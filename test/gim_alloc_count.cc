//
//  gim_alloc_count.cc
//
//  Helper of the leak tests: counts the allocations that are still alive (malloc, calloc, strdup, new and the matching
//  frees). The calls are intercepted by the linker (--wrap), so it counts what the code linked with it allocates and
//  does not free. This is exact where the memory of the process (psapi) is not: the heap keeps freed blocks and grows
//  by fragmentation, a count that does not come back to the start is a real leak.
//  Link with:
//    -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free,--wrap=strdup,--wrap=_Znwy,--wrap=_Znay,--wrap=_ZdlPv,--wrap=_ZdaPv,--wrap=_ZdlPvy,--wrap=_ZdaPvy
//
/* Standard library used on purpose: this is a test helper that checks the library from outside, it has to
   intercept the allocation functions of the C library and of the C++ runtime. */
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
void *	__real__Znwy( size_t n );
void *	__real__Znay( size_t n );
void	__real__ZdlPv( void * p );
void	__real__ZdaPv( void * p );
void	__real__ZdlPvy( void * p , size_t n );
void	__real__ZdaPvy( void * p , size_t n );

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
void *	__wrap__Znwy( size_t n )				{ void * p = __real__Znwy( n ); if ( p ) g_live++; return p; }
void *	__wrap__Znay( size_t n )				{ void * p = __real__Znay( n ); if ( p ) g_live++; return p; }
void	__wrap__ZdlPv( void * p )				{ if ( p ) g_live--; __real__ZdlPv( p ); }
void	__wrap__ZdaPv( void * p )				{ if ( p ) g_live--; __real__ZdaPv( p ); }
void	__wrap__ZdlPvy( void * p , size_t n )	{ if ( p ) g_live--; __real__ZdlPvy( p , n ); }
void	__wrap__ZdaPvy( void * p , size_t n )	{ if ( p ) g_live--; __real__ZdaPvy( p , n ); }
}

/* the allocations alive now, as counted since the start of the program */
long alloc_live( void ) {
	return g_live;
}
