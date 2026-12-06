//
// gim_lexical.cc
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

/*!     \file       gim_lexical.cc
		\brief      Copyright (C) 2002-2026<BR>
				    Danilo Zannoni (AsYntote) - Corrado Tumiati (SkyMatrix)<BR>
					Released under the terms of the GNU General Public License v3<BR>
					[ https://www.gnu.org/licenses/gpl-3.0.html ]
*/

#include "../include/gim_lexical.h"
#include "../include/gim_file.h"

prsr_lexical_class	Lexical;
char 				Tok[20][GIM_PRSR_VALUE_MAX + 1];
SyntaxCoerence_obj	Syntax;
static int			tokenizer_failed = 0;	/* set by tokenizer(), checked by scan(): an error of the tokenizer must stop the reading */

char * 	prsr_lexical_class::get_line( FILE * fp ) {
	static char line[PRSR_MAX_LINE];
	__GIM_CLEAR( line , PRSR_MAX_LINE , char );
	fgets( line , PRSR_MAX_LINE , fp );
	if ( feof(fp) ) 
		Syntax.Feof = __GIM_ON;
	return line;
}

bool	prsr_lexical_class::is_in_string ( char * s1 , const char * s2 ) {
	int flag = 0 ;
	char * start_str2 = (char *)s2;
	char * start_str1 = s1;
	if ( strlen (s1) < strlen (s2) )
		return __GIM_NO;
	for ( ; *s1 != '\0' ; s1++ )
		if ((*s1) == (*s2))
			start_str1 = s1, s2++, flag++;
	if ( flag == ( int ) strlen (start_str2))
		return __GIM_YES;
	else
		return __GIM_NO;
}

bool	prsr_lexical_class::is_in_string ( char s1 , const char * s2 ) {
	for ( ; *s2 != '\0' ; s2++ )
		if ((s1) == (*s2))
			return __GIM_YES;
	return __GIM_NO;
}

/* line has no spaces and no tabs. True if it is all a comment; otherwise the comment at its end, if any, is cut away,
   so the line is classified by what comes before "#" (the tokenizer already stops there). */
static bool is_comment_line( char * line ) {
	char * hash = strchr( line , '#' );
	if ( hash == line )
		return true;
	if ( hash != NULL )
		*hash = '\0';
	return false;
}

_gim_flag	prsr_lexical_class::scan_line	( char * line ) {
	if 	( lex_type == __LEX_A ) {
		if	( Syntax.Feof == __GIM_ON ) 
			return __END;
		else if	( strlen( line ) == 1 )	
			return __BLANK;
		char filt[ PRSR_MAX_LINE ];
			snprintf( filt , sizeof( filt ) , "%s" , line );	/* a copy: 'line' must keep its spaces */
			char * tmp = char_filter( char_filter( filt , ' ' ) , '\t' );
		if ( is_comment_line( tmp ) )
			return __COMMENT;
		if	( is_in_string ( tmp , "<" ) )
			return __TITLE_O ;
		else if ( is_in_string ( tmp , ">" ) )
			return __TITLE_C ;
		else if ( is_in_string ( tmp , "[" ) )
			return __SECTION_O ;
		else if ( is_in_string ( tmp , "]" ) ) 
			return __SECTION_C ;
		else if ( is_in_string ( tmp , "=" ) ) 
			return __KEY ;
		else if ( ( ! is_in_string( tmp , "#=[]<>" ) ) && ( strlen( tmp ) > 0 ) )
			return __SYNTAX_ERROR;
		gim_error->set( GIM_ERROR_WARNING , "prsr_lexical_class::scan_line" , "Lex A unknown token found" , __GIM_NOT_OK );
		return __UNKNOWN;
	}
	else if 	( lex_type == __LEX_B ) {
		if	( Syntax.Feof == __GIM_ON ) 
			return __END;
		else if	( strlen( line ) == 1 ) 
			return __BLANK;
		char filt[ PRSR_MAX_LINE ];
			snprintf( filt , sizeof( filt ) , "%s" , line );	/* a copy: 'line' must keep its spaces */
			char * tmp = char_filter( char_filter( filt , ' ' ) , '\t' );
		if ( is_comment_line( tmp ) )
			return __COMMENT;
		if	( is_in_string ( tmp , "<" ) )
			return __TITLE_O ;
		else if ( is_in_string ( tmp , ">" ) ) 
			return __TITLE_C ;
		else if ( ( is_in_string( tmp , "::" ) ) && ( is_in_string( tmp , "=" ) ) )
			return __KEY ;
		else if ( ( ! is_in_string( tmp , "#=:<>" ) ) && ( strlen( tmp ) > 0 ) )
			return __SYNTAX_ERROR;
		gim_error->set( GIM_ERROR_WARNING , "prsr_lexical_class::scan_line" , "Lex B unknown token found" , __GIM_NOT_OK );
		return __UNKNOWN;
	}
	else if 	( lex_type == __LEX_C ) {
		if	( Syntax.Feof == __GIM_ON ) 
			return __END;
		else if	( strlen( line ) < 3 )	
			return __BLANK;
		char filt[ PRSR_MAX_LINE ];
			snprintf( filt , sizeof( filt ) , "%s" , line );	/* a copy: 'line' must keep its spaces */
			char * tmp = char_filter( char_filter( filt , ' ' ) , '\t' );
		if ( is_comment_line( tmp ) )
			return __COMMENT;
		if	( is_in_string ( tmp , "<" ) )
			return __TITLE_O ;
		else if ( is_in_string ( tmp , ">" ) )
			return __TITLE_C ;
		else if ( is_in_string ( tmp , "{" ) )
			return __SECTION_O ;
		else if ( is_in_string ( tmp , "}" ) ) 
			return __SECTION_C ;
		else if ( is_in_string ( tmp , "=" ) )
			return __KEY ;
		else if ( ( ! is_in_string( tmp , "#=()<>|" ) ) && ( strlen( tmp ) > 0 ) )
			return __SYNTAX_ERROR;
		gim_error->set( GIM_ERROR_WARNING , "prsr_lexical_class::scan_line" , "Lex C unknown token found" , __GIM_NOT_OK );	
		return __UNKNOWN;
	}
	return __UNKNOWN;
}

_gim_flag	prsr_lexical_class::scan( gim_prsr_obj * prsr ) {
	char	* line;
	gim_error->set( "prsr_lexical_class::scan" , "start to scan" );
	Syntax.Title   = __GIM_CLOSE;
	Syntax.Section = __GIM_CLOSE;
	Syntax.Feof    = __GIM_OFF;
	if ( ! prsr->prsr_obj ) {
		gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::scan" , "parser non inizializzato" , __GIM_ERROR);
		return __GIM_ERROR;
	}
	if ( ! prsr->prsr_obj->fp ) {
		gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::scan" , "Parser inizializzato ma il file non e' aperto" , __GIM_ERROR );
		return __GIM_ERROR;
	}
	tokenizer_failed = 0;
	while ( ! feof( prsr->prsr_obj->fp ) ) {
		line = get_line ( prsr->prsr_obj->fp );
		if ( lex_type == __LEX_A ) scan_a( line , prsr );
		if ( lex_type == __LEX_B ) scan_b( line , prsr );
		if ( lex_type == __LEX_C ) scan_c( line , prsr );
	}
	if ( tokenizer_failed ) {
		gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::scan" , "a line has a value or a key longer than 255 characters, or too many tokens: the file is not read" , __GIM_ERROR );
		return __SYNTAX_ERROR;
	}
	gim_error->set( "prsr_lexical_class::scan" , "finished" );
	
	return __GIM_OK;
}


void	prsr_lexical_class::scan_a( char * line , gim_prsr_obj * prsr ) {
	static char	last_section_open[256];
	switch ( scan_line ( line ) ) {
		case __TITLE_O : {
			char *tmp;
			tmp = line;
			tokenizer( tmp , PRSR_LEX_SEPARATORS );
			strcpy( prsr->prsr_obj->title , Tok[1] );
			Syntax.Title = __GIM_OPEN;
			char message[256];
			snprintf( message , sizeof( message ) , "Creating object : %s" , Tok[1] );
			gim_error->set( "prsr_lexical_class::scan_a" , message );
			break;
		}
		case __TITLE_C : {
			Syntax.Title = __GIM_CLOSE;
			break;
		}
		case __SECTION_O : {
			char *tmp;
			tmp = line;
			tokenizer( tmp , PRSR_LEX_SEPARATORS );
			strcpy( last_section_open , Tok[1] );
			Syntax.Section = __GIM_OPEN;
			prsr->AddSection( Tok[1] );
			char message[256];
			snprintf( message , sizeof( message ) , "Creating section : %s" , Tok[1] );
			gim_error->set( "prsr_lexical_class::scan_a" , message );
			break;
		}
		case __SECTION_C : {
			__GIM_CLEAR( last_section_open , 256 , char );
			Syntax.Section = __GIM_CLOSE;
			break;
		}
		case __KEY : {
			char *tmp;
			tmp = line;
			tokenizer( tmp , PRSR_LEX_SEPARATORS );
			prsr->AddKey( last_section_open , Tok[0] , Tok[1] );
			char message[256];
			snprintf( message , sizeof( message ) , "Adding key %1s in section %s with value %s" , Tok[0] , last_section_open , Tok[1] );
			gim_error->set( "prsr_lexical_class::scan_a" , message );
			break;
		}
		case __END : {
			break;
		}
	}
}

void	prsr_lexical_class::scan_b( char * line , gim_prsr_obj * prsr ) {
	switch ( scan_line ( line ) ) {
		case __TITLE_O : {
			char *tmp;
			tmp = line;
			tokenizer( tmp , PRSR_LEX_SEPARATORS );
			strcpy( prsr->prsr_obj->title , Tok[1] );
			Syntax.Title = __GIM_OPEN;
			char message[256];
			snprintf( message , sizeof( message ) , "Creating object : %s" , Tok[1] );
			gim_error->set( "prsr_lexical_class::scan_b" , message );
			break;
		}
		case __TITLE_C : {
			Syntax.Title = __GIM_CLOSE;
			break;
		}
		case __KEY : {
			char *tmp;
			tmp = line;
			tokenizer( tmp , PRSR_LEX_SEPARATORS );
			if ( prsr->ExistSection( Tok[0] ) == __GIM_NOT_EXIST ) {
				prsr->AddSection( Tok[0] );
				char message[256];
				snprintf( message , sizeof( message ) , "    section : %s" , Tok[0] );
				gim_error->set( "prsr_lexical_class::scan_b" , message );
			}
			prsr->AddKey( Tok[0] , Tok[2] , Tok[3] );
			char message[256];
			snprintf( message , sizeof( message ) , "        key %-15s : %s" , Tok[2] , Tok[3] );
			gim_error->set( "prsr_lexical_class::scan_b" , message );
			break;
		}
		case __END : {
			break;
		}
	}
}


void	prsr_lexical_class::scan_c( char * line , gim_prsr_obj * prsr ) {
	static char	last_section_open[256];
	switch ( scan_line ( line ) ) {
		case __TITLE_O : {
//			puts("Title o");
			char *tmp;
			tmp = line;
			tokenizer( tmp , PRSR_LEX_SEPARATORS );
			strcpy( prsr->prsr_obj->title , Tok[1] );
			Syntax.Title = __GIM_OPEN;
			gim_error->Set( GIM_ERROR_MESSAGE , "prsr_lexical_class::scan_c" , "Creating object : %s" , Tok[1] );
			break;
		}
		case __TITLE_C : {
//			puts("Title c");
			Syntax.Title = __GIM_CLOSE;
			gim_error->Set( GIM_ERROR_MESSAGE , "prsr_lexical_class::scan_c" , "Creating object : %s" , prsr->prsr_obj->title );
			break;
		}
		case __SECTION_O : {
//			puts("Section o");
			char *tmp;
			tmp = line;
			tokenizer( tmp , PRSR_LEX_SEPARATORS );
			strcpy( last_section_open , Tok[1] );
			Syntax.Section = __GIM_OPEN;
			prsr->AddSection( Tok[1] );
			gim_error->Set( GIM_ERROR_MESSAGE , "prsr_lexical_class::scan_c" , "Creating section : %s" , Tok[1] );
			break;
		}
		case __SECTION_C : {
//			puts("Section c");
			gim_error->Set( GIM_ERROR_MESSAGE , "prsr_lexical_class::scan_c" , "Closing section : %s" , last_section_open );
			__GIM_CLEAR( last_section_open , 256 , char );
			Syntax.Section = __GIM_CLOSE;
			break;
		}
		case __KEY : {
//			puts("Key");
			char *tmp;
			tmp = line;
			tokenizer( tmp , PRSR_LEX_SEPARATORS );
			prsr->AddKey( last_section_open , Tok[0] , Tok[1] );
			gim_error->Set( GIM_ERROR_MESSAGE , "prsr_lexical_class::scan_c" , "Adding key %1s in section %s with value %s" , Tok[0] , last_section_open , Tok[1] );
			break;
		}
		case __END : {
			break;
		}
	}
}



void	prsr_lexical_class::scan_lex_type( const char * filename ) {
	char * line;
	FILE *  tmpfp;
	_gim_flag title = __GIM_NO;
	lex_type = __LEX_UNKNOWN;
	tmpfp = fopen( filename , "rb" );
	if ( tmpfp ) {
		while ( ( ! feof ( tmpfp ) ) && ( lex_type == __LEX_UNKNOWN )  ) {
			line = get_line ( tmpfp );
			/* the comments do not tell the lexicon: a "[" in a comment made a Lex B file be read as Lex A */
			char * hash = strchr( line , '#' );
			if ( hash != NULL )
				*hash = '\0';
			if ( is_in_string ( line , "<" ) )
				title = __GIM_YES;
			if ( title == __GIM_YES ) {
				if ( is_in_string ( line , "[" ) )  {
					lex_type = __LEX_A;
					gim_error->set( "prsr_lexical_class::scan_lex_type" , "Lex is type A" );
				}
				if ( is_in_string ( line , "::" ) && is_in_string ( line , "=" ) ) {
					lex_type = __LEX_B;
					gim_error->set( "prsr_lexical_class::scan_lex_type" , "Lex is type B" );
				}
				if ( is_in_string ( line , "( " ) ) {
					lex_type = __LEX_C;
					gim_error->set( "prsr_lexical_class::scan_lex_type" , "Lex is type C" );
				}
			}
		}
		if ( lex_type == __LEX_UNKNOWN )
			gim_error->Set( GIM_ERROR_WARNING , "prsr_lexical_class::scan_lex_type" , "Lex is UNKNOWN" );
		fclose(tmpfp);
	}
}

_gim_flag	prsr_lexical_class::scan_empty( const char * filename ) {
	char	buffer[ 1024 ];
	FILE *	tmpfp;
	if ( gim_file_manager->exist( filename ) == __GIM_NOT_EXIST )
		return __GIM_NOT_EXIST;
	// same line reading as scan_lex_type: the file is empty when no line has a section ('[') or a key ('=' or '::')
	tmpfp = fopen( filename , "rb" );
	if ( ! tmpfp )
		return __GIM_NOT_EXIST;
	_gim_flag empty = __GIM_OK;
	while ( fgets( buffer , sizeof( buffer ) , tmpfp ) ) {
		if ( strchr( buffer , '[' ) || strchr( buffer , '=' ) || strstr( buffer , "( " ) ) {
			empty = __GIM_NOT_OK;
			break;
		}
	}
	fclose( tmpfp );
	return empty;
}

_gim_flag	prsr_lexical_class::scan_syntax( const char * filename , gim_prsr_obj * prsr ) {
	_gim_flag	error = 0;
	if ( gim_file_manager->exist( filename ) == __GIM_NOT_EXIST )
		return __GIM_NOT_EXIST;
	lex_type = __LEX_UNKNOWN; 
	scan_lex_type( filename );
	if ( lex_type == __LEX_UNKNOWN )
		return __LEX_UNKNOWN;
	switch ( lex_type ) {
		case __LEX_A : {
			prsr->Lex = __LEX_A ;
			error = syntax_a( filename );
			break;
		}
		case __LEX_B : {
			prsr->Lex = __LEX_B ;
			error = syntax_b( filename );
			break;
		}
		case __LEX_C : {
			prsr->Lex = __LEX_C ;
			error = syntax_c( filename );
			break;
		}
	}
	return error;
}

_gim_flag prsr_lexical_class::syntax_a( const char * filename ) {
	unsigned int	Line_number = 0;
	char	* line , tmp_error[512];
	char	last_section_open[256];
	FILE * 	tmpfp;
	_gim_flag	error = __GIM_OK;
	tmpfp = fopen( filename , "rb" );
	if ( ! tmpfp ) return __GIM_NOT_EXIST;
	Syntax.Title   = __GIM_CLOSE;
	Syntax.Section = __GIM_CLOSE;
	Syntax.Feof    = __GIM_OFF;
	while ( ( ( Syntax.Feof == __GIM_OFF ) && ( error == 0 ) ) ) {
		line = get_line ( tmpfp );
		switch ( scan_line ( line ) ) {
			case __BLANK : {
				if ( Syntax.Section == __GIM_OPEN ) {
					snprintf( tmp_error , sizeof( tmp_error ) , "blank line inside a section : %s::%d\n" , filename , Line_number );
					gim_error->set( "prsr_lexical_class::syntax_a" , tmp_error );
				}
				break;
			}
			case __TITLE_O : {
				if ( Syntax.Title == __GIM_OPEN ) {
					snprintf( tmp_error , sizeof( tmp_error ) , "received title twice : %s::%d\n" , filename , Line_number );
					gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_a" , tmp_error , __GIM_ERROR );
					error = __SYNTAX_ERROR;
				}
				Syntax.Title = __GIM_OPEN;
				break;
			}
			case __TITLE_C : {
				if ( Syntax.Section == __GIM_OPEN ) {
					snprintf( tmp_error , sizeof( tmp_error ) , "received a title close with a section yet opened : %s::%d\n" , filename , Line_number );
					gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_a" , tmp_error , __GIM_ERROR );
					error = __SYNTAX_ERROR;
				}
				Syntax.Title = __GIM_CLOSE;
				Syntax.Feof  = __GIM_ON;
				break;
			}
			case __SECTION_O : {
				char *tmp;
				if ( Syntax.Section == __GIM_OPEN ) {
					snprintf( tmp_error , sizeof( tmp_error ) , "Syntax error : last section open : %s\n" , last_section_open );
					gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_a" , tmp_error , __GIM_ERROR );
					snprintf( tmp_error , sizeof( tmp_error ) , "received open section twice : %s::%d\n" , filename , Line_number );
					gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_a" , tmp_error , __GIM_ERROR );
					error = __SYNTAX_ERROR;
				}
				if ( Syntax.Title == __GIM_CLOSE ) {
					snprintf( tmp_error , sizeof( tmp_error ) , "received open section before a title : %s::%d\n" , filename , Line_number );
					gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_a" , tmp_error , __GIM_ERROR );
					error = __SYNTAX_ERROR;
				}
				tmp = line;
				if ( tokenizer( tmp , PRSR_LEX_SEPARATORS ) == __SYNTAX_ERROR ) error = __SYNTAX_ERROR;
				if ( strlen( Tok[1] ) == 0 ) {
					snprintf( tmp_error , sizeof( tmp_error ) , "received a section open without a section name : %s::%d\n" , filename , Line_number );
					gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_a" , tmp_error , __GIM_ERROR );
					error = __SYNTAX_ERROR;
				}
				strcpy( last_section_open , Tok[1] );
				Syntax.Section = __GIM_OPEN;
				break;
			}
			case __SECTION_C : {
				__GIM_CLEAR( last_section_open , PRSR_MAX_LINE , char );
				Syntax.Section = __GIM_CLOSE;
				break;
			}
			case __KEY : {
				char *tmp;
				if ( Syntax.Section == __GIM_CLOSE ) {
					snprintf( tmp_error , sizeof( tmp_error ) , "received a key with no section open : %s::%d\n" , filename , Line_number );
					gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_a" , tmp_error , __GIM_ERROR );
					error = __SYNTAX_ERROR;
				}
				tmp = line;
				if ( tokenizer( tmp , PRSR_LEX_SEPARATORS ) == __SYNTAX_ERROR ) error = __SYNTAX_ERROR;
				if ( strlen( Tok[2] ) || strlen( Tok[3] ) || strlen( Tok[4] ) ) {
					snprintf( tmp_error , sizeof( tmp_error ) , "too much token in line : %s::%d\n" , filename , Line_number );
					gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_a" , tmp_error , __GIM_ERROR );
					error = __SYNTAX_ERROR;
				}
				else {
					if ( ( ! strlen( Tok[0] ) ) || ( ! strlen( Tok[1] ) ) ) {
						if ( ! strlen( Tok[0] ) ) {
							snprintf( tmp_error , sizeof( tmp_error ) , "received a value without a key : %s::%d\n" , filename , Line_number );
							gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_a" , tmp_error , __GIM_ERROR );
						}
						if ( ! strlen( Tok[1] ) ) {
							snprintf( tmp_error , sizeof( tmp_error ) , "received a key without a value : %s::%d\n" , filename , Line_number );
							gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_a" , tmp_error , __GIM_ERROR );
						}
						gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_a" , "I suggest to check the file" , __GIM_ERROR  );
						error = __SYNTAX_ERROR;
					}
				}
				break;
			}
			case __COMMENT : {
				break;
			}
			case __SYNTAX_ERROR : {
				snprintf( tmp_error , sizeof( tmp_error ) , "unknow kind of line : %s::%d\n" , filename , Line_number );
				gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_a" , tmp_error , __GIM_ERROR );
				error = __SYNTAX_ERROR;
			}
			case __END : {
				if ( Syntax.Title == __GIM_CLOSE ) {
					snprintf( tmp_error , sizeof( tmp_error ) , "received the end of file before a title : %s::%d\n" , filename , Line_number );
					gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_a" , tmp_error , __GIM_ERROR );
					error = __SYNTAX_ERROR;
				}
				if ( strlen( line ) && ( is_in_string( ']' , line ) ) )	Syntax.Section = __GIM_CLOSE;
				if ( Syntax.Section == __GIM_OPEN ) {
					snprintf( tmp_error , sizeof( tmp_error ) , "unespectly received the end of file with a section yet opened : %s::%d\n" , filename , Line_number );
					gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_a" , tmp_error , __GIM_ERROR );
					error = __SYNTAX_ERROR;
				}
				gim_error->set( GIM_ERROR_WARNING , "prsr_lexical_class::syntax_a" , "Warning : maybe the file not contain the title close" , __GIM_ERROR );
				break;
			}
		}
		Line_number++;
	}
	fclose(tmpfp);
	return error;
}


_gim_flag prsr_lexical_class::syntax_b( const char * filename ) {
	unsigned int	Line_number = 0;
	char	* line , tmp_error[512];
	FILE	* tmpfp;
	_gim_flag	ever_key = __GIM_NO;
	_gim_flag	error = __GIM_OK;
	tmpfp = fopen( filename , "rb" );
	if ( ! tmpfp ) return __GIM_NOT_EXIST;
	Syntax.Title   = __GIM_CLOSE;
	Syntax.Section = __GIM_CLOSE;
	Syntax.Feof    = __GIM_OFF;
	while ( ( ( Syntax.Feof == __GIM_OFF ) && ( error == 0 ) ) ) {
		line = get_line ( tmpfp );
//		puts(line);
		switch ( scan_line ( line ) ) {
			case __BLANK : {
				if ( Syntax.Section == __GIM_OPEN )
					snprintf( tmp_error , sizeof( tmp_error ) , "blank line inside a section : %s::%d\n" , filename , Line_number );
					gim_error->set( GIM_ERROR_WARNING , "prsr_lexical_class::syntax_b" , tmp_error , __GIM_ERROR );
				break;
			}
			case __TITLE_O : {
				if ( Syntax.Title == __GIM_OPEN ) {
					snprintf( tmp_error , sizeof( tmp_error ) , "received title twice : %s::%d\n" , filename , Line_number );
					gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_b" , tmp_error , __GIM_ERROR  );
					error = __SYNTAX_ERROR;
				}
				Syntax.Title = __GIM_OPEN;
				break;
			}
			case __TITLE_C : {
				if ( ever_key == __GIM_NO ) {
					snprintf( tmp_error , sizeof( tmp_error ) , "no key defined in this file : %s::%d\n" , filename , Line_number );
					gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_b" , tmp_error , __GIM_ERROR );
					error = __SYNTAX_ERROR;
				}
				Syntax.Title = __GIM_CLOSE;
				Syntax.Feof  = __GIM_ON;
				break;
			}
			case __KEY : {
				char *tmp;
				tmp = line;
				if ( tokenizer( tmp , PRSR_LEX_SEPARATORS ) == __SYNTAX_ERROR ) error = __SYNTAX_ERROR;
				if ( ( strlen( Tok[1] ) ) || ( strlen( Tok[4] ) ) ) {
					snprintf( tmp_error , sizeof( tmp_error ) , "too much token in line : %s::%d\n" , filename , Line_number );
					gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_b" , tmp_error , __GIM_ERROR );
					error = __SYNTAX_ERROR;
				}
				else {
					if ( ( ! strlen( Tok[0] ) ) || ( ! strlen( Tok[2] ) ) || ( ! strlen( Tok[3] ) ) ) {
						if ( ! strlen( Tok[0] ) ) {
							snprintf( tmp_error , sizeof( tmp_error ) , "too much token in line : %s::%d\n" , filename , Line_number );
							gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_b" , tmp_error , __GIM_ERROR );
						}
						if ( ! strlen( Tok[2] ) ) {
							snprintf( tmp_error , sizeof( tmp_error ) , "received a key withonly the Father : %s::%d\n" , filename , Line_number );
							gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_b" , tmp_error , __GIM_ERROR );
						}
						if ( ! strlen( Tok[3] ) ) {
							snprintf( tmp_error , sizeof( tmp_error ) , "received a key without a value : %s::%d\n" , filename , Line_number );
							gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_b" , tmp_error , __GIM_ERROR );
						}
						error = __SYNTAX_ERROR;
					}
				}
				ever_key = __GIM_YES;
				break;
			}
			case __COMMENT : {
					snprintf( tmp_error , sizeof( tmp_error ) , "Found a comment : %s::%d\n" , filename , Line_number );
					gim_error->set( "prsr_lexical_class::syntax_b" , tmp_error );
				break;
			}
			case __SYNTAX_ERROR : {
				snprintf( tmp_error , sizeof( tmp_error ) , "unknow kind of line : %s::%d\n" , filename , Line_number );
				gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_b" , tmp_error , __GIM_ERROR );
				error = __SYNTAX_ERROR;
			}
			case __END : {
				if ( Syntax.Title == __GIM_CLOSE ) {
					snprintf( tmp_error , sizeof( tmp_error ) , "received the end of file before a title : %s::%d\n" , filename , Line_number );
					gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_b" , tmp_error , __GIM_ERROR );
					error = __SYNTAX_ERROR;
				}
				gim_error->set( GIM_ERROR_WARNING , "prsr_lexical_class::syntax_b" , "Warning : maybe the file not contain the title close" , __GIM_ERROR  );
				break;
			}
		}
		Line_number++;
	}
	fclose( tmpfp );
	return error;
}


_gim_flag prsr_lexical_class::syntax_c( const char * filename ) {
	unsigned int	Line_number = 0;
	char	* line;
	char	last_section_open[256];
	FILE * 	tmpfp;
	_gim_flag	error = __GIM_OK;
	tmpfp = fopen( filename , "rb" );
	if ( ! tmpfp ) return __GIM_NOT_EXIST;
	Syntax.Title   = __GIM_CLOSE;
	Syntax.Section = __GIM_CLOSE;
	Syntax.Feof    = __GIM_OFF;
	while ( ( ( Syntax.Feof == __GIM_OFF ) && ( error == 0 ) ) ) {
		line = get_line ( tmpfp );
		switch ( scan_line ( line ) ) {
			case __BLANK : {
				if ( Syntax.Section == __GIM_OPEN ) 
					gim_error->Set( GIM_ERROR_WARNING , "prsr_lexical_class::syntax_c" , "blank line inside a section : %s::%d  -  Will be removed\n" , filename , Line_number );
				break;
			}
			case __TITLE_O : {
				if ( Syntax.Title == __GIM_OPEN ) {
					gim_error->Set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_c" , "received title twice : %s::%d\n" , filename , Line_number );
					error = __SYNTAX_ERROR;
				}
				Syntax.Title = __GIM_OPEN;
				break;
			}
			case __TITLE_C : {
				if ( Syntax.Section == __GIM_OPEN ) {
					gim_error->Set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_c" , "received a 'title close' with a yet opened section : %s::%d\n" , filename , Line_number );
					error = __SYNTAX_ERROR;
				}
				Syntax.Title = __GIM_CLOSE;
				Syntax.Feof  = __GIM_ON;
				break;
			}
			case __SECTION_O : {
				char *tmp;
				if ( Syntax.Section == __GIM_OPEN ) {
					gim_error->Set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_c" , "Syntax error : last section open : %s\n" , last_section_open );
					gim_error->Set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_c" , "received an 'open section' twice : %s::%d\n" , filename , Line_number );
					error = __SYNTAX_ERROR;
				}
				if ( Syntax.Title == __GIM_CLOSE ) {
					gim_error->Set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_c" , "received open section before a title : %s::%d\n" , filename , Line_number );
					error = __SYNTAX_ERROR;
				}
				tmp = line;
				if ( tokenizer( tmp , PRSR_LEX_SEPARATORS ) == __SYNTAX_ERROR ) error = __SYNTAX_ERROR;
				if ( strlen( Tok[1] ) == 0 ) {
					gim_error->Set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_c" , "received a 'section open' without section name : %s::%d\n" , filename , Line_number );
					error = __SYNTAX_ERROR;
				}
				strcpy( last_section_open , Tok[1] );
				Syntax.Section = __GIM_OPEN;
				break;
			}
			case __SECTION_C : {
				__GIM_CLEAR( last_section_open , PRSR_MAX_LINE , char );
				Syntax.Section = __GIM_CLOSE;
				break;
			}
			case __KEY : {
				char *tmp;
				if ( Syntax.Section == __GIM_CLOSE ) {
					gim_error->Set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_c" , "received a 'key' without a 'section open' : %s::%d\n" , filename , Line_number );
					error = __SYNTAX_ERROR;
				}
				tmp = line;
				if ( tokenizer( tmp , PRSR_LEX_SEPARATORS ) == __SYNTAX_ERROR ) error = __SYNTAX_ERROR;
				if ( strlen( Tok[2] ) || strlen( Tok[3] ) || strlen( Tok[4] ) ) {
					gim_error->Set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_c" , "too much tokens in line : %s::%d\n" , filename , Line_number );
					error = __SYNTAX_ERROR;
				}
				else {
					if ( ( ! strlen( Tok[0] ) ) || ( ! strlen( Tok[1] ) ) ) {
						if ( ! strlen( Tok[0] ) )
							gim_error->Set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_c" , "received a value without a key : %s::%d\n" , filename , Line_number );
						if ( ! strlen( Tok[1] ) )
							gim_error->Set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_c" , "received a key without a value : %s::%d\n" , filename , Line_number );
						gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_c" , "I suggest to check the file" , __GIM_ERROR  );
						error = __SYNTAX_ERROR;
					}
				}
				break;
			}
			case __COMMENT : {
				break;
			}
			case __SYNTAX_ERROR : {
				gim_error->Set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_c" , "This line is unknown : %s::%d\n" , filename , Line_number );
				error = __SYNTAX_ERROR;
			}
			case __END : {
				if ( Syntax.Title == __GIM_CLOSE ) {
					gim_error->Set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_c" , "received the end of file before a title : %s::%d\n" , filename , Line_number );
					error = __SYNTAX_ERROR;
				}
				if ( strlen( line ) && ( is_in_string( ']' , line ) ) )	
					Syntax.Section = __GIM_CLOSE;
				if ( Syntax.Section == __GIM_OPEN ) {
					gim_error->Set( GIM_ERROR_CRITICAL , "prsr_lexical_class::syntax_c" , "Received an unexpected EOF with a yet opened section : %s::%d\n" , filename , Line_number );
					error = __SYNTAX_ERROR;
				}
				gim_error->set( GIM_ERROR_WARNING , "prsr_lexical_class::syntax_c" , "Warning : maybe the file not contain the title close" , __GIM_ERROR );
				break;
			}
		}
		Line_number++;
	}
	fclose(tmpfp);
	return error;
}


char *	prsr_lexical_class::char_filter( char * from , char to_filter ) {
	/* in place: the characters that are not to_filter move forward; nothing is allocated */
	_gim_Uint32	a = 0 , b = 0;
	for ( a = 0 ; from[ a ] != '\0' ; a++ ) {
		if ( from[ a ] != to_filter ) {
			from[ b ] = from[ a ];
			b++;
		}
	}
	from[ b ] = '\0';
	return from;
}

char *	prsr_lexical_class::char_subst( char * from , char to_subst , char with ) {
	_gim_Uint32	a = 0 , l =0;
	l = strlen( from );
	for( ; a < l ; a++ )
		if ( from[a] == to_subst ) {
			from[a] = with;
		}
	return from;
}

_gim_int8 prsr_lexical_class::tokenizer( char * line , const char * separator ) {
	char				* tmp = NULL;
	char				buf[ PRSR_MAX_LINE + 2 ];	/* the copy of the line: tokenizer() does not change its argument */
	size_t				l = 0;	/* a line can be longer than 255 characters: not 8 bits */
	static unsigned int	i;
	unsigned int		a , b = 0;
	_gim_flag			after_equal = __GIM_NO;	/* after the first "=" the rest of the line is the value: only "#" (comment) ends it */
	_gim_flag			is_sep;

	i = 0;
	__GIM_CLEAR( Tok , 1 , Tok );
	if ( gim_memory->caller != __GIM_MEM_READ_KEY ) {
		/*	"key = value" line: spaces are layout only before the "=" ( key, section, padding ),
			so they are all removed there; the value keeps its inner spaces and only loses the
			leading ones ( the trailing ones are trimmed at the end ). Other lines are filtered as before. */
		const char * eq = is_in_string( '=' , separator ) ? strchr( line , '=' ) : NULL;
		if ( eq && ! memchr( line , '#' , eq - line ) ) {
			size_t		p = 0 , o = 0;
			tmp = buf;
			for ( ; line + p < eq ; p++ )
				if ( line[p] != ' ' )
					tmp[o++] = line[p];
			tmp[o++] = '=';
			for ( p++ ; line[p] == ' ' || line[p] == '\t' ; p++ )
				;
			strcpy( tmp + o , line + p );
		}
		else {
			tmp = buf;
			snprintf( buf , sizeof( buf ) , "%s" , line );
			char_filter( buf , ' ' );
		}
	}
	else {
		tmp = buf;
		snprintf( buf , sizeof( buf ) , "%s" , line );
		gim_memory->caller = __GIM_MEM_OTHER ;
	}
	l = strlen( tmp ) - 1;
//	printf( "%s" , tmp );
	for( a = 0 ; a < l ; a++ ) {
		if ( i > 19 ) {
			gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::tokenizer" , "too much token in line" , __GIM_ERROR  );
			{ tokenizer_failed = 1; return __SYNTAX_ERROR; }
		}
		if ( after_equal == __GIM_YES )
			is_sep = ( tmp[a] == '#' ) ? __GIM_YES : __GIM_NO;	// value: ( ) [ ] < > : % = are plain text
		else
			is_sep = is_in_string( tmp[a] , separator );
		if ( is_sep == __GIM_YES ) {
			if ( tmp[a] == '#' ) {
				a = l;
			}
			else {
				Tok[i][ b ] = '\0';
//				printf( "%d:%s - " , i , Tok[i] );
				i++;
				b=0;
				if ( tmp[a] == '=' )
					after_equal = __GIM_YES;
			}
		}
		else {
			if ( b >= GIM_PRSR_VALUE_MAX ) {
				gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::tokenizer" , "a value or a key is longer than 255 characters" , __GIM_ERROR );
				{ tokenizer_failed = 1; return __SYNTAX_ERROR; }
			}
			Tok[i][b] = tmp[a];
			b++;
		}
	}
//	printf( "\n%d\n\n" , i );
	if ( after_equal == __GIM_YES && i < 20 ) {		// trim the spaces left at the end of the value
		size_t k = strlen( Tok[i] );
		while ( k && ( Tok[i][k-1] == ' ' || Tok[i][k-1] == '\t' || Tok[i][k-1] == '\r' ) )
			Tok[i][--k] = '\0';
	}
	return i;
}


/* The results of str_up() and str_down() are copied into one of GIM_STR_SLOTS buffers, kept per thread and used
   in turn: a result stays valid for the next GIM_STR_SLOTS calls of the same thread. Nothing is allocated, nothing to free.
   A string of 511 characters or more is cut (and logged): the callers pass names and values, which are shorter. */
#define GIM_STR_SLOTS		16
#define GIM_STR_SLOT_SIZE	512
static char * str_slot( void ) {
	static thread_local char slots[ GIM_STR_SLOTS ][ GIM_STR_SLOT_SIZE ];
	static thread_local int next = 0;
	char * s = slots[ next ];
	next = ( next + 1 ) % GIM_STR_SLOTS;
	return s;
}

char * prsr_lexical_class::str_up( const char * line , int len ) {
	char	* tmp = str_slot();
	int		a = 0;		// int, not _gim_Uint8: with len > 255 an 8 bit index never reaches len
	if ( len >= GIM_STR_SLOT_SIZE ) {
		gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::str_up" , "string longer than 511 characters: cut" , __GIM_ERROR );
		len = GIM_STR_SLOT_SIZE - 1;
	}
	snprintf( tmp , GIM_STR_SLOT_SIZE , "%s" , line );
	for ( a = 0 ; a < len && tmp[ a ] ; a++ )
		tmp[ a ] = (char) toupper( (unsigned char) tmp[ a ] );
	return tmp;
}

char * prsr_lexical_class::str_down( const char * line , int len ) {
	char	* tmp = str_slot();
	int		a = 0;		// int, not _gim_Uint8: with len > 255 an 8 bit index never reaches len
	if ( len >= GIM_STR_SLOT_SIZE ) {
		gim_error->set( GIM_ERROR_CRITICAL , "prsr_lexical_class::str_down" , "string longer than 511 characters: cut" , __GIM_ERROR );
		len = GIM_STR_SLOT_SIZE - 1;
	}
	snprintf( tmp , GIM_STR_SLOT_SIZE , "%s" , line );
	for ( a = 0 ; a < len && tmp[ a ] ; a++ )
		tmp[ a ] = (char) tolower( (unsigned char) tmp[ a ] );
	return tmp;
}


char * prsr_lexical_class::str_offset_pre( char * line , _gim_Uint16 offset ) {

	if ( strlen( line ) > offset ) {
		return &line[offset];
	}
	else 
		return NULL;
}


void	prsr_lexical_class::strend( char * str , char chr ) {
    if ( ! str )
        return;
    char * p;
    if ( ( p = strchr( str , chr ) ) )
        *p = 0;
}


char *	prsr_lexical_class::strend_s( char * str , char chr ) {
    if ( ! str )
        return NULL;
    static char * p;
    if ( ( p = strchr( str , chr ) ) )
        *p = 0;
    return p;
}


void 	prsr_lexical_class::remove_quotes( char * str ) {
    if ( ! str )
        return;
    while ( *str == '"' )
        *( str++ ) = ' ';
    
    strend( str , '"' );
}

void	prsr_lexical_class::remove_linefeed( char * str ) {
    strend( str , '\n' );
}


_gim_flag	prsr_lexical_class::str_equal( const char * str , const char * str1 ) {
	if ( str == NULL ) 
		return __GIM_ERROR;
	if ( str1 == NULL ) 
		return __GIM_ERROR;
	if ( ! ( strcmp( str , str1 ) ) )
		return __GIM_YES;
	else
		return __GIM_NO;
}



char *		prsr_lexical_class::string_trunc( const char * string , _gim_int16 trunc ) {
	_gim_Uint8	len = 0 , offset = 0; 
	int	c;
	static char	tmp[4096];
	static char	* newstr;
	__GIM_VCLEAR( tmp , sizeof( tmp ) , char , '\0' );
	strcpy( tmp , string );
	len = strlen( string );
	if ( len > trunc ) {
		offset = len - trunc;
		newstr = &tmp[offset];
		for ( c=0 ; c<3 ; c++ )
			newstr[c] = '.' ;
	}
	else {
		
		for( c = len ; c < trunc ; c++ )
			strcat(tmp," ");
		newstr = tmp ;
	}	
	return newstr ;
}


char *		prsr_lexical_class::str_nostd_conv( const char * string , char * result ) {
	static char	res[4096];
	char	tmp[1024] , tmp2[16];
	_gim_Uint16	slen , c;
	if (!result)
		result = ( char * )gim_memory->Alloc( ( sizeof( char ) * 4096 ) , __GIM_MEM_NOSTD_CONV , __GIM_HIDE );
	strcpy( result , "");
	strcpy( tmp    , "");
	slen = strlen( string );
	for ( c = 0 ; c < slen ; c++ ) {
		if ( isprint( string[c] ) ) {
			sprintf( result , "%s%c" ,tmp , ( string[c] ) );
			strcpy( tmp , result );
		}
		else {
			sprintf( tmp2  , "[%x]" , string[c] & 0xff );
			sprintf( result , "%s%s" ,tmp , tmp2);
			strcpy( tmp , result );
		}
	}
	strcpy( res , result );
	gim_memory->Free( result );
	return res;
}
