//
// gim_signal.h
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

/*!	\file		gim_signal.h
	\version	1.0-0
	\brief		Copyright (C) 2002-2026<BR>
				Danilo Zannoni (AsYntote) - Corrado Tumiati (SkyMatrix)<BR>
				Released under the terms of the GNU General Public License v3<BR>
				[ https://www.gnu.org/licenses/gpl-3.0.html ]
*/ 		

#ifndef _GIM_SIGNAL_H_
#define _GIM_SIGNAL_H_

#include "gim_base_header.h"

	/*!	\fn		void	gim_signal_received( int sig )
		\warning	\n <b>It is not possible to use directly this function.</b>
		\internal
		\brief		This funtion is automatically called by Gim when a signal will be received.
	*/
	void	gim_signal_received( int sig );

	/*!	\fn		void	gim_signal_handler( void )
		\warning	\n <b>It is not possible to use directly this function.</b>
		\internal
		\brief		This funtion is automatically called by Gim at the constructor. It set the default action when a signal will be received
					
	*/
	void	gim_signal_handler( void );

	/*!	\fn		void	gim_forever( void )
		\brief	If you call this function Gim will enter in a forever loop. You can only type ctrl-c to exit. 
				It is useful to test the signal handler.
	*/
	void	gim_forever( void );

	/*!	\fn		void	gim_fatal_test( void )
		\brief	If you call this function Gim generates a \a FATAL occurrence. It is useful to test the \a FATAL error
	*/
	void	gim_fatal_test( void );

	/*! Function called by gim_signal_obj::dispatch() for a signal. */
	typedef void ( * gim_signal_fn )( int sig , void * data );

	/*! Signals are numbered below this value. */
	#define GIM_SIGNAL_MAX	64

	/*!	@class	gim_signal_obj
		@brief	Orderly handling of the signals. Object: gim->signals.

		The signal handler does only one thing: it raises a flag. Nothing else runs inside the signal.
		- trap_stop(): Ctrl+C, termination (and Ctrl+Break on Windows, SIGHUP elsewhere) become a request to stop: the program
		  looks at stop_requested() and closes in order. A second signal of the same kind ends the program, so a program
		  that does not answer can still be stopped. On Windows also the close of the console, the logoff and the shutdown
		  set the request: call finished() when the cleanup is done (the system waits a few seconds, then ends the process).
		- trap(): your function for a signal. It is called by dispatch(), from the thread that calls it, not from the signal.
		The crashes (SIGSEGV, SIGABRT, SIGFPE, SIGILL) cannot be deferred: trap() refuses them, they stay with Gim's
		default (gim.conf, system::sig_trap).

		@warning	The signals are of the process: use one object, gim->signals.
		@warning	release() (also called by the destructor) puts back the handlers found before.
	*/
	class gim_signal_obj {
		public:
			gim_signal_obj( void );
			~gim_signal_obj();
			/*! Turns the termination signals into a stop request. @return __GIM_OK or __GIM_NOT_OK */
			_gim_flag	trap_stop( void );
			/*! Registers @a fn for @a sig. @return __GIM_NOT_OK for a crash signal, a NULL function or a signal that cannot be caught */
			_gim_flag	trap( int sig , gim_signal_fn fn , void * data = NULL );
			/*! @return __GIM_YES after a stop signal */
			_gim_flag	stop_requested( void );
			/*! @return the last signal received, 0 if none */
			int			last( void );
			/*! Calls the registered functions of the signals received since the previous call (one call per signal received).
				@return how many calls were made */
			int			dispatch( void );
			/*!	With __GIM_YES a thread of Gim sleeps until a signal arrives and then calls the registered functions at once:
				no dispatch() needed (while it runs, dispatch() does nothing). With __GIM_NO the thread is stopped.
				Allowed only if gim.conf has system::sig_auto_dispatch = ON (default OFF) and thread::gim_signal is not NO:
				the configuration gives the permission, only the code starts it.
				@warning	The functions then run in another thread: protect the shared data. Do not use it if they touch a GUI.
				@return		__GIM_OK, or __GIM_NOT_OK if not allowed */
			_gim_flag	auto_dispatch( _gim_flag on );	// started only by code: gim.conf (sig_auto_dispatch = ON) allows it, never starts it
			/*! Tells that the cleanup after a stop request is done (needed only for the close of a Windows console). */
			void		finished( void );
			/*! Forgets the signals received and the stop request. */
			void		clear( void );
			/*! Puts back the handlers that were installed before this object. */
			void		release( void );
	};

#endif // _GIM_SIGNAL_H_
