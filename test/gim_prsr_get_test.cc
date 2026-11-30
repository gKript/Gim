//
//  gim_prsr_get_test.cc
//
//  The Get* functions of gim_prsr_obj (the key/value parser of a .conf file): the values are right, and many calls of
//  every Get* on the same parsed file leave no allocation alive (the Get* used to strdup the names and never free
//  them). The allocations are counted by gim_alloc_count.cc, which the linker puts in front of malloc, strdup and new.
//  Run it in a scratch folder: it writes gim_prsr_get_test.conf there.
//  Build (from the Gim folder, with the library built by gkmake):
//    g++ -std=c++14 -I build-proxima/stage/gim test/gim_prsr_get_test.cc test/gim_prsr_get_mem.cc test/gim_alloc_count.cc build-proxima/libgim.a -lpthread -lpsapi -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free,--wrap=strdup,--wrap=_Znwy,--wrap=_Znay,--wrap=_ZdlPv,--wrap=_ZdaPv,--wrap=_ZdlPvy,--wrap=_ZdaPvy -o gim_prsr_get_test.exe
//
/* Standard library used on purpose: this is a test program that checks the library from outside. It writes the
   file with the library, it counts the allocations in gim_alloc_count.cc and it prints the memory of the process
   from gim_prsr_get_mem.cc (psapi): no Gim class does that. The parser is the library class under test. */
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "gim.h"

static int failures = 0;
static const char * conf = "gim_prsr_get_test.conf";
static const int rounds = 50000;

static void check( bool ok , const char * what ) {
	printf( "%s  %s\n" , ok ? "ok  " : "FAIL" , what );
	fflush( stdout );
	if ( !ok )
		failures++;
}

/* the memory in use by the process: in gim_prsr_get_mem.cc (windows.h cannot be included with the Gim headers) */
size_t memory_in_use( void );
/* the allocations alive now: in gim_alloc_count.cc */
long alloc_live( void );

static void write_conf( void ) {
	_gim_prsr * bc = new _gim_prsr;
	bc->SetLex( __LEX_B );
	bc->Up( conf , "gim get test" );
	bc->AddSection( "ALPHA" );
	bc->AddKey( "ALPHA" , "name" , "gim" );
	bc->AddKey( "ALPHA" , "count" , "42" );
	bc->AddKey( "ALPHA" , "ratio" , "2.5" );
	bc->AddKey( "ALPHA" , "flag" , "YES" );
	bc->AddSection( "my section" );
	bc->AddKey( "my section" , "path" , "I:/GitHub Asy/Gim" );
	bc->Write();
	delete bc;
}

/* calls every Get* on a parsed file: returns false if one value is not the expected one */
static bool get_all( _gim_prsr * p ) {
	bool ok = true;
	const char * name = p->GetKeySTR( "ALPHA" , "NAME" );
	if ( name == NULL || strcmp( name , "gim" ) != 0 )
		ok = false;
	if ( p->GetKeyINT( "alpha" , "count" ) != 42 )
		ok = false;
	if ( p->GetKeyFLT( "alpha" , "ratio" ) != 2.5f )
		ok = false;
	if ( p->GetKeyFLAG( "alpha" , "flag" ) != __GIM_YES )
		ok = false;
	if ( p->GetHowManyKey( "ALPHA" ) != 4 )
		ok = false;
	const char * second = p->GetKeyName( "ALPHA" , 1 );
	if ( second == NULL || strcmp( second , "count" ) != 0 )
		ok = false;
	if ( p->GetKeySTR( "ALPHA" , "missing" ) != NULL )
		ok = false;
	if ( p->GetKeySTR( "no such section" , "name" ) != NULL )
		ok = false;
	const char * path = p->GetKeySTR( "my section" , "path" );
	if ( path == NULL || strcmp( path , "I:/GitHub Asy/Gim" ) != 0 )
		ok = false;
	return ok;
}

/* reads the file once: the parser is returned, the caller frees it with Down() and delete
   (gim_prsr_obj has no destructor: Down() frees the sections and keys) */
static _gim_prsr * read_file( void ) {
	_gim_prsr * p = new _gim_prsr;
	p->SetLex( __LEX_B );
	if ( p->Read( conf ) != __GIM_OK ) {
		p->Down();
		delete p;
		return NULL;
	}
	return p;
}

int main() {
	gim_obj gim;
	write_conf();

	/* 1. the values */
	_gim_prsr * p = read_file();
	check( p != NULL && get_all( p ) , "1. every Get* returns the value written in the file" );

	/* 2. many calls of every Get* on the same parsed file: the memory of the process must not grow */
	bool all_ok = true;
	for ( int i = 0 ; i < 1000 ; i++ )
		all_ok = get_all( p ) && all_ok;
	size_t before = memory_in_use();
	long live_before = alloc_live();
	for ( int i = 0 ; i < rounds ; i++ )
		all_ok = get_all( p ) && all_ok;
	long live_after = alloc_live();
	size_t after = memory_in_use();
	long growth_kb = ( (long) after - (long) before ) / 1024;
	printf( "     %d rounds of all the Get*: memory %lu KB -> %lu KB (growth %ld KB)\n" , rounds , (unsigned long) ( before / 1024 ) , (unsigned long) ( after / 1024 ) , growth_kb );
	check( all_ok , "2. all the calls gave the right values" );
	printf( "     allocations alive: %ld before, %ld after\n" , live_before , live_after );
	check( live_after == live_before , "2. the Get* leave no allocation alive (50000 rounds)" );
	if ( p != NULL ) {
		p->Down();
		delete p;
	}

	remove( conf );
	printf( "\n%s: %d failure(s)\n" , failures ? "FAILED" : "ALL OK" , failures );
	return failures ? 1 : 0;
}
