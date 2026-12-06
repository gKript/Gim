//
//  gim_assistant_reply_test.cc
//
//  The reply of the network, end to end, without gkmake: the .gkgr weights and the subword vocabulary of a run are
//  loaded (gim_assistant/reply_model.h), a message is fed, and a reply is sampled. Checks: the sizes agree, the
//  message gives the state of the network, the reply is the same when it is sampled again with the same seed, and
//  the text of the reply has no control characters.
//  Run it with the files of a run (scripts/export_v3.py writes them):
//    gim_assistant_reply_test.exe <epoch.gkgr> <vocab_8000.txt>
//  Build (from the Gim folder, with the library built by gkmake):
//    g++ -std=c++14 -I include -I build-proxima/stage/gim -I gim_assistant test/gim_assistant_reply_test.cc gim_assistant/gru_model.cc build-proxima/libgim.a -lpthread -o gim_assistant_reply_test.exe
//
/* The standard headers come first: gim.h defines min() as a macro, which breaks the C++ library headers after it.
   Standard library used on purpose: this is a test program that checks the reply from outside. */
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>

#include "gim.h"
#include "reply_model.h"

static int failures = 0;

static void check( bool ok , const char * what ) {
	printf( "%s  %s\n" , ok ? "ok  " : "FAIL" , what );
	if ( !ok )
		failures++;
}

int main( int argc , char ** argv ) {
	if ( argc < 3 ) {
		printf( "usage: gim_assistant_reply_test <epoch.gkgr> <vocab.txt>\n" );
		return 2;
	}
	gim_obj gim;
	reply_model rm;
	rm.net = new gru_model_obj;
	rm.temperature = 0.8f;
	rm.top_k = 20;
	rm.max_words = 40;
	rm.seed = 12345u;

	check( rm.net->load( argv[ 1 ] ) == __GIM_OK , "the weights are loaded (checksum, sizes)" );
	check( rm_load_vocab( argv[ 2 ] , rm ) , "the vocabulary is loaded, with the four special pieces" );
	check( rm.n == rm.net->vocabulary() , "the vocabulary and the network agree on the size" );

	/* a message, then a reply; the same reply again from the same state and seed */
	rm.net->reset();
	rm_feed_message( rm , "Ciao, come stai oggi?" );
	gim_string_obj first;
	int n1 = rm_generate( rm , first );
	printf( "     reply (%d pieces): %s\n" , n1 , first.c_str() );

	rm.net->reset();
	rm.seed = 12345u;
	rm_feed_message( rm , "Ciao, come stai oggi?" );
	gim_string_obj second;
	int n2 = rm_generate( rm , second );
	check( n1 == n2 && strcmp( first.c_str() , second.c_str() ) == 0 , "the same message and the same seed give the same reply" );

	bool clean = true;
	for ( const char * p = first.c_str() ; *p ; p++ )
		if ( ( (unsigned char) *p < 0x20 ) || ( *p == 0x7F ) )
			clean = false;
	check( clean , "the reply has no control characters" );

	rm.net->reset();
	rm_feed_message( rm , "" );
	gim_string_obj empty_msg;
	check( rm_generate( rm , empty_msg ) >= 0 , "an empty message does not stop the sampling" );

	rm_free( rm );
	printf( "\n%s: %d failure(s)\n" , failures ? "FAILED" : "ALL OK" , failures );
	return failures ? 1 : 0;
}
