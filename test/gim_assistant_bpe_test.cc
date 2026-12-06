//
//  gim_assistant_bpe_test.cc
//
//  The subword encoder of gim_assistant (gim_assistant/bpe.h) gives the same ids as SentencePiece, on the cases of
//  test/gim_assistant_bpe_vectors.txt (text TAB ids, written with the SentencePiece model of corpus v3), and the
//  decoding gives back the text (with the spaces collapsed, as SentencePiece does).
//  Run it with the vocabulary of the model and the vectors:
//    gim_assistant_bpe_test.exe <vocab_8000.txt> <gim_assistant_bpe_vectors.txt>
//  Build (from the Gim folder):
//    g++ -std=c++14 -I gim_assistant test/gim_assistant_bpe_test.cc -o gim_assistant_bpe_test.exe
//
/* Standard library used on purpose: this is a test program that checks the encoder from outside. It reads the
   vectors with fopen and compares with string. The encoder under test is gim_assistant/bpe.h. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

#include "bpe.h"

static int failures = 0;

static void check( bool ok , const char * what ) {
	printf( "%s  %s\n" , ok ? "ok  " : "FAIL" , what );
	if ( !ok )
		failures++;
}

/* the text with the runs of spaces collapsed and the ones at the ends removed: what SentencePiece keeps */
static std::string collapse( const char * s ) {
	std::string out;
	bool pending = false;
	for ( const char * p = s ; *p ; p++ ) {
		if ( *p == ' ' ) {
			pending = true;
			continue;
		}
		if ( pending && ! out.empty() )
			out += ' ';
		pending = false;
		out += *p;
	}
	return out;
}

int main( int argc , char ** argv ) {
	if ( argc < 3 ) {
		printf( "usage: gim_assistant_bpe_test <vocab> <vectors>\n" );
		return 2;
	}
	bpe_vocab v;
	check( bpe_load( argv[ 1 ] , v ) , "the vocabulary is read" );
	check( v.size() == 8000 , "the vocabulary has 8000 pieces" );

	FILE * f = fopen( argv[ 2 ] , "rb" );
	check( f != NULL , "the vectors are read" );
	if ( f == NULL )
		return 1;
	static char line[ 8192 ];
	int cases = 0 , bad = 0 , bad_decode = 0;
	std::vector<int> ids;
	while ( fgets( line , sizeof( line ) , f ) != NULL ) {
		size_t l = strlen( line );
		while ( ( l > 0 ) && ( ( line[ l - 1 ] == '\n' ) || ( line[ l - 1 ] == '\r' ) ) )
			line[ --l ] = '\0';
		char * tab = strchr( line , '\t' );
		if ( tab == NULL )
			continue;
		*tab = '\0';
		const char * text = line;
		std::vector<int> want;
		char * p = tab + 1;
		while ( *p ) {
			char * end = NULL;
			long id = strtol( p , &end , 10 );
			if ( end == p )
				break;
			want.push_back( (int) id );
			p = end;
		}
		bpe_encode( v , text , ids );
		cases++;
		if ( ids != want ) {
			bad++;
			printf( "     differs: \"%s\"\n" , text );
		}
		std::string back;
		bpe_decode( v , ids , back , 4 );
		if ( back != collapse( text ) ) {
			bad_decode++;
			printf( "     decode differs: \"%s\" -> \"%s\"\n" , text , back.c_str() );
		}
	}
	fclose( f );
	printf( "%d cases\n" , cases );
	check( cases >= 100 , "there are at least 100 cases" );
	check( bad == 0 , "every text gives the ids of SentencePiece" );
	check( bad_decode == 0 , "every text decodes back to itself (spaces collapsed)" );
	printf( "\n%s: %d failure(s)\n" , failures ? "FAILED" : "ALL OK" , failures );
	return failures ? 1 : 0;
}
