//
//  gim_process.cc
//
//  Gim - Generic Information Manager
//
//  [http://www.gkript.org]
//
/*#############################################################################

	Copyright (C) 2002-2026
	Danilo Zannoni (AsYntote) - Corrado Tumiati (SkyMatrix)

	This file is part of Gim library.

	Gim is free software; you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation; either version 3 of the License, or
	(at your option) any later version.

#############################################################################*/
//
//  See gim_process.h. Gim classes: gim_string_obj (the line being read), gim_error_obj, gim_signal_obj.
//  System calls, on purpose: Gim had no class to start a program. The Windows ones are in gim_platform_win32.cc
//  (windows.h cannot be included together with gim.h).
//

#include "../include/gim.h"

#if ! defined( _WIN32 )
	#include <spawn.h>
	#include <poll.h>
	#include <unistd.h>
	#include <sys/wait.h>
	#include <errno.h>
#endif

#define GIM_PROCESS_LINE	65536		/* a longer line is given in pieces */

struct gim_process_reader {
	gim_process_line_fn	fn;
	void *				data;
	gim_string_obj		line;
};

static void gim_process_flush( gim_process_reader & r ) {
	_gim_Uint32 n = r.line.length();
	if ( n > 0 && r.line.c_str()[ n - 1 ] == '\r' )
		r.line.erase( n - 1 , 1 );
	if ( r.fn != NULL )
		r.fn( r.line.c_str() , r.data );
	r.line.clean();
}

/* splits what arrives in lines */
static void gim_process_chunk( const char * bytes , size_t n , void * data ) {
	gim_process_reader & r = *(gim_process_reader *) data;
	char piece[ 1025 ];
	size_t k = 0;
	for ( size_t i = 0 ; i < n ; i++ ) {
		if ( bytes[ i ] != '\n' && bytes[ i ] != '\0' )
			piece[ k++ ] = bytes[ i ];
		if ( k == sizeof( piece ) - 1 || bytes[ i ] == '\n' || i + 1 == n ) {
			piece[ k ] = '\0';
			r.line.cat( piece );
			k = 0;
		}
		if ( bytes[ i ] == '\n' || r.line.length() >= GIM_PROCESS_LINE )
			gim_process_flush( r );
	}
}

static int gim_process_must_stop( void * ) {
	return internal_gim != NULL && internal_gim->signals->stop_requested() == __GIM_YES;
}

#if ! defined( _WIN32 )
extern char ** environ;

/* 0 exited, 1 not started, 2 stopped */
static int gim_posix_spawn( char * const argv[] , gim_process_reader & r , int * code ) {
	int fd[ 2 ];
	if ( pipe( fd ) != 0 )
		return 1;
	posix_spawn_file_actions_t actions;
	posix_spawnattr_t attr;
	posix_spawn_file_actions_init( &actions );
	posix_spawn_file_actions_addopen( &actions , 0 , "/dev/null" , O_RDONLY , 0 );
	posix_spawn_file_actions_adddup2( &actions , fd[ 1 ] , 1 );
	posix_spawn_file_actions_adddup2( &actions , fd[ 1 ] , 2 );
	posix_spawn_file_actions_addclose( &actions , fd[ 0 ] );
	posix_spawn_file_actions_addclose( &actions , fd[ 1 ] );
	posix_spawnattr_init( &attr );
	posix_spawnattr_setflags( &attr , POSIX_SPAWN_SETPGROUP );		/* a group: its children are killed with it */
	pid_t pid = 0;
	int failed = posix_spawnp( &pid , argv[ 0 ] , &actions , &attr , argv , environ );
	posix_spawn_file_actions_destroy( &actions );
	posix_spawnattr_destroy( &attr );
	close( fd[ 1 ] );
	if ( failed != 0 ) {
		close( fd[ 0 ] );
		return 1;
	}
	int status = 0 , result = 0;
	bool ended = false;
	for ( ;; ) {
		if ( gim_process_must_stop( NULL ) ) {
			kill( -pid , SIGKILL );
			result = 2;
			break;
		}
		struct pollfd p = { fd[ 0 ] , POLLIN , 0 };
		if ( poll( &p , 1 , ended ? 0 : 20 ) > 0 ) {
			char buffer[ 4096 ];
			ssize_t n = read( fd[ 0 ] , buffer , sizeof( buffer ) );
			if ( n > 0 ) {
				gim_process_chunk( buffer , (size_t) n , &r );
				continue;
			}
			if ( n == 0 )
				break;
		}
		if ( ended )
			break;
		ended = waitpid( pid , &status , WNOHANG ) == pid;
	}
	close( fd[ 0 ] );
	if ( ! ended )
		while ( waitpid( pid , &status , 0 ) < 0 && errno == EINTR )
			;
	*code = WIFEXITED( status ) ? WEXITSTATUS( status ) : 128 + WTERMSIG( status );
	return result;
}
#endif


gim_process_result gim_process_obj::run( char * const argv[] , gim_process_line_fn fn , void * data , int & code ) {
	code = -1;
	if ( argv == NULL || argv[ 0 ] == NULL || argv[ 0 ][ 0 ] == '\0' ) {
		gim_error->Set( GIM_ERROR_CRITICAL , "gim_process_obj::run" , "no program to run" );
		return GIM_PROCESS_NOT_STARTED;
	}
	gim_process_reader r;
	r.fn = fn;
	r.data = data;
	int exit_code = -1;
#if defined( _WIN32 )
	int result = gim_win_spawn( argv , gim_process_chunk , &r , gim_process_must_stop , &exit_code );
#else
	int result = gim_posix_spawn( argv , r , &exit_code );
#endif
	if ( result == 0 || result == 2 )
		if ( r.line.empty() != __GIM_YES )
			gim_process_flush( r );			/* the last line had no end */
	if ( result == 2 )
		return GIM_PROCESS_STOPPED;
	if ( result != 0 ) {
		gim_error->Set( GIM_ERROR_CRITICAL , "gim_process_obj::run" , "cannot start \"%.200s\"%s" , argv[ 0 ] ,
			result == 3 ? ": the command line is too long" : result == 4 ? ": .bat and .cmd files are not run" : "" );
		return GIM_PROCESS_NOT_STARTED;
	}
	code = exit_code;
	return GIM_PROCESS_EXITED;
}
