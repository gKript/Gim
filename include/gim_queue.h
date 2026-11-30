//
//  gim_queue.h
//
//  Gim - Generic Information Manager
//  A thread-safe FIFO queue of pointers: one thread puts items in, another takes them out.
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

/*!     \file       gim_queue.h
		\brief      Copyright (C) 2002-2026<BR>
				    Danilo Zannoni (AsYntote) - Corrado Tumiati (SkyMatrix)<BR>
					Released under the terms of the GNU General Public License v3<BR>
					[ https://www.gnu.org/licenses/gpl-3.0.html ]
*/

#ifndef _GIM_QUEUE_OBJ_H_
#define _GIM_QUEUE_OBJ_H_

	#include "gim_custom_type.h"

	/*!	\class		gim_queue_obj
		\brief		A thread-safe FIFO queue of pointers.

					Items are stored in a gim_list_obj, protected by a lock. push() adds an item at the end,
					pop() takes the first one and waits at most the timeout you give, so that the consumer
					can do other work when nothing arrives. close() tells the consumer that no more items
					will come; the items already in the queue are still delivered.

					Ownership: the queue stores the pointers only. The caller allocates each item and frees it
					after pop() returns it.

		\code
		gim_queue_obj q;
		// producer thread:
		q.push( item );
		// consumer thread:
		void * item = NULL;
		if ( q.pop( &item , 100 ) == __GIM_OK ) { ... }   // waits at most 100 ms
		q.close();
		\endcode
	*/
	class gim_queue_obj {
		public:
			/*!	Builds an empty, open queue. */
			gim_queue_obj();

			/*!	Frees the queue. It does not free the items: they belong to the caller. */
			~gim_queue_obj();

			/*!	Adds an item at the end of the queue.
				\param	item	the pointer to add (not copied, not freed)
				\return	__GIM_OK, or __GIM_NOT_OK if the queue is closed or the item cannot be added
			*/
			_gim_flag		push		( void * item );

			/*!	Takes the first item, waiting at most timeout_ms milliseconds for one to arrive.
				\param	item		where the pointer of the item is stored
				\param	timeout_ms	the longest wait in milliseconds; 0 means do not wait
				\return	__GIM_OK if an item was taken; __GIM_NOT_OK on timeout, or if the queue is closed and empty
			*/
			_gim_flag		pop			( void ** item , _gim_int32 timeout_ms );

			/*!	Closes the queue: push() is refused from now on. pop() returns the items left, then __GIM_NOT_OK.
				Threads waiting in pop() are woken up.
			*/
			void			close		( void );

			/*!	Tells whether close() was called.
				\return	__GIM_YES if the queue is closed (items may still be waiting), __GIM_NO otherwise
			*/
			_gim_flag		is_closed	( void );

			/*!	Number of items waiting in the queue.
				\return	the number of items
			*/
			_gim_Uint32		size		( void );

		private:
			/*!	\brief	The lock, the condition variable, the list and the closed flag: defined in gim_queue.cc. */
			struct gim_queue_private;
			gim_queue_private *	priv;

			gim_queue_obj( const gim_queue_obj & );
			gim_queue_obj & operator=( const gim_queue_obj & );
	};

#endif	//_GIM_QUEUE_OBJ_H_
