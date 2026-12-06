//
// gim_memory_page_test.cc
//
// Tests of gim_memory_page_obj: small blocks served from the pages, constant time reuse, pages added and given back
// (one empty page is kept), big blocks, double Free, Reset and destructor. The memory taken from gim_memory must come
// back to the value it had before the pool was built.
// Build: see the comment at the end of this file.

#include <gim/gim.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

static int failures = 0;

static void check( int ok , const char * what ) {
	if ( ok )
		printf( "ok:   %s\n" , what );
	else {
		failures++;
		printf( "FAIL: %s\n" , what );
	}
}

static int all_equal( const unsigned char * p , size_t n , unsigned char v ) {
	for ( size_t i = 0 ; i < n ; i++ )
		if ( p[ i ] != v )
			return 0;
	return 1;
}

#define N 2000

static unsigned char * p[ N ];
static size_t s[ N ];

int main( void ) {
	gim_set_application_name( "gim_memory_page_test" );
	gim_obj * gim = new gim_obj;
	long long before = gim_memory->Allocated();

	{
		gim_memory_page_obj pool( 4096 , 256 );
		check( pool.get_page_size() == 4096 && pool.get_small_max() == 256 , "sizes: the parameters are used" );
		check( pool.pages() == 1 && pool.live_blocks() == 0 , "start: one empty page" );

		// many blocks of different sizes: aligned, zeroed, and they do not overlap
		int aligned = 1 , zeroed = 1 , given = 1;
		for ( int i = 0 ; i < N ; i++ ) {
			s[ i ] = 1 + ( i * 37 ) % 256;
			p[ i ] = (unsigned char *)pool.Alloc( s[ i ] );
			if ( p[ i ] == NULL ) { given = 0; break; }
			if ( (uintptr_t)p[ i ] % ( sizeof( void * ) * 2 ) != 0 ) aligned = 0;
			if ( !all_equal( p[ i ] , s[ i ] , 0 ) ) zeroed = 0;
			memset( p[ i ] , i & 0xff , s[ i ] );
		}
		check( given , "alloc: every block is given" );
		check( aligned , "alloc: the blocks are aligned" );
		check( zeroed , "alloc: the blocks are zeroed" );
		int intact = 1;
		for ( int i = 0 ; i < N ; i++ )
			if ( !all_equal( p[ i ] , s[ i ] , i & 0xff ) ) intact = 0;
		check( intact , "alloc: no block was overwritten by another" );
		check( pool.pages() > 1 , "growth: pages were added" );
		check( pool.live_blocks() == N , "count: all the blocks are alive" );

		// a freed block is given again for the same class, zeroed
		unsigned char * old = p[ 10 ];
		check( pool.Free( p[ 10 ] ) == __GIM_OK , "free: a live block" );
		check( pool.Free( old ) == __GIM_NOT_OK , "free: the second Free of the same block is refused" );
		p[ 10 ] = (unsigned char *)pool.Alloc( s[ 10 ] );
		check( p[ 10 ] == old , "reuse: the same block comes back" );
		check( p[ 10 ] != NULL && all_equal( p[ 10 ] , s[ 10 ] , 0 ) , "reuse: it is zeroed again" );
		check( pool.Free( NULL ) == __GIM_NOT_OK , "free: NULL is refused" );

		// all free: the pages go back, one spare stays
		for ( int i = 0 ; i < N ; i++ )
			pool.Free( p[ i ] );
		check( pool.live_blocks() == 0 && pool.live_bytes() == 0 , "free all: nothing alive" );
		check( pool.pages() == 1 , "shrink: only the spare page is left" );

		// the spare and the free lists still work after pages were given back
		int again = 1;
		for ( int round = 0 ; round < 200 ; round++ ) {
			for ( int i = 0 ; i < N ; i += 7 ) {
				p[ i ] = (unsigned char *)pool.Alloc( s[ i ] );
				if ( p[ i ] == NULL || !all_equal( p[ i ] , s[ i ] , 0 ) ) again = 0;
				else memset( p[ i ] , 0x5a , s[ i ] );
			}
			// free in reverse order on even rounds, forward on odd ones
			int last = ( N - 1 ) / 7 * 7;
			for ( int i = 0 ; i < N ; i += 7 )
				pool.Free( p[ ( round & 1 ) ? i : last - i ] );
		}
		check( again , "rounds: blocks are always given and clean" );
		check( pool.pages() == 1 && pool.live_blocks() == 0 , "rounds: no growth left behind" );

		// big blocks go to gim_memory but belong to the pool
		unsigned char * big = (unsigned char *)pool.Alloc( 100000 );
		unsigned char * big2 = (unsigned char *)pool.Alloc( 257 );
		check( big != NULL && big2 != NULL && all_equal( big , 100000 , 0 ) , "big: given and zeroed" );
		check( pool.live_bytes() == 100257 && pool.pages() == 1 , "big: counted, no page used" );
		if ( big != NULL )
			memset( big , 7 , 100000 );
		check( pool.Free( big ) == __GIM_OK && pool.live_blocks() == 1 , "big: freed" );
		check( pool.Alloc( 0 ) == NULL , "size 0: NULL" );

		// Reset releases what is alive
		pool.Alloc( 16 );
		pool.Reset();
		check( pool.live_blocks() == 0 && pool.pages() == 1 , "reset: empty, one page" );

		// the destructor releases blocks that are still alive
		pool.Alloc( 64 );
		pool.Alloc( 5000 );
	}
	check( gim_memory->Allocated() == before , "destructor: gim_memory is back to the starting value" );

	{
		gim_memory_page_obj pool;
		check( pool.get_page_size() >= MIN_PAGE_SIZE , "config: the default sizes come from gim.conf or the defaults" );
		printf( "      page %zu bytes, small blocks up to %zu\n" , pool.get_page_size() , pool.get_small_max() );
	}
	{
		gim_memory_page_obj pool( 100 , 100000 );
		check( pool.get_page_size() == MIN_PAGE_SIZE && pool.get_small_max() == MIN_PAGE_SIZE / 4 , "limits: page raised, small_max capped" );
	}
	// the blocks forgotten: report_live() writes each one, and only the live ones; the destructor releases them
	{
		gim_memory_page_obj pool( 4096 , 256 );
		check( pool.report_live() == 0 , "report: an empty pool has nothing to say" );
		void * a = pool.Alloc( 20 );
		pool.Alloc( 64 );
		pool.Alloc( 5000 );
		pool.Free( a );
		for ( int i = 0 ; i < 100 ; i++ )		// more than one page
			pool.Alloc( 100 );
		check( pool.report_live() == 102 , "report: the live blocks only, in every page, big ones too" );
		check( pool.live_blocks() == 102 , "report: it frees nothing" );
		pool.report_leaks( __GIM_YES );			// the destructor writes them before releasing
	}

	check( gim_memory->Allocated() == before , "end: no memory left in gim_memory" );

	printf( "\n%s (%d failures)\n" , failures ? "FAILED" : "ALL OK" , failures );
	delete gim;
	return failures ? 1 : 0;
}

/*
	Build (MinGW, Windows) with the libgim.a of this machine's build folder, as for the other tests:
	  g++ -std=c++17 -I build_e/stage -I include test/gim_memory_page_test.cc build_e/libgim.a -static \
	      -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32 \
	      -o <folder>/gim_memory_page_test.exe
	Run it with no arguments.
*/
