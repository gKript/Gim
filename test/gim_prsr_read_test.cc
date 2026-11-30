//
//  gim_prsr_read_test.cc
//
//  Reading a key/value file many times (gim_prsr_obj::Read, lexer included, then Down): the values are right and no
//  allocation is left alive (counted by gim_alloc_count.cc). The lexer used to strdup every line and every token, and
//  gim_error used to lose one allocation for every message, and nobody freed them.
//  The log level is set to CRITICAL during the loop: the messages of a read are below it, so they are not kept in
//  memory (gim_error keeps them until the log file is open), and the count is the parser's.
//  Run it in a scratch folder: it writes gim_prsr_read_test.conf there.
//  Build (from the Gim folder, with the library built by gkmake):
//    g++ -std=c++14 -I build-proxima/stage/gim test/gim_prsr_read_test.cc test/gim_prsr_get_mem.cc test/gim_alloc_count.cc build-proxima/libgim.a -lpthread -lpsapi -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free,--wrap=strdup,--wrap=_Znwy,--wrap=_Znay,--wrap=_ZdlPv,--wrap=_ZdaPv,--wrap=_ZdlPvy,--wrap=_ZdaPvy -o gim_prsr_read_test.exe
//
/* Standard library used on purpose: this is a test program that checks the library from outside. The allocations are
   counted in gim_alloc_count.cc and the memory of the process is printed from gim_prsr_get_mem.cc (psapi): no Gim class
   does that. The parser is the class under test. */
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "gim.h"

size_t memory_in_use( void );
long alloc_live( void );

static int failures = 0;
static const char * conf = "gim_prsr_read_test.conf";
static const int rounds = 20000;

static void check( bool ok , const char * what ) {
	printf( "%s  %s\n" , ok ? "ok  " : "FAIL" , what );
	fflush( stdout );
	if ( !ok )
		failures++;
}

static void write_conf( void ) {
	_gim_prsr * bc = new _gim_prsr;
	bc->SetLex( __LEX_B );
	bc->Up( conf , "gim read test" );
	bc->AddSection( "ALPHA" );
	bc->AddKey( "ALPHA" , "name" , "gim" );
	bc->AddKey( "ALPHA" , "count" , "42" );
	bc->AddSection( "my section" );
	bc->AddKey( "my section" , "path" , "I:/GitHub Asy/Gim" );
	bc->Write();
	bc->Down();
	delete bc;
}

/* reads the file, checks three values, frees the parser: false if a value is wrong */
static bool read_once( void ) {
	_gim_prsr * p = new _gim_prsr;
	p->SetLex( __LEX_B );
	if ( p->Read( conf ) != __GIM_OK ) {
		p->Down();
		delete p;
		return false;
	}
	bool ok = true;
	const char * name = p->GetKeySTR( "ALPHA" , "name" );
	if ( name == NULL || strcmp( name , "gim" ) != 0 )
		ok = false;
	if ( p->GetKeyINT( "ALPHA" , "count" ) != 42 )
		ok = false;
	const char * path = p->GetKeySTR( "my section" , "path" );
	if ( path == NULL || strcmp( path , "I:/GitHub Asy/Gim" ) != 0 )
		ok = false;
	p->Down();
	delete p;
	return ok;
}

int main() {
	gim_obj gim;
	write_conf();
	gim_error->set_min_type( GIM_ERROR_CRITICAL );

	bool all_ok = true;
	for ( int i = 0 ; i < 500 ; i++ )
		all_ok = read_once() && all_ok;
	size_t before = memory_in_use();
	long live_before = alloc_live();
	for ( int i = 0 ; i < rounds ; i++ )
		all_ok = read_once() && all_ok;
	long live_after = alloc_live();
	size_t after = memory_in_use();
	long growth_kb = ( (long) after - (long) before ) / 1024;
	printf( "     %d reads: memory %lu KB -> %lu KB (growth %ld KB)\n" , rounds , (unsigned long) ( before / 1024 ) , (unsigned long) ( after / 1024 ) , growth_kb );
	check( all_ok , "1. every read gave the right values" );
	printf( "     allocations alive: %ld before, %ld after\n" , live_before , live_after );
	check( live_after == live_before , "1. Read and Down leave no allocation alive (20000 reads)" );

	remove( conf );
	printf( "\n%s: %d failure(s)\n" , failures ? "FAILED" : "ALL OK" , failures );
	return failures ? 1 : 0;
}
