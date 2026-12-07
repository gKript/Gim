//
//  gim_process.h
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

/*!	\file		gim_process.h
	\brief		Runs another program and reads what it writes (gim_process_obj).
*/

#ifndef _GIM_PROCESS_H_
#define _GIM_PROCESS_H_

	#include "gim_base_header.h"

	/*! How a run ended. */
	enum gim_process_result {
		GIM_PROCESS_EXITED = 0 ,	/*!< the program ran and ended: see the exit code */
		GIM_PROCESS_NOT_STARTED ,	/*!< not found, not allowed, or the line is too long */
		GIM_PROCESS_STOPPED			/*!< a stop request (gim->signals) arrived: the program was killed */
	};

	/*! Receives one line written by the program, without the end of line. */
	typedef void ( * gim_process_line_fn )( const char * line , void * data );

	/*!	\class	gim_process_obj
		\brief	Runs a program and waits for it.

		- argv[0] is the program (searched in the PATH), the others are its arguments, ended by NULL.
		- No shell in the middle: every argument arrives as it is written, so >, |, & and * are ordinary characters.
		- What the program writes on stdout and on stderr arrives together, line by line, while it runs.
		- The program has no input: it reads an empty file.
		- Windows: .bat and .cmd files are refused (they would pass through cmd.exe). Texts are read as UTF-8.
		- Linux: written, not tried yet.
	*/
	class gim_process_obj {
		public:
			/*! @param code the exit code when the result is GIM_PROCESS_EXITED, -1 otherwise */
			static gim_process_result	run( char * const argv[] , gim_process_line_fn fn , void * data , int & code );
	};

	typedef class gim_process_obj	_gim_process;

#endif /* _GIM_PROCESS_H_ */
