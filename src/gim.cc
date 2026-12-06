//
// gim.cc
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

/*!     \file       gim.cc
		\brief      Copyright (C) 2002-2026<BR>
				    Danilo Zannoni (AsYntote) - Corrado Tumiati (SkyMatrix)<BR>
					Released under the terms of the GNU General Public License v3<BR>
					[ https://www.gnu.org/licenses/gpl-3.0.html ]
*/

#include "../include/gim.h"

gim_obj	* internal_gim;

gim_prsr_obj	* gim_conf;
gim_prsr_obj	* gim_compatibility;
gim_prsr_obj	* gim_alias;
gim_prsr_obj	* gim_environ;

/* ----------------------/
 *  gim_base_obj : Begin
 * ---------------------*/
 
void gim_obj::gim_init( void ) {
	set_state( __GIM_TH_INIT );

	error			= new gim_error_obj;
	gim_error		= error;

	memory			= new gim_memory_obj;
	gim_memory		= memory;

	gim_log			= new gim_log_obj;

	conf			= new gim_prsr_obj;
	gim_conf		= conf;

	compatibility		= new gim_prsr_obj;
	gim_compatibility	= compatibility;

	alias			= new gim_prsr_obj;
	gim_alias		= alias;

	environ			= new gim_prsr_obj;
	gim_environ		= environ;
	
	identity		= new gim_identity_obj;
	gim_identity	= identity;

	environment		= new gim_conf_data;
	env_data		= environment;

	home			= new gim_home_obj;
	gim_home		= home;
	
	internal_gim	= this;

	signals			= new gim_signal_obj;

	memory->up();
	gim_log->start();
	home->up();

	interface		= new gim_interface_obj;
	gim_interface	= interface;
	
	file_manager		= new gim_file_manager_obj;
	gim_file_manager	= file_manager;
	
	key					= new gim_private_key_obj;
	gim_key				= key;
	
	checksum			= new gim_checksum_obj;
	gim_checksum		= checksum;	
	
	mt_test_check();
	
	crypt				= new gim_cryptography_obj;
	gim_crypt			= crypt;
	
/*	compression			= new gim_compression_obj;
	gim_compression		= compression;
*/	
	error->set( "gim_base_obj::init" , 0 );
	set_state( __GIM_TH_IDLE );
}


void gim_obj::gim_release( void ) {
	set_state( __GIM_TH_EXIT );
	error->set( "gim_base_obj::release" , 18 );

	// the handlers go back to what they were before the objects they log with disappear
	delete signals;
	signals = NULL;

	delete crypt;
	crypt= NULL;

/*	delete compression;
	compression = NULL;
*/
	delete  checksum;
	checksum = NULL;

	delete	key;
	key = NULL;

	delete	file_manager;
	file_manager = NULL;
	
	delete 	identity;
	identity		= NULL;
	
	delete	interface;
	interface		= NULL;
	gim_interface	= NULL;

	home->down();
	gim_memory->down();

	delete	memory;
	memory			= NULL;
	delete	compatibility;
	compatibility	= NULL;
	delete	alias;
	alias			= NULL;	
	delete	environ;
	environ			= NULL;
	delete	conf;
	conf			= NULL;
	delete	environment;
	environment		= NULL;
	delete	home;
	home			= NULL;
	
/*	gim_compression		= NULL;*/
	gim_file_manager	= NULL;
	gim_key				= NULL;
	gim_checksum		= NULL;
	gim_time			= NULL;
	gim_memory			= NULL;
	gim_conf			= NULL;
	gim_compatibility	= NULL;
	gim_alias			= NULL;
	gim_environ			= NULL;
	env_data			= NULL;
	gim_identity		= NULL;
	gim_interface		= NULL;
	gim_home			= NULL;
	gim_crypt			= NULL;

	error->set( "gim_base_obj::release" , 19 );
	
	delete gim_log;
	delete error;
	error			= NULL;
	
	gim_log			= NULL;
	gim_error		= &gim_error_fallback;	// never NULL: see gim_error.cc
	internal_gim	= NULL;
}


void gim_obj::down( _gim_flag code ) {
	set_state( __GIM_TH_EXIT );
	error->set( GIM_ERROR_MESSAGE , "gim_base_obj::down" , "Gim shutdown." , __GIM_OK );
	error->set( "gim_base_obj::down" , 18 );
	signals->auto_dispatch( __GIM_NO );
	gim_file_manager->release();
	gim_identity->release();
	home->down();
	gim_memory->down();
	exit( code );
}


void			gim_obj::set_state( _gim_th_state state ) {
	gim_state = state;
}


void			gim_obj::stop_operation( void ) {
	set_state( __GIM_TH_STOP );
}


_gim_th_state	gim_obj::get_state			( void ) {
	return gim_state;
}


/* --------------------/
 *  gim_base_obj : End
 * -------------------*/


void gim_obj::mt_test( void ) {
	gim_error->set( "gim_enhanced_base_obj::mt_test" , "MersenneTwister random number generation test..." );
	gim_time_obj t;
	_gim_rand	mt;
	int iters = gim_conf->GetKeyINT( "mersenne" , "iterations" );
	int test[iters];
	int c = 0;
	char res[128];
	time_t	sys = ::time( NULL );
	mt.seed( sys );
	t.start_usec();
	for( c = 0 ; c < iters ; c++ ) {
		test[c] = mt.randInt( 50 );
	}
	strcpy( res , t.get_usec() );
	char message[256];
	__GIM_CLEAR( message , 256 , char );
	for( c = 0 ; c < 20 ; c++ ) 
		sprintf( message , "%s%2d " ,message , test[c] );
	strcat( message , "..." );
	gim_error->set( "gim_enhanced_base_obj::mt_test" , message );
	sprintf( message , "%d number generated in sec [%s]. Test done" , iters , res );
	gim_error->set( "gim_enhanced_base_obj::mt_test" , message );
}


void gim_obj::mt_test_check( void ) {
	volatile int changed = __GIM_NO;
	if ( gim_conf->ExistSection( "mersenne" ) == __GIM_EXIST ) {
		if ( gim_conf->ExistKey( "mersenne" , "test" ) == __GIM_EXIST ) {
			if ( gim_conf->ExistKey( "mersenne" , "iterations" ) == __GIM_EXIST ) {
				if ( gim_conf->GetKeyFLAG( "mersenne" , "test" ) == __GIM_YES ) {
					mt_test();
				}
			}
		}
		else {
			gim_conf->AddKeyFlag( "mersenne" , "test" , __GIM_NO );
			gim_error->set( GIM_ERROR_WARNING , "gim_enhanced_base_obj::mt_test_check" , "Mersenne::test key not found. Test setted NO per default" , __GIM_ERROR );
			changed = __GIM_YES;
		}
		if ( gim_conf->ExistKey( "mersenne" , "iterations" ) == __GIM_NOT_EXIST ) {
			gim_conf->AddKey( "mersenne" , "iterations" , 200 );
			gim_error->set( GIM_ERROR_WARNING , "gim_enhanced_base_obj::mt_test_check" , "Mersenne::iterations key not found. Iterations setted 200 per default" , __GIM_ERROR );
			changed = __GIM_YES;
		}
	}
	else {
		gim_conf->AddSection( "mersenne" );
		gim_conf->AddKeyFlag( "mersenne" , "test" , __GIM_NO );
		gim_error->set( GIM_ERROR_WARNING , "gim_enhanced_base_obj::mt_test_check" , "Mersenne Section not found. Test setted NO per default" , __GIM_ERROR );
		changed = __GIM_YES;
	}
	if ( changed == __GIM_YES ) {
		gim_home->add_default_comment();
		gim_conf->Write();
	}
}



// **********************
//
//	GKDP code start here
//
// **********************




void	gim_gkdp_obj::set_prg( const char * prg_name , _gim_Uint8 major , _gim_Uint8 minor , _gim_Uint8 subminor ) {
	strcpy( header.program , prg_name );
	header.major = major;
	header.minor = minor;
	header.built = subminor;
}




void	gim_gkdp_obj::New( const char * filename , _gim_flag crypt ) {
	strcpy( header.title , __GKP_TITLE_DATA );
	strcpy( file_name , filename );
	strcpy( header.user , gim_identity->login() );
	strcpy( header.hostname , gim_identity->node() );
	header.recursive = __GIM_NO;
	header.crypt = ( crypt == __GIM_FOG ) ? __GIM_FOG : __GIM_SUN;   /* canonical: FOG = encrypted, SUN = plain */
	header.compression = __GIM_NO;
	header.hashed_file = __GIM_NO;
	header.xhk = __GIM_NO;
}


void	gim_gkdp_obj::new_path( const char * path_in ) {
	header.members = make_gkdp( path_in );
}


void 	gim_gkdp_obj::write( void ) {
	if ( ! strlen( file_name ) ) {
		gim_error->set( GIM_ERROR_CRITICAL , "gim_gkp_obj::write" , "New file not yet setted. I don't write anything" , __GIM_NOT_OK );
	}
	else {
		_gim_handler * out = gim_file_manager->open( file_name , __GIM_FILE_POINTER , __GIM_WRITE );
		if ( out == NULL ) {
			gim_error->set( GIM_ERROR_FATAL , "gim_gkp_obj::write" , "Is not possible to write on disk" , __GIM_ERROR );
		}
		hwrite( out );
		lwrite( out );
		write_gkdp( out );
		gim_file_manager->close( out );
		gim_error->set( "gim_gkp_obj::write" , "New GKP file wrote" );
	}
}


void 	gim_gkdp_obj::open( const char * filename ) {
	char message[1024];
	strcpy( file_name , filename );
	hand = gim_file_manager->open( filename , __GIM_FILE_MAPPING , __GIM_READ );
	if ( hand == NULL ) {
		gim_error->set( GIM_ERROR_FATAL , "gim_gkp_obj::open" , "GKP data file not found" , __GIM_ERROR );
	}
	_gim_map map = hand->fm;
	map = hread( map );
	sprintf( message , "Calculated : %s" , gim_checksum->md5( (char *)&(header) , sizeof( gim_file_header_struct) ) );
	gim_error->set( "gim_gkp_obj::open" , message );
	sprintf( message , "Readed     : %s" , verify.hash );
	gim_error->set( "gim_gkp_obj::open" , message );
	if ( Lexical.str_equal( verify.hash , gim_checksum->md5( (char *)&(header) , sizeof( gim_file_header_struct) ) ) != __GIM_YES ) {
		gim_file_manager->close( hand );
		gim_error->set( GIM_ERROR_FATAL , "gim_gkp_obj::open" , "Gkp file header corrupted." , __GIM_ERROR );
	}
	map = lread( map );
	read_gkdp( map );
}


void 	gim_gkdp_obj::open_buffer( const void * buffer ) {
	char message[1024];
	/* read only: the same reading as open(), only the source of the bytes is the buffer */
	hand = NULL;
	file_name[ 0 ] = '\0';
	if ( buffer == NULL ) {
		gim_error->set( GIM_ERROR_CRITICAL , "gim_gkdp_obj::open_buffer" , "The buffer cannot be NULL" , __GIM_ERROR );
		return;
	}
	_gim_map map = (_gim_map) buffer;
	map = hread( map );
	if ( Lexical.str_equal( verify.hash , gim_checksum->md5( (char *)&(header) , sizeof( gim_file_header_struct) ) ) != __GIM_YES ) {
		sprintf( message , "Gkp buffer header corrupted (readed %s)" , verify.hash );
		/* CRITICAL, not FATAL: a package inside a program must not stop the program (see open_buffer in gim.h) */
		gim_error->set( GIM_ERROR_CRITICAL , "gim_gkdp_obj::open_buffer" , message , __GIM_NOT_OK );
		return;
	}
	map = lread( map );
	read_gkdp( map );
	gim_error->set( "gim_gkdp_obj::open_buffer" , "GKDP opened from a buffer (read only)" );
}


void	gim_gkdp_obj::close( void ) {
	char message[256];
	if ( hand != NULL ) {
		sprintf( message , "Closing GKDP file [%s]" , hand->name );
		gim_error->set( "gim_gkp_obj::gkdp_close" , message );
		gim_file_manager->close( hand );
		hand = NULL;
	}
	else
		gim_error->set( "gim_gkp_obj::gkdp_close" , "Closing GKDP buffer" );
	__GIM_CLEAR( &(header) , 1 , gim_file_header_struct );
	if ( startlist != NULL )
		destroy();
	if ( attached != NULL ) {		/* the copy made by open_attached() (allocations can be locked: memory::default_lock) */
		gim_memory->Unlock_and_free( attached );
		attached = NULL;
	}
	gim_error->set( "gim_gkp_obj::close" , "Closed" );
}


_gim_gkdp *	gim_gkdp_obj::take( const char * name ) {
	char message[256];
	if ( name == NULL ) {
		gim_error->set( GIM_ERROR_CRITICAL , "gim_gkp_obj::gkdp_take" , "You cannot take a NULL name" , __GIM_ERROR );
		return NULL;
	}
	if ( startlist == NULL ) {		/* no package open: it used to crash on startlist->link */
		gim_error->set( GIM_ERROR_CRITICAL , "gim_gkp_obj::gkdp_take" , "No package is open" , __GIM_ERROR );
		return NULL;
	}
	for( currentlist = startlist->link ; currentlist != NULL ; currentlist = currentlist->link ) {
		if ( Lexical.str_equal( name , currentlist->name ) == __GIM_YES ) {
			_gim_gkdp * gkdp = (_gim_gkdp *)gim_memory->Alloc( sizeof( _gim_gkdp ) , __GIM_MEM_GKDP_TAKE , __GIM_HIDE );
			strcpy( gkdp->name , currentlist->name );
			currentlist->buffer = (_gim_buffer)gim_memory->Alloc( currentlist->size , __GIM_MEM_GKDP_TAKE , __GIM_HIDE );
			memcpy( currentlist->buffer , currentlist->handle , currentlist->size );
			gkdp->data = currentlist->buffer;
			gkdp->size = currentlist->size;
			if ( header.crypt == __GIM_FOG ) {
				crypt->set_secondary( currentlist->name );
				crypt->advanced_password_nonce( gkdp->data , gkdp->size , currentlist->nonce );   /* same nonce as the writer: the chunk id */
			}
			sprintf( message , "File GKP::%s taken" , gkdp->name );
			gim_error->set( "gim_gkp_obj::gkdp_take" , message );
			return gkdp;
		}
	}
	sprintf( message , "File GKP::%s not found" , name );
	gim_error->set( GIM_ERROR_CRITICAL , "gim_gkp_obj::gkdp_take" , message , __GIM_ERROR );
	return NULL;
}


void		gim_gkdp_obj::leave( _gim_gkdp * gkdp ) {
	char message[256];
	_gim_gkp_flist * currentlist = lget();
	for( currentlist = next( currentlist ) ; currentlist != NULL ; currentlist = next( currentlist ) ) {
		if ( Lexical.str_equal( gkdp->name , currentlist->name ) == __GIM_YES ) {
			if ( currentlist->buffer != NULL ) {
				gim_memory->Free( currentlist->buffer );
				currentlist->buffer = NULL;
				gim_memory->Free( gkdp );
				sprintf( message , "File GKP::%s left" , currentlist->name );
				gim_error->set( "gim_gkp_obj::leave" , message );
			}
		}
	}
}

void		gim_gkdp_obj::set_password( const char * passwd ) {
	if ( passwd != NULL ) {
		crypt->set( passwd );
		gim_error->set( "gim_gkdp_obj::set_password" , "A new password succesfully setted" );
	}
	else {
		gim_error->set( GIM_ERROR_CRITICAL , "gim_gkdp_obj::set_password" , "You cannot pass NULL to this function" , __GIM_ERROR );
	}	
}


_gim_flag		gim_gkdp_obj::tmp_extract( _gim_gkdp * to_extract , const char * path ) {
	char			message[256] , AbsoluteFileName[2048];
	_gim_handler	*hand;
	if ( to_extract == NULL ) {
		gim_error->set( GIM_ERROR_CRITICAL , "gim_gkdp_obj::tmp_extract" , "You cannot extract a NULL item" , __GIM_ERROR );
		return __GIM_NOT_OK;
	}
	if ( path == NULL ) {
		gim_error->set( GIM_ERROR_CRITICAL , "gim_gkdp_obj::tmp_extract" , "Path cannot be NULL" , __GIM_ERROR );
		return __GIM_NOT_OK;
	}
	sprintf( AbsoluteFileName , "%s%s" , path , to_extract->name );
	sprintf( message , "Item GKP::%s is ready to extract in %s" , to_extract->name , path );
	gim_error->set( "gim_gkdp_obj::tmp_extract::gkdp_take" , message );
	hand = gim_file_manager->open( AbsoluteFileName , __GIM_FILE_POINTER , __GIM_WRITE );
	if ( hand == NULL ) {
		gim_error->set( GIM_ERROR_CRITICAL , "gim_gkdp_obj::tmp_extract" , "Error in opening file for writing" , __GIM_ERROR );
		return __GIM_NOT_OK;
	}
	gim_file_manager->flush( hand , to_extract->data , to_extract->size );
	gim_file_manager->close( hand );
	sprintf( message , "Item GKP::%s succesfully extracted" , to_extract->name );
	gim_error->set( "gim_gkdp_obj::tmp_extract::gkdp_take" , message );
	return __GIM_OK;
}


/* ---- attach, detach, update: helpers ---------------------------------------------------------------------------- */

/* the trailer written after a package attached to an executable (see attach() in gim.h): 24 bytes, little-endian */
#define GKDP_TAIL_MAGIC		"GKDPTAIL"
#define GKDP_TAIL_SIZE		24
#define GKDP_TAIL_VERSION	1

/* Reads a whole file into a buffer of gim_memory (the caller frees it with Unlock_and_free). NULL when it cannot. */
static _gim_buffer gkdp_read_file( const char * name , _gim_Uint32 * size ) {
	*size = 0;
	if ( ( name == NULL ) || ( gim_file_manager->exist( name ) != __GIM_EXIST ) ) {
		gim_error->Set( GIM_ERROR_CRITICAL , "gim_gkdp_obj" , "file not found [%s]" , name ? name : "(null)" );
		return NULL;
	}
	gim_file_obj file( name );
	_gim_buffer data = file.load();
	_gim_Uint32 n = file.size();
	_gim_buffer copy = ( data != NULL ) ? (_gim_buffer) gim_memory->Alloc( n + 1 , __GIM_MEM_OTHER , __GIM_HIDE ) : NULL;
	if ( copy != NULL ) {
		memcpy( copy , data , n );
		*size = n;
	}
	else
		gim_error->Set( GIM_ERROR_CRITICAL , "gim_gkdp_obj" , "cannot read [%s]" , name );
	file.close();		/* close() frees the loaded buffer: the copy stays */
	return copy;
}

/* Writes a file from up to two parts (the second may be NULL). */
static _gim_flag gkdp_write_file( const char * name , _gim_buffer a , _gim_Uint32 na , _gim_buffer b , _gim_Uint32 nb ) {
	_gim_handler * out = gim_file_manager->open( name , __GIM_FILE_POINTER , __GIM_WRITE );
	if ( out == NULL ) {
		gim_error->Set( GIM_ERROR_CRITICAL , "gim_gkdp_obj" , "cannot write [%s]" , name );
		return __GIM_NOT_OK;
	}
	_gim_flag ok = __GIM_OK;
	if ( ( na > 0 ) && ( gim_file_manager->flush( out , a , (int) na ) != __GIM_OK ) )
		ok = __GIM_NOT_OK;
	if ( ( b != NULL ) && ( nb > 0 ) && ( gim_file_manager->flush( out , b , (int) nb ) != __GIM_OK ) )
		ok = __GIM_NOT_OK;
	gim_file_manager->close( out );
	if ( ok != __GIM_OK )
		gim_error->Set( GIM_ERROR_CRITICAL , "gim_gkdp_obj" , "write error on [%s]" , name );
	return ok;
}

/* Finds the package attached to the bytes of an executable: its offset and size. false when there is none. */
static bool gkdp_find_attached( _gim_buffer data , _gim_Uint32 n , _gim_Uint32 * offset , _gim_Uint32 * size ) {
	if ( n < GKDP_TAIL_SIZE )
		return false;
	const unsigned char * t = (const unsigned char *) data + n - GKDP_TAIL_SIZE;
	if ( memcmp( t , GKDP_TAIL_MAGIC , 8 ) != 0 )
		return false;
	unsigned long long s = 0;
	for ( int i = 7 ; i >= 0 ; i-- )
		s = ( s << 8 ) | t[ 8 + i ];
	if ( ( s == 0 ) || ( s > (unsigned long long) ( n - GKDP_TAIL_SIZE ) ) )
		return false;
	*size = (_gim_Uint32) s;
	*offset = n - GKDP_TAIL_SIZE - *size;
	return memcmp( data + *offset , __GKP_TITLE_DATA , 4 ) == 0;		/* the package starts with its title "GKDP" */
}


/* ---- update ------------------------------------------------------------------------------------------------------ */

_gim_flag	gim_gkdp_obj::update( const char * gkdp_file , const char * name , const void * data , int size ) {
	if ( ( gkdp_file == NULL ) || ( name == NULL ) || ( name[ 0 ] == '\0' ) || ( strlen( name ) > 255 ) || ( size < 0 ) || ( ( data == NULL ) && ( size > 0 ) ) ) {
		gim_error->set( GIM_ERROR_CRITICAL , "gim_gkdp_obj::update" , "bad arguments (file, name of 1..255 characters, data and size)" , __GIM_NOT_OK );
		return __GIM_NOT_OK;
	}
	if ( startlist != NULL ) {
		gim_error->set( GIM_ERROR_CRITICAL , "gim_gkdp_obj::update" , "a package is open in this object: close() it first" , __GIM_NOT_OK );
		return __GIM_NOT_OK;
	}
	_gim_Uint32 file_size = 0;
	_gim_buffer file = gkdp_read_file( gkdp_file , &file_size );
	if ( file == NULL )
		return __GIM_NOT_OK;
	open_buffer( file );
	if ( startlist == NULL ) {		/* open_buffer() refused the header: the reason is logged */
		gim_memory->Unlock_and_free( file );
		return __GIM_NOT_OK;
	}

	/* what the package has: program, version, crypt mode, and a copy of every item (decrypted by take()) */
	char		prg[ 32 ];
	_gim_Uint8	major = header.major , minor = header.minor;
	_gim_Uint16	built = header.built;
	_gim_flag	crypt_mode = header.crypt;
	snprintf( prg , sizeof( prg ) , "%s" , header.program );
	_gim_Uint32	count = header.members;
	_gim_buffer	* copies = (_gim_buffer *) gim_memory->Alloc( sizeof( _gim_buffer ) * ( count + 1 ) , __GIM_MEM_OTHER , __GIM_HIDE );
	int			* sizes = (int *) gim_memory->Alloc( sizeof( int ) * ( count + 1 ) , __GIM_MEM_OTHER , __GIM_HIDE );
	char		( * names )[ 256 ] = ( char (*)[ 256 ] ) gim_memory->Alloc( 256 * ( count + 1 ) , __GIM_MEM_OTHER , __GIM_HIDE );
	_gim_Uint32	n = 0;
	bool		found = false , ok = ( copies != NULL ) && ( sizes != NULL ) && ( names != NULL );
	for ( _gim_gkp_flist * item = startlist->link ; ok && ( item != NULL ) && ( n < count + 1 ) ; item = item->link ) {
		snprintf( names[ n ] , 256 , "%s" , item->name );
		const void *	src = NULL;
		int				len = 0;
		_gim_gkdp *		taken = NULL;
		if ( strcmp( item->name , name ) == 0 ) {	/* the item to replace: its new data */
			src = data;
			len = size;
			found = true;
		}
		else {
			taken = take( item->name );
			if ( taken == NULL ) {
				ok = false;
				break;
			}
			src = taken->data;
			len = (int) taken->size;
		}
		copies[ n ] = (_gim_buffer) gim_memory->Alloc( len + 1 , __GIM_MEM_OTHER , __GIM_HIDE );
		if ( copies[ n ] == NULL )
			ok = false;
		else if ( len > 0 )
			memcpy( copies[ n ] , src , len );
		sizes[ n ] = len;
		if ( taken != NULL )
			leave( taken );
		if ( ok )
			n++;
	}
	close();
	gim_memory->Unlock_and_free( file );
	if ( ok && ! found ) {			/* a new item: added at the end */
		snprintf( names[ n ] , 256 , "%s" , name );
		copies[ n ] = (_gim_buffer) gim_memory->Alloc( size + 1 , __GIM_MEM_OTHER , __GIM_HIDE );
		if ( copies[ n ] == NULL )
			ok = false;
		else {
			if ( size > 0 )
				memcpy( copies[ n ] , data , size );
			sizes[ n ] = size;
			n++;
		}
	}

	/* the package written again to a temporary file, which then takes the place of the original */
	char tmp[ 1100 ];
	snprintf( tmp , sizeof( tmp ) , "%s.tmp" , gkdp_file );
	if ( ok ) {
		New( tmp , crypt_mode );
		set_prg( prg , major , minor , (_gim_Uint8) built );
		set_manual();
		for ( _gim_Uint32 i = 0 ; i < n ; i++ )
			add( names[ i ] , copies[ i ] , sizes[ i ] );
		write();
		close();
		ok = ( gim_file_manager->exist( tmp ) == __GIM_EXIST ) && ( gim_file_manager->move( tmp , gkdp_file ) == __GIM_OK );
	}
	for ( _gim_Uint32 i = 0 ; i < n ; i++ )
		gim_memory->Unlock_and_free( copies[ i ] );
	if ( copies ) gim_memory->Unlock_and_free( copies );
	if ( sizes ) gim_memory->Unlock_and_free( sizes );
	if ( names ) gim_memory->Unlock_and_free( names );
	if ( ! ok ) {
		gim_error->Set( GIM_ERROR_CRITICAL , "gim_gkdp_obj::update" , "[%s] not updated: the original file is kept" , gkdp_file );
		return __GIM_NOT_OK;
	}
	gim_error->Set( GIM_ERROR_MESSAGE , "gim_gkdp_obj::update" , "[%s] item [%s] %s" , gkdp_file , name , found ? "replaced" : "added" );
	return __GIM_OK;
}


/* ---- attach, detach, open_attached --------------------------------------------------------------------------------- */

_gim_flag	gim_gkdp_obj::attach( const char * exe_file , const char * gkdp_file ) {
	_gim_Uint32 exe_size = 0 , pkg_size = 0 , off = 0 , old = 0;
	_gim_buffer exe = gkdp_read_file( exe_file , &exe_size );
	if ( exe == NULL )
		return __GIM_NOT_OK;
	bool has = gkdp_find_attached( exe , exe_size , &off , &old );
	gim_memory->Unlock_and_free( exe );
	if ( has ) {
		gim_error->Set( GIM_ERROR_CRITICAL , "gim_gkdp_obj::attach" , "[%s] has a package already: detach() it first" , exe_file );
		return __GIM_NOT_OK;
	}
	_gim_buffer pkg = gkdp_read_file( gkdp_file , &pkg_size );
	if ( pkg == NULL )
		return __GIM_NOT_OK;
	if ( ( pkg_size < 4 ) || ( memcmp( pkg , __GKP_TITLE_DATA , 4 ) != 0 ) ) {
		gim_error->Set( GIM_ERROR_CRITICAL , "gim_gkdp_obj::attach" , "[%s] is not a GKDP package" , gkdp_file );
		gim_memory->Unlock_and_free( pkg );
		return __GIM_NOT_OK;
	}
	unsigned char tail[ GKDP_TAIL_SIZE ];
	memset( tail , 0 , sizeof( tail ) );
	memcpy( tail , GKDP_TAIL_MAGIC , 8 );
	unsigned long long s = pkg_size;
	for ( int i = 0 ; i < 8 ; i++ )
		tail[ 8 + i ] = (unsigned char) ( s >> ( 8 * i ) );
	tail[ 16 ] = GKDP_TAIL_VERSION;		/* version, 32 bits little-endian; 4 reserved bytes stay 0 */

	_gim_handler * out = gim_file_manager->open( exe_file , __GIM_FILE_POINTER , __GIM_APPEND );
	_gim_flag ok = __GIM_NOT_OK;
	if ( out != NULL ) {
		ok = gim_file_manager->flush( out , pkg , (int) pkg_size );
		if ( ok == __GIM_OK )
			ok = gim_file_manager->flush( out , (_gim_buffer) tail , GKDP_TAIL_SIZE );
		gim_file_manager->close( out );
	}
	gim_memory->Unlock_and_free( pkg );
	if ( ok != __GIM_OK ) {
		gim_error->Set( GIM_ERROR_CRITICAL , "gim_gkdp_obj::attach" , "cannot append the package to [%s]" , exe_file );
		return __GIM_NOT_OK;
	}
	gim_error->Set( GIM_ERROR_WARNING , "gim_gkdp_obj::attach" , "package [%s] attached to [%s]: the digital signature of the executable, if any, is no longer valid" , gkdp_file , exe_file );
	return __GIM_OK;
}


_gim_flag	gim_gkdp_obj::detach( const char * exe_file , const char * gkdp_out ) {
	_gim_Uint32 exe_size = 0 , off = 0 , size = 0;
	_gim_buffer exe = gkdp_read_file( exe_file , &exe_size );
	if ( exe == NULL )
		return __GIM_NOT_OK;
	if ( ! gkdp_find_attached( exe , exe_size , &off , &size ) ) {
		gim_error->Set( GIM_ERROR_CRITICAL , "gim_gkdp_obj::detach" , "[%s] has no package attached" , exe_file );
		gim_memory->Unlock_and_free( exe );
		return __GIM_NOT_OK;
	}
	if ( ( gkdp_out != NULL ) && ( gkdp_out[ 0 ] != '\0' ) && ( gkdp_write_file( gkdp_out , exe + off , size , NULL , 0 ) != __GIM_OK ) ) {
		gim_memory->Unlock_and_free( exe );
		return __GIM_NOT_OK;		/* the package could not be saved: the executable is not touched */
	}
	char tmp[ 1100 ];
	snprintf( tmp , sizeof( tmp ) , "%s.tmp" , exe_file );
	_gim_flag ok = gkdp_write_file( tmp , exe , off , NULL , 0 );
	gim_memory->Unlock_and_free( exe );
	if ( ( ok != __GIM_OK ) || ( gim_file_manager->move( tmp , exe_file ) != __GIM_OK ) ) {
		gim_error->Set( GIM_ERROR_CRITICAL , "gim_gkdp_obj::detach" , "[%s] not detached (a running program cannot change its own executable)" , exe_file );
		return __GIM_NOT_OK;
	}
	gim_error->Set( GIM_ERROR_MESSAGE , "gim_gkdp_obj::detach" , "package detached from [%s]%s%s" , exe_file , gkdp_out ? " and saved to " : "" , gkdp_out ? gkdp_out : "" );
	return __GIM_OK;
}


_gim_flag	gim_gkdp_obj::open_attached( const char * exe_file ) {
	if ( startlist != NULL ) {
		gim_error->set( GIM_ERROR_CRITICAL , "gim_gkdp_obj::open_attached" , "a package is open in this object: close() it first" , __GIM_NOT_OK );
		return __GIM_NOT_OK;
	}
	_gim_Uint32 exe_size = 0 , off = 0 , size = 0;
	_gim_buffer exe = gkdp_read_file( exe_file , &exe_size );
	if ( exe == NULL )
		return __GIM_NOT_OK;
	if ( ! gkdp_find_attached( exe , exe_size , &off , &size ) ) {
		gim_error->Set( GIM_ERROR_CRITICAL , "gim_gkdp_obj::open_attached" , "[%s] has no package attached" , exe_file );
		gim_memory->Unlock_and_free( exe );
		return __GIM_NOT_OK;
	}
	attached = (_gim_buffer) gim_memory->Alloc( size , __GIM_MEM_OTHER , __GIM_HIDE );
	if ( attached != NULL )
		memcpy( attached , exe + off , size );
	gim_memory->Unlock_and_free( exe );
	if ( attached == NULL )
		return __GIM_NOT_OK;
	open_buffer( attached );
	if ( startlist == NULL ) {			/* the header of the package is damaged: the reason is logged */
		gim_memory->Unlock_and_free( attached );
		attached = NULL;
		return __GIM_NOT_OK;
	}
	return __GIM_OK;
}

// **********************
//
//	GKFP code start here
//
// **********************


void	gim_gkfp_obj::New( const char * filename , _gim_flag recursion , _gim_flag crypt , _gim_flag compress , _gim_flag hash ) {
	strcpy( header.title , __GKP_TITLE_FILE );
	strcpy( file_name , filename );
	strcpy( header.user , gim_identity->login() );
	strcpy( header.hostname , gim_identity->node() );
	header.recursive = recursion;
	header.crypt = crypt;
	header.compression = compress;
	header.hashed_file = hash;
	header.xhk = __GIM_NO;
}


_gim_Ulong	gim_gkfp_obj::New_path( const char * path_in ) {
	header.members = lmake( path_in , __GIM_ROOT );
	return header.members;
}

void	gim_gkfp_obj::New_root	( const char * path_in ) {
	char m[256];
	strcpy( new_root , path_in );
	sprintf( m , "New root changed in %s" , new_root );
	gim_error->set( "gim_gkfp_obj::New_root" , m );
}


_gim_flag 	gim_gkfp_obj::Write( void ) {
	if ( ! strlen( file_name ) ) {
		gim_error->set( GIM_ERROR_CRITICAL , "gim_gkfp_obj::Write" , "New file not yet setted. I don't write anything" , __GIM_ERROR );
		return __GIM_NOT_EXIST;
	}
	else {
		_gim_handler * out = gim_file_manager->open( file_name , __GIM_FILE_POINTER , __GIM_WRITE );
		if ( out == NULL ) {
			gim_error->set( GIM_ERROR_FATAL , "gim_gkfp_obj::Write" , "Is not possible to write on disk" , __GIM_ERROR );
		}
		if ( internal_gim->get_state() == __GIM_TH_STOP ) return __GIM_NOT_OK;
		hwrite( out );
		if ( internal_gim->get_state() == __GIM_TH_STOP ) return __GIM_NOT_OK;
		lwrite( out );
		if ( internal_gim->get_state() == __GIM_TH_STOP ) return __GIM_NOT_OK;
		if ( write_data( out , lget() ) == __GIM_NOT_OK ) 
			return __GIM_NOT_OK;
		gim_file_manager->close( out );
		gim_error->set( "gim_gkfp_obj::Write" , "New GKP file wrote" );
	}
	return __GIM_OK;
}

void	gim_gkfp_obj::Set_prg( const char * prg_name , _gim_Uint8 major , _gim_Uint8 minor , _gim_Uint8 subminor ) {
	strcpy( header.program , prg_name );
	header.major = major;
	header.minor = minor;
	header.built = subminor;
}


_gim_map 	gim_gkfp_obj::Open( const char * filename ) {
	strcpy( file_name , filename );
	hand = gim_file_manager->open( filename , __GIM_FILE_MAPPING , __GIM_READ );
	if ( hand == NULL ) {
		char m[256];
		sprintf( m , "GKFP file not found : %s" , filename );
		gim_error->set( GIM_ERROR_FATAL , "gim_gkfp_obj::open" , m , __GIM_ERROR );
	}
	_gim_map map = hand->fm;
	map = hread( map );
	if ( Lexical.str_equal( verify.hash , gim_checksum->md5( (char *)&(header) , sizeof( gim_file_header_struct) ) ) != __GIM_YES ) {
		gim_file_manager->close( hand );
		gim_error->set( GIM_ERROR_FATAL , "gim_gkfp_obj::open" , "GKFP file header corrupted." , __GIM_ERROR );
	}
	map = lread( map );
	read_data( map , lget() );
	return map;
}



void 	gim_gkfp_obj::Extract( const char * filename ) {
	strcpy( file_name , filename );
	hand = gim_file_manager->open( filename , __GIM_FILE_MAPPING , __GIM_READ );
	if ( hand == NULL ) {
		gim_error->set( GIM_ERROR_FATAL , "gim_gkfp_obj::open" , "GKFP file not found" , __GIM_ERROR );
	}
	_gim_map map = hand->fm;
	map = hread( map );
	if ( Lexical.str_equal( verify.hash , gim_checksum->md5( (char *)&(header) , sizeof( gim_file_header_struct) ) ) != __GIM_YES ) {
		gim_file_manager->close( hand );
		gim_error->set( GIM_ERROR_FATAL , "gim_gkfp_obj::open" , "GKFP file header corrupted." , __GIM_ERROR );
	}
	map = lread( map );
	read_data( map , lget() );
	extract_data( lget() );
}

void		gim_gkfp_obj::set_password( const char * passwd ) {
	if ( passwd != NULL ) {
		crypt->set( passwd );
		gim_error->set( "gim_gkdp_obj::set_password" , "A new password succesfully setted" );
	}
	else {
		gim_error->set( GIM_ERROR_CRITICAL , "gim_gkdp_obj::set_password" , "You cannot pass NULL to this function" , __GIM_ERROR );
	}	
}


