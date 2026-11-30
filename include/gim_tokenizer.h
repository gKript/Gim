//
//  gim_tokenizer.h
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
/*!     \file       gim_tokenizer.h
		\brief      Splits Italian text into words. Same rules as estrai_parole() of the vocabulary script
					(gim_tokenizer, SYNC/ROADMAP_ASSISTENTE.md, fase 1):
					  - the text is lower case first (Latin-1 letters included, see gim_string_obj::lower());
					  - a word is a run of the letters a-z and of the accented letters a grave, e grave, e acute,
					    i grave, o grave, u grave (UTF-8), and of the apostrophe;
					  - an apostrophe that follows a letter ends the word (l'albero -> "l'" and "albero");
					  - every other character is a separator;
					  - a word with no letter (only apostrophes) is dropped.
*/

#ifndef _GIM_TOKENIZER_H_
#define _GIM_TOKENIZER_H_

	#include "gim_base_header.h"
	#include "gim_string.h"

	/*! \class		gim_tokenizer_obj
		\brief		Gives the words of a line, one at a time.

		Usage:
		\code
		gim_tokenizer_obj tok;
		tok.set_line( "l'albero e l'orso" );
		gim_string_obj word;
		while ( tok.next_word( word ) == __GIM_OK ) { ... }   // l' , albero , e , l' , orso
		\endcode

		The line is copied: the one passed to set_line() may be freed at once.
		Not thread-safe: one object per thread.
	*/
	class gim_tokenizer_obj {
		public:
			/*! Sets the line to split and starts from its first character.
				\param line	the text (UTF-8); it is copied and lower cased
			*/
			void			set_line	( const char * line );
			/*! Gives the next word of the line.
				\param out	receives the word (replaces what it had)
				\return		__GIM_OK when a word was found, __GIM_NOT_OK at the end of the line
			*/
			_gim_flag		next_word	( gim_string_obj & out );
		private:
			gim_string_obj	text;		/*!< the line, lower cased */
			_gim_Uint32		pos;		/*!< position of the next character to read */
	};

#endif /* _GIM_TOKENIZER_H_ */
