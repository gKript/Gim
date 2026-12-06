//
//  gim_alloc_count.cc
//
//  Helper of the leak tests: counts the allocations that are still alive (malloc, calloc, realloc, strdup and the
//  matching frees). The calls are intercepted by the linker (--wrap), so it counts what the code linked with it
//  allocates and does not free. This is exact where the memory of the process (psapi) is not: the heap keeps freed
//  blocks and grows by fragmentation, a count that does not come back to the start is a real leak.
//
//  new and delete are NOT wrapped on purpose. The C++ runtime (libstdc++) implements operator new with malloc and
//  operator delete with free, and the --wrap of the linker also applies to those calls. Wrapping operator new too
//  counted every new twice (once by the wrapper, once by the malloc inside the runtime), so the count was wrong.
//  With only the C functions wrapped, each new and delete is counted exactly once, by the malloc/free it makes.
//  Link with:
//    -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free,--wrap=strdup
//
/* Standard library used on purpose: this is a test helper that checks the library from outside, it has to
   intercept the allocation functions of the C library. */
#include <cstdlib>
#include <cstring>
#include <cstddef>

static long g_live = 0;

extern "C" {
void *	__real_malloc( size_t n );
void *	__real_calloc( size_t a , size_t b );
void *	__real_realloc( void * q , size_t n );
void	__real_free( void * p );
char *	__real_strdup( const char * s );

void *	__wrap_malloc( size_t n )				{ void * p = __real_malloc( n ); if ( p ) g_live++; return p; }
void *	__wrap_calloc( size_t a , size_t b )	{ void * p = __real_calloc( a , b ); if ( p ) g_live++; return p; }
void *	__wrap_realloc( void * q , size_t n ) {
	void * p = __real_realloc( q , n );
	if ( q == NULL && p != NULL ) g_live++;
	else if ( q != NULL && n == 0 ) g_live--;
	return p;
}
void	__wrap_free( void * p )					{ if ( p ) g_live--; __real_free( p ); }
char *	__wrap_strdup( const char * s )			{ char * p = __real_strdup( s ); if ( p ) g_live++; return p; }
}

/* the allocations alive now, as counted since the start of the program */
long alloc_live( void ) {
	return g_live;
}
