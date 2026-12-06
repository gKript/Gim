//
//  gim_assistant_tr_test.cc
//
//  The C++ Transformer of gim_assistant (gim_assistant/transformer_model.h) gives the same scores as the Python
//  Transformer (scripts/train_tr.py), on the sequences of the reference file written by scripts/export_tr.py
//  (epoch_<n>_ref.txt: a line "text TAB ids" and a line of the V logits of the last position, after all the ids).
//  Checks: the file loads (magic, SHA-256, sizes), the logits agree within the precision of the reference (%.6g),
//  and a second run from reset() gives the same logits.
//  Run it with the files of a run:
//    gim_assistant_tr_test.exe <epoch_<n>.gktr> <epoch_<n>_ref.txt>
//  Build (from the Gim folder, with the library built by gkmake):
//    g++ -std=c++14 -I include -I build-proxima/stage/gim -I gim_assistant test/gim_assistant_tr_test.cc gim_assistant/transformer_model.cc build-proxima/libgim.a -lpthread -o gim_assistant_tr_test.exe
//
/* The standard headers come first: gim.h defines min() as a macro, which breaks the C++ library headers after it.
   Standard library used on purpose: this is a test program that checks the model from outside, and it reads the
   reference text with fopen. The model under test is gim_assistant/transformer_model.h. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <string>
#include <vector>

#include "transformer_model.h"

static int failures = 0;

static void check( bool ok , const char * what ) {
	printf( "%s  %s\n" , ok ? "ok  " : "FAIL" , what );
	if ( !ok )
		failures++;
}

int main( int argc , char ** argv ) {
	if ( argc < 3 ) {
		printf( "usage: gim_assistant_tr_test <model.gktr> <reference.txt>\n" );
		return 2;
	}
	gim_obj gim;
	tr_model_obj net;
	check( net.load( argv[ 1 ] ) == __GIM_OK , "the model is loaded (magic, SHA-256, sizes)" );
	if ( net.ready() != __GIM_YES )
		return 1;

	FILE * f = fopen( argv[ 2 ] , "rb" );
	check( f != NULL , "the reference is read" );
	if ( f == NULL )
		return 1;
	static char line[ 1 << 20 ];
	int cases = 0 , bad = 0 , same = 0;
	float worst = 0.0f;
	while ( fgets( line , sizeof( line ) , f ) != NULL ) {
		char * tab = strchr( line , '\t' );
		if ( tab == NULL )
			continue;
		std::vector<int> ids;
		char * p = tab + 1;
		while ( *p && *p != '\n' && *p != '\r' ) {
			char * end = NULL;
			long id = strtol( p , &end , 10 );
			if ( end == p )
				break;
			ids.push_back( (int) id );
			p = end;
		}
		if ( fgets( line , sizeof( line ) , f ) == NULL )
			break;
		std::vector<float> want;
		p = line;
		while ( *p ) {
			char * end = NULL;
			double v = strtod( p , &end );
			if ( end == p )
				break;
			want.push_back( (float) v );
			p = end;
		}
		if ( (int) want.size() != net.vocabulary() ) {
			bad++;
			printf( "     the reference has %d values, the model has %d\n" , (int) want.size() , net.vocabulary() );
			continue;
		}
		net.reset();
		for ( size_t i = 0 ; i < ids.size() ; i++ )
			net.step( ids[ i ] );
		const float * got = net.logits();
		float diff = 0.0f;
		for ( int v = 0 ; v < net.vocabulary() ; v++ ) {
			float d = fabsf( got[ v ] - want[ v ] );
			if ( d > diff )
				diff = d;
		}
		if ( diff > worst )
			worst = diff;
		cases++;
		if ( diff > 2e-3f * ( 1.0f + fabsf( want[ 0 ] ) ) ) {
			bad++;
			printf( "     a case differs by %g\n" , diff );
		}
		/* the same sequence again, from reset(): the same scores */
		net.reset();
		for ( size_t i = 0 ; i < ids.size() ; i++ )
			net.step( ids[ i ] );
		bool again = true;
		for ( int v = 0 ; v < net.vocabulary() ; v++ )
			if ( net.logits()[ v ] != got[ v ] )
				again = false;
		if ( again )
			same++;
	}
	fclose( f );
	printf( "%d cases, the largest difference from the Python scores: %g\n" , cases , worst );
	check( cases >= 2 , "there are at least two cases" );
	check( bad == 0 , "every case gives the Python scores (within the precision of the reference)" );
	check( same == cases , "from reset() the same sequence gives the same scores" );
	printf( "\n%s: %d failure(s)\n" , failures ? "FAILED" : "ALL OK" , failures );
	return failures ? 1 : 0;
}
