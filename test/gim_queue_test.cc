//
//  gim_queue_test.cc
//
//  Test of gim_queue_obj: order and count with two threads, timeout, close.
//  Build (from the Gim folder, with the library built by gkmake):
//    g++ -std=c++14 -I include test/gim_queue_test.cc build-proxima/libgim.a -lpthread -o gim_queue_test.exe
//
/* the standard headers first: gim_sha512.h defines a min() macro that breaks them if included later */
#include <chrono>
#include <cstdio>
#include <thread>

#include "gim.h"
#include "gim_queue.h"

static int failures = 0;

static void check( bool ok , const char * what ) {
	printf( "%s  %s\n" , ok ? "ok  " : "FAIL" , what );
	if ( !ok )
		failures++;
}

static long elapsed_ms( std::chrono::steady_clock::time_point since ) {
	return (long) std::chrono::duration_cast< std::chrono::milliseconds >( std::chrono::steady_clock::now() - since ).count();
}

/* the items: the queue stores pointers, so the test uses the elements of this array */
static int values[ 20000 ];

int main() {
	gim_obj gim;	/* the library objects (gim_error, gim_list, gim_memory) must exist first */

	/* 1. one producer, one consumer: every item arrives, in order */
	{
		const int N = 20000;
		gim_queue_obj q;
		std::thread producer( [ &q , N ]() {
			for ( int i = 0 ; i < N ; i++ ) {
				values[ i ] = i;
				q.push( &values[ i ] );
			}
			q.close();
		} );
		int expected = 0;
		bool in_order = true;
		void * item = NULL;
		while ( q.pop( &item , 1000 ) == __GIM_OK ) {
			if ( item != &values[ expected ] )
				in_order = false;
			expected++;
		}
		producer.join();
		check( expected == N , "20000 items from one thread arrive, none lost" );
		check( in_order , "items arrive in the order they were pushed" );
	}

	/* 2. timeout: pop on an empty queue returns after about the timeout */
	{
		gim_queue_obj q;
		void * item = NULL;
		auto t0 = std::chrono::steady_clock::now();
		_gim_flag r = q.pop( &item , 100 );
		long ms = elapsed_ms( t0 );
		check( r == __GIM_NOT_OK , "pop on an empty queue returns NOT_OK" );
		check( ms >= 90 && ms < 1000 , "pop waits about the timeout (100 ms), not more" );
	}

	/* 3. close: items before close are still delivered, push is refused, pop returns at once */
	{
		gim_queue_obj q;
		void * item = NULL;
		q.push( &values[ 7 ] );
		q.push( &values[ 8 ] );
		check( q.pop( &item , 0 ) == __GIM_OK && item == &values[ 7 ] , "item pushed before close is delivered" );
		q.close();
		check( q.is_closed() == __GIM_YES , "is_closed() is YES after close()" );
		check( q.push( &values[ 9 ] ) == __GIM_NOT_OK , "push after close is refused" );
		check( q.size() == 1 , "the item still in the queue is counted" );
		check( q.pop( &item , 0 ) == __GIM_OK && item == &values[ 8 ] , "the item still in the queue is delivered after close" );
		auto t0 = std::chrono::steady_clock::now();
		check( q.pop( &item , 5000 ) == __GIM_NOT_OK && elapsed_ms( t0 ) < 1000 , "pop on a closed, empty queue returns at once" );
	}

	/* 4. close wakes a consumer that waits in pop() */
	{
		gim_queue_obj q;
		void * item = NULL;
		_gim_flag r = __GIM_OK;
		auto t0 = std::chrono::steady_clock::now();
		std::thread waiter( [ &q , &r , &item ]() { r = q.pop( &item , 10000 ); } );
		std::this_thread::sleep_for( std::chrono::milliseconds( 50 ) );
		q.close();
		waiter.join();
		check( r == __GIM_NOT_OK , "close() wakes a thread waiting in pop()" );
		check( elapsed_ms( t0 ) < 5000 , "the waiting thread does not wait for the whole 10 s timeout" );
	}

	printf( "\n%s: %d failure(s)\n" , failures ? "FAILED" : "ALL OK" , failures );
	return failures ? 1 : 0;
}
