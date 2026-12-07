//
// gim_sh_commands.cc
//
// Gim Shell  -  a GIM application to work
// Version 0.1-0
// AsYntote - SkyMatrix
//
//  [http://www.gkript.org]
//  [http://phorus.nibbles.it/trac/gkript/milestone/Gim%201.0?by=version]
//
/*#############################################################################

	Copyright (C) 2002-2026
	Danilo Zannoni (AsYntote) - Corrado Tumiati (SkyMatrix)

	This file is part of Gim library.

	Gim is free software; you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation; either version 3 of the License, or
	(at your option) any later version.

	Gim is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
	GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with Gim.  If not, see <https://www.gnu.org/licenses/>.

#############################################################################*/

#include "gim_shell.h"

typedef int ( * gim_sh_cmd_fn )( int argc , char ** argv );

struct gim_sh_command {
	const char *	name;
	gim_sh_cmd_fn	fn;
	const char *	help;
};

static int cmd_help		( int argc , char ** argv );
static int cmd_exit		( int argc , char ** argv );
static int cmd_version	( int argc , char ** argv );

// command table: to add a command, write its function and add a row here
static const gim_sh_command gim_sh_commands[] = {
	{ "help"	, cmd_help		, "list the available commands" },
	{ "version"	, cmd_version	, "show the Gim version" },
	{ "exit"	, cmd_exit		, "leave the shell" },
	{ "quit"	, cmd_exit		, "same as exit" },
	{ "db"		, cmd_db		, "manage databases: db create | list | use" },
	{ "dblist"	, cmd_dblist	, "list the databases (same as 'db list')" },
	{ "table"	, cmd_table		, "show tables: table list | show <name>" },
	{ "insert"	, cmd_insert	, "add a record: insert <table> <field> <value> ..." },
	{ "select"	, cmd_select	, "list records: select <table> [where ... [and ...]] [order by <f> [desc]] [limit n | last n]" },
	{ "update"	, cmd_update	, "change records: update <table> set <f> <v> [...] where <f> <op> <v> [and ...]" },
	{ "delete"	, cmd_delete	, "remove records: delete <table> where <f> <op> <v> [and ...]" },
	{ NULL		, NULL			, NULL }
};

static int gim_sh_strcasecmp( const char * a , const char * b ) {
	for ( ; *a && *b ; a++ , b++ ) {
		char ca = ( *a >= 'A' && *a <= 'Z' ) ? *a + 32 : *a;
		char cb = ( *b >= 'A' && *b <= 'Z' ) ? *b + 32 : *b;
		if ( ca != cb )
			return ca - cb;
	}
	return (unsigned char)*a - (unsigned char)*b;
}

int gim_sh_tokenize( char * line , char ** argv , int max_args ) {
	int argc = 0;
	char * p = line;

	while ( *p && argc < max_args ) {
		while ( *p == ' ' || *p == '\t' )
			p++;
		if ( ! *p )
			break;
		if ( *p == '"' ) {
			argv[argc++] = ++p;
			while ( *p && *p != '"' )
				p++;
		} else {
			argv[argc++] = p;
			while ( *p && *p != ' ' && *p != '\t' )
				p++;
		}
		if ( *p )
			*p++ = '\0';
	}
	return argc;
}

int gim_sh_execute( char * line ) {
	char * argv[GIM_SH_ARGV_MAX];
	int argc = gim_sh_tokenize( line , argv , GIM_SH_ARGV_MAX );

	if ( argc == 0 )
		return GIM_SH_CMD_OK;			// empty line

	for ( const gim_sh_command * c = gim_sh_commands ; c->name ; c++ ) {
		if ( gim_sh_strcasecmp( argv[0] , c->name ) == 0 )
			return c->fn( argc , argv );
	}
	printf( "gimshell: unknown command '%s' (try 'help')\n" , argv[0] );
	return GIM_SH_CMD_ERROR;
}

// the commands of the shell are also commands of the GKS scripts
static _gim_flag gim_sh_from_script( gim_gks_obj & , int argc , char ** argv , void * data ) {
	const gim_sh_command * c = (const gim_sh_command *) data;
	return c->fn( argc , argv ) == GIM_SH_CMD_OK ? __GIM_OK : __GIM_NOT_OK;
}

static void gim_sh_script_echo( const char * line , void * ) {
	puts( line );
}

// ---- progress and count: programs that write one line for each thing done ---------------------------------

#define GIM_SH_LINE_WIDTH	79		// a longer line would wrap, and the console would scroll again

struct gim_sh_progress {
	long long	total , done;
	bool		overwrite;			// false when the output is not a screen: plain lines
};

// spaces and tabs become one space
static void gim_sh_squeeze( const char * from , char * to , size_t size ) {
	size_t n = 0;
	for ( ; *from && n < size - 1 ; from++ ) {
		bool space = *from == ' ' || *from == '\t';
		if ( ! space )
			to[ n++ ] = *from;
		else if ( n > 0 && to[ n - 1 ] != ' ' )
			to[ n++ ] = ' ';
	}
	while ( n > 0 && to[ n - 1 ] == ' ' )
		n--;
	to[ n ] = '\0';
}

static void gim_sh_progress_line( const char * line , void * data ) {
	gim_sh_progress & p = *(gim_sh_progress *) data;
	char text[ 1024 ];
	gim_sh_squeeze( line , text , sizeof( text ) );
	if ( text[ 0 ] == '\0' )
		return;
	p.done++;
	if ( ! p.overwrite ) {
		puts( text );
		return;
	}
	// an error stays on the screen
	if ( strstr( text , "ERROR" ) != NULL ) {		// also matches the Italian "ERRORE"
		printf( "\r%-*s\r%s\n" , GIM_SH_LINE_WIDTH , "" , text );
		return;
	}
	char head[ 48 ] = "";
	if ( p.total > 0 ) {
		int percent = p.done >= p.total ? 100 : (int) ( p.done * 100 / p.total );
		char bar[ 21 ];
		for ( int i = 0 ; i < 20 ; i++ )
			bar[ i ] = i < percent / 5 ? '#' : '.';
		bar[ 20 ] = '\0';
		snprintf( head , sizeof( head ) , "[%s] %3d%% " , bar , percent );
	}
	else
		snprintf( head , sizeof( head ) , "%lld " , p.done );
	int room = GIM_SH_LINE_WIDTH - (int) strlen( head );
	int length = (int) strlen( text );
	char shown[ 128 ];
	if ( length <= room )
		snprintf( shown , sizeof( shown ) , "%s" , text );
	else			// the end of a path says more than its beginning
		snprintf( shown , sizeof( shown ) , "...%s" , text + length - ( room - 3 ) );
	printf( "\r%s%-*s" , head , room , shown );
	fflush( stdout );
}

static void gim_sh_count_line( const char * line , void * data ) {
	char text[ 8 ];
	gim_sh_squeeze( line , text , sizeof( text ) );
	if ( text[ 0 ] != '\0' )
		( *(long long *) data )++;
}

static void gim_sh_set_int( gim_gks_obj & gks , const char * name , long long value ) {
	gim_value_obj v;
	v.set_int( value );
	gks.set( name , v );
}

// progress <total> program arguments... : one line that is rewritten; total 0 = no bar
static _gim_flag gim_sh_cmd_progress( gim_gks_obj & gks , int argc , char ** argv , void * ) {
	gim_string_obj number( argc > 2 ? argv[ 1 ] : "" );
	_gim_Llong total = 0;
	if ( argc < 3 || number.parse_int( total ) != __GIM_OK ) {
		puts( "use: progress <total> program arguments..." );
		return __GIM_NOT_OK;
	}
	gim_sh_progress p;
	p.total = total;
	p.done = 0;
	const char * forced = getenv( "GIM_SH_PROGRESS" );		// "1": rewrite the line also when it is not a screen
	p.overwrite = isatty( 1 ) || ( forced != NULL && forced[ 0 ] == '1' );
	int code = -1;
	gim_process_result r = gim_process_obj::run( argv + 2 , gim_sh_progress_line , &p , code );
	if ( p.overwrite && p.done > 0 )
		printf( "\r%-*s\r" , GIM_SH_LINE_WIDTH , "" );
	fflush( stdout );
	gim_sh_set_int( gks , "exit" , code );
	return r == GIM_PROCESS_EXITED && code == 0 ? __GIM_OK : __GIM_NOT_OK;
}

// count program arguments... : $count is the number of lines (not empty) the program writes
static _gim_flag gim_sh_cmd_count( gim_gks_obj & gks , int argc , char ** argv , void * ) {
	long long lines = 0;
	int code = -1;
	gim_process_result r = GIM_PROCESS_NOT_STARTED;
	if ( argc > 1 )
		r = gim_process_obj::run( argv + 1 , gim_sh_count_line , &lines , code );
	gim_sh_set_int( gks , "count" , lines );
	gim_sh_set_int( gks , "exit" , code );
	return r == GIM_PROCESS_EXITED && code == 0 ? __GIM_OK : __GIM_NOT_OK;
}

int gim_sh_run_script( const char * path , int argc , char ** argv ) {
	gim_gks_obj * gks = new gim_gks_obj;
	gks->output( gim_sh_script_echo );
	gks->add_process();					// a shell may start programs: exec and capture()
	gks->command( "progress" , gim_sh_cmd_progress );
	gks->command( "count" , gim_sh_cmd_count );
	for ( const gim_sh_command * c = gim_sh_commands ; c->name ; c++ )
		if ( c->fn != cmd_exit )			// exit belongs to the language
			gks->command( c->name , gim_sh_from_script , (void *) c );

	// the arguments after the script: $1 , $2 ... and all of them in the list $args
	gim_value_obj all;
	all.set_list();
	for ( int i = 0 ; i < argc ; i++ ) {
		gim_value_obj one;
		one.set_text( argv[i] );
		all.push( one );
	}
	gks->set( "args" , all );
	for ( int i = 0 ; i < argc ; i++ ) {
		gim_string_obj name;
		name.set_int( i + 1 );
		gks->set_text( name.c_str() , argv[i] );
	}

	int result = 1;
	if ( gks->run_file( path ) == __GIM_OK )
		result = gks->exit_code();
	else
		printf( "gimshell: %s\n" , gks->error() );
	delete gks;
	return result;
}

static int cmd_help( int argc , char ** argv ) {
	puts( "Available commands:" );
	for ( const gim_sh_command * c = gim_sh_commands ; c->name ; c++ )
		printf( "  %-10s %s\n" , c->name , c->help );
	return GIM_SH_CMD_OK;
}

static int cmd_version( int argc , char ** argv ) {
	puts( gim_version() );
	return GIM_SH_CMD_OK;
}

static int cmd_exit( int argc , char ** argv ) {
	return GIM_SH_CMD_EXIT;
}
