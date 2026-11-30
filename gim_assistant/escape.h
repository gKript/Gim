//
//  escape.h  -  text of the conversation stored in the Gim database (gim_assistant, fase 2)
//
//  A message is stored as printable text only (the database refuses control characters):
//    backslash -> \\      new line -> \n      tab -> \t      carriage return -> \r
//    other control characters and DEL -> \xHH
//    valid UTF-8 letters are kept as they are; a byte that is not part of a valid UTF-8 character -> \xHH
//  The decoding gives back exactly the bytes of the message.
//  A stored text is cut in parts of at most max characters: a unit is never cut (an escape stays whole).
//
#ifndef _GIM_ASSISTANT_ESCAPE_H_
#define _GIM_ASSISTANT_ESCAPE_H_

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "gim.h"	// after the standard headers: gim.h defines min and max as macros

/* length of the UTF-8 character starting at p (n bytes left), 0 when it is not a valid character.
   C1 control characters (U+0080..U+009F) are not valid here: the database refuses them. */
static size_t assist_utf8_len( const unsigned char * p , size_t left ) {
	unsigned char c = p[ 0 ];
	size_t len = 0;
	unsigned char lo = 0x80 , hi = 0xBF;
	if ( c < 0x80 ) return 1;
	if ( ( c >= 0xC2 ) && ( c <= 0xDF ) ) { len = 2; if ( c == 0xC2 ) lo = 0xA0; }	/* C2 80..9F are the C1 controls */
	else if ( ( c >= 0xE0 ) && ( c <= 0xEF ) ) { len = 3; if ( c == 0xE0 ) lo = 0xA0; if ( c == 0xED ) hi = 0x9F; }
	else if ( ( c >= 0xF0 ) && ( c <= 0xF4 ) ) { len = 4; if ( c == 0xF0 ) lo = 0x90; if ( c == 0xF4 ) hi = 0x8F; }
	else return 0;
	if ( left < len ) return 0;
	if ( ( p[ 1 ] < lo ) || ( p[ 1 ] > hi ) ) return 0;
	for ( size_t k = 2 ; k < len ; k++ )
		if ( ( p[ k ] < 0x80 ) || ( p[ k ] > 0xBF ) ) return 0;
	return len;
}

/* Encodes n bytes of the message. Returns false only if out cannot hold the text. */
static bool assist_escape( const char * in , size_t n , gim_string_obj & out ) {
	out.clean();
	const unsigned char * p = (const unsigned char *) in;
	size_t i = 0;
	while ( i < n ) {
		unsigned char c = p[ i ];
		if ( c == '\\' )        { out.cat( "\\\\" ); i++; continue; }
		if ( c == '\n' )        { out.cat( "\\n" ); i++; continue; }
		if ( c == '\t' )        { out.cat( "\\t" ); i++; continue; }
		if ( c == '\r' )        { out.cat( "\\r" ); i++; continue; }
		if ( ( c < 0x20 ) || ( c == 0x7F ) ) {
			char esc[ 8 ];
			snprintf( esc , sizeof( esc ) , "\\x%02X" , c );
			out.cat( esc ); i++; continue;
		}
		if ( c < 0x80 ) {
			char one[ 2 ] = { (char) c , '\0' };
			out.cat( one ); i++; continue;
		}
		size_t len = assist_utf8_len( p + i , n - i );
		if ( len == 0 ) {
			char esc[ 8 ];
			snprintf( esc , sizeof( esc ) , "\\x%02X" , c );
			out.cat( esc ); i++; continue;
		}
		for ( size_t k = 0 ; k < len ; k++ ) {
			char one[ 2 ] = { (char) p[ i + k ] , '\0' };
			out.cat( one );
		}
		i += len;
	}
	return true;
}

/* Decodes a stored text back to the bytes of the message. Returns false on an escape that is not valid. */
static bool assist_unescape( const char * in , size_t n , gim_string_obj & out ) {
	out.clean();
	size_t i = 0;
	while ( i < n ) {
		if ( in[ i ] != '\\' ) {
			char one[ 2 ] = { in[ i ] , '\0' };
			out.cat( one ); i++; continue;
		}
		if ( i + 1 >= n ) return false;
		char e = in[ i + 1 ];
		if ( e == '\\' ) { out.cat( "\\" ); i += 2; continue; }
		if ( e == 'n' )  { out.cat( "\n" ); i += 2; continue; }
		if ( e == 't' )  { out.cat( "\t" ); i += 2; continue; }
		if ( e == 'r' )  { out.cat( "\r" ); i += 2; continue; }
		if ( ( e == 'x' ) && ( i + 3 < n ) && isxdigit( (unsigned char) in[ i + 2 ] ) && isxdigit( (unsigned char) in[ i + 3 ] ) ) {
			unsigned int v = 0;
			sscanf( in + i + 2 , "%2x" , &v );
			char one[ 2 ] = { (char) v , '\0' };
			out.cat( one ); i += 4; continue;
		}
		return false;
	}
	return true;
}

/* Calls part(ctx, text, len) for each part of an escaped text, every part at most max characters.
   The parts are cut between units: a unit is one character, or an escape (\\ \n \t \r \xHH) kept whole.
   Returns false when a unit is longer than max (cannot happen with max >= 4). */
typedef void (*assist_part_fn)( void * ctx , const char * text , size_t len );

static bool assist_for_each_part( const char * esc , size_t n , size_t max , assist_part_fn part , void * ctx ) {
	if ( max < 4 ) return false;
	size_t start = 0 , cur = 0 , i = 0;
	while ( i < n ) {
		size_t unit = 1;
		if ( esc[ i ] == '\\' )
			unit = ( ( i + 1 < n ) && ( esc[ i + 1 ] == 'x' ) ) ? 4 : 2;
		if ( cur + unit > max ) {
			part( ctx , esc + start , cur );
			start = i;
			cur = 0;
		}
		cur += unit;
		i += unit;
	}
	if ( cur > 0 )
		part( ctx , esc + start , cur );
	return true;
}

#endif /* _GIM_ASSISTANT_ESCAPE_H_ */
