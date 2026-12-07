//
//  gim_platform.h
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

	Gim is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
	GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with Gim.  If not, see <https://www.gnu.org/licenses/>.

#############################################################################*/
//
/*!     \file       gim_platform.h
		\brief      Copyright (C) 2002-2026<BR>
				    Danilo Zannoni (AsYntote) - Corrado Tumiati (SkyMatrix)<BR>
					Released under the terms of the GNU General Public License v3<BR>
					[ https://www.gnu.org/licenses/gpl-3.0.html ]
*/
//
// gim_platform.h
//
// Gim  -  Generic Information Manager static library
// Platform abstraction layer: on POSIX systems it just pulls in the native
// headers, on Windows it provides small replacements for the POSIX calls
// used by the library (mmap, uname, getpwuid, statvfs, getrusage, scandir...)
//
// Released under the terms of the GNU General Public License

#ifndef _GIM_PLATFORM_H
#define _GIM_PLATFORM_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <signal.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>

#ifdef environ
	#undef environ
#endif

#if defined( _WIN32 )

	#define GIM_PLATFORM_WINDOWS	1

	#include <io.h>
	#include <direct.h>
	#include <process.h>
	#include <sys/time.h>

	#ifdef __cplusplus
	extern "C" {
	#endif

	/* ---- file mode helpers -------------------------------------------- */
	#ifndef S_ISDIR
		#define S_ISDIR(m)	(((m) & _S_IFMT) == _S_IFDIR)
	#endif
	#ifndef S_ISREG
		#define S_ISREG(m)	(((m) & _S_IFMT) == _S_IFREG)
	#endif
	#ifndef S_ISCHR
		#define S_ISCHR(m)	(((m) & _S_IFMT) == _S_IFCHR)
	#endif
	#ifndef S_ISBLK
		#define S_ISBLK(m)	(0)
	#endif
	#ifndef S_ISLNK
		#define S_ISLNK(m)	(0)
	#endif

	#define lstat(path,buf)		stat( (path) , (buf) )
	#define mkdir(path,mode)	_mkdir( (path) )
	#define rmdir(path)			_rmdir( (path) )
	#define chmod(path,mode)	_chmod( (path) , (mode) & ( _S_IREAD | _S_IWRITE ) )
	#ifndef O_BINARY
		#define O_BINARY 0x8000
	#endif

	/* ---- identity ------------------------------------------------------ */
	typedef int	uid_t;

	struct utsname {
		char	sysname		[ 65 ];
		char	nodename	[ 65 ];
		char	release		[ 65 ];
		char	version		[ 65 ];
		char	machine		[ 65 ];
	};
	int		uname( struct utsname * u );

	struct passwd {
		char	pw_name		[ 256 ];
		char	pw_dir		[ 512 ];
		char	pw_gecos	[ 256 ];
		int		pw_uid;
	};
	uid_t			getuid( void );
	struct passwd *	getpwuid( uid_t uid );

	/* ---- filesystem info ------------------------------------------------ */
	struct statvfs {
		unsigned long	f_namemax;
		unsigned long long	f_bsize;
		unsigned long long	f_blocks;
		unsigned long long	f_bfree;
		unsigned long long	f_bavail;
	};
	int		statvfs( const char * path , struct statvfs * buf );

	/* ---- resource usage ------------------------------------------------- */
	#define RUSAGE_SELF	0
	struct rusage {
		struct timeval	ru_utime;
		struct timeval	ru_stime;
	};
	int		getrusage( int who , struct rusage * usage );

	/* ---- memory mapped files -------------------------------------------- */
	#define PROT_READ		1
	#define MAP_PRIVATE		2
	#define MAP_FAILED		( (void *) -1 )
	void *	mmap( void * addr , size_t length , int prot , int flags , int fd , long long offset );
	int		munmap( void * addr , size_t length );

	/* ---- directories ---------------------------------------------------- */
	#define DT_UNKNOWN	0
	#define DT_DIR		4
	#define DT_REG		8
	#define DT_BLK		6
	#define DT_CHR		2
	#define DT_FIFO		1
	#define DT_SOCK		12
	#define DT_LNK		10
	struct dirent {
		unsigned char	d_type;
		char			d_name[ 260 ];
	};
	int		scandir( const char * dir , struct dirent *** namelist , int (*filter)( const struct dirent * ) , int (*compar)( const struct dirent ** , const struct dirent ** ) );
	int		alphasort( const struct dirent ** a , const struct dirent ** b );

	/* ---- signals / threads ---------------------------------------------- */
	#ifndef SIGQUIT
		#define SIGQUIT	SIGBREAK
	#endif
	#ifndef SIGKILL
		#define SIGKILL	SIGTERM
	#endif
	char *	strsignal( int sig );

	long	gim_gettid( void );
	int	gim_is_main_thread( void );   /* TRUE on the thread that started the process */
	long	gethostid( void );

	/* ---- misc ------------------------------------------------------------ */
	int		getloadavg( double loadavg[] , int nelem );
	char *	get_current_dir_name( void );

	/* ---- host information (replaces /proc/cpuinfo and /proc/meminfo) ---- */
	int		gim_win_cpu_count( void );
	int		gim_win_cpu_info( int index , char * name , char * vendor , float * mhz , int * family , int * model , int * stepping );
	int		gim_win_mem_info( unsigned long long * total , unsigned long long * avail );
	int		gim_win_cache_kb( void );

	/* ---- other programs (used by gim_process_obj) ----------------------- */
	/* 0 exited (see code), 1 not started, 2 stopped, 3 command line too long, 4 .bat or .cmd */
	int		gim_win_spawn( char * const argv[] , void ( * chunk )( const char * , size_t , void * ) , void * data ,
						   int ( * must_stop )( void * ) , int * code );
	char *	strcasestr( const char * haystack , const char * needle );

	/* ---- getopt (short options, GNU-like argument permutation) ----------- */
	extern char *	gim_optarg;
	extern int		gim_optind , gim_opterr , gim_optopt;
	int				gim_getopt( int argc , char * const argv[] , const char * optstring );
	#define optarg	gim_optarg
	#define optind	gim_optind
	#define opterr	gim_opterr
	#define optopt	gim_optopt
	#define getopt	gim_getopt
	#define	gim_getpid()	( (long) _getpid() )

	#ifdef __cplusplus
	}
	#endif

#else /* ------------------------------------------------------------ POSIX */

	#include <sys/mman.h>
	#include <unistd.h>
	#include <dirent.h>
	#include <pwd.h>
	#include <sys/utsname.h>
	#include <sys/statvfs.h>
	#include <sys/time.h>
	#include <sys/resource.h>
	#include <sys/syscall.h>

	#ifndef O_BINARY
		#define O_BINARY 0
	#endif

	#ifdef SYS_gettid
		#define	gim_gettid()	( (long) syscall( SYS_gettid ) )
	#else
		#define	gim_gettid()	( (long) getpid() )
	#define	gim_is_main_thread()	( gim_gettid() == gim_getpid() )
	#endif
	#define	gim_getpid()	( (long) getpid() )

#endif

#endif /* _GIM_PLATFORM_H */
