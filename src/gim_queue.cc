//
//  gim_queue.cc
//
//  Gim - Generic Information Manager
//  See gim_queue.h.
//
/*#############################################################################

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

/*!     \file       gim_queue.cc
		\brief      Copyright (C) 2002-2026<BR>
				    Danilo Zannoni (AsYntote) - Corrado Tumiati (SkyMatrix)<BR>
					Released under the terms of the GNU General Public License v3<BR>
					[ https://www.gnu.org/licenses/gpl-3.0.html ]
*/

/* Standard headers first: gim_sha512.h defines a min() macro that breaks them if included later.
   Standard library used here on purpose: Gim has no lock or condition variable of its own yet
   (gim_log and gim_gkfp_file_data use std::mutex too). A gim_mutex class is the planned fix. */
#include <chrono>
#include <condition_variable>
#include <mutex>

#include "../include/gim_queue.h"
#include "../include/gim_error.h"
#include "../include/gim_list.h"

/* the state of the queue: the list keeps the pointers, the lock protects the list */
struct gim_queue_obj::gim_queue_private {
	gim_list_obj *				list;
	bool						closed;
	std::mutex					lock;
	std::condition_variable		changed;
};

gim_queue_obj::gim_queue_obj() {
	priv = new gim_queue_private;
	priv->list = new gim_list_obj;
	priv->closed = false;
}

gim_queue_obj::~gim_queue_obj() {
	delete priv->list;
	delete priv;
}

_gim_flag	gim_queue_obj::push( void * item ) {
	{
		std::lock_guard< std::mutex > guard( priv->lock );
		if ( priv->closed ) {
			gim_error->set( GIM_ERROR_WARNING , "gim_queue_obj::push" , "push on a closed queue: item discarded" , __GIM_NOT_OK );
			return __GIM_NOT_OK;
		}
		if ( priv->list->add_item( item ) != __GIM_OK )
			return __GIM_NOT_OK;
	}
	priv->changed.notify_one();
	return __GIM_OK;
}

_gim_flag	gim_queue_obj::pop( void ** item , _gim_int32 timeout_ms ) {
	std::unique_lock< std::mutex > guard( priv->lock );
	if ( timeout_ms > 0 )
		priv->changed.wait_for( guard , std::chrono::milliseconds( timeout_ms ) ,
			[ this ]() { return priv->list->items() > 0 || priv->closed; } );
	if ( priv->list->items() == 0 )
		return __GIM_NOT_OK;
	*item = priv->list->get_item( 1 );
	priv->list->del_item( 1 );
	return __GIM_OK;
}

void		gim_queue_obj::close( void ) {
	{
		std::lock_guard< std::mutex > guard( priv->lock );
		priv->closed = true;
	}
	priv->changed.notify_all();
}

_gim_flag	gim_queue_obj::is_closed( void ) {
	std::lock_guard< std::mutex > guard( priv->lock );
	return priv->closed ? __GIM_YES : __GIM_NO;
}

_gim_Uint32	gim_queue_obj::size( void ) {
	std::lock_guard< std::mutex > guard( priv->lock );
	return priv->list->items();
}
