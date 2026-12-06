//
//  gim_getopt.cc
//
//  Gim - Generic Information Manager
//  Version 2.4-1  -  Milestone 2.5
//  Creator - asyntote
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
// Gim is developed with Anjuta version 1.2.4  - 2.32.1.1
//


/*!     \file       gim_getopt.cc
		\brief      Copyright (C) 2002-2026<BR>
				    Danilo Zannoni (AsYntote) - Corrado Tumiati (SkyMatrix)<BR>
					Released under the terms of the GNU General Public License v3<BR>
					[ https://www.gnu.org/licenses/gpl-3.0.html ]
*/

#include    "../include/gim_base_header.h"
#include    "../include/gim_getopt.h"

void	gim_getopt_obj::setopt( const char * useropt ) {
	strcpy( options , useropt );
}


/* Empties both lists. Each argument was copied with strdup(), so it is freed here, before the items.
   destroy_list() is called only on a non empty list: on an empty one it only logs a warning. */
void	gim_getopt_obj::clear_lists( void ) {
	_gim_list * lists[ 2 ] = { optlist , errlist };
	for ( int l = 0 ; l < 2 ; l++ ) {
		_gim_Uint32 n = lists[ l ]->items();
		if ( n == 0 )
			continue;
		lists[ l ]->rewind();
		for ( _gim_Uint32 i = 0 ; i < n ; i++ ) {
			_gim_option * item = (_gim_option *) lists[ l ]->get_item();
			if ( item != NULL ) {
				free( item->argument );
				item->argument = NULL;
			}
			if ( i + 1 < n )
				lists[ l ]->next_item();
		}
		lists[ l ]->destroy_list();
	}
}


void	gim_getopt_obj::scanopt( int argc, char * const argv[] ) {
	_gim_option *  temp_opt = NULL;
	char c;

	/* a new scan replaces the results of the previous one: the lists describe this call only */
	clear_lists();

	/* getopt() keeps its position in optind between calls: a new scan must start from the first argument,
	   otherwise a second object (or a second call) finds nothing after the first scan */
	optind = 1;

	while ( ( c = getopt ( argc , argv , options )) != -1 ) {
		temp_opt = (_gim_option *)gim_memory->Alloc ( sizeof( _gim_option ) , __GIM_GETOPT_ITEM , __GIM_HIDE  );
		temp_opt->option = c;
		if ( optarg == NULL ) 
			temp_opt->argument = NULL;
		else
			temp_opt->argument = strdup( optarg );
		temp_opt->opterror = optopt;
//		printf( "opt %c - arg %s - optopt %X\n" , c , optarg , optopt );
//		printf( "opt %c - arg %s - optopt %X\n" , temp_opt->option , temp_opt->argument , temp_opt->opterror );
		if ( ( c != '?' ) && ( c != ':' ) ) {
			temp_opt->status = __GIM_OPT_OK;
			optlist->add_item( temp_opt );
		}
		else {
			temp_opt->option = optopt;
			if ( options[0] == ':' ) {
				if ( c == ':' ) 
					temp_opt->status = __GIM_OPT_NO_ARG;
				if ( c == '?' )
					temp_opt->status = __GIM_OPT_UNKNOWN;
			}
			else {
				/* without the leading ':' a missing value and an unknown option are both __GIM_OPT_NOT_OK */
				temp_opt->status = __GIM_OPT_NOT_OK;
			}
			errlist->add_item( temp_opt );
		}
	}
}


void	gim_getopt_obj::scanopt( int argc, char * const argv[] , const char * useropt ) {
	setopt( useropt );
	scanopt( argc , argv );
}


gim_option_item *   gim_getopt_obj::getoption( void ) {
	return (gim_option_item *)optlist->get_item();
}


gim_option_item *   gim_getopt_obj::geterror( void ) {
	return (gim_option_item *)errlist->get_item();
}


void	gim_getopt_obj::nextoption( void ) {
	optlist->next_item();
}


void	gim_getopt_obj::nexterror( void ) {
	errlist->next_item();
}


_gim_Uint32	gim_getopt_obj::opt_members( void ) {
	return  optlist->items();
}


_gim_Uint32	gim_getopt_obj::err_members( void ) {
	return  errlist->items();
}


void	gim_getopt_obj::rewind( void ) {
	optlist->rewind();
	errlist->rewind();
}


_gim_flag   gim_getopt_obj::errors_present( void ) {
	if ( err_members() )
		return __GIM_YES;
	return __GIM_NO;
}


_gim_flag   gim_getopt_obj::search( char opt ) {
	optlist->backup();
	optlist->rewind();
	for( ; optlist->get_item() != NULL ; optlist->next_item() ) {
		_gim_option * tmp = (_gim_option *)optlist->get_item();
		if ( tmp->option == opt ) {
			optlist->restore();
			return __GIM_YES;
		}
	}
	return __GIM_NO;
}



