//
// gim.h
//
// Gim  -  Generic Information Manager static library
// Version 2.5-x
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

/*!	\file		gim.h
	\version	2.5-x
	\brief		Main header of the Gim library: it includes all the modules and defines the
				gim_obj base object, the GKFP and GKDP file classes.
				Copyright (C) 2002-2026<BR>
				Danilo Zannoni (AsYntote) - Corrado Tumiati (SkyMatrix)<BR>
				Released under the terms of the GNU General Public License v3<BR>
				[ http://gkript.org/gk_gpl_v2.php ]
*/

#ifndef	__cplusplus
	#error	"Gim nedd a C++ compiler. G++ GNU c++ compiler should be better"
#endif

#ifndef _GIM_H
#define _GIM_H

	/*! Architecture of the target. */
	#define ARCHITECTURE		X86

	#include <stdio.h>

	#include "gim_doxygen.h"
//	#include "gim_version.h"
	#include "gim_define.h"
	#include "gim_custom_type.h"
	#include "gim_log.h"
	#include "gim_memory.h"
	#include "gim_time.h"
	#include "gim_error.h"
	#include "gim_kvalue.h"
	#include "gim_environment.h"
	#include "gim_identity.h"
	#include "gim_interface.h"
	#include "gim_signal.h"
	#include "gim_string.h"
	#include "gim_list.h"
	#include "gim_getopt.h"
	#include "gim_ascii_buffer.h"

	#include "gim_picgim.h"
	#include "gim_picgim_GKH32.h"

	#include "gim_file.h"
	#include "gim_expr.h"
	#include "gim_process.h"
	#include "gim_gks.h"
	#include "gim_mersennetwister.h"
	#include "gim_private_key.h"
	#include "gim_checksum.h"

	#include "gim_gkp_utils.h"
	#include "gim_gkp_header.h"
	#include "gim_gkp_file_list.h"
	#include "gim_gkp_file_data.h"
	#include "gim_gkp_password.h"
	#include "gim_gkp_cryptography.h"
	#include "gim_html.h"
	#include "gim_gkl.h"
	#include "gim_cnc.h"
 	#include "gim_db.h"
	#include "gim_directory.h"

	#include "gim_gkp_header.h"
	#include "gim_gkp_file_list.h"
	#include "gim_gkp_file_data.h"

	/*! \class 		gim_obj
		\brief		Generic Information Manager Documentation base object
		\author		Danilo Zannoni
		\author		Corrado Tumiati
		\version	2.0-0
		\date		2003-2008
	*/
	class gim_obj {
		public:

			/*! \fn		virtual void down ( _gim_flag code )
				\brief	This method say to Gim to unload every allocated memory and classes before to delete.
				\param	code	The exit code.
			*/
	virtual void 					down				( _gim_flag code );

			/*! \fn		void stop_operation ( void )
				\brief	This method say to Gim to stop the current operation if possible.
			*/
			void					stop_operation		( void );

			/*! \fn		_gim_th_state get_state ( void )
				\brief	This method say to Gim to stop the current operation if possible.
				\return The current Gim state. The state are defined in the \a GimThState enumerator.
			*/
			_gim_th_state			get_state			( void );

			/*! \fn		void set_state ( _gim_th_state state )
				\brief	With this method you can say to Gim to the new state.
				\param	state	The new Gim state. The state are defined in the \a GimThState enumerator.
			*/
			void					set_state			( _gim_th_state state );

			/*!
				\brief	Useful to report an error divided in 5 levels of priority\n\n
						See the methods of gim_error_obj.
			*/
			gim_error_obj			* error;

			/*!
				\brief	Using this class, insted the standard malloc end free, you are sure to hold trace of all the operations
						in memory and being able to verify if exist any problems.\n\n
						See the methods of gim_memory_obj.
			*/
			gim_memory_obj			* memory;

			/*!
				\brief	With this class you can manage the configuration file of Gim [~/.gim/gim.conf].\n\n
						See the methods of gim_prsr_obj.
			*/
			gim_prsr_obj			* conf;

			/*!
				\brief	With this class you can manage the compatibility file of Gim [~/.gim/compatibility.conf].\n\n
						See the methods of gim_prsr_obj.
			*/
			gim_prsr_obj			* compatibility;

			/*!
				\brief	With this class you can manage the alias file of Gim [~/.gim/alias.conf].\n\n
						See the methods of gim_prsr_obj.
			*/
			gim_prsr_obj			* alias;

			/*!
				\brief	With this class you can manage the environment file of Gim.\n\n
						See the methods of gim_prsr_obj.
			*/
			gim_prsr_obj			* environ;

			/*!
				\brief	Gim knows who you are :) and with this class you can use this informations.\n\n
						See the methods of gim_identity_obj.
			*/
			gim_identity_obj		* identity;

			/*!
				\brief	Orderly handling of the signals: stop requests and your functions. See gim_signal_obj.
			*/
			gim_signal_obj			* signals;

			/*!
				\brief	Interface of the application: window and console facilities.
			*/
			gim_interface_obj		* interface;

			/*!
				\brief	In this struct you can find the path for your programs and to get the path of the other public keys .\n\n
						See the methods of gim_home_obj.
			*/
			gim_home_obj			* home;

			/*!
				\brief	To use this class, instead the standard open/close or fopen/fclose, is useful to hold trace
						of operation on the files or knowing if problems exist.\n\n
						See the methods of gim_file_manager_obj.
			*/
			gim_file_manager_obj	* file_manager;

			/*!
				\brief	With this class you can manage your key\n\n
						See the methods of gim_private_key_obj.
			*/
			gim_private_key_obj		* key;

			/*!
				\brief	To make digest of any objects [files or generic buffers] with 4 different algorithms\n\n
						See the methods of gim_file_manager_obj.
			*/
			gim_checksum_obj		* checksum;

			/*!
				\brief	With this class you can crypt and decrypt a GKDP file.\n\n
						See the methods of gim_cryptography_obj.
			*/
			gim_cryptography_obj	* crypt;

			/*!
				\brief	With this class you can compress any kind of data.\n\n
						See the methods of gim_compression_obj.
			*/
/*			gim_compression_obj		* compression;
*/
		private:
	friend	class	gim_home_obj;
	friend	class	gim_error_obj;

	friend	void	abort( int sig );

			/*! \brief	Initializes the Gim environment (called by the constructor). */
			void 	gim_init( void );
			/*! \brief	Releases the Gim environment (called by the destructor). */
			void 	gim_release( void );
			/*! \brief	Tests the Mersenne Twister random generator. */
			void 	mt_test( void );
			/*! \brief	Checks the results of mt_test(). */
			void 	mt_test_check( void );

			/*! \brief	Configuration data of the environment. */
			gim_conf_data	* environment;

			/*! \brief	Debug flag. */
			_gim_flag		debug;
			/*! \brief	Current state of Gim (see GimThState). */
			_gim_th_state	gim_state;

		public:
			/*!
				gim_obj constructor
			*/
			inline gim_obj() {
				gim_interface = NULL;
				gim_init();
			};

			/*!
				gim_obj destructor
			*/
			inline virtual ~gim_obj() {
				gim_release();
			};
	};

	/*! Alias of gim_obj. */
	typedef class gim_obj	gim_base_obj;

	/*! The global Gim object of the application. */
	extern gim_obj	* internal_gim;

	/*!	\enum	gim_gkp_mode
		\brief	This enum contain the two possible mode to treat data in Gpk
	*/
	enum gim_gkp_mode {
		__GIM_FOG = 1,	/*!<	Use this mode to crypt all data stored in a Gkp file	*/
		__GIM_SUN,		/*!<	Use this mode to store the uncrypted data in a Gkp file	*/
	};

	/*!	\struct		gim_gkdp_data_struct
		\warning	\n <b>It is not possible to use directly this struct.</b>
		\internal
		\brief		This struct is uesd as defined type ::_gim_gkdp.
					It is used to take a file from a GKDP file. It will be used as inner file descriptor.
	*/
	struct gim_gkdp_data_struct {
		char		name[256];	/*!<	The name of the file taken from a GKDP	*/
		_gim_buffer	data;		/*!<	The buffer contain the data file	*/
		_gim_Uint32	size;		/*!<	The size of the bufer	*/
	};

	/*! Progress hook of gkfp: called before each regular file is packed (done counts from 1). NULL = no hook. */
	typedef void (*gim_gkfp_progress_fn)( int done , int total , const char * name );
	extern gim_gkfp_progress_fn gim_gkfp_progress;

/*! Worker progress hook of gkfp: called with the state of each worker (see write_fog_batches). worker = index of the thread
	    (0 .. gkfp_write_threads() - 1); bytes_done / bytes_total = progress of the current file (long long: files can be over 2 GB);
	    name = the file (empty when the worker is free); step = "Reading", "Hashing", "Crypting" or "Flushing". It can be called from
	    several threads at once: it must be thread-safe and quick. */
typedef void (*gim_gkfp_worker_progress_fn)( int worker , long long bytes_done , long long bytes_total , const char * name , const char * step );

	/*! \class 		gim_gkfp_obj
		\brief		Generic Information Manager Documentation gkfp object\n\n
					<b>GKP</b> - GKript Package\n
					With this class you can create, open and use <b>only GKFP file</b> and
					you are not able to manage GKDP files\n
					<b>GKDP</b> - GKript Data Packaged\n
					<b>GKFP</b> - GKript File Packaged\n
		\author		Danilo Zannoni  -  asyntote@gkript.org
		\author		Corrado Tumiati - skymatrix@gkript.org
		\version	2.0-0
		\date		2003-2008
	*/
	class gim_gkfp_obj {
		public:
			/*! \brief	Sets the name and the version of the program that creates the GKFP.
				\param	prg_name	The name of the program
				\param	major		Major version
				\param	minor		Minor version
				\param	subminor	Subminor version
			*/
			void		Set_prg		( const char * prg_name , _gim_Uint8 major , _gim_Uint8 minor , _gim_Uint8 subminor );
			/*! \brief	Creates a new GKFP file.
				\param	filename	The name of the new GKFP file
				\param	recursion	__GIM_YES to add the sub directories too
				\param	crypt		__GIM_YES to crypt the data
				\param	compress	__GIM_YES to compress the data
				\param	hash		__GIM_YES to store a hash of each file
			*/
			void		New			( const char * filename , _gim_flag recursion , _gim_flag crypt , _gim_flag compress , _gim_flag hash );
			/*! \brief	Adds a path to the file list.
				\param	path_in	The path to add
				\return	The number of files added
			*/
			_gim_Ulong	New_path	( const char * path_in );
			/*! \brief	Sets the root path of the file list.
				\param	path_in	The root path
			*/
			void		New_root	( const char * path_in );
			/*! \brief	Writes the GKFP file on disk.
				\return	__GIM_OK on success
			*/
			_gim_flag	Write		( void );
			/*! \brief	Opens an existing GKFP file.
				\param	filename	The GKFP file to open
				\return	The mapping of the file, or NULL on error
			*/
			_gim_map	Open		( const char * filename );
			/*! \brief	Extracts the files of a GKFP file.
				\param	filename	The GKFP file to extract
			*/
			void 		Extract		( const char * filename );

			/*! \fn		void		set_password( char * passwd )
				\brief	With this method you can set a password in a \a GKDP file.
				\param	passwd		The \a password to set
			*/
			void		set_password( const char * passwd );

			/*! \fn	void write( _gim_handler * out , _gim_gkp_flist * startlist )
				\brief	Use this to write the content of the files present in the file list into a new gkp file
				\param	out			The pointer to the \a ::_gim_handler of the file you want to write
				\param	startlist	The pointer to the start of the file list
				\return	__GIM_OK on success
			*/
			_gim_flag	write_data( _gim_handler * out , _gim_gkp_flist * startlist );
			/*!	Writes the encrypted (FOG) chunks in batches: the files of a batch are read and encrypted in parallel, the
				package is written in file order, so the output is the same as with one thread.
				\param	threads	how many files are encrypted at the same time (1 = sequential)
			*/
			_gim_flag	write_fog_batches( _gim_handler * out , _gim_gkp_flist * startlist , int threads );

			/*! Sets the worker progress hook of this object (NULL = none, the default). It is per object, not global. */
			void		set_worker_progress( gim_gkfp_worker_progress_fn fn );

			private:
			/*! Worker progress hook of this object (NULL = none). */
			gim_gkfp_worker_progress_fn	worker_progress = NULL;

			public:

			/*! \fn	void read( _gim_map map , _gim_gkp_flist * startlist )
				\brief	Use this to read the content of the files present in the file list into an existing gkp file
				\param	map		The \a ::_gim_map of the file you want to read previously opened in file mapping.
				\param	startlist	The pointer to the start of the file list
				\return	__GIM_OK on success
			*/
			_gim_flag	read_data( _gim_map map , _gim_gkp_flist * startlist );

			/*! \brief	Extracts the files of the file list on disk.
				\param	startlist	The pointer to the start of the file list
				\return	__GIM_OK on success
			*/
			_gim_flag	extract_data( _gim_gkp_flist * startlist );

			/*! \fn		void clear( void )
				\brief	Use this method to clear the file list
			*/
			void				lclear( void );

			/*! \fn		void write( _gim_handler * out )
				\brief	Use this method to write the file list into the Gkp file
				\param	out		Apointer to the \a ::_gim_handler of the new Gkp file
			*/
			void				lwrite( _gim_handler * out );

			/*! \fn		_gim_Uint32 make( char * dir_name , _gim_flag recursive , _gim_flag hashing )
				\brief	With this method you can create automatically the file list for a new Gkp file
				\param	dir_name	The name of the directory contain the file to put into a Gkp file
				\param	level		The recursion level
				\return The number of files stored into the file list
			*/
			_gim_Uint32			lmake( const char * dir_name , _gim_Uint16 level );

			/*! \fn		_gim_map read( _gim_map map )
				\brief	With this method you can create automatically the file list for a new Gkp file
				\param	map		The \a ::_gim_map of the file you want to read previously opened in file mapping.
				\return The _gim_map updated
			*/
			_gim_map			lread( _gim_map map );

			/*! \fn		_gim_gkp_flist * get( void )
				\brief	This method is useful to get the first member of the file list.
						With this member you can brows the list.
				\return A pointer to the first member of list or \n NULL in case of error
				\see	next( _gim_gkp_flist * tmplist )
			*/
			_gim_gkp_flist *	lget( void );

			/*! \fn		_gim_gkp_flist * next( _gim_gkp_flist * tmplist )
				\brief	This method is useful to get the next member of the file list if exist.
						With this member you can brows the list.
				\param	A pointer to a member of the file list.
				\return A pointer to the next member of list or \n NULL in case of end of list
				\see	get( void )
			*/
			_gim_gkp_flist *	lnext( _gim_gkp_flist * tmplist );

			/*! \brief	Cryptography object of the file. */
			gim_cryptography_obj	* crypt;

			/*! \brief	Header of the GKFP file. */
			gim_file_header_struct	header;
			/*! \brief	Verification data of the GKFP file. */
			gim_file_header_verify	verify;

		private:
	friend	class gim_gkfp_header_obj;
	friend	class gim_gkfp_file_list_obj;
	friend	class gim_gkfp_file_data_obj;

			/*! \brief	Name of the GKFP file. */
			char				file_name[256];
			/*! \brief	Handler of the GKFP file. */
			_gim_handler *		hand;

			/*! \brief	Initializes the file list. */
			void 				linit( void );
			/*! \brief	Releases the file list. */
			void 				lrelease( void );
			/*! \brief	Adds an item to the file list.
				\return	The new item
			*/
			_gim_gkp_flist *	ladd( void );
			/*! \brief	Destroys the file list. */
			void				ldestroy( void );

			/*! \brief	Root path before the change. */
			char				old_root[2048];
			/*! \brief	Root path after the change. */
			char				new_root[2048];

			/*! \brief	First item of the file list. */
			_gim_gkp_flist *	startlist;
			/*! \brief	Current item of the file list. */
			_gim_gkp_flist *	currentlist;
			/*! \brief	Last item of the file list. */
			_gim_gkp_flist *	endlist;

			/*! \brief	Reads the header of the GKFP file.
				\param	map	The mapping of the file
				\return	The header read
			*/
			char *				hread	( _gim_map map );
			/*! \brief	Writes the header of the GKFP file.
				\param	out	The handler of the output file
				\return	__GIM_OK on success
			*/
			_gim_flag			hwrite	( _gim_handler * out );

			/*! \brief	Name of the program that created the file. */
			char				prog[32];

		public:

			/*! gim_gkfp_obj constructor */
			inline gim_gkfp_obj() {
				__GIM_CLEAR( file_name , 256  , char );
				__GIM_CLEAR( &header  , 1   , gim_file_header_struct );
				header.gim_major = GIM_MAJOR;
				header.gim_minor = GIM_MINOR;
				header.gim_subminor = (_gim_Uint16)GIM_SUBMINOR;
				hand			= NULL;
				memset( old_root , 0 , sizeof( old_root ) );
				memset( new_root , 0 , sizeof( new_root ) );
				linit();
				crypt 			= new gim_cryptography_obj;
			};

			/*! gim_gkfp_obj destructor */
			inline ~gim_gkfp_obj() {
				delete	crypt;
				lrelease();
			};
	};

	/*! \class 		gim_gkdp_obj
		\brief		Generic Information Manager Documentation gkfp object\n\n
					<b>GKP</b> - GKript Package\n
					With this class you can create, open and use <b>only GKDP file</b> and
					you are not able to manage GKFP files\n
					<b>GKDP</b> - GKript Data Packaged\n
					<b>GKFP</b> - GKript File Packaged\n
					A package is opened with open() from a file, or with open_buffer() from a buffer already in memory
					(read only, for a package inside a program). The buffer must stay valid until close().\n

		<b>Change an item: update()</b>\n
		update() replaces the data of one item of a package file, or adds the item when it is missing. The package is
		written again to a temporary file that then takes the place of the original, so a failure leaves the original
		untouched. An encrypted package needs set_password() first.
		\code
		gim_gkdp_obj pkg;
		pkg.update( "data.gkp" , "config.txt" , text , text_size );
		\endcode

		<b>A package inside the executable: attach(), open_attached(), detach()</b>\n
		attach() appends a package to an executable, followed by a trailer of 24 bytes (\c "GKDPTAIL", the size of the
		package, a version). The program then opens its own package with open_attached(), read only, giving the path of its
		executable (GetModuleFileName() on Windows, \c /proc/self/exe on Linux). detach() gives the executable back its own
		bytes and can save the package to a file.
		\code
		gim_gkdp_obj::attach( "prog.exe" , "data.gkp" );      // once, after the build

		gim_gkdp_obj pkg;                                     // in prog.exe, at run time
		pkg.open_attached( my_executable_path );
		_gim_gkdp * item = pkg.take( "config.txt" );
		pkg.leave( item );
		pkg.close();
		\endcode
		\warning	<b>Attaching a package invalidates the digital signature of the executable</b> (Authenticode on Windows,
					codesign on macOS). Sign the program after attaching, never before.
		\note		An attached package cannot be changed in place. To change it: detach() it to a file, update() the file,
					attach() it again. A running program cannot change its own executable on Windows (the file is locked):
					it must be done by another program, for example by the installer or by gkmake after the build.

		\author		Danilo Zannoni  -  asyntote@gkript.org
		\version	2.0-0
		\date		2003-2008	*/
	class gim_gkdp_obj {
		public:

			/*! \fn		void		set_password( char * passwd )
				\brief	With this method you can set a password in a \a GKDP file.
				\param	passwd		The \a password to set
			*/
			void		set_password( const char * passwd );

			/*! \fn		void gkp_set_prg( char * prg_name , _gim_Uint8 major , _gim_Uint8 minor , _gim_Uint8 subminor )
				\brief	With this method you can insert in a \a GKDP the application name and version.
				\param	prg_name	The application name that create a new \a GKDP
				\param	major		The \a major number of the application version
				\param	minor		The \a minor number of the application version
				\param	subminor	The \a subminor number of the application version
			*/
			void		set_prg( const char * prg_name , _gim_Uint8 major , _gim_Uint8 minor , _gim_Uint8 subminor );

			/*! \fn		void gkdp_new( char * filename , _gim_flag crypt )
				\brief	With this method you can insert in a \a GKDP the application name and version.
				\param	filename	The file name of the new \a GKDP you want to create.
				\param	crypt		The \a major number of the application version. \n
									\a crypt must be : \n
									\a __GIM_FOG	to enable the crypting \n
									\a __GIM_SUN	to leave the data in broad daylight
			*/
			void		New( const char * filename , _gim_flag crypt );

			/*! \fn		void		gkdp_new_path( char * path_in )
				\brief	With this method you can insert a path in the \a GKDP.
				\param	path_in		The path name that you want to put in a new \a GKDP.
			*/
			void		new_path( const char * path_in );

			/*! \fn		void 		gkdp_write( void )
				\brief	With this method you can write the new \a GKDP.
			*/
			void 		write( void );

			/*! \fn		void 		gkdp_open( char * filename )
				\brief	Use this method to open an existent \a GKDP.
				\param	filename	The file name of the \a GKDP you want to open.
			*/
			void 		open( const char * filename );

			/*! \fn		void open_buffer( const void * buffer )
				\brief	Opens a \a GKDP that is already in memory (read only). The buffer is not copied and not freed:
						it must stay valid until close(), because the items taken from it point into it.
				\param	buffer	The first byte of the \a GKDP package, as it is in the file.
			*/
			void		open_buffer( const void * buffer );

			/*! \fn		void 		gkdp_close( void )
				\brief	With this method you can close an opened \a GKDP.
			*/
			void 		close( void );

			/*! \fn		_gim_gkdp *	gkdp_take( char * name )
				\brief	With this method you can \a take an item (file) inside a \a GKDP.
				\param	name	The \a item name you want to take from the \a GKDP file.
				\return	A \a _gim_gkdp obj or \a NULL if fail.
			*/
			_gim_gkdp *	take( const char * name );

			/*! \fn		void		gkdp_leave( _gim_gkdp * gkdp )
				\brief	With this method you can \a leave an item (file) taken earlier.
				\param	gkdp	The \a _gim_gkdp obj you want to leave.
			*/
			void		leave( _gim_gkdp * gkdp );

			/*! \fn		_gim_flag	tmp_extract( _gim_gkdp * to_extract , char * path )
				\brief	With this method you can \a extract an item (file) physically on the disk at the specified \a path.
				\param	to_extract	The \a _gim_gkdp obj you want to extract.
				\param	path		The \a path where you want to extract the \a item.
				\return	\a __GIM_OK on success or \a __GIM_NOT_OK if fail.
			*/
			_gim_flag	tmp_extract( _gim_gkdp * to_extract , const char * path );

			/*! \brief	Updates one item of a \a GKDP file: its data are replaced, or the item is added when the package
						does not have it. The other items, the program name and version and the crypt mode are kept.
				\details The package is rebuilt: it is read, written again to \a gkdp_file \c ".tmp", and the new file takes
						the place of the old one (gim_file_manager_obj::move()). If something fails before the move, the
						original file is not touched.
				\warning	For an encrypted package (\a __GIM_FOG) call set_password() first, with the password of the package:
						a wrong password cannot be detected, and the items would be written again with the wrong data.
				\warning	The object must be closed (no package open). After the call it is closed again.
				\note	update() works on a package file. A package attached to an executable must be detached first (detach()),
						then updated, then attached again (attach()).
				\param	gkdp_file	The \a GKDP file to update
				\param	name		The name of the item (at most 255 characters)
				\param	data		The new content of the item (copied: the caller keeps it)
				\param	size		The size of \a data, in bytes
				\return	\a __GIM_OK on success, \a __GIM_NOT_OK if not (the reason is logged)
			*/
			_gim_flag	update( const char * gkdp_file , const char * name , const void * data , int size );

			/*! \brief	Attaches a \a GKDP file to the end of an executable, so the program carries its data with itself.
				\details The bytes of the package are appended to \a exe_file, followed by a trailer of 24 bytes: the text
						\c "GKDPTAIL", the size of the package (64 bits) and a version (32 bits) and 4 reserved bytes, all
						little-endian. The program reads the package with open_attached().
				\warning	<b>The digital signature of the executable is lost.</b> A signed program (Authenticode on Windows,
						codesign on macOS) is no longer valid after the attach: sign it again after attaching, or do not attach
						to a signed program.
				\warning	An executable that has a package already is refused: detach() it first. Only \a GKDP packages are
						accepted (not GKFP).
				\note	An attached package is read only. To change its content: detach() it to a file, change the file
						with update(), and attach() it again.
				\param	exe_file	The executable
				\param	gkdp_file	The \a GKDP file to attach
				\return	\a __GIM_OK on success, \a __GIM_NOT_OK if not (the reason is logged)
			*/
			static _gim_flag	attach( const char * exe_file , const char * gkdp_file );

			/*! \brief	Detaches the \a GKDP package from an executable: the executable goes back to its own bytes.
				\details The executable is written again without the package to \a exe_file \c ".tmp", then the new file takes
						its place. The signature lost by attach() does not come back: sign the program again if needed.
				\warning	A running program cannot detach its own package on Windows: the executable is locked.
						Do it from another program.
				\param	exe_file	The executable
				\param	gkdp_out	Where to save the package that is detached, or \a NULL to drop it
				\return	\a __GIM_OK on success, \a __GIM_NOT_OK if not, or if the executable has no package
			*/
			static _gim_flag	detach( const char * exe_file , const char * gkdp_out );

			/*! \brief	Opens (read only) the \a GKDP package attached to an executable, as open_buffer() does. A program
						usually opens its own executable: its path comes from the system (GetModuleFileName() on Windows,
						\c /proc/self/exe on Linux), \c argv[0] is not reliable.
				\details The package is copied into memory, owned by this object and freed by close().
				\param	exe_file	The executable
				\return	\a __GIM_OK when the package is open, \a __GIM_NOT_OK if the file has no package or it is damaged
			*/
			_gim_flag	open_attached( const char * exe_file );

		private:

			/*! \brief	Copy of an attached package (open_attached()), freed by close(). NULL otherwise. */
			_gim_buffer	attached;

			/*! \brief	Reads the header of the GKDP file.
				\param	map	The mapping of the file
				\return	The header read
			*/
			char *		hread( _gim_map map );
			/*! \brief	Writes the header of the GKDP file.
				\param	out	The handler of the output file
				\return	__GIM_OK on success
			*/
			_gim_flag	hwrite( _gim_handler * out );

			/*! \brief	Name of the program that created the file. */
			char		prog[32];


			/*! \fn		void set_manual( void )
				\brief	Use this method in order to inform Gim that the file list will be created manually
			*/
			void				set_manual( void );

			/*! \fn		void add( char * name , _gim_buffer data , int size )
				\brief	Use this method to add manually a file into the file list
				\param	name	The name of the file you want to add
				\param	data	A buffer contain the the data of file you want to add
				\param	size	The size of the buffer
			*/
			void				add( const char * name , _gim_buffer data , int size );

			/*! \fn		void clear( void )
				\brief	Use this method to clear the file list
			*/
			void				clear( void );

			/*! \fn		void lwrite( _gim_handler * out )
				\brief	Use this method to write the file list into the Gkp file
				\param	out	A pointer to the \a ::_gim_handler of the new Gkp file
			*/
			void				lwrite( _gim_handler * out );

			/*! \fn		_gim_Uint32 make_gkdp( char * dir_name )
				\brief	With this method you can create automatically the file list for a new Gkp file
				\param	dir_name	The name of the directory contain the file to put into a Gkp file
				\return The number of files stored into the file list
			*/
			_gim_Uint32			make_gkdp( const char * dir_name );

			/*! \fn		_gim_map lread( _gim_map map )
				\brief	With this method you can create automatically the file list for a new Gkp file
				\param	map		The \a ::_gim_map of the file you want to read previously opened in file mapping.
				\return The _gim_map updated
			*/
			_gim_map			lread( _gim_map map );

		public:
			/*! \fn		_gim_gkp_flist * lget( void )
				\brief	This method is useful to get the first member of the file list.
						With this member you can brows the list.
				\return A pointer to the first member of list or \n NULL in case of error
				\see	next( _gim_gkp_flist * tmplist )
			*/
			_gim_gkp_flist *	lget( void );

			/*! \fn		_gim_gkp_flist * next( _gim_gkp_flist * tmplist )
				\brief	This method is useful to get the next member of the file list if exist.
						With this member you can brows the list.
				\param	A pointer to a member of the file list.
				\return A pointer to the next member of list or \n NULL in case of end of list
				\see	get( void )
			*/
			_gim_gkp_flist *	next( _gim_gkp_flist * tmplist );
		private:


			/*! \fn	void	write_gkdp( _gim_handler * out )
				\brief	Use this to write the content of the files present in the file list into a new gkp file
				\param	out			The pointer to the \a ::_gim_handler of the file you want to write
			*/
			void	write_gkdp( _gim_handler * out );

			/*! \fn	void	read_gkdp( _gim_map map )
				\brief	Use this to read the content of the files present in the file list into an existing gkp file
				\param	map		The \a ::_gim_map of the file you want to read previously opened in file mapping.
			*/
			void	read_gkdp( _gim_map map );

			/*! \brief	Cryptography object of the file. */
			gim_cryptography_obj	* crypt;

		private:
			/*! \brief	Name of the GKDP file. */
			char				file_name[256];
			/*! \brief	Handler of the GKDP file. */
			_gim_handler		* hand;
			/*! \brief	Initializes the file list. */
			void 				init( void );
			/*! \brief	Releases the file list. */
			void 				release( void );
			/*! \brief	Adds an item to the file list.
				\return	The new item
			*/
			_gim_gkp_flist *	add( void );
			/*! \brief	Destroys the file list. */
			void				destroy( void );

			/*! \brief	Header of the GKDP file. */
			gim_file_header_struct	header;
			/*! \brief	Verification data of the GKDP file. */
			gim_file_header_verify	verify;

			/*! \brief	First item of the file list. */
			_gim_gkp_flist 		*startlist;
			/*! \brief	Current item of the file list. */
			_gim_gkp_flist 		*currentlist;
			/*! \brief	Last item of the file list. */
			_gim_gkp_flist 		*endlist;

		public:

			/*!
				gim_gkdp_obj constructor
			*/
			inline gim_gkdp_obj() {
				crypt		= new gim_cryptography_obj;
				__GIM_CLEAR( file_name , 256  , char );
				hand = NULL;
				attached = NULL;
				__GIM_CLEAR( &header  , 1   , gim_file_header_struct );
				__GIM_CLEAR( &verify  , 1   , gim_file_header_verify );
				header.gim_major = GIM_MAJOR;
				header.gim_minor = GIM_MINOR;
				header.gim_subminor = (_gim_Uint16)GIM_SUBMINOR;
				init();
			};

			/*!
				gim_gkdp_obj destructor
			*/
			inline virtual ~gim_gkdp_obj() {
				delete crypt;
				release();
				if ( attached != NULL )
					gim_memory->Unlock_and_free( attached );
			};
	};

#endif /* _GIM_H */
