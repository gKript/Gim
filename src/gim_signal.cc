//
// gim_signal.cc
//
// Gim  -  Generic Information Manager static library
// Version 1.0-0
// AsYntote - SkyMatrix
//
//  [http://www.gkript.org]
//  [http://phorus.nibbles.it/trac/gkript/milestone/Gim%201.0?by=version]
//
/*#############################################################################

	Copyright (C) 2002-2026 
	Danilo Zannoni (AsYntote) - Corrado Tumiati (SkyMatrix)

	This file is part of Gim library.

	Gim is free software; you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation; either version 3 of the License, or
	(at your option) any later version.

	Gim is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
	GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with Gim.  If not, see <https://www.gnu.org/licenses/>.

#############################################################################*/
//
// Gim is developed with Anjuta version 1.2.4
//

/*!     \file       gim_signal.cc
		\brief      Copyright (C) 2002-2026<BR>
				    Danilo Zannoni (AsYntote) - Corrado Tumiati (SkyMatrix)<BR>
					Released under the terms of the GNU General Public License v3<BR>
					[ https://www.gnu.org/licenses/gpl-3.0.html ]
*/

#include "../include/gim_signal.h"
#include "../include/gim_thread.h"
#include "../include/gim_kvalue.h"
/* Standard library atomic and mutex used on purpose: a lock free atomic can be written inside a signal, a Gim class cannot. */
#include <atomic>
#include <mutex>
#ifndef _WIN32
#include <errno.h>
#include <semaphore.h>
#endif

volatile sig_atomic_t fatal_error_in_progress = __GIM_NO;

void	gim_signal_received( int sig) {
	/* first of all the default action: a second fault while writing the log ends the program instead of looping */
	signal( sig , SIG_DFL );
	if ( fatal_error_in_progress == __GIM_YES )
		raise( sig );
	fatal_error_in_progress = __GIM_YES;
	gim_error->set( GIM_ERROR_CRITICAL , "::gim_signal_received" , "Signal received" , sig );
	char fault[512] , buf[512];
	gim_error->set( GIM_ON_FATAL_EXIT , __GIM_YES );
	strcpy( fault , strsignal( sig ) );
	snprintf( buf , sizeof( buf ), "Gim : [ %s ]", fault );
	gim_error->set( GIM_ERROR_FATAL , "::gim_signal_received" , buf , sig );
}

void	gim_signal_handler( void ) {
	signal(SIGINT , gim_signal_received );
	signal(SIGQUIT, gim_signal_received );
	signal(SIGABRT, gim_signal_received );
	signal(SIGTERM, gim_signal_received );
	signal(SIGSEGV, gim_signal_received );
	signal(SIGFPE , gim_signal_received );
	signal(SIGILL , gim_signal_received );
	gim_error->set( "::gim_signal_handler" , "Signal are now managed by Gim" );
}

void	gim_forever( void ) {
	gim_error->set( GIM_ALWAYSE_VERBOSE , __GIM_YES );
	gim_error->set( "::gim_forever" , "Type control-c to exit" );
	gim_error->set( GIM_ALWAYSE_VERBOSE , __GIM_NO );
	while( 1 );
}

void	gim_fatal_test( void ) {
	gim_error->set( GIM_ERROR_FATAL , "::gim_fatal_test" , "This is a test for a FATAL occurrence" , __GIM_ERROR );
}


/* ---------------------------------------------------------------- gim_signal_obj
   The state is of the process, as the signals are. Inside a signal only these variables are written. */

/* Standard library signal() and raise() used on purpose: this class is Gim's wrapper around them. */
typedef void ( * gim_os_handler )( int );

static std::atomic<int>			gim_sig_count[ GIM_SIGNAL_MAX ];	/* received and not yet dispatched */
static volatile sig_atomic_t	gim_sig_stop = 0;
static volatile sig_atomic_t	gim_sig_last = 0;
static unsigned char			gim_sig_kind[ GIM_SIGNAL_MAX ];		/* 0 not ours, 1 stop request, 2 callback */
static gim_os_handler			gim_sig_old[ GIM_SIGNAL_MAX ];
static gim_signal_fn			gim_sig_fn[ GIM_SIGNAL_MAX ];
static void *					gim_sig_data[ GIM_SIGNAL_MAX ];

#ifdef _WIN32
extern "C" void gim_console_hook( void ( * on_close )( int ) );
extern "C" void gim_console_finished( void );
extern "C" int  gim_wake_open( void );
extern "C" void gim_wake_post( void );
extern "C" void gim_wake_wait( void );
#else
/* sem_post() is one of the few calls allowed inside a signal */
static sem_t			gim_wake_sem;
static volatile sig_atomic_t	gim_wake_ready = 0;

static int gim_wake_open( void ) {
	if ( ! gim_wake_ready && sem_init( &gim_wake_sem , 0 , 0 ) == 0 )
		gim_wake_ready = 1;
	return gim_wake_ready;
}

static void gim_wake_post( void ) {
	if ( gim_wake_ready )
		sem_post( &gim_wake_sem );
}

static void gim_wake_wait( void ) {
	while ( sem_wait( &gim_wake_sem ) != 0 && errno == EINTR )
		;
}
#endif

static gim_thread_obj		* gim_sig_thread = NULL;
static thread_local bool	gim_sig_in_thread = false;	/* true inside the auto dispatch thread */

static void gim_sig_note( int sig ) {
	if ( sig <= 0 || sig >= GIM_SIGNAL_MAX )
		return;
	gim_sig_last = sig;
	if ( gim_sig_kind[ sig ] == 1 )
		gim_sig_stop = 1;
	if ( gim_sig_count[ sig ].load() < 1000 )
		gim_sig_count[ sig ].fetch_add( 1 );
	gim_wake_post();
}

static void gim_sig_catch( int sig ) {
	if ( gim_sig_kind[ sig ] == 1 && gim_sig_stop ) {
		/* the program did not stop after the first request: the second one ends it */
		signal( sig , SIG_DFL );
		raise( sig );
		return;
	}
	/* Windows goes back to the default action at every signal: install again */
	signal( sig , gim_sig_catch );
	gim_sig_note( sig );
}

static _gim_flag gim_sig_install( int sig , unsigned char kind ) {
	gim_os_handler old = signal( sig , gim_sig_catch );
	if ( old == SIG_ERR ) {
		gim_error->Set( GIM_ERROR_WARNING , "gim_signal_obj::trap" , "The signal %d cannot be caught" , sig );
		return __GIM_NOT_OK;
	}
	if ( gim_sig_kind[ sig ] == 0 )
		gim_sig_old[ sig ] = old;
	gim_sig_kind[ sig ] = kind;
	return __GIM_OK;
}


gim_signal_obj::gim_signal_obj( void ) {
}


gim_signal_obj::~gim_signal_obj() {
	release();
}


_gim_flag gim_signal_obj::trap_stop( void ) {
	_gim_flag result = __GIM_OK;
	if ( gim_sig_install( SIGINT , 1 ) != __GIM_OK )
		result = __GIM_NOT_OK;
	if ( gim_sig_install( SIGTERM , 1 ) != __GIM_OK )
		result = __GIM_NOT_OK;
#ifdef _WIN32
	if ( gim_sig_install( SIGBREAK , 1 ) != __GIM_OK )
		result = __GIM_NOT_OK;
	gim_console_hook( gim_sig_note );
#else
	if ( gim_sig_install( SIGHUP , 1 ) != __GIM_OK )
		result = __GIM_NOT_OK;
#endif
	return result;
}


_gim_flag gim_signal_obj::trap( int sig , gim_signal_fn fn , void * data ) {
	if ( fn == NULL || sig <= 0 || sig >= GIM_SIGNAL_MAX
		|| sig == SIGSEGV || sig == SIGABRT || sig == SIGFPE || sig == SIGILL ) {
		gim_error->Set( GIM_ERROR_WARNING , "gim_signal_obj::trap" , "Signal %d refused: a crash signal, or no function" , sig );
		return __GIM_NOT_OK;
	}
	{
		std::lock_guard<std::recursive_mutex> guard( gim_global_lock() );
		gim_sig_fn[ sig ] = fn;
		gim_sig_data[ sig ] = data;
	}
	/* a stop signal keeps its meaning and gets the function too */
	return gim_sig_install( sig , gim_sig_kind[ sig ] == 1 ? 1 : 2 );
}


_gim_flag gim_signal_obj::stop_requested( void ) {
	return gim_sig_stop ? __GIM_YES : __GIM_NO;
}


int gim_signal_obj::last( void ) {
	return (int) gim_sig_last;
}


/* The work of dispatch(), also run by the auto dispatch thread. */
static int gim_sig_run( void ) {
	int calls = 0;
	for ( int sig = 1 ; sig < GIM_SIGNAL_MAX ; sig++ ) {
		int n = gim_sig_count[ sig ].exchange( 0 );
		if ( n == 0 )
			continue;
		gim_error->Set( GIM_ERROR_MESSAGE , "gim_signal_obj::dispatch" , "Signal %d received (%s)" , sig , strsignal( sig ) );
		for ( ; n > 0 ; n-- , calls++ ) {
			gim_signal_fn	fn;
			void			* data;
			{	/* the lock is not held while your function runs */
				std::lock_guard<std::recursive_mutex> guard( gim_global_lock() );
				fn = gim_sig_fn[ sig ];
				data = gim_sig_data[ sig ];
			}
			if ( fn == NULL )
				break;
			fn( sig , data );
		}
	}
	return calls;
}


int gim_signal_obj::dispatch( void ) {
	/* one road at a time: a function never runs in two threads together */
	if ( gim_sig_thread != NULL && ! gim_sig_in_thread )
		return 0;
	return gim_sig_run();
}


_gim_flag gim_signal_obj::auto_dispatch( _gim_flag on ) {
	if ( on != __GIM_YES ) {
		if ( gim_sig_thread == NULL )
			return __GIM_OK;
		gim_sig_thread->request_stop();
		gim_wake_post();
		/* called by one of your functions: the thread ends by itself when the function returns, it cannot wait for itself */
		if ( ! gim_sig_in_thread ) {
			delete gim_sig_thread;
			gim_sig_thread = NULL;
		}
		return __GIM_OK;
	}
	if ( gim_sig_thread != NULL ) {
		if ( gim_sig_thread->is_running() == __GIM_YES && ! gim_sig_thread->stop_requested() )
			return __GIM_OK;
		if ( gim_sig_in_thread )
			return __GIM_NOT_OK;
		delete gim_sig_thread;
		gim_sig_thread = NULL;
	}
	if ( gim_conf == NULL || gim_conf->ExistKey( "system" , "sig_auto_dispatch" ) != __GIM_EXIST
		|| gim_conf->GetKeyFLAG( "system" , "sig_auto_dispatch" ) != __GIM_ON ) {
		gim_error->set( GIM_ERROR_WARNING , "gim_signal_obj::auto_dispatch" , "Not allowed: system::sig_auto_dispatch is not ON" , __GIM_NOT_OK );
		return __GIM_NOT_OK;
	}
	if ( ! gim_wake_open() ) {
		gim_error->set( GIM_ERROR_CRITICAL , "gim_signal_obj::auto_dispatch" , "Cannot create the wake up event" , __GIM_NOT_OK );
		return __GIM_NOT_OK;
	}
	gim_sig_thread = new gim_thread_obj;
	if ( gim_sig_thread->start_if_allowed( "gim_signal" , []( gim_thread_obj & me ) {
			gim_sig_in_thread = true;
			while ( ! me.stop_requested() ) {
				gim_sig_run();		/* first, so signals already waiting are not left there */
				if ( ! me.stop_requested() )
					gim_wake_wait();
			}
		} ) != __GIM_OK ) {
		delete gim_sig_thread;
		gim_sig_thread = NULL;
		return __GIM_NOT_OK;
	}
	return __GIM_OK;
}


void gim_signal_obj::finished( void ) {
#ifdef _WIN32
	gim_console_finished();
#endif
}


void gim_signal_obj::clear( void ) {
	for ( int sig = 0 ; sig < GIM_SIGNAL_MAX ; sig++ )
		gim_sig_count[ sig ] = 0;
	gim_sig_stop = 0;
	gim_sig_last = 0;
}


void gim_signal_obj::release( void ) {
	auto_dispatch( __GIM_NO );
	for ( int sig = 1 ; sig < GIM_SIGNAL_MAX ; sig++ ) {
		if ( gim_sig_kind[ sig ] != 0 )
			signal( sig , gim_sig_old[ sig ] );
		gim_sig_kind[ sig ] = 0;
		gim_sig_fn[ sig ] = NULL;
		gim_sig_data[ sig ] = NULL;
	}
#ifdef _WIN32
	gim_console_hook( NULL );
#endif
	clear();
}
