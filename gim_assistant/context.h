//
//  context.h  -  the conversation kept in memory for one run of gim_assistant (fase 3)
//
//  The context is a list of lines, one per message or reply:  "U:<text>"  and  "M:<text>"  (the text escaped as in
//  escape.h, so one line each). A turn is a pair U + M. The size of the context is its length in bytes, and it never
//  goes over the limit, except for the message being answered, which is checked on its own.
//  When the limit is reached the oldest turns are removed: the caller prints a warning for each one.
//
#ifndef _GIM_ASSISTANT_CONTEXT_H_
#define _GIM_ASSISTANT_CONTEXT_H_

#include "gim.h"

/* a line of the context: its role ('U' or 'M'), the escaped text and its length */
typedef void (*assist_line_fn)( void * c , char role , const char * escaped , size_t len );

class assist_context {
	public:
		assist_context( size_t limit_bytes ) : limit( limit_bytes ) {
			lines.clean();
		}
		size_t limit_bytes( void ) {
			return limit;
		}
		/* bytes of the context, lines included */
		size_t size( void ) {
			return lines.size();
		}
		/* Calls fn(c, role, escaped text, length) for each line, the oldest first. role is 'U' or 'M'. */
		void for_each_line( assist_line_fn fn , void * c ) {
			gim_string_obj line;
			line.clean();
			for ( size_t i = 0 ; i < lines.size() ; i++ ) {
				char ch = lines.at( (_gim_Uint32) i );
				if ( ch != '\n' ) {
					char one[ 2 ] = { ch , '\0' };
					line.cat( one );
					continue;
				}
				if ( line.size() >= 2 )
					fn( c , line.c_str()[ 0 ] , line.c_str() + 2 , line.size() - 2 );
				line.clean();
			}
		}
		/* number of turns (U lines) in the context */
		int turns( void ) {
			int n = 0;
			for ( size_t i = 0 ; i < lines.size() ; i++ )
				if ( ( lines.at( (_gim_Uint32) i ) == 'U' ) && ( ( i == 0 ) || ( lines.at( (_gim_Uint32) i - 1 ) == '\n' ) ) )
					n++;
			return n;
		}
		/* true when one line of this length (the role and the new line included) can be in the context at all */
		bool fits( size_t text_len ) {
			return ( text_len + 3 ) <= limit;
		}
		/* Makes room for extra more bytes: removes the oldest turns while the context would go over the limit.
		   With protect_last the last turn is kept (the message being answered).
		   Returns the number of turns removed. */
		int make_room( size_t extra , bool protect_last ) {
			int removed = 0;
			while ( ( lines.size() + extra > limit ) && ( turns() > ( protect_last ? 1 : 0 ) ) ) {
				drop_oldest_turn();
				removed++;
			}
			return removed;
		}
		/* Adds a line: role 'U' or 'M', and the text already escaped (one line, no new line inside). */
		void add( char role , const char * escaped ) {
			lines.cat( role == 'U' ? "U:" : "M:" );
			lines.cat( escaped );
			lines.cat( "\n" );
		}
		/* Removes the last line (used when a reply does not fit: it is not kept). */
		void drop_last_line( void ) {
			size_t end = lines.size();
			if ( end == 0 )
				return;
			size_t start = 0;		/* the last line ends with a new line: look for the one before it */
			for ( int i = (int) end - 2 ; i >= 0 ; i-- )
				if ( lines.at( (_gim_Uint32) i ) == '\n' ) {
					start = (size_t) i + 1;
					break;
				}
			lines.erase( (_gim_Uint32) start , (_gim_Uint32) ( end - start ) );
		}
	private:
		/* removes the first two lines: the oldest turn is a U line followed by its M line */
		void drop_oldest_turn( void ) {
			for ( int lines_gone = 0 ; lines_gone < 2 && lines.size() > 0 ; lines_gone++ ) {
				int p = lines.pos_of( "\n" );
				if ( p < 0 ) {
					lines.clean();
					return;
				}
				lines.erase( 0 , (_gim_Uint32) ( p + 1 ) );
			}
		}
		gim_string_obj	lines;
		size_t			limit;
};

#endif /* _GIM_ASSISTANT_CONTEXT_H_ */
