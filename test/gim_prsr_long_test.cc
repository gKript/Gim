//
//  gim_prsr_long_test.cc
//
//  Limits of the key/value parser (gim_prsr_obj, __LEX_B): a value of 255 characters is kept whole, a value of
//  256 is refused, a key of 40 characters read from a file is kept (it used to overflow a 32 bytes field), and a
//  value too long in the file is an error, never cut. The file is written in the folder where the test runs.
//  Build (from the Gim folder, with the library built by gkmake):
//    g++ -std=c++14 -I build-proxima/stage/gim test/gim_prsr_long_test.cc build-proxima/libgim.a -lpthread -o gim_prsr_long_test.exe
//
/* Standard library used on purpose: this is a test program that checks the library from outside. It writes a
   plain text file by hand (fopen, fputs, remove) to test the reader, and builds the strings with std::string.
   The parser is the library class under test. */
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "gim.h"

static int failures = 0;

static void check( bool ok , const char * what ) {
	printf( "%s  %s\n" , ok ? "ok  " : "FAIL" , what );
	fflush( stdout );
	if ( !ok )
		failures++;
}

static std::string repeat( char c , int n ) {
	return std::string( (size_t) n , c );
}

/* writes a file in the form the parser reads (title, a section, one key) */
static void write_file( const char * name , const char * key , const std::string & value ) {
	FILE * f = fopen( name , "wb" );
	if ( f == NULL )
		return;
	fputs( "< gim long test >\n\n\n  SEC\n" , f );
	fputs( ( std::string( "        sec::" ) + key + " = " + value + "\n" ).c_str() , f );
	fclose( f );
}

int main() {
	gim_obj gim;
	const char * file = "gim_prsr_long_test.conf";

	/* 1. limits of AddSection / AddKey */
	_gim_prsr * bc = new _gim_prsr;
	bc->SetLex( __LEX_B );
	bc->Up( file , "gim long test" );
	check( bc->AddSection( repeat( 's' , 63 ).c_str() ) == __GIM_OK , "1. section name of 63 characters is accepted" );
	check( bc->AddSection( repeat( 'S' , 64 ).c_str() ) != __GIM_OK , "1. section name of 64 characters is refused" );
	std::string sec = repeat( 's' , 63 );
	check( bc->AddKey( sec.c_str() , repeat( 'k' , 63 ).c_str() , repeat( 'v' , 255 ).c_str() ) == __GIM_OK , "1. key of 63 and value of 255 characters are accepted" );
	check( bc->AddKey( sec.c_str() , repeat( 'K' , 64 ).c_str() , "x" ) != __GIM_OK , "1. key of 64 characters is refused" );
	check( bc->AddKey( sec.c_str() , "y" , repeat( 'V' , 256 ).c_str() ) != __GIM_OK , "1. value of 256 characters is refused" );
	check( bc->ExistKey( sec.c_str() , "y" ) != __GIM_EXIST , "1. the refused value left no key" );
	check( bc->ChangeKey( sec.c_str() , repeat( 'k' , 63 ).c_str() , repeat( 'w' , 255 ).c_str() ) == __GIM_OK , "1. ChangeKey accepts 255 characters" );
	check( bc->ChangeKey( sec.c_str() , repeat( 'k' , 63 ).c_str() , repeat( 'W' , 256 ).c_str() ) != __GIM_OK , "1. ChangeKey refuses 256 characters" );
	check( bc->Write() == __GIM_OK , "1. the file is written" );
	delete bc;

	/* 2. the value of 255 characters comes back whole from the file */
	_gim_prsr * back = new _gim_prsr;
	back->SetLex( __LEX_B );
	check( back->Read( file ) == __GIM_OK , "2. the written file is read" );
	const char * got = back->GetKeySTR( sec.c_str() , repeat( 'k' , 63 ).c_str() );
	check( got != NULL && strlen( got ) == 255 && strcmp( got , repeat( 'w' , 255 ).c_str() ) == 0 , "2. the value of 255 characters comes back whole" );
	delete back;

	/* 3. a key of 40 characters and a value of 200 characters, written by hand */
	std::string v200 = repeat( 'a' , 199 ) + "z";
	write_file( file , repeat( 'q' , 40 ).c_str() , v200 );
	_gim_prsr * long_key = new _gim_prsr;
	long_key->SetLex( __LEX_B );
	check( long_key->Read( file ) == __GIM_OK , "3. a file with a key of 40 and a value of 200 characters is read" );
	const char * v = long_key->GetKeySTR( "SEC" , repeat( 'q' , 40 ).c_str() );
	check( v != NULL && strcmp( v , v200.c_str() ) == 0 , "3. the value of 200 characters is equal to the one written (no cut, no overflow)" );
	delete long_key;

	/* 4. a value of 300 characters in the file is an error: the file is not read, nothing is cut */
	write_file( file , "big" , repeat( 'b' , 300 ) );
	_gim_prsr * too_long = new _gim_prsr;
	too_long->SetLex( __LEX_B );
	check( too_long->Read( file ) != __GIM_OK , "4. a value of 300 characters in the file is refused" );
	delete too_long;

	remove( file );
	printf( "\n%s: %d failure(s)\n" , failures ? "FAILED" : "ALL OK" , failures );
	return failures ? 1 : 0;
}
