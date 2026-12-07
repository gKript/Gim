//
//  gim_expr.cc
//
//  See gim_expr.h. Recursive descent: one method per level of precedence. With live == false the expression is
//  only read (right side of "and"/"or" when the left side has decided): nothing is computed and no value error is raised.
//
//  Gim classes: gim_string_obj (texts, number reading and writing), gim_list_obj (user functions).
//  Standard library, on purpose:
//  - math.h and the overflow builtins: Gim has no class for arithmetic;
//  - strlen/strncmp on the reading cursor: a gim_string_obj would copy the rest of the expression at each test;
//  - new/delete for objects with a constructor: gim_memory gives raw bytes.
//

#include "../include/gim.h"
#include <math.h>
#include <limits.h>

#define GIM_EXPR_MAX_DEPTH	200

void gim_value_obj::to_text( gim_string_obj & out ) {
	if ( kind == GIM_VALUE_INT )
		out.set_int( i );
	else if ( kind == GIM_VALUE_REAL ) {
		out.set_format( "%.15g" , d );
		out.replace( "," , "." );		/* the locale may write a comma */
	}
	else if ( kind == GIM_VALUE_TEXT )
		out.set( s.c_str() );
	else {
		gim_string_obj all , one;
		for ( _gim_Uint32 n = 1 ; n <= count() ; n++ ) {
			( (gim_value_obj *) l->get_item( n ) )->to_text( one );
			if ( n > 1 )
				all.cat( " " );
			all.cat( one.c_str() );
		}
		out.set( all.c_str() );
	}
}


/* The items are gim_value_obj made with new: they are deleted here, then the list only frees its own nodes. */
void gim_value_obj::drop( void ) {
	if ( l == NULL )
		return;
	if ( l->items() > 0 ) {
		l->rewind();
		for ( _gim_Uint32 n = l->items() ; n > 0 ; n-- ) {
			delete (gim_value_obj *) l->get_item();
			l->next_item();
		}
	}
	l->clear();
	delete l;
	l = NULL;
}


/* The new list is built before the old one is dropped: o may be an item of this value. */
gim_value_obj & gim_value_obj::operator=( const gim_value_obj & o ) {
	if ( this == &o )
		return *this;
	gim_list_obj * copy = NULL;
	if ( o.l != NULL && o.l->items() > 0 ) {
		copy = new gim_list_obj;
		o.l->rewind();
		for ( _gim_Uint32 n = o.l->items() ; n > 0 ; n-- ) {
			copy->add_item( new gim_value_obj( *(gim_value_obj *) o.l->get_item() ) );
			o.l->next_item();
		}
	}
	kind = o.kind;
	i = o.i;
	d = o.d;
	s = o.s;
	drop();
	l = copy;
	return *this;
}


_gim_flag gim_value_obj::push( const gim_value_obj & v ) {
	if ( kind != GIM_VALUE_LIST || count() >= GIM_VALUE_MAX_ITEMS || v.levels() >= GIM_VALUE_MAX_LEVELS )
		return __GIM_NOT_OK;
	gim_value_obj * item = new gim_value_obj( v );
	if ( l == NULL )
		l = new gim_list_obj;
	l->add_item( item );
	return __GIM_OK;
}


_gim_Uint32 gim_value_obj::count( void ) const {
	return l == NULL ? 0 : l->items();
}


const gim_value_obj * gim_value_obj::at( _gim_Llong index ) const {
	if ( index < 1 || index > (_gim_Llong) count() )
		return NULL;
	return (const gim_value_obj *) l->get_item( (_gim_Uint32) index );
}


int gim_value_obj::levels( void ) const {
	if ( kind != GIM_VALUE_LIST )
		return 0;
	int deepest = 0;
	for ( _gim_Uint32 n = 1 ; n <= count() ; n++ ) {
		int one = at( n )->levels();
		if ( one > deepest )
			deepest = one;
	}
	return deepest + 1;
}


static bool number( const gim_value_obj & v ) {
	return v.type() == GIM_VALUE_INT || v.type() == GIM_VALUE_REAL;
}


gim_expr_obj::gim_expr_obj( void ) : p( NULL ) , depth( 0 ) , var_fn( NULL ) , var_data( NULL ) , functions( NULL ) {
}


gim_expr_obj::~gim_expr_obj() {
	if ( functions != NULL ) {
		for ( _gim_Uint32 n = 1 ; n <= functions->items() ; n++ )
			delete (item *) functions->get_item( n );
		functions->clear();		/* the members are already deleted */
		delete functions;
	}
}


void gim_expr_obj::variables( gim_expr_var_fn fn , void * data ) {
	var_fn = fn;
	var_data = data;
}


gim_expr_obj::item * gim_expr_obj::find( const char * name ) {
	if ( functions == NULL )
		return NULL;
	for ( _gim_Uint32 n = 1 ; n <= functions->items() ; n++ ) {
		item * it = (item *) functions->get_item( n );
		if ( it->name.equal( name ) == __GIM_YES )
			return it;
	}
	return NULL;
}


_gim_flag gim_expr_obj::function( const char * name , int args , gim_expr_fn fn , void * data ) {
	if ( name == NULL || *name == '\0' || fn == NULL || args > GIM_EXPR_MAX_ARGS )
		return __GIM_NOT_OK;
	item * it = find( name );
	if ( it == NULL ) {
		it = new item;
		it->name.set( name );
		if ( functions == NULL )
			functions = new gim_list_obj;
		functions->add_item( it );
	}
	it->args = args;
	it->fn = fn;
	it->data = data;
	return __GIM_OK;
}


/* Keeps the first reason: it is the one nearest to the cause. Always returns false. */
bool gim_expr_obj::fail( const char * fmt , ... ) {
	if ( message.empty() == __GIM_YES ) {
		va_list ap;
		va_start( ap , fmt );
		message.set_vformat( fmt , ap );
		va_end( ap );
	}
	return false;
}


void gim_expr_obj::skip( void ) {
	while ( *p == ' ' || *p == '\t' || *p == '\r' || *p == '\n' )
		p++;
}


static bool name_start( char c ) {
	return ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || c == '_';
}

static bool name_char( char c ) {
	return name_start( c ) || ( c >= '0' && c <= '9' );
}


/* Consumes the keyword w, only if it is a whole word. */
bool gim_expr_obj::word( const char * w ) {
	skip();
	size_t n = strlen( w );
	if ( strncmp( p , w , n ) != 0 || name_char( p[ n ] ) )
		return false;
	p += n;
	return true;
}


bool gim_expr_obj::sign( const char * s ) {
	skip();
	size_t n = strlen( s );
	if ( strncmp( p , s , n ) != 0 )
		return false;
	p += n;
	return true;
}


bool gim_expr_obj::read_name( gim_string_obj & name ) {
	char buf[ 64 ];
	size_t n = 0;
	/* a name can start with a digit only after "$" ($1: the arguments of a script); a number is read before */
	if ( ! name_char( *p ) )
		return false;
	while ( name_char( *p ) ) {
		if ( n >= sizeof( buf ) - 1 )
			return false;
		buf[ n++ ] = *p++;
	}
	buf[ n ] = '\0';
	name.set( buf );
	return true;
}


bool gim_expr_obj::truth( gim_value_obj & v , bool & out ) {
	if ( v.type() == GIM_VALUE_LIST )
		return fail( "a list is not a condition: use len()" );
	if ( v.type() == GIM_VALUE_TEXT )
		return fail( "a text is not a condition: compare it, for example != \"\"" );
	out = v.type() == GIM_VALUE_INT ? v.integer() != 0 : v.real() != 0.0;
	return true;
}


_gim_flag gim_expr_obj::evaluate( const char * text , gim_value_obj & out ) {
	message.clean();
	if ( text == NULL ) {
		fail( "no expression" );
		return __GIM_NOT_OK;
	}
	p = text;
	depth = 0;
	if ( ! or_expr( out , true ) )
		return __GIM_NOT_OK;
	skip();
	if ( *p != '\0' ) {
		fail( "unexpected \"%.20s\"" , p );
		return __GIM_NOT_OK;
	}
	return __GIM_OK;
}


_gim_flag gim_expr_obj::condition( const char * text , bool & out ) {
	gim_value_obj v;
	if ( evaluate( text , v ) != __GIM_OK || ! truth( v , out ) )
		return __GIM_NOT_OK;
	return __GIM_OK;
}


bool gim_expr_obj::or_expr( gim_value_obj & v , bool live ) {
	if ( ! and_expr( v , live ) )
		return false;
	while ( word( "or" ) ) {
		bool a = false , b = false;
		if ( live && ! truth( v , a ) )
			return false;
		gim_value_obj r;
		if ( ! and_expr( r , live && ! a ) )
			return false;
		if ( live && ! a && ! truth( r , b ) )
			return false;
		v.set_int( a || b );
	}
	return true;
}


bool gim_expr_obj::and_expr( gim_value_obj & v , bool live ) {
	if ( ! not_expr( v , live ) )
		return false;
	while ( word( "and" ) ) {
		bool a = false , b = false;
		if ( live && ! truth( v , a ) )
			return false;
		gim_value_obj r;
		if ( ! not_expr( r , live && a ) )
			return false;
		if ( live && a && ! truth( r , b ) )
			return false;
		v.set_int( a && b );
	}
	return true;
}


bool gim_expr_obj::not_expr( gim_value_obj & v , bool live ) {
	if ( ! word( "not" ) )
		return compare( v , live );
	if ( ++depth > GIM_EXPR_MAX_DEPTH )
		return fail( "expression too deep" );
	if ( ! not_expr( v , live ) )
		return false;
	depth--;
	bool a = false;
	if ( live && ! truth( v , a ) )
		return false;
	v.set_int( ! a );
	return true;
}


bool gim_expr_obj::compare( gim_value_obj & v , bool live ) {
	if ( ! sum( v , live ) )
		return false;
	int op;
	if      ( sign( "==" ) ) op = 0;
	else if ( sign( "!=" ) ) op = 1;
	else if ( sign( "<=" ) ) op = 2;
	else if ( sign( ">=" ) ) op = 3;
	else if ( sign( "<" ) )  op = 4;
	else if ( sign( ">" ) )  op = 5;
	else
		return true;
	gim_value_obj r;
	if ( ! sum( r , live ) )
		return false;
	if ( ! live ) {
		v.set_int( 0 );
		return true;
	}
	int c;
	if ( v.type() == GIM_VALUE_LIST || r.type() == GIM_VALUE_LIST )
		return fail( "a list cannot be compared: compare its items" );
	bool vt = v.type() == GIM_VALUE_TEXT , rt = r.type() == GIM_VALUE_TEXT;
	if ( vt != rt )
		return fail( "cannot compare a text with a number: use num() or str()" );
	if ( vt )
		c = v.compare( r );
	else if ( v.type() == GIM_VALUE_INT && r.type() == GIM_VALUE_INT )
		c = v.integer() < r.integer() ? -1 : v.integer() > r.integer() ? 1 : 0;
	else
		c = v.real() < r.real() ? -1 : v.real() > r.real() ? 1 : 0;
	v.set_int( op == 0 ? c == 0 : op == 1 ? c != 0 : op == 2 ? c <= 0 : op == 3 ? c >= 0 : op == 4 ? c < 0 : c > 0 );
	return true;
}


bool gim_expr_obj::arithmetic( char op , gim_value_obj & a , gim_value_obj & b ) {
	if ( a.type() == GIM_VALUE_LIST || b.type() == GIM_VALUE_LIST )
		return fail( "\"%c\" does not work on a list (to add an item use push())" , op );
	bool at = a.type() == GIM_VALUE_TEXT , bt = b.type() == GIM_VALUE_TEXT;
	if ( at || bt ) {
		if ( op != '+' || ! ( at && bt ) )
			return fail( "\"%c\" wants numbers (+ also joins two texts: use str() for a number)" , op );
		gim_string_obj joined( a.text() );
		joined.cat( b.text() );
		a.set_text( joined.c_str() );
		return true;
	}
	bool ints = a.type() == GIM_VALUE_INT && b.type() == GIM_VALUE_INT;
	if ( ( op == '/' || op == '%' ) && b.real() == 0.0 )
		return fail( "division by zero" );
	if ( op == '%' && ! ints )
		return fail( "\"%%\" wants two integers" );
	if ( ints ) {
		long long x = a.integer() , y = b.integer() , r = 0;
		bool over = false;
		if      ( op == '+' ) over = __builtin_add_overflow( x , y , &r );
		else if ( op == '-' ) over = __builtin_sub_overflow( x , y , &r );
		else if ( op == '*' ) over = __builtin_mul_overflow( x , y , &r );
		else if ( op == '%' ) r = y == -1 ? 0 : x % y;
		else {
			if ( x == LLONG_MIN && y == -1 )
				over = true;
			else if ( x % y != 0 ) {		/* not exact: a decimal result */
				a.set_real( (double) x / (double) y );
				return true;
			}
			else
				r = x / y;
		}
		if ( over )
			return fail( "integer overflow" );
		a.set_int( r );
		return true;
	}
	double x = a.real() , y = b.real();
	double r = op == '+' ? x + y : op == '-' ? x - y : op == '*' ? x * y : x / y;
	if ( ! isfinite( r ) )
		return fail( "number out of range" );
	a.set_real( r );
	return true;
}


bool gim_expr_obj::sum( gim_value_obj & v , bool live ) {
	if ( ! product( v , live ) )
		return false;
	for ( ;; ) {
		char op;
		if      ( sign( "+" ) ) op = '+';
		else if ( sign( "-" ) ) op = '-';
		else
			return true;
		gim_value_obj r;
		if ( ! product( r , live ) || ( live && ! arithmetic( op , v , r ) ) )
			return false;
	}
}


bool gim_expr_obj::product( gim_value_obj & v , bool live ) {
	if ( ! unary( v , live ) )
		return false;
	for ( ;; ) {
		char op;
		if      ( sign( "*" ) ) op = '*';
		else if ( sign( "/" ) ) op = '/';
		else if ( sign( "%" ) ) op = '%';
		else
			return true;
		gim_value_obj r;
		if ( ! unary( r , live ) || ( live && ! arithmetic( op , v , r ) ) )
			return false;
	}
}


bool gim_expr_obj::unary( gim_value_obj & v , bool live ) {
	if ( ! sign( "-" ) )
		return primary( v , live );
	if ( ++depth > GIM_EXPR_MAX_DEPTH )
		return fail( "expression too deep" );
	if ( ! unary( v , live ) )
		return false;
	depth--;
	if ( ! live )
		return true;
	if ( ! number( v ) )
		return fail( "\"-\" wants a number" );
	if ( v.type() == GIM_VALUE_REAL )
		v.set_real( -v.real() );
	else if ( v.integer() == LLONG_MIN )
		return fail( "integer overflow" );
	else
		v.set_int( -v.integer() );
	return true;
}


/* A value, followed by any number of [index]. */
bool gim_expr_obj::primary( gim_value_obj & v , bool live ) {
	if ( ! atom( v , live ) )
		return false;
	while ( sign( "[" ) ) {
		if ( ++depth > GIM_EXPR_MAX_DEPTH )
			return fail( "expression too deep" );
		gim_value_obj index;
		if ( ! or_expr( index , live ) )
			return false;
		depth--;
		if ( ! sign( "]" ) )
			return fail( "missing \"]\"" );
		if ( ! live )
			continue;
		if ( v.type() != GIM_VALUE_LIST )
			return fail( "\"[ ]\" wants a list" );
		if ( index.type() != GIM_VALUE_INT )
			return fail( "the index of a list is an integer" );
		const gim_value_obj * item = v.at( index.integer() );
		if ( item == NULL )
			return fail( "index %lld outside the list (it has %u items)" , (long long) index.integer() , (unsigned) v.count() );
		v = *item;
	}
	return true;
}


bool gim_expr_obj::atom( gim_value_obj & v , bool live ) {
	skip();
	if ( sign( "[" ) ) {
		if ( ++depth > GIM_EXPR_MAX_DEPTH )
			return fail( "expression too deep" );
		v.set_list();
		if ( ! sign( "]" ) ) {
			do {
				gim_value_obj item;
				if ( ! or_expr( item , live ) )
					return false;
				if ( live && v.push( item ) != __GIM_OK )
					return fail( "the list is too long or too deep" );
			} while ( sign( "," ) );
			if ( ! sign( "]" ) )
				return fail( "missing \"]\"" );
		}
		depth--;
		return true;
	}
	if ( sign( "(" ) ) {
		if ( ++depth > GIM_EXPR_MAX_DEPTH )
			return fail( "expression too deep" );
		if ( ! or_expr( v , live ) )
			return false;
		depth--;
		return sign( ")" ) ? true : fail( "missing \")\"" );
	}
	if ( *p >= '0' && *p <= '9' ) {
		gim_string_obj digits;
		char one[ 2 ] = { 0 , 0 };
		bool real = false;
		while ( ( *p >= '0' && *p <= '9' ) || ( ! real && *p == '.' && p[ 1 ] >= '0' && p[ 1 ] <= '9' ) ) {
			real = real || *p == '.';
			one[ 0 ] = *p++;
			digits.cat( one );
		}
		_gim_Llong i = 0;
		double d = 0;
		if ( ( real ? digits.parse_float( d ) : digits.parse_int( i ) ) != __GIM_OK )
			return fail( "number out of range" );
		if ( real )
			v.set_real( d );
		else
			v.set_int( i );
		return name_char( *p ) ? fail( "wrong number" ) : true;
	}
	if ( *p == '"' ) {
		gim_string_obj s;
		char one[ 2 ] = { 0 , 0 };
		for ( p++ ; *p != '"' ; p++ ) {
			if ( *p == '\0' )
				return fail( "text without the closing quote" );
			one[ 0 ] = *p;
			if ( *p == '\\' && p[ 1 ] != '\0' ) {
				p++;
				one[ 0 ] = *p == 'n' ? '\n' : *p == 't' ? '\t' : *p;
			}
			s.cat( one );
		}
		p++;
		v.set_text( s.c_str() );
		return true;
	}
	if ( *p == '$' ) {
		p++;
		bool braces = *p == '{';
		if ( braces )
			p++;
		gim_string_obj name;
		if ( ! read_name( name ) || ( braces && *p++ != '}' ) )
			return fail( "wrong variable name after \"$\"" );
		if ( ! live ) {
			v.set_int( 0 );
			return true;
		}
		if ( var_fn == NULL || var_fn( name.c_str() , v , var_data ) != __GIM_OK )
			return fail( "unknown variable \"%s\"" , name.c_str() );
		return true;
	}
	if ( word( "true" ) )  { v.set_int( 1 ); return true; }
	if ( word( "false" ) ) { v.set_int( 0 ); return true; }
	gim_string_obj name;
	if ( read_name( name ) ) {
		if ( ! sign( "(" ) )
			return fail( "\"%s\" is not known: a variable is written $%s" , name.c_str() , name.c_str() );
		return call( name , v , live );
	}
	return fail( *p == '\0' ? "the expression is incomplete" : "unexpected \"%.20s\"" , p );
}


bool gim_expr_obj::call( gim_string_obj & called , gim_value_obj & v , bool live ) {
	const char * name = called.c_str();
	gim_value_obj args[ GIM_EXPR_MAX_ARGS ];
	int n = 0;
	if ( ++depth > 20 )		/* every level keeps its arguments on the stack */
		return fail( "too many functions one inside the other" );
	if ( ! sign( ")" ) ) {
		do {
			if ( n >= GIM_EXPR_MAX_ARGS )
				return fail( "too many arguments for %s()" , name );
			if ( ! or_expr( args[ n++ ] , live ) )
				return false;
		} while ( sign( "," ) );
		if ( ! sign( ")" ) )
			return fail( "missing \")\" after the arguments of %s()" , name );
	}
	depth--;

	item * user = find( name );
	if ( user != NULL ) {
		if ( ( user->args >= 0 && n != user->args ) || ( user->args < 0 && n == 0 ) )
			return fail( "wrong number of arguments for %s()" , name );
		if ( ! live ) {
			v.set_int( 0 );
			return true;
		}
		gim_string_obj why;
		if ( user->fn( args , n , v , why , user->data ) != __GIM_OK )
			return fail( "%s(): %s" , name , why.empty() == __GIM_YES ? "failed" : why.c_str() );
		return true;
	}

	static const char * const known[] = { "min" , "max" , "abs" , "round" , "int" , "len" , "str" , "num" , "push" };
	int f = 0;
	while ( f < 9 && called.equal( known[ f ] ) != __GIM_YES )
		f++;
	if ( f == 9 )
		return fail( "unknown function %s()" , name );
	if ( ( f < 2 && n == 0 ) || ( f >= 2 && f < 8 && n != 1 ) || ( f == 8 && n != 2 ) )
		return fail( "wrong number of arguments for %s()" , name );
	if ( ! live ) {
		v.set_int( 0 );
		return true;
	}
	gim_value_obj & a = args[ 0 ];
	if ( f == 5 ) {									/* len */
		if ( a.type() != GIM_VALUE_TEXT && a.type() != GIM_VALUE_LIST )
			return fail( "len() wants a text or a list" );
		v.set_int( a.type() == GIM_VALUE_LIST ? a.count() : a.length() );
	}
	else if ( f == 8 ) {							/* push: a new list with one item more */
		if ( a.type() != GIM_VALUE_LIST )
			return fail( "push() wants a list as first argument" );
		v = a;
		if ( v.push( args[ 1 ] ) != __GIM_OK )
			return fail( "the list is too long or too deep" );
	}
	else if ( f == 6 ) {							/* str */
		gim_string_obj s;
		a.to_text( s );
		v.set_text( s.c_str() );
	}
	else if ( f == 7 ) {							/* num: the whole text must be a number */
		if ( a.type() == GIM_VALUE_LIST )
			return fail( "num() wants a text or a number" );
		if ( a.type() != GIM_VALUE_TEXT ) {
			v = a;
			return true;
		}
		gim_string_obj number( a.text() );
		_gim_Llong i = 0;
		double d = 0;
		if ( number.parse_int( i ) == __GIM_OK )
			v.set_int( i );
		else if ( number.parse_float( d ) == __GIM_OK )
			v.set_real( d );
		else
			return fail( "num(): \"%.40s\" is not a number" , number.c_str() );
	}
	else {
		for ( int k = 0 ; k < n ; k++ )
			if ( ! number( args[ k ] ) )
				return fail( "%s() wants numbers" , name );
		if ( f < 2 ) {								/* min, max */
			int best = 0;
			for ( int k = 1 ; k < n ; k++ )
				if ( f == 0 ? args[ k ].real() < args[ best ].real() : args[ k ].real() > args[ best ].real() )
					best = k;
			v = args[ best ];
		}
		else if ( a.type() == GIM_VALUE_INT ) {		/* abs, round, int of an integer */
			if ( f == 2 && a.integer() == LLONG_MIN )
				return fail( "integer overflow" );
			v.set_int( f == 2 && a.integer() < 0 ? -a.integer() : a.integer() );
		}
		else if ( f == 2 )
			v.set_real( fabs( a.real() ) );
		else {
			double d = f == 3 ? ::round( a.real() ) : trunc( a.real() );
			if ( d >= 9.2233720368547758e18 || d < -9.2233720368547758e18 )
				return fail( "number out of range for an integer" );
			v.set_int( (long long) d );
		}
	}
	return true;
}
