// Test of gim_signal_obj: stop request, deferred functions, release, second Ctrl+C.
// The signals are sent with raise(). The forced exit of the second signal is tried in a child process
// (the test runs itself with the argument "twice").

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <gim/gim.h>
#include <atomic>
#include <chrono>
#include <thread>

static int failures = 0;

static void check( bool ok , const char * what ) {
	printf( "%s  %s\n" , ok ? "ok  " : "FAIL" , what );
	if ( ! ok )
		failures++;
}

static int calls = 0;
static int got = 0;

static void on_signal( int sig , void * data ) {
	got = sig;
	*(int *) data += 1;
}

/* written by the dispatch thread, read by the test */
static std::atomic<int> auto_calls( 0 );

static void on_auto( int , void * ) {
	auto_calls++;
}

static void on_auto_off( int , void * data ) {
	auto_calls++;
	( (gim_signal_obj *) data )->auto_dispatch( __GIM_NO );	// from inside: must not block
}

static bool wait_calls( int n ) {
	// Standard library used on purpose: Gim has no sleep with milliseconds.
	for ( int i = 0 ; i < 200 && auto_calls < n ; i++ )
		std::this_thread::sleep_for( std::chrono::milliseconds( 10 ) );
	return auto_calls >= n;
}

static void before( int ) {
}

int main( int argc , char ** argv ) {
	gim_set_application_name( "gim_signal_test" );
	gim_obj * gim = new gim_obj;
	gim_signal_obj * s = gim->signals;

	if ( argc > 1 && strcmp( argv[ 1 ] , "twice" ) == 0 ) {
		s->trap_stop();
		raise( SIGINT );
		raise( SIGINT );	// the program did not stop: this one must end it
		return 0;
	}

	signal( SIGTERM , before );

	check( s->stop_requested() == __GIM_NO && s->last() == 0 , "start: no stop, no signal" );
	check( s->trap_stop() == __GIM_OK , "trap_stop installs the handlers" );
	raise( SIGTERM );
	check( s->stop_requested() == __GIM_YES && s->last() == SIGTERM , "SIGTERM becomes a stop request" );
	s->clear();
	check( s->stop_requested() == __GIM_NO && s->last() == 0 , "clear forgets it" );
	raise( SIGINT );
	check( s->stop_requested() == __GIM_YES && s->last() == SIGINT , "SIGINT becomes a stop request" );
	s->clear();

	check( s->trap( SIGINT , on_signal , &calls ) == __GIM_OK , "a function on a stop signal" );
	raise( SIGINT );
	check( calls == 0 , "the function does not run inside the signal" );
	check( s->dispatch() == 1 && calls == 1 && got == SIGINT , "dispatch calls it once, with the signal" );
	check( s->stop_requested() == __GIM_YES , "the stop request stays after dispatch" );
	check( s->dispatch() == 0 && calls == 1 , "a second dispatch does nothing" );
	s->clear();

#ifdef SIGUSR1
	const int other = SIGUSR1;
#else
	const int other = SIGBREAK;
#endif
	s->release();
	check( s->trap( other , on_signal , &calls ) == __GIM_OK , "a function on another signal" );
	calls = 0;
	raise( other );
	raise( other );		// also checks that the handler is still installed after the first one
	check( s->stop_requested() == __GIM_NO , "it is not a stop request" );
	check( s->dispatch() == 2 && calls == 2 , "two signals, two calls" );

	check( s->trap( SIGSEGV , on_signal , &calls ) == __GIM_NOT_OK , "SIGSEGV refused" );
	check( s->trap( SIGABRT , on_signal , &calls ) == __GIM_NOT_OK , "SIGABRT refused" );
	check( s->trap( SIGINT , NULL ) == __GIM_NOT_OK , "no function refused" );
	check( s->trap( GIM_SIGNAL_MAX , on_signal ) == __GIM_NOT_OK , "out of range refused" );

	signal( SIGTERM , before );
	s->trap_stop();
	s->release();
	check( signal( SIGTERM , SIG_DFL ) == before , "release puts back the previous handler" );

	// auto dispatch: refused without the permission, then allowed.
	// The key is changed only in memory (the file is not written) and put back.
	_gim_flag saved = gim_conf->GetKeyFLAG( "system" , "sig_auto_dispatch" );
	gim_conf->ChangeKeyFlag( "system" , "sig_auto_dispatch" , __GIM_OFF );
	check( s->auto_dispatch( __GIM_YES ) == __GIM_NOT_OK , "auto dispatch refused with sig_auto_dispatch OFF" );
	gim_conf->ChangeKeyFlag( "system" , "sig_auto_dispatch" , __GIM_ON );
	s->trap( other , on_auto , NULL );
	check( s->auto_dispatch( __GIM_YES ) == __GIM_OK , "allowed with ON" );
	raise( other );
	check( wait_calls( 1 ) , "the function runs without dispatch()" );
	raise( other );
	check( wait_calls( 2 ) , "and again at the next signal" );
	check( s->dispatch() == 0 , "dispatch() does nothing meanwhile" );
	check( s->auto_dispatch( __GIM_NO ) == __GIM_OK , "switched off" );
	raise( other );
	check( auto_calls == 2 && s->dispatch() == 1 && auto_calls == 3 , "back to dispatch() by hand" );
	s->trap( other , on_auto_off , s );
	s->auto_dispatch( __GIM_YES );
	raise( other );
	check( wait_calls( 4 ) , "switching off from inside a function" );
	s->release();
	s->trap( other , on_auto , NULL );
	s->auto_dispatch( __GIM_YES );
	s->release();
	check( 1 , "release() with the thread running returns" );
	gim_conf->ChangeKeyFlag( "system" , "sig_auto_dispatch" , saved );

	// Standard library (system) used on purpose: Gim has no class to run a child process.
	char command[ 1024 ];
	snprintf( command , sizeof( command ) , "\"%s\" twice" , argv[ 0 ] );
	check( system( command ) != 0 , "a second SIGINT ends the program" );

	printf( "\n%s (%d failures)\n" , failures ? "FAILED" : "ALL OK" , failures );
	delete gim;
	return failures ? 1 : 0;
}

/*
	Build (MinGW, Windows) with the libgim.a of this machine's build folder, as for the other tests:
	  g++ -std=c++17 -I build_e/stage -I include test/gim_signal_test.cc build_e/libgim.a -static \
	      -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32 \
	      -o <folder>/gim_signal_test.exe
	Run it with no arguments.
*/
