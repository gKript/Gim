//
// gim_assistant_test.cc
//
// Tests of the text of the conversation (gim_assistant/escape.h): every byte, UTF-8 letters, the round trip,
// and the cut in parts of at most 255 characters. Mode "db": prints the rows of the table messaggi of the
// database of gim_assistant (after a run of gim_assistant), one row per line.
// Build: see the comment at the end of this file.

#include <stdio.h>
#include <string.h>
#include <string>
#include "../gim_assistant/escape.h"
#include "../gim_assistant/context.h"

static int failures = 0;

static void check( bool ok , const char * what ) {
	if ( ok )
		printf( "ok:   %s\n" , what );
	else {
		failures++;
		printf( "FAIL: %s\n" , what );
	}
}

/* the stored text must hold only printable characters: no control character, no DEL, no C1 control */
static bool printable_stored( const char * s , size_t n ) {
	for ( size_t i = 0 ; i < n ; i++ ) {
		unsigned char c = (unsigned char) s[ i ];
		if ( ( c < 0x20 ) || ( c == 0x7F ) )
			return false;
		if ( ( c == 0xC2 ) && ( i + 1 < n ) && ( (unsigned char) s[ i + 1 ] >= 0x80 ) && ( (unsigned char) s[ i + 1 ] <= 0x9F ) )
			return false;
	}
	return true;
}

static std::string roundtrip( const std::string & in , bool * stored_ok ) {
	gim_string_obj esc , back;
	assist_escape( in.data() , in.size() , esc );
	*stored_ok = printable_stored( esc.c_str() , esc.size() );
	if ( ! assist_unescape( esc.c_str() , esc.size() , back ) )
		return "<unescape failed>";
	return std::string( back.c_str() , back.size() );
}

/* collects the parts of a cut text, and checks each one */
struct parts_ctx {
	std::string	joined;
	int			count;
	bool		all_short;
	bool		all_decode;
	size_t		max;
};

static void collect( void * c , const char * text , size_t len ) {
	parts_ctx * p = (parts_ctx *) c;
	p->count++;
	if ( len > p->max )
		p->all_short = false;
	gim_string_obj back;
	if ( ! assist_unescape( text , len , back ) )
		p->all_decode = false;
	p->joined.append( text , len );
}

int main( int argc , char ** argv ) {
	/* gim_string_obj uses gim_memory: the Gim object must exist in both modes */
	gim_set_application_name( "assistente" );
	gim_obj gim;
	gim_error->set_min_type( GIM_ERROR_CRITICAL );
	if ( ( argc > 1 ) && ( strcmp( argv[ 1 ] , "db" ) == 0 ) ) {
		/* reads the table of gim_assistant: the rows are printed as they are stored */
		gim_db_obj * db = new gim_db_obj;
		if ( db->read( "assistente" ) != __GIM_OK ) {
			printf( "FAIL: the database assistente is not there\n" );
			delete db;
			return 1;
		}
		char sha[ 65 ];
		if ( db->export_csv( "messaggi" , "assistente_check.csv" , sha ) != __GIM_OK ) {
			printf( "FAIL: export of messaggi\n" );
			delete db;
			return 1;
		}
		delete db;
		FILE * f = fopen( "assistente_check.csv" , "rb" );
		if ( f ) {
			char line[ 1024 ];
			while ( fgets( line , sizeof( line ) , f ) != NULL )
				fputs( line , stdout );
			fclose( f );
		}
		remove( "assistente_check.csv" );
		return 0;
	}

	/* 1. every byte: escaped, stored as printable text, and back to the same byte.
	   Byte 0 is left out: a gim_string_obj is a C string, a message cannot contain a NUL (argv and fgets end at it). */
	int bad_round = 0 , bad_store = 0;
	for ( int b = 1 ; b < 256 ; b++ ) {
		std::string one( 1 , (char) b );
		bool ok_store = false;
		std::string back = roundtrip( one , &ok_store );
		if ( back != one )
			bad_round++;
		if ( ! ok_store )
			bad_store++;
	}
	check( bad_round == 0 , "1. every single byte 0..255 comes back the same" );
	check( bad_store == 0 , "1. every single byte 0..255 is stored as printable text" );

	/* 2. the usual cases */
	bool s = false;
	gim_string_obj e;
	assist_escape( "perch\xC3\xA9 \xC3\xA8 \xC3\xA0" , 13 , e );
	check( strcmp( e.c_str() , "perch\xC3\xA9 \xC3\xA8 \xC3\xA0" ) == 0 , "2. valid UTF-8 letters are kept as they are" );
	assist_escape( "a\\b\tc\nd\re" , 9 , e );
	check( strcmp( e.c_str() , "a\\\\b\\tc\\nd\\re" ) == 0 , "2. backslash, tab, new line and carriage return are escaped" );
	check( roundtrip( "a\\b\tc\nd\re" , &s ) == "a\\b\tc\nd\re" && s , "2. round trip of backslash, tab, new line" );
	check( roundtrip( "\xC3\xA8 \xE2\x82\xAC \xF0\x9F\x98\x80" , &s ) == "\xC3\xA8 \xE2\x82\xAC \xF0\x9F\x98\x80" && s , "2. round trip of 2, 3 and 4 bytes UTF-8" );
	check( roundtrip( "\xC2\x80" , &s ) == "\xC2\x80" && s , "2. the C1 control U+0080 is escaped and comes back" );

	/* 3. a long message: parts of at most 255 characters, joined they are the whole stored text, each one decodes */
	std::string long_msg;
	for ( int i = 0 ; i < 120 ; i++ )
		long_msg += "parola\n\\e\x01 ";
	gim_string_obj le;
	assist_escape( long_msg.data() , long_msg.size() , le );
	parts_ctx pc = { "" , 0 , true , true , 255 };
	check( assist_for_each_part( le.c_str() , le.size() , 255 , collect , &pc ) , "3. the cut of a long message is accepted" );
	check( pc.count > 1 , "3. a long message gives more than one part" );
	check( pc.all_short , "3. every part is at most 255 characters" );
	check( pc.all_decode , "3. every part is a whole escape sequence (each one decodes)" );
	check( pc.joined == std::string( le.c_str() , le.size() ) , "3. the parts joined are the stored text" );
	bool s2 = false;
	check( roundtrip( long_msg , &s2 ) == long_msg && s2 , "3. the long message comes back the same" );

	/* 4. a text that is short gives one part */
	parts_ctx one_part = { "" , 0 , true , true , 255 };
	assist_for_each_part( "ciao" , 4 , 255 , collect , &one_part );
	check( one_part.count == 1 && one_part.joined == "ciao" , "4. a short text is one part" );

	/* 5. unescape rejects an escape that is not valid */
	gim_string_obj bad;
	check( ! assist_unescape( "abc\\q" , 5 , bad ) , "5. an unknown escape is refused" );
	check( ! assist_unescape( "abc\\" , 4 , bad ) , "5. a backslash at the end is refused" );

	/* 6. the context: turns are pairs, the oldest go first, the size never goes over the limit */
	{
		assist_context conv( 30 );
		check( conv.fits( 27 ) && ! conv.fits( 28 ) , "6. a line of 30 bytes (text + 3) is the most that fits" );
		conv.add( 'U' , "ciao" );					/* "U:ciao\n" = 7 bytes */
		conv.add( 'M' , "eco: ciao" );				/* "M:eco: ciao\n" = 12 bytes */
		check( conv.turns() == 1 && conv.size() == 19 , "6. one turn: 1 turn, 19 bytes" );
		int removed = conv.make_room( 12 , false );	/* 19 + 12 = 31 > 30: the turn goes */
		check( removed == 1 && conv.turns() == 0 && conv.size() == 0 , "6. make_room removes the oldest turn when the new line does not fit" );
		conv.add( 'U' , "uno" );					/* 6 bytes */
		conv.add( 'M' , "eco: uno" );				/* 11 bytes: 17 in all */
		conv.add( 'U' , "due" );					/* the current message: 6 more, 23 in all */
		removed = conv.make_room( 6 , true );		/* 23 + 6 = 29: fits, nothing removed */
		check( removed == 0 && conv.turns() == 2 , "6. no room needed: nothing removed" );
		removed = conv.make_room( 20 , true );		/* 23 + 20 > 30: the first turn goes, the current one stays */
		check( removed == 1 && conv.turns() == 1 && conv.size() == 6 , "6. with protect_last the current turn is kept" );
		conv.drop_last_line();						/* the reply does not fit: the message is removed as well */
		check( conv.turns() == 0 && conv.size() == 0 , "6. drop_last_line removes the current message" );
		conv.add( 'U' , "x" );
		conv.add( 'M' , "y" );
		check( conv.size() == 8 && conv.turns() == 1 , "6. adding again after a drop: 8 bytes, 1 turn" );
	}

	printf( "\n%s: %d failure(s)\n" , failures ? "FAILED" : "ALL OK" , failures );
	return failures ? 1 : 0;
}

/*
	Compile with the libgim.a of this machine's build folder (MinGW, Windows):
	  g++ -std=c++17 -I build_e/stage/gim -I include test/gim_assistant_test.cc build_e/libgim.a -static \
	      -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32 \
	      -o <folder>/gim_assistant_test.exe
	Run: <folder>/gim_assistant_test.exe           (unit tests)
	     <folder>/gim_assistant_test.exe db         (rows of the database, after a run of gim_assistant)
*/
