//
// gim_gru_test.cc
//
// Loads a .gkgr file (gim_assistant/gru_model.h) and prints the scores after one word from the start of a
// conversation, to compare with the same computation in Python (scripts/gru_lm.py, see the comment at the end).
// Usage:  gim_gru_test <file.gkgr> [token ...]      (default token: 2 = <BOS>)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gim.h"
#include "../gim_assistant/gru_model.h"

int main( int argc , char ** argv ) {
	if ( argc < 2 ) {
		printf( "usage: gim_gru_test <file.gkgr> [token ...]\n" );
		return 2;
	}
	gim_set_application_name( "grutest" );
	gim_obj gim;
	gim_error->set_min_type( GIM_ERROR_CRITICAL );

	gru_model_obj * m = new gru_model_obj;
	if ( m->load( argv[ 1 ] ) != __GIM_OK ) {
		printf( "FAIL: load\n" );
		delete m;
		return 1;
	}
	printf( "loaded: V=%d D=%d H=%d\n" , m->vocabulary() , m->embedding() , m->hidden() );

	m->reset();
	int tokens[ 64 ] , n = 0;
	if ( argc > 2 ) {
		for ( int i = 2 ; i < argc && n < 64 ; i++ )
			tokens[ n++ ] = atoi( argv[ i ] );
	}
	else {
		tokens[ n++ ] = 2;
	}
	for ( int i = 0 ; i < n ; i++ )
		m->step( tokens[ i ] );

	const float * out = m->logits();
	int best = 0;
	for ( int k = 1 ; k < m->vocabulary() ; k++ )
		if ( out[ k ] > out[ best ] )
			best = k;
	for ( int k = 0 ; k < 5 ; k++ )
		printf( "logit %d: %.4f\n" , k , out[ k ] );
	printf( "argmax: %d (%.4f)\n" , best , out[ best ] );
	delete m;
	return 0;
}

/*
	Compile with the libgim.a of this machine's build folder (MinGW, Windows):
	  g++ -std=c++17 -I build_e/stage/gim -I include -I gim_assistant test/gim_gru_test.cc gim_assistant/gru_model.cc build_e/libgim.a -static \
	      -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32 \
	      -o <folder>/gim_gru_test.exe
	Reference (Python, the same weights in the npz): scripts/gru_lm.py, step() from a zero state after <BOS> (token 2).
	Checked on 2026-11-30 with epoch_3: the logits agree to 4 decimals, and the 5-word sequence 2 37 512 9 1 gives the
	same argmax (1, 6.6619). See SYNC/HANDOFF.md, section 3n.
*/
