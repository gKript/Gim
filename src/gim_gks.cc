//
//  gim_gks.cc
//
//  See gim_gks.h. The script is split in lines once; each block (if, else, while, end) knows where to jump.
//
//  Gim classes: gim_string_obj, gim_list_obj, gim_file_obj / gim_file_manager_obj, gim_error_obj, gim_signal_obj,
//  gim_expr_obj.
//  Standard library, on purpose: strncmp to test "try" inside a line; new/delete for objects with a constructor
//  (gim_memory gives raw bytes).
//

#include "../include/gim.h"

#define GIM_GKS_MAX_BLOCKS	64
#define GIM_GKS_MAX_RUNS	16		/* run inside run */

enum gim_gks_word { GKS_NONE , GKS_LET , GKS_IF , GKS_ELSE , GKS_END , GKS_WHILE , GKS_ECHO , GKS_LOG , GKS_EXIT , GKS_FOR , GKS_RUN , GKS_ELIF , GKS_COMMAND };

static const char * const gks_words[] = { "" , "let" , "if" , "else" , "end" , "while" , "echo" , "log" , "exit" , "for" , "run" , "elif" };

struct gim_gks_obj::line {
	gim_string_obj	rest;		/* what follows the first word */
	gim_string_obj	name;		/* the first word */
	int				word;
	int				jump;		/* while, for, elif, else: after end; end of a loop: the loop; -1 otherwise */
	int				next;		/* if, elif: the next elif or else, or the end */
	bool			tried;
};


static bool gks_space( char c ) {
	return c == ' ' || c == '\t' || c == '\r';
}

static bool gks_name_char( char c ) {
	return ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || ( c >= '0' && c <= '9' ) || c == '_';
}


static _gim_flag gks_variable( const char * name , gim_value_obj & out , void * data ) {
	return ( (gim_gks_obj *) data )->get( name , out );
}


gim_gks_obj::gim_gks_obj( void ) : vars( NULL ) , commands( NULL ) , out_fn( NULL ) , out_data( NULL ) , code( 0 ) , leaving( false ) , nest( 0 ) {
	expr.variables( gks_variable , this );
}


gim_gks_obj::~gim_gks_obj() {
	if ( vars != NULL ) {
		for ( _gim_Uint32 n = 1 ; n <= vars->items() ; n++ )
			delete (variable *) vars->get_item( n );
		vars->clear();		/* the members are already deleted */
		delete vars;
	}
	if ( commands != NULL ) {
		for ( _gim_Uint32 n = 1 ; n <= commands->items() ; n++ )
			delete (entry *) commands->get_item( n );
		commands->clear();
		delete commands;
	}
}


gim_gks_obj::variable * gim_gks_obj::find_var( const char * name ) {
	if ( vars == NULL )
		return NULL;
	for ( _gim_Uint32 n = 1 ; n <= vars->items() ; n++ ) {
		variable * v = (variable *) vars->get_item( n );
		if ( v->name.equal( name ) == __GIM_YES )
			return v;
	}
	return NULL;
}


gim_gks_obj::entry * gim_gks_obj::find_command( const char * name ) {
	if ( commands == NULL )
		return NULL;
	for ( _gim_Uint32 n = 1 ; n <= commands->items() ; n++ ) {
		entry * e = (entry *) commands->get_item( n );
		if ( e->name.equal( name ) == __GIM_YES )
			return e;
	}
	return NULL;
}


void gim_gks_obj::set( const char * name , gim_value_obj & value ) {
	variable * v = find_var( name );
	if ( v == NULL ) {
		v = new variable;
		v->name.set( name );
		if ( vars == NULL )
			vars = new gim_list_obj;
		vars->add_item( v );
	}
	v->value = value;
}


void gim_gks_obj::set_text( const char * name , const char * value ) {
	gim_value_obj v;
	v.set_text( value );
	set( name , v );
}


_gim_flag gim_gks_obj::get( const char * name , gim_value_obj & value ) {
	variable * v = find_var( name );
	if ( v == NULL )
		return __GIM_NOT_OK;
	value = v->value;
	return __GIM_OK;
}


_gim_flag gim_gks_obj::command( const char * name , gim_gks_cmd_fn fn , void * data ) {
	if ( name == NULL || *name == '\0' || fn == NULL )
		return __GIM_NOT_OK;
	gim_string_obj wanted( name );
	for ( int w = GKS_LET ; w <= GKS_ELIF ; w++ )
		if ( wanted.equal( gks_words[ w ] ) == __GIM_YES )
			return __GIM_NOT_OK;
	if ( wanted.equal( "try" ) == __GIM_YES )
		return __GIM_NOT_OK;
	entry * e = find_command( name );
	if ( e == NULL ) {
		e = new entry;
		e->name.set( name );
		if ( commands == NULL )
			commands = new gim_list_obj;
		commands->add_item( e );
	}
	e->fn = fn;
	e->data = data;
	return __GIM_OK;
}


void gim_gks_obj::output( gim_gks_out_fn fn , void * data ) {
	out_fn = fn;
	out_data = data;
}


void gim_gks_obj::failed( int number , const char * why ) {
	if ( number > 0 )
		message.set_format( "%s:%d: %s" , script.c_str() , number , why );
	else
		message.set_format( "%s: %s" , script.c_str() , why );
	gim_error->Set( GIM_ERROR_CRITICAL , "gim_gks_obj::run" , "%s" , message.c_str() );
}


_gim_flag gim_gks_obj::run_file( const char * path ) {
	script.set( path );
	message.clean();
	/* the check comes first: a gim_file_obj on a missing file cannot be closed */
	if ( path == NULL || gim_file_manager->exist( path ) != __GIM_EXIST ) {
		failed( 0 , "the script does not exist" );
		return __GIM_NOT_OK;
	}
	gim_file_obj file( path , __GIM_FILE_POINTER , __GIM_READ );
	if ( file.error() != __GIM_OK ) {
		failed( 0 , "the script cannot be opened" );
		return __GIM_NOT_OK;
	}
	char * buffer = (char *) file.load();
	gim_string_obj text( buffer );
	file.close();		/* frees the buffer too */
	return run_text( text.c_str() , path );
}


_gim_flag gim_gks_obj::run_text( const char * text , const char * name ) {
	gim_string_obj source( text );	/* a copy: name or text may be members of this object */
	gim_string_obj title( name );
	script = title;
	message.clean();
	code = 0;
	leaving = false;

	const char * p = source.c_str();
	if ( (unsigned char) p[ 0 ] == 0xEF && (unsigned char) p[ 1 ] == 0xBB && (unsigned char) p[ 2 ] == 0xBF )
		p += 3;		/* byte order mark written by some Windows editors */

	int n = 1;
	for ( const char * q = p ; *q ; q++ )
		if ( *q == '\n' )
			n++;
	line * lines = new line[ n ];

	for ( int i = 0 ; i < n ; i++ ) {
		const char * end = p;
		while ( *end && *end != '\n' )
			end++;
		/* the comment: the first # outside quotes */
		const char * stop = p;
		bool quoted = false;
		for ( ; stop < end ; stop++ ) {
			if ( quoted && *stop == '\\' && stop + 1 < end )
				stop++;
			else if ( *stop == '"' )
				quoted = ! quoted;
			else if ( *stop == '#' && ! quoted )
				break;
		}
		gim_string_obj all = source.substr( (_gim_Uint32) ( p - source.c_str() ) , (_gim_Uint32) ( stop - p ) );
		all.trim();
		const char * s = all.c_str();

		line & l = lines[ i ];
		l.tried = false;
		l.jump = -1;
		l.next = -1;
		if ( strncmp( s , "try" , 3 ) == 0 && ( s[ 3 ] == '\0' || gks_space( s[ 3 ] ) ) ) {
			l.tried = true;
			for ( s += 3 ; gks_space( *s ) ; s++ )
				;
		}
		const char * e = s;
		while ( *e && ! gks_space( *e ) )
			e++;
		l.name.set( s );
		l.name.erase( (_gim_Uint32) ( e - s ) , l.name.size() );
		while ( gks_space( *e ) )
			e++;
		l.rest.set( e );

		l.word = *s ? GKS_COMMAND : GKS_NONE;
		for ( int w = GKS_LET ; w <= GKS_ELIF ; w++ )
			if ( l.name.equal( gks_words[ w ] ) == __GIM_YES )
				l.word = w;

		p = *end ? end + 1 : end;
	}

	bool good = prepare( lines , n );
	/* the loops "for" that are running: a copy of the list and the next item */
	struct loop {
		int				at;
		_gim_Uint32		next;
		gim_value_obj	list;
	} loops[ GIM_GKS_MAX_BLOCKS ];
	int top = 0;
	for ( int i = 0 ; good && ! leaving && i < n ; ) {
		line & l = lines[ i ];
		if ( internal_gim->signals->stop_requested() == __GIM_YES ) {
			failed( i + 1 , "stopped by a signal" );
			good = false;
			break;
		}
		const char * why = "";
		if ( l.word == GKS_WHILE ) {
			bool yes = false;
			if ( expr.condition( l.rest.c_str() , yes ) != __GIM_OK ) {
				failed( i + 1 , expr.error() );
				good = false;
			}
			else
				i = yes ? i + 1 : l.jump;
			continue;
		}
		if ( l.word == GKS_IF ) {		/* the whole chain is decided here: if, then the elif one by one */
			int at = i;
			while ( good && ( lines[ at ].word == GKS_IF || lines[ at ].word == GKS_ELIF ) ) {
				bool yes = false;
				if ( expr.condition( lines[ at ].rest.c_str() , yes ) != __GIM_OK ) {
					failed( at + 1 , expr.error() );
					good = false;
				}
				else if ( yes )
					break;
				else
					at = lines[ at ].next;
			}
			i = at + 1;
			continue;
		}
		if ( l.word == GKS_FOR ) {
			if ( top == 0 || loops[ top - 1 ].at != i ) {		/* the loop starts */
				if ( expr.evaluate( l.rest.c_str() , loops[ top ].list ) != __GIM_OK ) {
					failed( i + 1 , expr.error() );
					good = false;
					continue;
				}
				if ( loops[ top ].list.type() != GIM_VALUE_LIST ) {
					failed( i + 1 , "for wants a list" );
					good = false;
					continue;
				}
				loops[ top ].at = i;
				loops[ top ].next = 1;
				top++;
			}
			loop & f = loops[ top - 1 ];
			if ( f.next > f.list.count() ) {
				f.list.set_int( 0 );
				top--;
				i = l.jump;
			}
			else {
				gim_value_obj item( *f.list.at( f.next++ ) );
				set( l.name.c_str() , item );
				i++;
			}
			continue;
		}
		/* reached from the branch above: the chain is over */
		if ( l.word == GKS_ELSE || l.word == GKS_ELIF || ( l.word == GKS_END && l.jump >= 0 ) ) {
			i = l.jump;
			continue;
		}
		if ( l.word != GKS_NONE && l.word != GKS_END ) {
			bool done = execute( l , why );
			if ( l.word != GKS_EXIT ) {
				gim_value_obj status;
				status.set_int( done ? 0 : 1 );
				set( "status" , status );
			}
			if ( ! done ) {
				if ( l.tried )
					gim_error->Set( GIM_ERROR_WARNING , "gim_gks_obj::run" , "%s:%d: %s (try)" , script.c_str() , i + 1 , why );
				else {
					failed( i + 1 , why );
					good = false;
				}
			}
		}
		i++;
	}
	delete [] lines;
	return good ? __GIM_OK : __GIM_NOT_OK;
}


/* Matches the blocks before anything runs, so a missing end does not leave a script done by half. */
bool gim_gks_obj::prepare( line * lines , int n ) {
	int open[ GIM_GKS_MAX_BLOCKS ] , last[ GIM_GKS_MAX_BLOCKS ];		/* the first line and the last branch */
	int depth = 0;
	for ( int i = 0 ; i < n ; i++ ) {
		int w = lines[ i ].word;
		if ( lines[ i ].tried && w != GKS_LET && w != GKS_ECHO && w != GKS_LOG && w != GKS_RUN && w != GKS_COMMAND ) {
			failed( i + 1 , "try wants a command or let" );
			return false;
		}
		if ( w == GKS_FOR ) {		/* for name in expression: name and expression are kept apart */
			const char * p = lines[ i ].rest.c_str();
			char name[ 64 ];
			size_t k = 0;
			if ( ! ( *p >= '0' && *p <= '9' ) )
				while ( gks_name_char( *p ) && k < sizeof( name ) - 1 )
					name[ k++ ] = *p++;
			name[ k ] = '\0';
			while ( gks_space( *p ) )
				p++;
			if ( k == 0 || p[ 0 ] != 'i' || p[ 1 ] != 'n' || gks_name_char( p[ 2 ] ) ) {
				failed( i + 1 , "write: for name in list" );
				return false;
			}
			gim_string_obj list( p + 2 );
			lines[ i ].name.set( name );
			lines[ i ].rest = list;
		}
		if ( w == GKS_IF || w == GKS_WHILE || w == GKS_FOR ) {
			if ( depth >= GIM_GKS_MAX_BLOCKS ) {
				failed( i + 1 , "too many blocks one inside the other" );
				return false;
			}
			open[ depth ] = i;
			last[ depth ] = i;
			depth++;
		}
		else if ( w == GKS_ELSE || w == GKS_ELIF ) {
			bool in_if = depth > 0 && lines[ open[ depth - 1 ] ].word == GKS_IF && lines[ last[ depth - 1 ] ].word != GKS_ELSE;
			if ( w == GKS_ELSE && ( ! in_if || lines[ i ].rest.empty() != __GIM_YES ) ) {
				failed( i + 1 , "else without its if (else stands alone on its line)" );
				return false;
			}
			if ( w == GKS_ELIF && ! in_if ) {
				failed( i + 1 , "elif without its if" );
				return false;
			}
			lines[ last[ depth - 1 ] ].next = i;
			last[ depth - 1 ] = i;
		}
		else if ( w == GKS_END ) {
			if ( depth == 0 || lines[ i ].rest.empty() != __GIM_YES ) {
				failed( i + 1 , "end without if, while or for (end stands alone on its line)" );
				return false;
			}
			depth--;
			int start = open[ depth ];
			if ( lines[ start ].word == GKS_WHILE || lines[ start ].word == GKS_FOR ) {
				lines[ start ].jump = i + 1;
				lines[ i ].jump = start;
			}
			else {
				lines[ last[ depth ] ].next = i;
				for ( int at = lines[ start ].next ; at != i ; at = lines[ at ].next )
					lines[ at ].jump = i + 1;
			}
		}
	}
	if ( depth > 0 ) {
		failed( open[ depth - 1 ] + 1 , "this block has no end" );
		return false;
	}
	return true;
}


/* p is on a "$": appends to out the value of the variable that follows. */
bool gim_gks_obj::expand( const char * & p , gim_string_obj & out , const char * & why ) {
	p++;
	if ( *p == '$' ) {
		p++;
		out.cat( "$" );
		return true;
	}
	bool braces = *p == '{';
	if ( braces )
		p++;
	char name[ 64 ];
	size_t n = 0;
	while ( gks_name_char( *p ) && n < sizeof( name ) - 1 )
		name[ n++ ] = *p++;
	name[ n ] = '\0';
	if ( n == 0 || ( braces && *p++ != '}' ) ) {
		why = "wrong variable name after \"$\" (write $$ for a dollar)";
		return false;
	}
	variable * v = find_var( name );
	if ( v == NULL ) {
		reason.set_format( "unknown variable \"%s\"" , name );
		why = reason.c_str();
		return false;
	}
	if ( v->value.type() == GIM_VALUE_LIST && *p == '[' ) {
		why = "an item of a list is taken with let: let x = $list[1]";
		return false;
	}
	gim_string_obj text;
	v->value.to_text( text );
	out.cat( text.c_str() );
	return true;
}


/* Splits a command in words (added to out as gim_string_obj, owned by the caller), replacing the variables. */
bool gim_gks_obj::words( const char * p , gim_list_obj & out , const char * & why ) {
	while ( *p ) {
		while ( gks_space( *p ) )
			p++;
		if ( ! *p )
			break;
		/* "$name..." alone: one word for each item of the list; for anything else the dots are text */
		if ( *p == '$' ) {
			const char * q = p + 1;
			bool braces = *q == '{';
			if ( braces )
				q++;
			char name[ 64 ];
			size_t k = 0;
			while ( gks_name_char( *q ) && k < sizeof( name ) - 1 )
				name[ k++ ] = *q++;
			name[ k ] = '\0';
			if ( braces && *q == '}' )
				q++;
			else if ( braces )
				k = 0;
			variable * v = k > 0 && q[ 0 ] == '.' && q[ 1 ] == '.' && q[ 2 ] == '.' && ( q[ 3 ] == '\0' || gks_space( q[ 3 ] ) ) ? find_var( name ) : NULL;
			if ( v != NULL && v->value.type() == GIM_VALUE_LIST ) {
				for ( _gim_Uint32 j = 1 ; j <= v->value.count() ; j++ ) {
					if ( out.items() >= GIM_GKS_MAX_ARGS - 1 ) {
						why = "too many words in a command";
						return false;
					}
					gim_value_obj item( *v->value.at( j ) );
					gim_string_obj * w = new gim_string_obj;
					item.to_text( *w );
					out.add_item( w );
				}
				p = q + 3;
				continue;
			}
		}
		if ( out.items() >= GIM_GKS_MAX_ARGS - 1 ) {
			why = "too many words in a command";
			return false;
		}
		gim_string_obj * w = new gim_string_obj;
		out.add_item( w );
		bool quoted = false;
		while ( *p && ( quoted || ! gks_space( *p ) ) ) {
			char one[ 2 ] = { *p , 0 };
			if ( *p == '"' ) {
				quoted = ! quoted;
				p++;
				continue;
			}
			if ( *p == '$' ) {
				if ( ! expand( p , *w , why ) )
					return false;
				continue;
			}
			/* inside quotes \" and \\ ; elsewhere \ is an ordinary character (Windows paths) */
			if ( quoted && *p == '\\' && ( p[ 1 ] == '"' || p[ 1 ] == '\\' ) )
				one[ 0 ] = *++p;
			w->cat( one );
			p++;
		}
		if ( quoted ) {
			why = "text without the closing quote";
			return false;
		}
	}
	return true;
}


bool gim_gks_obj::assign( const char * p , const char * & why ) {
	char name[ 64 ];
	size_t n = 0;
	if ( ! ( *p >= '0' && *p <= '9' ) )
		while ( gks_name_char( *p ) && n < sizeof( name ) - 1 )
			name[ n++ ] = *p++;
	name[ n ] = '\0';
	while ( gks_space( *p ) )
		p++;
	if ( n == 0 || *p != '=' || p[ 1 ] == '=' ) {
		why = "write: let name = expression";
		return false;
	}
	gim_value_obj v;
	if ( expr.evaluate( p + 1 , v ) != __GIM_OK ) {
		why = expr.error();
		return false;
	}
	set( name , v );
	return true;
}


bool gim_gks_obj::execute( line & l , const char * & why ) {
	if ( l.word == GKS_LET )
		return assign( l.rest.c_str() , why );

	if ( l.word == GKS_EXIT ) {
		if ( l.rest.empty() != __GIM_YES ) {
			gim_value_obj v;
			if ( expr.evaluate( l.rest.c_str() , v ) != __GIM_OK ) {
				why = expr.error();
				return false;
			}
			if ( v.type() != GIM_VALUE_INT ) {
				why = "exit wants an integer";
				return false;
			}
			code = (int) v.integer();
		}
		leaving = true;
		return true;
	}

	if ( l.word == GKS_RUN )
		return run_other( l.rest.c_str() , why );

	gim_list_obj * list = new gim_list_obj;
	bool done = true;
	entry * e = NULL;
	if ( l.word == GKS_COMMAND ) {
		e = find_command( l.name.c_str() );
		if ( e == NULL ) {
			reason.set_format( "unknown command \"%s\"" , l.name.c_str() );
			why = reason.c_str();
			done = false;
		}
		else {
			gim_string_obj * first = new gim_string_obj( l.name.c_str() );
			list->add_item( first );
		}
	}
	if ( done )
		done = words( l.rest.c_str() , *list , why );

	int argc = (int) list->items();
	if ( done && l.word == GKS_COMMAND ) {
		char * argv[ GIM_GKS_MAX_ARGS + 1 ];
		for ( int k = 0 ; k < argc ; k++ )
			argv[ k ] = ( (gim_string_obj *) list->get_item( k + 1 ) )->c_str();
		argv[ argc ] = NULL;
		if ( e->fn( *this , argc , argv , e->data ) != __GIM_OK ) {
			reason.set_format( "the command \"%s\" failed" , l.name.c_str() );
			why = reason.c_str();
			done = false;
		}
	}
	else if ( done ) {		/* echo, log */
		int from = 1;
		const char * type = GIM_ERROR_MESSAGE;
		if ( l.word == GKS_LOG && argc > 0 && ( (gim_string_obj *) list->get_item( 1 ) )->equal( "warning" ) == __GIM_YES ) {
			type = GIM_ERROR_WARNING;
			from = 2;
		}
		gim_string_obj text;
		for ( int k = from ; k <= argc ; k++ ) {
			if ( k > from )
				text.cat( " " );
			text.cat( ( (gim_string_obj *) list->get_item( k ) )->c_str() );
		}
		if ( l.word == GKS_ECHO )
			write( text.c_str() );
		else
			gim_error->Set( type , "gks::log" , "%.900s" , text.c_str() );
	}

	for ( _gim_Uint32 k = 1 ; k <= list->items() ; k++ )
		delete (gim_string_obj *) list->get_item( k );
	list->clear();
	delete list;
	return done;
}


/* "run file": the same object runs the other script, with the same variables, commands and functions. The state of
   the script that is running (name, exit) is put aside and restored; exit in the other script ends only that one. */
bool gim_gks_obj::run_other( const char * rest , const char * & why ) {
	gim_list_obj * list = new gim_list_obj;
	bool done = words( rest , *list , why );
	gim_string_obj path;
	if ( done && list->items() != 1 ) {
		why = "write: run file.gks";
		done = false;
	}
	if ( done )
		path.set( ( (gim_string_obj *) list->get_item( 1 ) )->c_str() );
	for ( _gim_Uint32 k = 1 ; k <= list->items() ; k++ )
		delete (gim_string_obj *) list->get_item( k );
	list->clear();
	delete list;
	if ( ! done )
		return false;
	if ( nest >= GIM_GKS_MAX_RUNS ) {
		why = "too many scripts one inside the other";
		return false;
	}
	gim_string_obj mine( script.c_str() );
	int my_code = code;
	nest++;
	done = run_file( path.c_str() ) == __GIM_OK;
	nest--;
	if ( ! done ) {
		reason.set( message.c_str() );
		why = reason.c_str();
	}
	message.clean();
	script = mine;
	code = my_code;
	leaving = false;
	return done;
}


/* the log of Gim formats into a buffer of 1024 characters: a longer line is cut there */
void gim_gks_obj::write( const char * line_text ) {
	if ( out_fn != NULL )
		out_fn( line_text , out_data );
	else
		gim_error->Set( GIM_ERROR_MESSAGE , "gks::echo" , "%.900s" , line_text );
}


/* ---- other programs: exec and capture() ------------------------------------------------------------------- */

static void gks_exec_line( const char * text , void * data ) {
	( (gim_gks_obj *) data )->write( text );
}

static void gks_set_exit( gim_gks_obj & gks , int code ) {
	gim_value_obj v;
	v.set_int( code );
	gks.set( "exit" , v );
}

static _gim_flag gks_exec( gim_gks_obj & gks , int argc , char ** argv , void * ) {
	int code = -1;
	gim_process_result r = GIM_PROCESS_NOT_STARTED;
	if ( argc > 1 )
		r = gim_process_obj::run( argv + 1 , gks_exec_line , &gks , code );
	gks_set_exit( gks , code );
	return r == GIM_PROCESS_EXITED && code == 0 ? __GIM_OK : __GIM_NOT_OK;
}

struct gks_captured {
	gim_value_obj	lines;
	bool			full;
};

static void gks_capture_line( const char * text , void * data ) {
	gks_captured & c = *(gks_captured *) data;
	gim_value_obj v;
	v.set_text( text );
	if ( c.lines.push( v ) != __GIM_OK )
		c.full = true;
}

/* capture(program, arguments...): the lines written by the program; a list argument gives one argument for each item */
static _gim_flag gks_capture( gim_value_obj * args , int n , gim_value_obj & out , gim_string_obj & why , void * data ) {
	gim_gks_obj & gks = *(gim_gks_obj *) data;
	gim_string_obj words[ GIM_GKS_MAX_ARGS ];
	char * argv[ GIM_GKS_MAX_ARGS + 1 ];
	int argc = 0;
	for ( int k = 0 ; k < n ; k++ ) {
		bool list = args[ k ].type() == GIM_VALUE_LIST;
		_gim_Uint32 items = list ? args[ k ].count() : 1;
		for ( _gim_Uint32 j = 1 ; j <= items ; j++ ) {
			if ( argc >= GIM_GKS_MAX_ARGS ) {
				why.set( "too many arguments" );
				return __GIM_NOT_OK;
			}
			gim_value_obj one( list ? *args[ k ].at( j ) : args[ k ] );
			one.to_text( words[ argc ] );
			argv[ argc ] = words[ argc ].c_str();
			argc++;
		}
	}
	argv[ argc ] = NULL;
	gks_captured c;
	c.full = false;
	c.lines.set_list();
	int code = -1;
	gim_process_result r = gim_process_obj::run( argv , gks_capture_line , &c , code );
	gks_set_exit( gks , code );
	if ( r != GIM_PROCESS_EXITED ) {
		why.set( r == GIM_PROCESS_STOPPED ? "stopped by a signal" : "the program cannot be started" );
		return __GIM_NOT_OK;
	}
	if ( c.full ) {
		why.set( "the program wrote too many lines for a list" );
		return __GIM_NOT_OK;
	}
	out = c.lines;
	return __GIM_OK;
}

void gim_gks_obj::add_process( void ) {
	command( "exec" , gks_exec );
	expr.function( "capture" , -1 , gks_capture , this );
}
