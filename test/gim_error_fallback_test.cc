//
// gim_error_fallback_test.cc
//
// Tests that the log and the lexer work without a gim_obj: gim_error and gim_log are not NULL then.
// Before 2026-11-29 gim_error_obj::set() crashed (segmentation fault) on a NULL gim_error, and the
// log writes crashed on a NULL gim_log.
// Build: see the comment at the end of this file.

#include "gim.h"
#include <stdio.h>
#include <string.h>

int main( void ) {
	/* no gim_obj here: the library must not crash */
	char * d = Lexical.str_down( "ABCdef" , 6 );
	int ok1 = ( strcmp( d , "abcdef" ) == 0 );
	gim_error->set( "test_fallback" , "message without gim_obj" );
	gim_error->Set( "test_fallback" , "formatted %s" , "x" );
	int ok2 = ( gim_error == &gim_error_fallback );
	printf( "%s: str_down without gim_obj %s, log without gim_obj %s\n" , ( ok1 && ok2 ) ? "ALL OK" : "FAILED" , ok1 ? "ok" : "wrong" , ok2 ? "ok" : "wrong" );
	return ( ok1 && ok2 ) ? 0 : 1;
}

/*
	Compile as for gim_list_test.cc (MinGW, Windows):
	  g++ -std=c++17 -I include test/gim_error_fallback_test.cc build_e/libgim.a -static \
	      -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32 \
	      -o <folder>/gim_error_fallback_test.exe
*/
