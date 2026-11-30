//
//  gim_prsr_write_test.cc
//
//  The write functions of gim_prsr_obj (ChangeKey, ExistKey, AddKey, DelKey) used to strdup the names and never
//  free them. Here they run many times on the same parser, the values are checked, and no allocation may be left
//  alive (counted by gim_alloc_count.cc). The log level is CRITICAL: gim_error keeps its messages in memory until the
//  log file is open, and they would be counted. Run it in a scratch folder: it writes gim_prsr_write_test.conf there.
//  Build (from the Gim folder, with the library built by gkmake):
//    g++ -std=c++14 -I build-proxima/stage/gim test/gim_prsr_write_test.cc test/gim_prsr_get_mem.cc test/gim_alloc_count.cc build-proxima/libgim.a -lpthread -lpsapi -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free,--wrap=strdup,--wrap=_Znwy,--wrap=_Znay,--wrap=_ZdlPv,--wrap=_ZdaPv,--wrap=_ZdlPvy,--wrap=_ZdaPvy -o gim_prsr_write_test.exe
//
/* Standard library used on purpose: this is a test program that checks the library from outside. The allocations are
   counted in gim_alloc_count.cc and the memory of the process is printed from gim_prsr_get_mem.cc (psapi): no Gim class
   does that. The parser is the class under test. */
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "gim.h"

size_t memory_in_use( void );
long alloc_live( void );

static int failures = 0;
static const char * conf = "gim_prsr_write_test.conf";
static const int rounds = 50000;

static void check( bool ok , const char * what ) {
	printf( "%s  %s\n" , ok ? "ok  " : "FAIL" , what );
	fflush( stdout );
	if ( !ok )
		failures++;
}

/* one round: change the value and check it. No log message is written here: the memory check uses these only,
   because gim_error keeps its messages in memory until the log file is open (about 32 bytes each). */
static bool round_change( _gim_prsr * p , int i ) {
	char value[ 32 ];
	snprintf( value , sizeof( value ) , "v%d" , i );
	if ( p->ChangeKey( "ALPHA" , "name" , value ) != __GIM_OK )
		return false;
	if ( p->ExistKey( "alpha" , "NAME" ) != __GIM_EXIST )
		return false;
	return strcmp( p->GetKeySTR( "ALPHA" , "name" ) , value ) == 0;
}

/* one round: add a key and remove it again: the number of keys must not change */
static bool round_add_del( _gim_prsr * p ) {
	int before = p->GetHowManyKey( "ALPHA" );
	if ( p->AddKey( "ALPHA" , "tmp" , "x" ) != __GIM_OK )
		return false;
	if ( p->ExistKey( "ALPHA" , "tmp" ) != __GIM_EXIST )
		return false;
	if ( p->DelKey( "ALPHA" , "tmp" ) != __GIM_OK )
		return false;
	return p->GetHowManyKey( "ALPHA" ) == before;
}

int main() {
	gim_obj gim;
	gim_error->set_min_type( GIM_ERROR_CRITICAL );
	_gim_prsr * p = new _gim_prsr;
	p->SetLex( __LEX_B );
	p->Up( conf , "gim write test" );
	p->AddSection( "ALPHA" );
	p->AddKey( "ALPHA" , "name" , "start" );
	check( p->ExistKey( "ALPHA" , "tmp" ) != __GIM_EXIST , "1. the parser starts with one key" );

	bool all_ok = true;
	for ( int i = 0 ; i < 1000 ; i++ )
		all_ok = round_change( p , i ) && all_ok;
	size_t before = memory_in_use();
	long live_before = alloc_live();
	for ( int i = 0 ; i < rounds ; i++ )
		all_ok = round_change( p , i ) && all_ok;
	long live_after = alloc_live();
	size_t after = memory_in_use();
	long growth_kb = ( (long) after - (long) before ) / 1024;
	printf( "     %d rounds of ChangeKey/ExistKey: memory %lu KB -> %lu KB (growth %ld KB)\n" , rounds , (unsigned long) ( before / 1024 ) , (unsigned long) ( after / 1024 ) , growth_kb );
	check( all_ok , "2. every ChangeKey gave the right value" );
	printf( "     allocations alive: %ld before, %ld after\n" , live_before , live_after );
	check( live_after == live_before , "2. ChangeKey and ExistKey leave no allocation alive (50000 rounds)" );

	bool add_del_ok = true;
	for ( int i = 0 ; i < 50 ; i++ )
		add_del_ok = round_add_del( p ) && add_del_ok;
	long add_before = alloc_live();
	for ( int i = 0 ; i < 5000 ; i++ )
		add_del_ok = round_add_del( p ) && add_del_ok;
	long add_after = alloc_live();
	check( add_del_ok , "2. AddKey and DelKey leave the number of keys unchanged (5000 rounds)" );
	printf( "     allocations alive: %ld before, %ld after\n" , add_before , add_after );
	check( add_after == add_before , "2. AddKey followed by DelKey leaves no allocation alive (5000 rounds)" );

	check( p->Write() == __GIM_OK , "3. the file is written" );
	p->Down();
	delete p;

	_gim_prsr * back = new _gim_prsr;
	back->SetLex( __LEX_B );
	check( back->Read( conf ) == __GIM_OK , "3. the written file is read back" );
	char expected[ 32 ];
	snprintf( expected , sizeof( expected ) , "v%d" , rounds - 1 );
	check( back->GetKeySTR( "ALPHA" , "name" ) != NULL && strcmp( back->GetKeySTR( "ALPHA" , "name" ) , expected ) == 0 , "3. the last value is in the file" );
	back->Down();
	delete back;

	remove( conf );
	printf( "\n%s: %d failure(s)\n" , failures ? "FAILED" : "ALL OK" , failures );
	return failures ? 1 : 0;
}
