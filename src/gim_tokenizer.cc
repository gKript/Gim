//
//  gim_tokenizer.cc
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

#include "../include/gim_tokenizer.h"

/* A letter at position pos of the (lower cased) text: returns its length in bytes, 0 when it is not a letter.
   a-z is 1 byte. The accented letters a grave, e grave, e acute, i grave, o grave, u grave are C3 A0, C3 A8, C3 A9,
   C3 AC, C3 B2, C3 B9 in UTF-8: 2 bytes. Any other byte is not a letter. */
static _gim_Uint32 tok_letter_len( gim_string_obj & text , _gim_Uint32 pos ) {
	unsigned char c = (unsigned char) text.at( pos );
	if ( ( c >= 'a' ) && ( c <= 'z' ) )
		return 1;
	if ( ( c == 0xC3 ) && ( pos + 1 < text.size() ) ) {
		unsigned char b = (unsigned char) text.at( pos + 1 );
		if ( ( b == 0xA0 ) || ( b == 0xA8 ) || ( b == 0xA9 ) || ( b == 0xAC ) || ( b == 0xB2 ) || ( b == 0xB9 ) )
			return 2;
	}
	return 0;
}

void gim_tokenizer_obj::set_line( const char * line ) {
	text.set( ( line != NULL ) ? line : "" );
	text.lower();
	pos = 0;
}

_gim_flag gim_tokenizer_obj::next_word( gim_string_obj & out ) {
	out.clean();
	bool has_letter = false;	/* the word being read has at least one letter */
	bool prev_letter = false;	/* the character just read is a letter */
	_gim_Uint32 n = text.size();
	while ( pos < n ) {
		_gim_Uint32 len = tok_letter_len( text , pos );
		if ( len > 0 ) {
			for ( _gim_Uint32 k = 0 ; k < len ; k++ ) {
				char one[ 2 ] = { text.at( pos + k ) , '\0' };
				out.cat( one );
			}
			pos += len;
			has_letter = true;
			prev_letter = true;
			continue;
		}
		char c = text.at( pos );
		pos++;
		if ( c == '\'' ) {
			out.cat( "'" );
			bool ends_word = prev_letter;	/* an apostrophe after a letter ends the word: l'albero -> l' , albero */
			prev_letter = false;
			if ( ends_word )
				return __GIM_OK;
			continue;
		}
		/* any other character is a separator */
		prev_letter = false;
		if ( out.size() > 0 ) {
			if ( has_letter )
				return __GIM_OK;
			out.clean();		/* only apostrophes: not a word */
		}
	}
	if ( has_letter )
		return __GIM_OK;
	out.clean();
	return __GIM_NOT_OK;
}
