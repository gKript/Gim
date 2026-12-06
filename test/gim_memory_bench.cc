//
// gim_memory_bench.cc
//
// Benchmark of gim_memory_obj and gim_memory_page_obj (page 1 MB, small blocks up to 2048) against malloc/free. It is not a pass/fail test: it prints the time per call, to see
// where the cost of gim_memory is (the system allocator, or the bookkeeping of Gim: global lock, two mallocs per block,
// memset, and the linear search of the list in Free()).
//
// For a fair comparison the baseline is malloc + memset to zero, because gim_memory_obj::Alloc() returns zeroed memory.
// The log is lowered to CRITICAL, and every block is allocated with __GIM_HIDE, as the library does for its own buffers.
// Scenarios, for each block size and number of live blocks N:
//   alloc          : N allocations in a row
//   free forward   : free the blocks in the order they were allocated (the list finds the block at its head)
//   free reverse   : free in reverse order (the list finds the block at its tail: worst case of the linear search)
//   pair           : allocate and free one block at a time (nothing else alive)
//
// Build: see the comment at the end of this file.

/* the standard headers first: gim.h defines min() and max() as macros */
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <gim/gim.h>

/* Standard library used on purpose: this program measures the library from outside, and std::chrono is the
   reference clock for it (the Gim time classes are under test elsewhere). malloc/free are the baseline. */
typedef std::chrono::steady_clock clk;

/* Free() refuses (and logs 3 CRITICAL lines) a LOCKED block allocated with __GIM_MEM_OTHER, so the blocks use another code. */
#define BENCH_CODE __GIM_MEM_GKDP_TAKE

static double ns_per_call( clk::time_point t0 , clk::time_point t1 , long calls ) {
	return (double) std::chrono::duration_cast< std::chrono::nanoseconds >( t1 - t0 ).count() / (double) calls;
}

struct timings {
	double alloc;
	double free_fwd;
	double free_rev;
	double pair;
};

static timings bench_malloc( size_t size , int n ) {
	timings t;
	std::vector< void * > p( n );
	clk::time_point a , b;

	a = clk::now();
	for ( int i = 0 ; i < n ; i++ ) {
		p[ i ] = malloc( size );
		memset( p[ i ] , 0 , size );
	}
	b = clk::now();
	t.alloc = ns_per_call( a , b , n );

	a = clk::now();
	for ( int i = 0 ; i < n ; i++ )
		free( p[ i ] );
	b = clk::now();
	t.free_fwd = ns_per_call( a , b , n );

	for ( int i = 0 ; i < n ; i++ ) {
		p[ i ] = malloc( size );
		memset( p[ i ] , 0 , size );
	}
	a = clk::now();
	for ( int i = n - 1 ; i >= 0 ; i-- )
		free( p[ i ] );
	b = clk::now();
	t.free_rev = ns_per_call( a , b , n );

	const int pairs = 20000;
	a = clk::now();
	for ( int i = 0 ; i < pairs ; i++ ) {
		void * q = malloc( size );
		memset( q , 0 , size );
		free( q );
	}
	b = clk::now();
	t.pair = ns_per_call( a , b , pairs );
	return t;
}

static timings bench_gim( size_t size , int n ) {
	timings t;
	std::vector< void * > p( n );
	clk::time_point a , b;

	a = clk::now();
	for ( int i = 0 ; i < n ; i++ )
		p[ i ] = gim_memory->Alloc( size , BENCH_CODE , __GIM_HIDE );
	b = clk::now();
	t.alloc = ns_per_call( a , b , n );

	a = clk::now();
	for ( int i = 0 ; i < n ; i++ )
		gim_memory->Free( p[ i ] );
	b = clk::now();
	t.free_fwd = ns_per_call( a , b , n );

	for ( int i = 0 ; i < n ; i++ )
		p[ i ] = gim_memory->Alloc( size , BENCH_CODE , __GIM_HIDE );
	a = clk::now();
	for ( int i = n - 1 ; i >= 0 ; i-- )
		gim_memory->Free( p[ i ] );
	b = clk::now();
	t.free_rev = ns_per_call( a , b , n );

	const int pairs = 20000;
	a = clk::now();
	for ( int i = 0 ; i < pairs ; i++ ) {
		void * q = gim_memory->Alloc( size , BENCH_CODE , __GIM_HIDE );
		gim_memory->Free( q );
	}
	b = clk::now();
	t.pair = ns_per_call( a , b , pairs );
	return t;
}

static timings bench_page( size_t size , int n ) {
	timings t;
	std::vector< void * > p( n );
	gim_memory_page_obj pool( 1024 * 1024 , 2048 );
	clk::time_point a , b;

	a = clk::now();
	for ( int i = 0 ; i < n ; i++ )
		p[ i ] = pool.Alloc( size );
	b = clk::now();
	t.alloc = ns_per_call( a , b , n );

	a = clk::now();
	for ( int i = 0 ; i < n ; i++ )
		pool.Free( p[ i ] );
	b = clk::now();
	t.free_fwd = ns_per_call( a , b , n );

	for ( int i = 0 ; i < n ; i++ )
		p[ i ] = pool.Alloc( size );
	a = clk::now();
	for ( int i = n - 1 ; i >= 0 ; i-- )
		pool.Free( p[ i ] );
	b = clk::now();
	t.free_rev = ns_per_call( a , b , n );

	const int pairs = 20000;
	a = clk::now();
	for ( int i = 0 ; i < pairs ; i++ ) {
		void * q = pool.Alloc( size );
		pool.Free( q );
	}
	b = clk::now();
	t.pair = ns_per_call( a , b , pairs );
	return t;
}

int main( void ) {
	gim_set_application_name( "gim_memory_bench" );
	gim_obj * gim = new gim_obj;
	gim_error->set_min_type( GIM_ERROR_CRITICAL );

	const size_t sizes[] = { 64 , 1472 , 4096 , 1024 * 1024 };
	const int counts_small[] = { 1000 , 5000 , 20000 };
	const int counts_big[] = { 100 };

	for ( int s = 0 ; s < 4 ; s++ ) {
		const int * counts = ( sizes[ s ] >= 1024 * 1024 ) ? counts_big : counts_small;
		const int ncounts = ( sizes[ s ] >= 1024 * 1024 ) ? 1 : 3;
		for ( int c = 0 ; c < ncounts ; c++ ) {
			timings m = bench_malloc( sizes[ s ] , counts[ c ] );
			timings g = bench_gim( sizes[ s ] , counts[ c ] );
			printf( "block %zu bytes, %d live blocks (ns per call)\n" , sizes[ s ] , counts[ c ] );
			printf( "  %-12s  malloc %10.0f   gim %10.0f   x%.1f\n" , "alloc" , m.alloc , g.alloc , g.alloc / m.alloc );
			printf( "  %-12s  malloc %10.0f   gim %10.0f   x%.1f\n" , "free forward" , m.free_fwd , g.free_fwd , g.free_fwd / m.free_fwd );
			printf( "  %-12s  malloc %10.0f   gim %10.0f   x%.1f\n" , "free reverse" , m.free_rev , g.free_rev , g.free_rev / m.free_rev );
			printf( "  %-12s  malloc %10.0f   gim %10.0f   x%.1f\n" , "pair" , m.pair , g.pair , g.pair / m.pair );
			if ( sizes[ s ] <= 2048 ) {
				timings q = bench_page( sizes[ s ] , counts[ c ] );
				printf( "  page (ns)     alloc %.0f   free forward %.0f   free reverse %.0f   pair %.0f\n" , q.alloc , q.free_fwd , q.free_rev , q.pair );
			}
		}
	}
	delete gim;
	return 0;
}

/*
	Build (MinGW, Windows) with the libgim.a of this machine's build folder, as for the other tests:
	  g++ -std=c++17 -I build_e/stage -I include test/gim_memory_bench.cc build_e/libgim.a -static \
	      -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32 \
	      -o <folder>/gim_memory_bench.exe
	Run it with no arguments. The output is a table of ns per call; "x" is how many times gim is slower than malloc.
*/
