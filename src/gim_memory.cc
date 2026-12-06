//
// gim_memory.cc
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

/*!     \file       gim_memory.cc
		\brief      Copyright (C) 2002-2026<BR>
				    Danilo Zannoni (AsYntote) - Corrado Tumiati (SkyMatrix)<BR>
					Released under the terms of the GNU General Public License v3<BR>
					[ https://www.gnu.org/licenses/gpl-3.0.html ]
*/

#include "../include/gim_memory.h"

gim_memory_obj	* gim_memory;

gim_memory_id memory_id_gim [] = {
	{	0xffff0000	,	"__GIM_MEM_MEMORY_UP"				} ,
	{	0xff000000	,	"__GIM_MEM_OTHER"					} ,
	{	0xff000001	,	"__GIM_MEM_OPEN_FMAP"				} ,
	{	0xff000002	,	"__GIM_MEM_READ_KEY"				} ,
	{	0xff000003	,	"__GIM_MEM_DEC_FOG_A_BUF"			} ,
	{	0xff000004	,	"__GIM_MEM_ENC_FOG_A_BUF"			} ,
	{	0xff000005	,	"__GIM_MEM_HOST_ID_GET"				} ,
	{	0xff000006	,	"__GIM_MEM_FILLBUF"					} ,
	{	0xff000007	,	"__GIM_MEM_FILLBUF_FMAP"			} ,
	{	0xff000008	,	"__GIM_MEM_FILLBUF_GCH"				} ,
	{	0xff000009	,	"__GIM_MEM_PRSP_UP"					} ,
	{	0xff000010	,	"__GIM_MEM_PRSR_ADDSECT"			} ,
	{	0xff000011	,	"__GIM_MEM_PRSR_ADDKEY"				} ,
	{	0xff000012	,	"__GIM_MEM_ENV_UP"					} ,
	{	0xff000013	,	"__GIM_MEM_NOSTD_CONV"				} ,
	{	0xff000014	,	"__GIM_MEM_START_USEC"				} ,
	{	0xff000015	,	"__GIM_MEM_FMAN_INIT"				} ,
	{	0xff000016	,	"__GIM_MEM_FMAN_NEW"				} ,
	{	0xff000017	,	"__GIM_MEM_FMAN_OPEN"				} ,
	{	0xff000018	,	"__GIM_MEM_FOBJ_LOAD"				} ,
	{	0xfff00001	,	"__GIM_W32_OPEN_FMAP"				} ,
	{	0xff000019	,	"__GIM_MEM_MTRAND_OBJ"				} ,
	{	0xff000020	,	"__GIM_MEM_FOBJ_OPEN_GCH"			} ,
	{	0xff000021	,	"__GIM_MEM_GETID_CPU"				} ,
	{	0xff000022	,	"__GIM_MEM_GETID_MEM"				} ,
	{	0xff000023	,	"__GIM_MEM_GKP_FLIST_ADD"			} ,
	{	0xff000024	,	"__GIM_MEM_FMAN_LOAD"				} ,
	{	0xff000025	,	"__GIM_HTML_PAGE"					} ,
	{	0xff000026	,	"__GIM_MEM_FILE_DATA_R"				} ,
	{	0xff000027	,	"__GIM_MEM_GKDP_TAKE"				} ,
	{	0xff000028	,	"__GIM_MEM_INTERF_DATA"				} ,
	{	0xff000029	,	"__GIM_MEM_DB_MAIN"					} ,
	{	0xff000030	,	"__GIM_MEM_DB_TABLE"				} ,
	{	0xff000037	,	"__GIM_MEM_GIMSTAT_BUF"				} ,
	{	0xfe000001	,	"__GGG_MEM_PRINT_SERV"				} ,
	{	0xfe000003	,	"__GGG_MEM_ADD_EVENT"				} ,
	{	0xff002000	,	"__GIM_MEM_PAGE_ADD"				} ,
	{	0xff000031	,	"__GIM_MEM_DIRECTORY_FLIST_ADD"		} ,
	{	0xff000032	,	"__GIM_MEM_DIRECTORY_ITEM"			} ,
	{	0xff000033	,	"__GIM_LIST_ITEM"					} ,
	{	0xff000034	,	"__GIM_GETOPT_ITEM"					} ,
	{	0xff000035	,	"__GIM_ASCII_BUFFER"				} ,
	{	0xff000036	,	"__GIM_GDBS_LINE"					} ,
	{	0xff000051	,	"__GIM_LIST_ITEM"					} ,
	{	0xffffffff	,	""									} ,
};

struct gim_memory_id memory_id_gkp [] = {
	{	0xff001000	,	"__GIM_MEM_GKP_FLIST_ADD"	} ,
	{	0xffffffff	,	""							} ,
};	
	
struct gim_memory_id memory_id_command [] = {
	{	0x00ff0000	,	"__ID_COMMAND_ERROR"		} ,
	{	0xffffffff	,	""							} ,
};
	

/* the file name without the directories of the machine that compiled */
static const char * gim_where_file( const char * path ) {
	const char * base = path;
	for ( const char * p = path ; p != NULL && *p != '\0' ; p++ )
		if ( *p == '/' || *p == '\\' )
			base = p + 1;
	return base;
}


void	gim_memory_obj::up		( void ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	if ( startlist == NULL ) {
		gim_mem_list * L_init;
		L_init = ( gim_mem_list * ) malloc ( sizeof ( gim_mem_list ) );
		L_init->data 	= NULL;
		L_init->next	= NULL;
		L_init->caller	= 0xffff0000;
		L_init->file	= NULL;
		L_init->line	= 0;
		startlist		= L_init;
		currentlist		= startlist;
		endlist			= startlist;
		allocated		= 0;
		allocated_peek	= 0;
		gim_error->set( "gim_memory_obj::up" , 9 );
	}
	else {
		gim_error->set( GIM_ERROR_WARNING , "gim_memory_obj::up" , "" ,0 );
	}
}

void	gim_memory_obj::down( void ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	gim_error->Set( GIM_ERROR_MESSAGE , "gim_memory_obj::down" , "Memory allocation system goes down..." );
	if ( startlist != NULL ) 
		release_memory_list();
	gim_error->Set( GIM_ERROR_MESSAGE , "gim_memory_obj::down" , "Alocation peek is : %s" , metric_converter( allocated_peek ) );
	gim_error->Set( GIM_ERROR_MESSAGE ,"gim_memory_obj::down" , "Free      [%s] index[%p] , Allocation id : %s" , metric_converter( sizeof( gim_mem_list ) ) , startlist , code_to_id( startlist->caller ) );
	free( startlist );
	startlist = NULL;
	gim_error->Set( GIM_ERROR_MESSAGE , "gim_memory_obj::down" , "Memory allocation system goes down...Done" );
}


void *	gim_memory_obj::Duplicate( void * to_dup , gim_where where ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	void *	duplicated;
	_gim_flag	found = __GIM_NO;
	gim_mem_list *	before = startlist;
	if ( to_dup == NULL ) 
		gim_error->set( GIM_ERROR_FATAL , "gim_memory_obj::Duplicate" , "It is not possible to pass a NULL pointer" , __GIM_ERROR );
	if ( startlist == NULL )
		gim_error->set( "gim_memory_obj::Free" , 14 );
	else {
		for ( currentlist = startlist ; currentlist != NULL ; currentlist = currentlist->next ) {
			if ( ( _gim_address ) to_dup == ( _gim_address )currentlist->data ) {
				found = __GIM_YES;
				duplicated = Alloc( currentlist->size , currentlist->caller , where );
				return duplicated;
			}
			else
				before = currentlist;
		}
		if ( found == __GIM_NO ) {
			gim_error->Set( GIM_ERROR_CRITICAL , "gim_memory_obj::Free" , "Frame NOT found : index[%p]" , to_dup );
			return NULL;
		}
	}
	return NULL;
}


void *	gim_memory_obj::Relloc( void * pntr , size_t size , char * id ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	_gim_flag	found = __GIM_NO;
	gim_mem_list *	before = startlist;
	if ( pntr == NULL ) 
		gim_error->set( GIM_ERROR_FATAL , "gim_memory_obj::Realloc" , "It is not possible to pass a NULL pointer" , __GIM_ERROR );
	if ( startlist == NULL )
		gim_error->set( "gim_memory_obj::Free" , 14 );
	else {
		for ( currentlist = startlist ; currentlist != NULL ; currentlist = currentlist->next ) {
			if ( ( _gim_address ) pntr == ( _gim_address )currentlist->data ) {
				found = __GIM_YES;
				if ( size < currentlist->size )
					  gim_error->Set( GIM_ERROR_WARNING , "gim_memory_obj::Realloc" , "Size is lower than the original one but, I proceed on." );
				else if ( size = currentlist->size )
					  gim_error->Set( GIM_ERROR_WARNING , "gim_memory_obj::Realloc" , "Size is the same as the original one but, I proceed on." );

				void *	temp = realloc( currentlist->data , size );
				if ( temp ) {
					currentlist->size = size;
					currentlist->data = temp;
					return temp;
				}
				else {
					gim_error->Set( GIM_ERROR_WARNING , "gim_memory_obj::Realloc" , "Realloc fails! Probably, there's not enough free memory to use!" );
					return NULL;
				}
			}
			else
				before = currentlist;
		}
		if ( found == __GIM_NO ) {
			gim_error->Set( GIM_ERROR_CRITICAL , "gim_memory_obj::Realloc" , "Frame NOT found : index[%p]" , pntr );
			return NULL;
		}
	}
	return NULL;
}


void * 	gim_memory_obj::Alloc	( size_t size , _gim_Uint32 id , _gim_flag hidden  , gim_where where ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	if ( virt_mem == __GIM_OFF ) {
		if ( gim_interface != NULL )
			gim_interface->data->mem_max_allocable = max_allocation;
		if ( size > (size_t)llabs( (long long)max_allocation - (long long)allocated ) ) {
			if ( max_allocation > 0 ) {
				gim_error->Set( GIM_ERROR_FATAL , "gim_memory_obj::Alloc" , "The demand for memory exceeds the max_allocation [ %s / %lld ]" , metric_converter( size ) , (long long)( max_allocation - allocated ) );
				return NULL;
			}
		}
	}
	gim_mem_list *	tmplist = NULL;
	if ( id != __GIM_MEM_OTHER ) {
		caller = id;
	}
	tmplist = ( gim_mem_list * ) malloc ( sizeof ( gim_mem_list ) );
	if ( tmplist == NULL )
		gim_error->Set( GIM_ERROR_FATAL , "gim_memory_obj::Alloc" , "Failed during a allocation of a new member of memory list" , __GIM_ERROR );
	tmplist->data = ( void *  ) malloc ( size );
	if ( tmplist->data == NULL ) {
		gim_error->Set( GIM_ERROR_FATAL , "gim_memory_obj::Alloc" , "Memory allocation failed on a request of %s size from %s" , metric_converter( size ) , code_to_id( caller ) );
		return NULL;
	}
	allocated += size;
	if ( allocated > allocated_peek ) {
		allocated_peek = allocated;
	}
	if ( gim_interface != NULL ) {
		if ( gim_interface->data != NULL ) {
			gim_interface->data->mem_allocated = allocated;
			gim_interface->data->mem_ratio	  = (float)( (float)allocated / (float)max_allocation );
			gim_interface->data->mem_allocated_peek = allocated_peek;
			gim_interface->data->mem_allocated_peek_ratio = (float)( (float)allocated_peek / (float)max_allocation );
		}
	}
	memset( tmplist->data , 0 , size );
	tmplist->size = size;
	tmplist->caller = caller;
	tmplist->hide = hidden;
	tmplist->lock = this->lock;
	tmplist->file = where.file;
	tmplist->line = where.line;
	endlist->next = tmplist;
	endlist = tmplist;
	endlist->next = NULL;
	if ( ( hidden != __GIM_HIDE ) || ( Hide == __GIM_NO ) ) {
		if ( tmplist->caller == id_to_code( "__ID_COMMAND_ERROR" ) )
			gim_error->Set( GIM_ERROR_CRITICAL , "gim_memory_obj::Alloc" , "Allocated [%s] index[%p] , Allocation id : %s" , metric_converter( size ) , endlist->data , code_to_id( caller ) );
		else
			gim_error->Set( GIM_ERROR_MESSAGE , "gim_memory_obj::Alloc" , "Allocated [%s] index[%p] , Allocation id : %s" , metric_converter( size ) , endlist->data , code_to_id( caller )  );
		if ( virt_mem == __GIM_OFF )
			gim_error->Set( GIM_ERROR_MESSAGE , "gim_memory_obj::alloc" , "Total memory allocated [%d] | Free memory for the application [%lld]" , allocated , (long long)( max_allocation - allocated )  );
	}
	caller = __GIM_MEM_OTHER;
	return tmplist->data;
}


void * 	gim_memory_obj::Alloc_unlocked	( size_t size , gim_where where ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	void * tmp;
	tmp = Alloc( size , where );
	if ( Get_lock_status( tmp ) == __GIM_MEM_LOCK ) 
		Unlock( tmp );
	return tmp;
}


void * 	gim_memory_obj::Alloc_locked	( size_t size , gim_where where ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	void * tmp;
	tmp = Alloc( size , where );
	if ( Get_lock_status( tmp ) == __GIM_MEM_UNLOCK ) 
		Lock( tmp );
	return tmp;
}



void * 	gim_memory_obj::Alloc	( size_t size , _gim_Uint32 code , gim_where where ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	if ( code != __GIM_MEM_OTHER ) {
		caller = code;
	}
	return Alloc( size , code , __GIM_NOT_HIDE , where );
}


void * 	gim_memory_obj::Alloc	( size_t size , char * id , gim_where where ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	_gim_Uint32	code;
	code = id_to_code( id );
	if ( code != __ID_COMMAND_ERROR ) {
		caller = code;
	}
	else {
		gim_error->Set( GIM_ERROR_WARNING , "gim_memory_obj::Alloc" , "%s : code not found" , id );
		caller = id_to_code( "__ID_COMMAND_ERROR" );
	}
	return Alloc( size , code , __GIM_NOT_HIDE , where );
}


void * 	gim_memory_obj::Alloc	( size_t size , gim_where where ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	return Alloc( size , __GIM_MEM_OTHER , __GIM_NOT_HIDE , where );
}


_gim_flag	gim_memory_obj::Unlock_and_free( void *  to_free ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	_gim_flag result = Check( to_free );
	if ( result == __GIM_NOT_EXIST ) 
		return __GIM_NOT_EXIST;
	Unlock( to_free );
	return Free( to_free );
}


_gim_flag	gim_memory_obj::Free	( void *  to_free ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	_gim_flag	found = __GIM_NO;
	gim_mem_list *	before = startlist;
	if ( to_free == NULL ) 
		gim_error->set( GIM_ERROR_FATAL , "gim_memory_obj::Free" , "Is not possible to free a NULL pointer" , __GIM_ERROR );
	if ( startlist == NULL )
		gim_error->set( "gim_memory_obj::Free" , 14 );
	else {
		for ( currentlist = startlist ; currentlist != NULL ; currentlist = currentlist->next ) {
			if ( ( _gim_address ) to_free == ( _gim_address )currentlist->data ) {
				found = __GIM_YES;
				if ( currentlist->lock == __GIM_MEM_LOCK )  {
					if ( currentlist->caller == __GIM_MEM_OTHER ) {
						gim_error->Set( GIM_ERROR_CRITICAL , "gim_memory_obj::Free" , "CRITICAL : You are attempting to free a  LOCKED frame." );
						gim_error->Set( GIM_ERROR_CRITICAL , "gim_memory_obj::Free" , "           [%s] index[%p] , Allocation id : %s." , metric_converter( currentlist->size ) , currentlist->data , code_to_id( currentlist->caller ) );
						gim_error->Set( GIM_ERROR_CRITICAL , "gim_memory_obj::Free" , "           You cannot free." , __GIM_ERROR );
//						tmplist = ( gim_mem_list * ) malloc ( sizeof ( gim_mem_list ) );
						return __GIM_NOT_OK;
					}
				}
				if ( ( currentlist->hide != __GIM_HIDE ) || ( Hide == __GIM_NO ) )
					gim_error->Set( GIM_ERROR_MESSAGE , "gim_memory_obj::Free" , "Free      [%s] index[%p] , Allocation id : %s" , metric_converter( currentlist->size ) , currentlist->data , code_to_id( currentlist->caller ) );
				free( currentlist->data );
				allocated -= currentlist->size;
				if ( ( currentlist->hide != __GIM_HIDE ) || ( Hide == __GIM_NO ) ) {
					if ( virt_mem == __GIM_OFF )
						gim_error->Set( GIM_ERROR_MESSAGE , "gim_memory_obj::Free" , "Total memory allocated [%d] | Free memory for the application [%lld]" , allocated , (long long)( max_allocation - allocated ) );
				}
				if ( gim_interface != NULL ) {
					if ( gim_interface->data != NULL ) {
						gim_interface->data->mem_allocated = allocated;
						gim_interface->data->mem_ratio  = (float)( (float)allocated / (float)max_allocation );
					}
				}
				before->next = currentlist->next;
				if ( currentlist->next == NULL )
					endlist = before;
				free( currentlist );
				to_free = NULL;
				return __GIM_OK;
			}
			else
				before = currentlist;
		}
		if ( found == __GIM_NO ) {
			gim_error->Set( GIM_ERROR_CRITICAL , "gim_memory_obj::Free" , "Frame NOT found : index[%p]" , to_free );
			return __GIM_NOT_OK;
		}
	}
	return __GIM_NOT_OK;
}


_gim_flag	gim_memory_obj::Check( void * to_check ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	for ( currentlist = startlist ; currentlist != NULL ; currentlist = currentlist->next ) {
		if ( (_gim_address)to_check == (_gim_address)currentlist->data )
			return __GIM_EXIST;
	}
	return __GIM_NOT_EXIST;
}

_gim_Uint32	gim_memory_obj::release_memory_list( void ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	gim_mem_list *	Next;
	_gim_Uint32	total = 0 , not_empty = 0 , total_size = 0 ;
	gim_error->set( "gim_memory_obj::release_memory_list" , 16 );
	for ( currentlist = startlist ; currentlist != NULL ; currentlist = Next ) {
		Next = currentlist->next;
		if ( currentlist->data != NULL ) {
			switch (currentlist->caller) {
				case __GIM_MEM_OTHER : {
					gim_error->Set( GIM_ERROR_WARNING , "gim_memory_obj::release_memory_list" , "Free      [%s] index[%p] __GIM_MEM_OTHER from %s:%d" , metric_converter( currentlist->size ) , currentlist->data , gim_where_file( currentlist->file ) , currentlist->line );
					total_size += currentlist->size;
					not_empty++;
					free( currentlist->data );
					free( currentlist );
					currentlist = NULL;
					break;
				}
				default : {
					gim_error->Set( GIM_ERROR_WARNING , "gim_memory_obj::release_memory_list" , "Free      [%s] index[%p] , Allocation id : %s" , metric_converter( currentlist->size ), currentlist->data , code_to_id( currentlist->caller ) );
					total_size += currentlist->size;
					not_empty++;
					free( currentlist->data );
					free( currentlist );
					currentlist = NULL;
					break;
				}
			}
		}
		else {
			if ( currentlist->caller == id_to_code( "__GIM_MEM_MEMORY_UP" ) ) {
				total -= 1;
			}
		}
		total++;
	}
	total_size += ( sizeof( gim_mem_list ) * total );
	gim_error->Set( GIM_ERROR_MESSAGE , "gim_memory_obj::destroy_list" , "Total element [%d] Not empty element [%d] Deallocated in MBytes [ %s - %d ]" , total , not_empty , metric_converter( total_size ) , total_size );
	currentlist = NULL;
	endlist = NULL;
	return total;
}


_gim_Uint32	gim_memory_obj::id_to_code( const char * id ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	_gim_Uint8 c;
	for( c = 0 ; memory_id_gim[c].code != 0xffffffff ; c++ ) {
		if ( ! ( strcmp( id , memory_id_gim[c].id ) ) )
			return memory_id_gim[c].code;
	}
	for( c = 0 ; memory_id_gkp[c].code != 0xffffffff ; c++ ) {
		if ( ! ( strcmp( id , memory_id_gkp[c].id ) ) )
			return memory_id_gkp[c].code;
	}
	for( c = 0 ; memory_id_command[c].code != 0xffffffff ; c++ ) {
		if ( ! ( strcmp( id , memory_id_command[c].id ) ) )
			return memory_id_command[c].code;
	}
	return __ID_COMMAND_ERROR;
}


char *		gim_memory_obj::code_to_id( _gim_Uint32 code ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	static char message[256];
	_gim_Uint8 c;
	for( c = 0 ; memory_id_gim[c].code != 0xffffffff ; c++ ) {
		if ( code == memory_id_gim[c].code )
			return memory_id_gim[c].id;
	}
	for( c = 0 ; memory_id_gkp[c].code != 0xffffffff ; c++ ) {
		if ( code == memory_id_gkp[c].code )
			return memory_id_gkp[c].id;
	}
	for( c = 0 ; memory_id_command[c].code != 0xffffffff ; c++ ) {
		if ( code == memory_id_command[c].code )
			return memory_id_command[c].id;
	}
	sprintf( message , "__GIM_MEM_UNKNOWN 0x%08x" , code );
	return message;
}


void		gim_memory_obj::hide( _gim_flag flag ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	if ( flag == __GIM_YES ) 
		Hide = __GIM_YES;
	if ( flag == __GIM_NO ) 
		Hide = __GIM_NO;
}


_gim_Uint32	gim_memory_obj::Memory( void ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
    FILE	* procmem;
    char	buffer[128];
	char	tmp[5][256];
	_gim_Uint32	free = 0;
	int		cached = 0;
#if defined( _WIN32 )
	{
		unsigned long long t = 0 , a = 0;
		if ( gim_win_mem_info( &t , &a ) != 0 )
			return (_gim_Uint32) -1;
		return ( a > 0xFFFFFFFFULL ) ? 0xFFFFFFFFu : (_gim_Uint32) a;
	}
#endif
    procmem = fopen( "/proc/meminfo" , "rb" );
    if ( procmem == NULL ) {
		return -1;
	}
    while ( fgets( buffer , 128 , procmem ) ) {
		gim_memory->caller = __GIM_MEM_READ_KEY;
		Lexical.tokenizer( buffer , ":kB\n" );
		strcpy( tmp[0] , Lexical.char_filter( Tok[0] , ' ' ) );
		strcpy( tmp[1] , Lexical.char_filter( Tok[1] , ' ' ) );
		get_int("MemFree", free );
		get_int("Cached" , cached );
	}
    fclose( procmem );
	free += cached;
	free *= __GIM_KB;
	return free;
}


void gim_memory_obj::Memory_update( void ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	if ( Alloc_limit == __GIM_YES ) {
		gim_error->Set( GIM_ERROR_WARNING , "gim_memory_obj::Memory_update", "Memory allocation limit activated");
		if ( ( Limit >= 0 ) && ( Limit <= 100 ) ) 
			max_allocation = (_gim_ULlong)( ( (double)gim_identity->mi->free * (double)Limit ) / 100.00 );
			gim_error->Set( GIM_ERROR_MESSAGE , "gim_memory_obj::Memory_update" , "Allocation limit setted to %d%% (%s)" , Limit , metric_converter( max_allocation ) );
	}
	else {
		gim_error->Set( GIM_ERROR_WARNING , "gim_memory_obj::Memory_update", "Memory allocation limit NOT activated");
		gim_error->Set( GIM_ERROR_WARNING , "gim_memory_obj::Memory_update" , "Allocation limit setted to 100%% (%s)" , metric_converter( gim_identity->mi->free ) );
		max_allocation = gim_identity->mi->free;
	}
}


void	gim_memory_obj::mem_alloc_limit( _gim_flag flag , _gim_Uint8 mlimit ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	Alloc_limit = flag;
	Limit = mlimit;
	Memory_update();
}

void		gim_memory_obj::set_default_lock( _gim_flag deflock ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	this->lock = deflock; 
}

void	gim_memory_obj::Vmem( _gim_flag flag ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	virt_mem = flag;
	if ( virt_mem == __GIM_ON )
		gim_error->Set( GIM_ERROR_MESSAGE , "gim_memory_obj::Vmem" , "Virtual memory enabled" );
	else if ( virt_mem == __GIM_OFF )
		gim_error->Set( GIM_ERROR_MESSAGE , "gim_memory_obj::Vmem" , "Virtual memory DISABLED" );
	else
		gim_error->Set( GIM_ERROR_CRITICAL , "gim_memory_obj::Vmem" , "Virtual memory : UNKNOWN VALUE" , __GIM_ERROR );
}


char *	gim_memory_obj::metric_converter( _gim_ULlong size ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	static char message[128];
	__GIM_CLEAR( message , 128 , char );
	if ( ( size / __GIM_MB ) >= 1 ) {
		sprintf( message , "%5llu MBytes" , (unsigned long long)( size / __GIM_MB ) );
		return message;
	}
	//~ if ( ( ( size / __GIM_MB ) >= 1 ) && ( ( size / __GIM_GB ) < 1 ) ) {
		//~ sprintf( message , "%5ld MBytes" , ( size / __GIM_MB ) );
		//~ return message;
	//~ }
	if ( ( ( size / __GIM_KB ) >= 1 ) && ( ( size / __GIM_MB ) < 1 ) ) {
		sprintf( message , "%5llu KBytes" , (unsigned long long)( size / __GIM_KB ) );
		return message;
	}
	if ( ( size / __GIM_KB ) < 1 ) {
		sprintf( message , "%5llu Bytes" , (unsigned long long)size );
		return message;
	}
	return NULL;
}


_gim_ULlong	gim_memory_obj::Max_allocable		( void ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	return max_allocation;
}


_gim_Uint32	gim_memory_obj::Allocated			( void ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	return allocated;
}


_gim_Uint32	gim_memory_obj::Allocated_peek		( void ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	return allocated_peek;
}


_gim_flag	gim_memory_obj::Virtual_memory		( void ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	return virt_mem;
}


_gim_flag	gim_memory_obj::Allocation_limit	( void ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	return Alloc_limit;
}


void		gim_memory_obj::peek_reset			( void ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	allocated_peek = 0;
}


_gim_flag	gim_memory_obj::Unlock( void * to_unlock ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	for ( currentlist = startlist ; currentlist != NULL ; currentlist = currentlist->next ) {
		if ( (_gim_address)to_unlock == (_gim_address)currentlist->data ) {
			if ( currentlist->lock == __GIM_MEM_UNLOCK ) {
				gim_error->Set( GIM_ERROR_WARNING , "gim_memory_obj::Unlock", "This frame was already Unlocked");
				return __GIM_MEM_UNLOCK;
			}
			currentlist->lock = __GIM_MEM_UNLOCK;
			gim_error->Set( "gim_memory_obj::Unlock" , "Correctly Unlocked      [%s] index[%p] , Allocation id : %s" , metric_converter( currentlist->size ) , currentlist->data , code_to_id( currentlist->caller ) );
			return __GIM_MEM_UNLOCK;
		}
	}
	gim_error->Set( GIM_ERROR_CRITICAL , "gim_memory_obj::Unlock", "Frame not found" );
	return __GIM_NOT_EXIST;
}


_gim_flag	gim_memory_obj::Lock( void * to_lock ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	for ( currentlist = startlist ; currentlist != NULL ; currentlist = currentlist->next ) {
		if ( (_gim_address)to_lock == (_gim_address)currentlist->data ) {
			if ( currentlist->lock == __GIM_MEM_LOCK ) {
				gim_error->Set( GIM_ERROR_WARNING , "gim_memory_obj::Lock", "This frame was already Locked" );
				return __GIM_MEM_LOCK;
			}
			currentlist->lock = __GIM_MEM_LOCK;
			gim_error->Set( "gim_memory_obj::Lock" , "Correctly Locked      [%s] index[%p] , Allocation id : %s" , metric_converter( currentlist->size ) , currentlist->data , code_to_id( currentlist->caller ) );
			return __GIM_MEM_LOCK;
		}
	}
	gim_error->Set( GIM_ERROR_CRITICAL , "gim_memory_obj::Lock", "Frame not found");
	return __GIM_NOT_EXIST;
}


_gim_flag	gim_memory_obj::Get_lock_status( void * to_check ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	for ( currentlist = startlist ; currentlist != NULL ; currentlist = currentlist->next ) {
		if ( (_gim_address)to_check == (_gim_address)currentlist->data ) {
			return currentlist->lock;
		}
	}
	gim_error->Set( GIM_ERROR_CRITICAL , "gim_memory_obj::Get_lock_status", "Frame not found");
	return __GIM_NOT_EXIST;
}



// ---------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------
//				MEMORY PAGE OBJ
// ---------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------



/* Layout. A page is one block of gim_memory: [page_head][block][block]...; a small block is [blk_head][data]; a big block is
   [large_head][blk_head][data]. Every header is a multiple of 16 bytes, so the data keeps the alignment of gim_memory. */
/* Standard library used on purpose: std::lock_guard on gim_global_lock(), the same lock that gim_memory_obj uses here. */
#define GIM_PAGE_GRAIN		16
#define GIM_PAGE_MAGIC_LIVE	0x50A6E5EDu
#define GIM_PAGE_MAGIC_FREE	0xF4EEF4EEu

struct gim_memory_page_obj::page_head {
	page_head *	next;
	size_t		size;		/* bytes of the whole page, header included */
	size_t		used;		/* bytes already cut from the page (the header is counted) */
	size_t		live;		/* blocks of this page that are alive */
};

struct alignas( 16 ) gim_memory_page_obj::blk_head {
	page_head *		page;	/* NULL for a big block */
	_gim_Uint32		cls;	/* class of a small block, 0 for a big one */
	_gim_Uint32		magic;	/* GIM_PAGE_MAGIC_LIVE or GIM_PAGE_MAGIC_FREE */
	const char *	file;	/* source line of the Alloc() */
	int				line;
	_gim_Uint32		size;	/* bytes asked (small blocks; a big one keeps it in large_head) */
};

struct alignas( 16 ) gim_memory_page_obj::large_head {
	large_head *	prev;
	large_head *	next;
	size_t			size;
};

static size_t gim_page_head_size( size_t head ) {
	return ( head + GIM_PAGE_GRAIN - 1 ) / GIM_PAGE_GRAIN * GIM_PAGE_GRAIN;
}


gim_memory_page_obj::gim_memory_page_obj( size_t page_size_in , size_t small_max_in ) {
	/* the sizes come from the [memory] section of gim.conf when the caller does not give them */
	if ( page_size_in == 0 ) {
		page_size_in = GIM_PAGE_DEFAULT_SIZE;
		if ( gim_conf != NULL && gim_conf->ExistKey( "memory" , "page_size_kb" ) != __GIM_NOT_EXIST ) {
			int kb = gim_conf->GetKeyINT( "memory" , "page_size_kb" );
			if ( kb > 0 )
				page_size_in = (size_t)kb * 1024;
		}
	}
	if ( small_max_in == 0 ) {
		small_max_in = GIM_PAGE_SMALL_MAX;
		if ( gim_conf != NULL && gim_conf->ExistKey( "memory" , "page_small_max" ) != __GIM_NOT_EXIST ) {
			int bytes = gim_conf->GetKeyINT( "memory" , "page_small_max" );
			if ( bytes > 0 )
				small_max_in = (size_t)bytes;
		}
	}
	if ( page_size_in < MIN_PAGE_SIZE ) {
		gim_error->Set( GIM_ERROR_WARNING , "gim_memory_page_obj::gim_memory_page_obj" , "Page size %zu is under the minimum: raised to %zu" , page_size_in , (size_t)MIN_PAGE_SIZE );
		page_size_in = MIN_PAGE_SIZE;
	}
	small_max_in = ( small_max_in + GIM_PAGE_GRAIN - 1 ) / GIM_PAGE_GRAIN * GIM_PAGE_GRAIN;
	if ( small_max_in > page_size_in / 4 )
		small_max_in = page_size_in / 4 / GIM_PAGE_GRAIN * GIM_PAGE_GRAIN;
	page_size	= page_size_in;
	small_max	= small_max_in;
	nclasses	= small_max / GIM_PAGE_GRAIN;
	pstart		= NULL;
	pcur		= NULL;
	lstart		= NULL;
	n_pages		= 0;
	n_empty		= 0;
	n_live		= 0;
	n_bytes		= 0;
	leak_report	= __GIM_NO;
	freelist	=(void **)gim_memory->Alloc( ( nclasses + 1 ) * sizeof( void * ) , __GIM_MEM_PAGE_ADD , __GIM_HIDE );
	if ( freelist == NULL ) {
		gim_error->Set( GIM_ERROR_FATAL , "gim_memory_page_obj::gim_memory_page_obj" , "Failed during the allocation of the free lists" );
		return;
	}
	add_page();
	gim_error->Set( GIM_ERROR_MESSAGE , "gim_memory_page_obj::gim_memory_page_obj" , "Memory page pool ready: page %zu bytes, small blocks up to %zu bytes" , page_size , small_max );
}


gim_memory_page_obj::~gim_memory_page_obj() {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	if ( n_live != 0 )
		gim_error->Set( GIM_ERROR_WARNING , "gim_memory_page_obj::~gim_memory_page_obj" , "%zu blocks were still alive: released with the pool" , n_live );
	release_all();
	if ( freelist != NULL )
		gim_memory->Free( freelist );
	freelist = NULL;
}


gim_memory_page_obj::page_head * gim_memory_page_obj::add_page( void ) {
	page_head * pg = (page_head *)gim_memory->Alloc( page_size , __GIM_MEM_PAGE_ADD , __GIM_HIDE );
	if ( pg == NULL ) {
		gim_error->Set( GIM_ERROR_CRITICAL , "gim_memory_page_obj::add_page" , "Failed during the allocation of a new page" );
		return NULL;
	}
	pg->next	= NULL;
	pg->size	= page_size;
	pg->used	= gim_page_head_size( sizeof( page_head ) );
	pg->live	= 0;
	if ( pcur != NULL )
		pcur->next = pg;
	else
		pstart = pg;
	pcur = pg;
	n_pages++;
	n_empty++;
	return pg;
}


void gim_memory_page_obj::release_page( page_head * pg ) {
	/* the free blocks of this page are in the lists: take them out before the page goes away */
	for ( size_t c = 1 ; c <= nclasses ; c++ ) {
		void ** link = &freelist[ c ];
		while ( *link != NULL ) {
			char * node = (char *)*link;
			if ( node >= (char *)pg && node < (char *)pg + pg->size )
				*link = *(void **)node;
			else
				link = (void **)node;
		}
	}
	page_head * before = NULL;
	for ( page_head * p = pstart ; p != NULL ; before = p , p = p->next ) {
		if ( p == pg ) {
			if ( before != NULL )
				before->next = p->next;
			else
				pstart = p->next;
			if ( pcur == p )
				pcur = before;
			break;
		}
	}
	n_pages--;
	n_empty--;
	gim_memory->Free( pg );
}


size_t gim_memory_page_obj::report_live( void ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	size_t found = 0;
	if ( n_live == 0 )
		return 0;
	/* the blocks of a page are cut one after the other: the class of each one gives the position of the next */
	for ( page_head * pg = pstart ; pg != NULL ; pg = pg->next ) {
		size_t off = gim_page_head_size( sizeof( page_head ) );
		while ( off < pg->used ) {
			blk_head * blk = (blk_head *)( (char *)pg + off );
			size_t bytes = (size_t)blk->cls * GIM_PAGE_GRAIN;
			if ( blk->magic == GIM_PAGE_MAGIC_LIVE ) {
				gim_error->Set( GIM_ERROR_WARNING , "gim_memory_page_obj::report_live" , "Still alive [%zu byte] index[%p] from %s:%d" , (size_t)blk->size , (void *)( blk + 1 ) , gim_where_file( blk->file ) , blk->line );
				found++;
			}
			off += sizeof( blk_head ) + bytes;
		}
	}
	for ( large_head * lh = lstart ; lh != NULL ; lh = lh->next ) {
		blk_head * blk = (blk_head *)( lh + 1 );
		gim_error->Set( GIM_ERROR_WARNING , "gim_memory_page_obj::report_live" , "Still alive [%zu byte] index[%p] from %s:%d" , lh->size , (void *)( blk + 1 ) , gim_where_file( blk->file ) , blk->line );
		found++;
	}
	return found;
}


void gim_memory_page_obj::release_all( void ) {
	if ( leak_report == __GIM_YES )
		report_live();
	page_head * pg = pstart;
	while ( pg != NULL ) {
		page_head * next = pg->next;
		gim_memory->Free( pg );
		pg = next;
	}
	large_head * lh = lstart;
	while ( lh != NULL ) {
		large_head * next = lh->next;
		gim_memory->Free( lh );
		lh = next;
	}
	pstart = NULL;
	pcur = NULL;
	lstart = NULL;
	n_pages = 0;
	n_empty = 0;
	n_live = 0;
	n_bytes = 0;
	if ( freelist != NULL )
		memset( freelist , 0 , ( nclasses + 1 ) * sizeof( void * ) );
}


void gim_memory_page_obj::Reset( void ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	release_all();
	add_page();
}


void * gim_memory_page_obj::alloc_large( size_t size , gim_where where ) {
	char * raw = (char *)gim_memory->Alloc( sizeof( large_head ) + sizeof( blk_head ) + size , __GIM_MEM_PAGE_ADD , __GIM_HIDE );
	if ( raw == NULL )
		return NULL;
	large_head * lh = (large_head *)raw;
	lh->prev = NULL;
	lh->next = lstart;
	lh->size = size;
	if ( lstart != NULL )
		lstart->prev = lh;
	lstart = lh;
	blk_head * blk = (blk_head *)( lh + 1 );
	blk->page	= NULL;
	blk->cls	= 0;
	blk->magic	= GIM_PAGE_MAGIC_LIVE;
	blk->file	= where.file;
	blk->line	= where.line;
	n_live++;
	n_bytes += size;
	return blk + 1;
}


_gim_flag gim_memory_page_obj::free_large( blk_head * blk ) {
	large_head * lh = (large_head *)blk - 1;
	if ( lh->prev != NULL )
		lh->prev->next = lh->next;
	else
		lstart = lh->next;
	if ( lh->next != NULL )
		lh->next->prev = lh->prev;
	blk->magic = GIM_PAGE_MAGIC_FREE;
	n_live--;
	n_bytes -= lh->size;
	return gim_memory->Free( lh );
}


void * gim_memory_page_obj::Alloc( size_t size , gim_where where ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	if ( freelist == NULL )
		return NULL;
	if ( size == 0 ) {
		gim_error->Set( GIM_ERROR_WARNING , "gim_memory_page_obj::Alloc" , "A block of size 0 was requested" );
		return NULL;
	}
	if ( size > small_max )
		return alloc_large( size , where );

	size_t cls = ( size + GIM_PAGE_GRAIN - 1 ) / GIM_PAGE_GRAIN;
	size_t bytes = cls * GIM_PAGE_GRAIN;
	void * node = freelist[ cls ];
	if ( node != NULL ) {
		/* a block that came back: it is not clean */
		blk_head * blk = (blk_head *)node - 1;
		freelist[ cls ] = *(void **)node;
		if ( blk->page->live == 0 )
			n_empty--;
		blk->page->live++;
		blk->magic = GIM_PAGE_MAGIC_LIVE;
		memset( node , 0 , bytes );
		blk->file = where.file;
		blk->line = where.line;
		blk->size = (_gim_Uint32)size;
		n_live++;
		n_bytes += bytes;
		return node;
	}
	/* a new block, cut from the last page (the page is zero there) */
	size_t total = sizeof( blk_head ) + bytes;
	if ( pcur == NULL || pcur->used + total > pcur->size ) {
		if ( add_page() == NULL )
			return NULL;
	}
	blk_head * blk = (blk_head *)( (char *)pcur + pcur->used );
	pcur->used += total;
	if ( pcur->live == 0 )
		n_empty--;
	pcur->live++;
	blk->page	= pcur;
	blk->cls	= (_gim_Uint32)cls;
	blk->magic	= GIM_PAGE_MAGIC_LIVE;
	blk->file	= where.file;
	blk->line	= where.line;
	blk->size	= (_gim_Uint32)size;
	n_live++;
	n_bytes += bytes;
	return blk + 1;
}


_gim_flag gim_memory_page_obj::Free( void * to_free ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	if ( to_free == NULL ) {
		gim_error->Set( GIM_ERROR_WARNING , "gim_memory_page_obj::Free" , "Is not possible to free a NULL pointer" );
		return __GIM_NOT_OK;
	}
	blk_head * blk = (blk_head *)to_free - 1;
	if ( blk->magic != GIM_PAGE_MAGIC_LIVE ) {
		gim_error->Set( GIM_ERROR_CRITICAL , "gim_memory_page_obj::Free" , "Not a live block of the pool (double Free or foreign pointer) : index[%p]" , to_free );
		return __GIM_NOT_OK;
	}
	if ( blk->page == NULL )
		return free_large( blk );

	page_head * pg = blk->page;
	blk->magic = GIM_PAGE_MAGIC_FREE;
	*(void **)to_free = freelist[ blk->cls ];
	freelist[ blk->cls ] = to_free;
	n_live--;
	n_bytes -= (size_t)blk->cls * GIM_PAGE_GRAIN;
	pg->live--;
	/* a page with no live block is given back, but one empty page is always kept as a spare */
	if ( pg->live == 0 ) {
		n_empty++;
		if ( n_empty > 1 )
			release_page( pg );
	}
	return __GIM_OK;
}


size_t gim_memory_page_obj::pages( void ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	return n_pages;
}

size_t gim_memory_page_obj::capacity( void ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	return n_pages * page_size;
}

size_t gim_memory_page_obj::live_blocks( void ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	return n_live;
}

size_t gim_memory_page_obj::live_bytes( void ) {
	std::lock_guard<std::recursive_mutex> gim_guard_( gim_global_lock() );
	return n_bytes;
}
	
