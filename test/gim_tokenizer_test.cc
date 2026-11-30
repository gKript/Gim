//
// gim_tokenizer_test.cc
//
// Driver of gim_tokenizer_obj: reads lines from stdin and prints, for each line, the words separated by '|'.
// The output must be the same as the one of estrai_parole() of the vocabulary script (Python), line by line:
// the comparison is made with diff, see the comment at the end of this file.

#include <stdio.h>
#include <string.h>
#include "gim.h"
#include "gim_tokenizer.h"

int main( void ) {
	gim_set_application_name( "tokenizer" );
	gim_obj gim;
	gim_error->set_min_type( GIM_ERROR_CRITICAL );

	static char line[ 65536 ];
	gim_tokenizer_obj tok;
	gim_string_obj word;
	while ( fgets( line , sizeof( line ) , stdin ) != NULL ) {
		size_t l = strlen( line );
		while ( ( l > 0 ) && ( ( line[ l - 1 ] == '\n' ) || ( line[ l - 1 ] == '\r' ) ) )
			line[ --l ] = '\0';
		tok.set_line( line );
		bool first = true;
		while ( tok.next_word( word ) == __GIM_OK ) {
			if ( ! first )
				putchar( '|' );
			fputs( word.c_str() , stdout );
			first = false;
		}
		putchar( '\n' );
	}
	return 0;
}

/*
	Compile with the libgim.a of this machine's build folder (MinGW, Windows):
	  g++ -std=c++17 -I build_e/stage/gim -I include test/gim_tokenizer_test.cc build_e/libgim.a -static \
	      -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32 \
	      -o <folder>/gim_tokenizer_test.exe
	Check against the Python reference (same rules, UTF-8 input and output):
	  <folder>/gim_tokenizer_test.exe < casi.txt > out.txt ; diff out.txt casi_ref.txt
*/
