//
//  gim_assistant  -  conversation with a model, one call: messages in, replies out, the exchange saved in a Gim database.
//  Phase 3 of SYNC/ROADMAP_ASSISTENTE.md: the context of the run is limited (assistente.conf, CONTEXT limit, bytes).
//  The model is still a placeholder (it repeats the message).
//
//  Usage:
//    gim_assistant "ciao" "come stai?"         messages as arguments
//    echo -e "ciao\ncome stai?" | gim_assistant  messages from stdin (one per line) when there are no arguments
//    gim_assistant "ciao" - < domande.txt       "-" reads stdin as well, after the arguments
//
//  stdout: one reply per line. Replies are stored and shown with the escapes of escape.h (a new line becomes \n).
//  stderr: errors and warnings (a turn removed from the context is a warning).
//  Exit code: 0 every message was answered and saved; 1 some message was not saved; 2 no message to answer.
//
#include <stdio.h>
#include <string.h>
/* the standard headers come before the Gim headers: gim.h defines min() as a macro, which breaks <string> and <vector> */
#include <string>
#include <vector>
#include <unordered_map>
#include "escape.h"
#include "context.h"
#include "reply_model.h"
#include "settings.h"

/* win_args.cc: argument i as UTF-8 (on Windows the command line is read again as UTF-16) */
extern "C" int assist_win_arg_utf8( int i , char * buf , int size );

#define ASSIST_APP		"assistente"
#define ASSIST_TABLE	"messaggi"
#define ASSIST_PART		255		/* the database stores at most 255 characters per value */

static gim_db_obj *	db			= NULL;
static char			session[ 128 ];
static int			turn		= 0;
static int			errors		= 0;
static reply_model	rmod		= { NULL , bpe_vocab() , 0 , 12345u };	/* the network, when --model is given */

/* The database for the conversation. Created on the first run. */
static bool open_database( void ) {
	db = new gim_db_obj;
	if ( db->read( ASSIST_APP ) == __GIM_OK )
		return true;
	const char * script = "assistente_setup.gdbs";
	FILE * f = fopen( script , "wb" );
	if ( f == NULL )
		return false;
	fprintf( f , "CREATE DB %s;\nSET DB PERMANENT;\nCREATE TABLE %s;\nPIN TABLE %s;\n"
				 "ADD FIELD 1 STRING chiave;\nSET FIELD 1 KEY;\nADD FIELD 2 STRING sessione;\n"
				 "ADD FIELD 3 INT turno;\nADD FIELD 4 STRING ruolo;\nADD FIELD 5 INT parte;\n"
				 "ADD FIELD 6 STRING testo;\nUNPIN TABLE;\n" , ASSIST_APP , ASSIST_TABLE , ASSIST_TABLE );
	fclose( f );
	bool ok = ( db->init_from_gdbs( script ) == __GIM_OK );
	remove( script );
	return ok;
}

/* Options that take a value. Each one overrides the value in assistente.conf for this run. */
static bool is_value_option( const char * t ) {
	return ( strcmp( t , "--model" ) == 0 ) || ( strcmp( t , "--vocab" ) == 0 ) || ( strcmp( t , "--temperature" ) == 0 ) ||
		   ( strcmp( t , "--top-k" ) == 0 ) || ( strcmp( t , "--max-words" ) == 0 ) || ( strcmp( t , "--limit" ) == 0 );
}

/* The value is read as the strict number of gim_string_obj (a text that is not a number gives 0, and the check
   of settings_valid() refuses it). */
static void apply_option( assist_settings & s , const char * name , const char * value ) {
	gim_string_obj v;
	v.set( value );
	if ( strcmp( name , "--model" ) == 0 )            snprintf( s.model , sizeof( s.model ) , "%s" , value );
	else if ( strcmp( name , "--vocab" ) == 0 )       snprintf( s.vocab , sizeof( s.vocab ) , "%s" , value );
	else if ( strcmp( name , "--temperature" ) == 0 ) s.temperature = (float) v.to_float();
	else if ( strcmp( name , "--top-k" ) == 0 )       s.top_k = (int) v.to_int();
	else if ( strcmp( name , "--max-words" ) == 0 )   s.max_words = (int) v.to_int();
	else if ( strcmp( name , "--limit" ) == 0 )       s.limit = (int) v.to_int();
}

/* A session name for this run: the local date (with no spaces or colons) and the process id, so two runs do not share it. */
static void make_session( void ) {
	char when[ 64 ];
	gim_time_obj clock;
	clock.date_buf( when , sizeof( when ) );
	gim_string_obj name;
	name.set( when );
	name.replace( " " , "_" );
	name.replace( ":" , "-" );
	snprintf( session , sizeof( session ) , "%s_%ld" , name.c_str() , gim_getpid() );
}

/* Saves one part of a text (role "U" for the message, "M" for the reply). */
struct save_ctx {
	const char *	role;
	int				part_no;
	bool			ok;
};

static void save_part( void * c , const char * text , size_t len ) {
	save_ctx * sc = (save_ctx *) c;
	sc->part_no++;
	char key[ 256 ] , turn_s[ 16 ] , part_s[ 16 ] , buf[ ASSIST_PART + 1 ];
	snprintf( key , sizeof( key ) , "%s:%d:%s:%d" , session , turn , sc->role , sc->part_no );
	snprintf( turn_s , sizeof( turn_s ) , "%d" , turn );
	snprintf( part_s , sizeof( part_s ) , "%d" , sc->part_no );
	memcpy( buf , text , len );
	buf[ len ] = '\0';
	const char * fields[ 6 ] = { "chiave" , "sessione" , "turno" , "ruolo" , "parte" , "testo" };
	const char * values[ 6 ] = { key , session , turn_s , sc->role , part_s , buf };
	if ( db->insert_record( ASSIST_TABLE , 6 , fields , values ) != __GIM_OK )
		sc->ok = false;
}

/* One warning for each turn removed from the context to make room. */
static void warn_removed( int removed , assist_context & conv ) {
	for ( int i = 0 ; i < removed ; i++ )
		fprintf( stderr , "gim_assistant: context over the limit of %d bytes: the oldest turn is removed from the context (it stays in the database)\n" ,
				 (int) conv.limit_bytes() );
}

/* Answers one message: the placeholder model repeats it. Returns false when the message could not be answered or saved. */
static bool answer( const char * message , size_t len , assist_context & conv ) {
	if ( len == 0 ) {
		fprintf( stderr , "gim_assistant: empty message: not answered\n" );
		return false;
	}
	gim_string_obj msg_esc , reply , reply_esc;
	assist_escape( message , len , msg_esc );
	if ( ! conv.fits( msg_esc.size() ) ) {
		fprintf( stderr , "gim_assistant: the message alone is over the context limit of %d bytes: not answered\n" , (int) conv.limit_bytes() );
		return false;
	}
	turn++;
	warn_removed( conv.make_room( msg_esc.size() + 3 , false ) , conv );
	if ( rmod.net != NULL ) {
		/* the network remembers only what it has read: rebuild its state from the lines still in the context */
		rmod.net->reset();
		conv.for_each_line( rm_replay_line , &rmod );
		rm_feed_message( rmod , message );
	}
	conv.add( 'U' , msg_esc.c_str() );

	if ( rmod.net != NULL ) {
		if ( rm_generate( rmod , reply ) == 0 )
			reply.set( "(nessuna risposta)" );		/* the network ended at once: the reply is never empty */
	}
	else {
		reply.set( "eco: " );
		reply.cat( message );				/* the raw message: escaped once, below */
	}
	assist_escape( reply.c_str() , reply.size() , reply_esc );
	warn_removed( conv.make_room( reply_esc.size() + 3 , true ) , conv );
	if ( conv.size() + reply_esc.size() + 3 <= conv.limit_bytes() )
		conv.add( 'M' , reply_esc.c_str() );
	else {
		/* the reply does not fit: it is not kept, and its message is removed too (a turn is a pair) */
		conv.drop_last_line();
		fprintf( stderr , "gim_assistant: the reply does not fit in the context of %d bytes: not kept there (it is in the database)\n" , (int) conv.limit_bytes() );
	}

	save_ctx user = { "U" , 0 , true };
	assist_for_each_part( msg_esc.c_str() , msg_esc.size() , ASSIST_PART , save_part , &user );
	save_ctx model = { "M" , 0 , true };
	assist_for_each_part( reply_esc.c_str() , reply_esc.size() , ASSIST_PART , save_part , &model );

	printf( "%s\n" , reply_esc.c_str() );
	return user.ok && model.ok;
}

static void usage( FILE * out ) {
	fprintf( out , "usage: gim_assistant [-h] [MESSAGE ...] [-]\n"
				   "  MESSAGE    a message; the replies go to stdout, one per line\n"
				   "  -          read the messages from stdin, one per line (also when there are arguments)\n"
				   "  no argument: read the messages from stdin\n"
				   "  --model FILE.gkgr --vocab FILE.txt   the replies come from the network (none = the echo)\n"
					   "  --temperature X   --top-k N   --max-words N   --limit BYTES   sampling and context (see assistente.conf)\n"
					   "  --save-config     writes the values of this run into assistente.conf, for the next runs\n" );
}

/* Argument i as UTF-8. On Windows it is converted from the command line in UTF-16 (see win_args.cc). */
static const char * arg_utf8( int i , char ** argv , char * buf , size_t size ) {
	if ( assist_win_arg_utf8( i , buf , (int) size ) > 0 )
		return buf;
	snprintf( buf , size , "%s" , argv[ i ] );
	return buf;
}

int main( int argc , char ** argv ) {
	gim_set_application_name( ASSIST_APP );
	gim_obj gim;
	gim_error->set_min_type( GIM_ERROR_CRITICAL );

	char arg[ 4096 ];
	if ( ( argc > 1 ) && ( ( strcmp( argv[ 1 ] , "-h" ) == 0 ) || ( strcmp( argv[ 1 ] , "--help" ) == 0 ) ) ) {
		usage( stdout );
		return 0;
	}
	/* the parameters: assistente.conf first (created with the defaults the first time), then the command line */
	assist_settings S;
	settings_load( S );
	bool save_config = false;
	for ( int i = 1 ; i < argc ; i++ ) {
		const char * t = arg_utf8( i , argv , arg , sizeof( arg ) );
		if ( strcmp( t , "--save-config" ) == 0 ) {
			save_config = true;
			continue;
		}
		if ( is_value_option( t ) && ( i + 1 < argc ) ) {
			/* the value goes to its own buffer: t points to arg, and reading the value would overwrite the name */
			char value[ 4096 ];
			apply_option( S , t , arg_utf8( i + 1 , argv , value , sizeof( value ) ) );
			i++;
		}
	}
	if ( save_config ) {
		if ( settings_save( S ) )
			fprintf( stderr , "gim_assistant: the settings are saved in assistente.conf\n" );
		else
			fprintf( stderr , "gim_assistant: cannot save assistente.conf\n" );
	}
	if ( ! settings_valid( S ) ) {
		fprintf( stderr , "gim_assistant: a value is out of range (temperature 0.05..5, top-k 1..7000, max-words 1..200, limit 100..100000)\n" );
		return 1;
	}

	/* the network: when the model is not "none" the replies come from it, otherwise the echo */
	if ( strcmp( S.model , SET_NONE ) != 0 && S.model[ 0 ] != '\0' ) {
		rmod.net = lm_create_for( S.model );	/* GRU (GKGR) or Transformer (GKTR), told by the file */
		if ( rmod.net == NULL || strcmp( S.vocab , SET_NONE ) == 0 || S.vocab[ 0 ] == '\0' || rmod.net->load( S.model ) != __GIM_OK ||
			 ! rm_load_vocab( S.vocab , rmod ) || rmod.n != rmod.net->vocabulary() ) {
			fprintf( stderr , "gim_assistant: cannot load the model %s with the vocabulary %s (both are needed, and the sizes must agree)\n" ,
					 S.model , S.vocab );
			return 1;
		}
		rmod.temperature = S.temperature;
		rmod.top_k = S.top_k;
		rmod.max_words = S.max_words;
	}

	if ( ! open_database() ) {
		fprintf( stderr , "gim_assistant: cannot open the database\n" );
		return 1;
	}
	db->set_deferred( __GIM_YES );		/* one write at the end, not one per row */
	make_session();
	assist_context conv( (size_t) S.limit );

	bool use_stdin = ( argc == 1 );
	int answered = 0;
	for ( int i = 1 ; i < argc ; i++ ) {
		const char * text = arg_utf8( i , argv , arg , sizeof( arg ) );
		if ( is_value_option( text ) ) {
			i++;				/* the option and its value were read above */
			continue;
		}
		if ( strcmp( text , "--save-config" ) == 0 )
			continue;
		if ( strcmp( text , "-" ) == 0 ) {
			use_stdin = true;
			continue;
		}
		if ( ! answer( text , strlen( text ) , conv ) )
			errors++;
		answered++;
	}
	if ( use_stdin ) {
		static char line[ 65536 ];
		while ( fgets( line , sizeof( line ) , stdin ) != NULL ) {
			size_t l = strlen( line );
			if ( ( l > 0 ) && ( line[ l - 1 ] != '\n' ) && ( ! feof( stdin ) ) ) {
				fprintf( stderr , "gim_assistant: a line is longer than %d bytes: not answered\n" , (int) sizeof( line ) - 1 );
				errors++;
				int c;
				while ( ( c = fgetc( stdin ) ) != EOF && c != '\n' ) ;
				continue;
			}
			while ( ( l > 0 ) && ( ( line[ l - 1 ] == '\n' ) || ( line[ l - 1 ] == '\r' ) ) )
				line[ --l ] = '\0';
			if ( l == 0 )
				continue;		/* an empty line is not a message */
			if ( ! answer( line , l , conv ) )
				errors++;
			answered++;
		}
	}

	db->set_deferred( __GIM_NO );		/* writes what is still pending */
	delete db;
	db = NULL;
	rm_free( rmod );

	if ( answered == 0 ) {
		usage( stderr );
		return 2;
	}
	return ( errors == 0 ) ? 0 : 1;
}
