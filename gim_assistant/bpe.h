//
//  bpe.h  -  subword vocabulary of gim_assistant (the same results as SentencePiece BPE, for the model of
//            scripts/train_v3.py). The vocabulary file is written by scripts/export_v3.py: one line per piece,
//            id TAB score TAB piece, in the id order.
//
//  How the text becomes pieces (the rules of SentencePiece with the defaults used in scripts/vocab_v3.py):
//    1. runs of spaces are collapsed and the spaces at the start and at the end are removed;
//    2. a "dummy prefix" U+2581 is put at the start, and every space becomes U+2581;
//    3. the text is split in UTF-8 characters; a character that is not a piece is written as its bytes ("<0xHH>");
//    4. the pair of neighbouring pieces whose join is a piece with the highest score is joined; repeat until no pair.
//  Decoding joins the pieces, turns U+2581 into a space and the "<0xHH>" pieces into bytes.
//
#ifndef _GIM_ASSISTANT_BPE_H_
#define _GIM_ASSISTANT_BPE_H_

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <unordered_map>
#include <vector>

/* standard library used on purpose: the pieces are looked up by their text (a hash map), and the text is UTF-8
   bytes that are split into characters: gim_string and gim_list do not give that (gim_list has no lookup). */
struct bpe_vocab {
	std::vector<std::string>			piece;		/* piece[id] */
	std::vector<float>					score;		/* score[id]: a higher score is joined first */
	std::unordered_map<std::string,int>	index;		/* the text of a piece -> id */
	int									unk;		/* id of <unk>, -1 if the file has none */
	bpe_vocab() : unk( -1 ) {}
	int size( void ) const { return (int) piece.size(); }
};

#define BPE_SPACE	"\xE2\x96\x81"	/* U+2581 LOWER ONE EIGHTH BLOCK: the space of SentencePiece */

/* reads the vocabulary file. Returns false if the file cannot be read or has no piece. */
static bool bpe_load( const char * path , bpe_vocab & v ) {
	FILE * f = fopen( path , "rb" );
	if ( f == NULL )
		return false;
	static char line[ 1024 ];
	while ( fgets( line , sizeof( line ) , f ) != NULL ) {
		size_t l = strlen( line );
		while ( ( l > 0 ) && ( ( line[ l - 1 ] == '\n' ) || ( line[ l - 1 ] == '\r' ) ) )
			line[ --l ] = '\0';
		char * t1 = strchr( line , '\t' );
		if ( t1 == NULL )
			continue;
		char * t2 = strchr( t1 + 1 , '\t' );
		if ( t2 == NULL )
			continue;
		*t1 = '\0';
		*t2 = '\0';
		int id = atoi( line );
		if ( id != (int) v.piece.size() )		/* the file is in id order: anything else is refused */
			break;
		std::string text( t2 + 1 );
		if ( strcmp( text.c_str() , "<unk>" ) == 0 )
			v.unk = id;
		v.piece.push_back( text );
		v.score.push_back( (float) atof( t1 + 1 ) );
		v.index[ text ] = id;
	}
	fclose( f );
	return v.piece.size() > 0;
}

/* the length of the UTF-8 character that starts with byte c (1 if c is not a valid start) */
static int bpe_char_len( unsigned char c ) {
	if ( c < 0x80 ) return 1;
	if ( ( c >= 0xC2 ) && ( c <= 0xDF ) ) return 2;
	if ( ( c >= 0xE0 ) && ( c <= 0xEF ) ) return 3;
	if ( ( c >= 0xF0 ) && ( c <= 0xF4 ) ) return 4;
	return 1;
}

/* the ids of the pieces of the text (see the top of this file); ids is replaced. */
static void bpe_encode( const bpe_vocab & v , const char * text , std::vector<int> & ids ) {
	ids.clear();
	/* 1. spaces: collapsed, and the ones at the start and at the end removed */
	std::string clean;
	bool pending = false;
	for ( const char * p = text ; *p ; p++ ) {
		if ( *p == ' ' ) {
			pending = true;
			continue;
		}
		if ( pending && ! clean.empty() )
			clean += ' ';
		pending = false;
		clean += *p;
	}
	if ( clean.empty() )
		return;
	/* 2. the dummy prefix and the spaces as U+2581 */
	std::string s = BPE_SPACE;
	for ( size_t i = 0 ; i < clean.size() ; i++ ) {
		if ( clean[ i ] == ' ' )
			s += BPE_SPACE;
		else
			s += clean[ i ];
	}
	/* 3. the first symbols: the characters that are pieces, the other characters as their bytes */
	std::vector<std::string> sym;
	for ( size_t i = 0 ; i < s.size() ; ) {
		int len = bpe_char_len( (unsigned char) s[ i ] );
		if ( i + len > s.size() )
			len = 1;
		std::string ch = s.substr( i , len );
		if ( v.index.find( ch ) != v.index.end() ) {
			sym.push_back( ch );
		}
		else {
			for ( int k = 0 ; k < len ; k++ ) {
				char hex[ 8 ];
				snprintf( hex , sizeof( hex ) , "<0x%02X>" , (unsigned char) s[ i + k ] );
				sym.push_back( hex );
			}
		}
		i += len;
	}
	/* 4. join the pair with the highest score that is a piece, until there is none */
	for ( ;; ) {
		int best = -1;
		float best_score = 0;
		std::string best_text;
		for ( size_t i = 0 ; i + 1 < sym.size() ; i++ ) {
			std::string joined = sym[ i ] + sym[ i + 1 ];
			std::unordered_map<std::string,int>::const_iterator it = v.index.find( joined );
			if ( it == v.index.end() )
				continue;
			float sc = v.score[ it->second ];
			if ( ( best < 0 ) || ( sc > best_score ) ) {		/* on a tie the leftmost pair is kept */
				best = (int) i;
				best_score = sc;
				best_text = joined;
			}
		}
		if ( best < 0 )
			break;
		sym[ best ] = best_text;
		sym.erase( sym.begin() + best + 1 );
	}
	for ( size_t i = 0 ; i < sym.size() ; i++ ) {
		std::unordered_map<std::string,int>::const_iterator it = v.index.find( sym[ i ] );
		ids.push_back( it != v.index.end() ? it->second : v.unk );
	}
}

/* the text of the pieces: special pieces (ids 0..3) are skipped; <0xHH> pieces are bytes. */
static void bpe_decode( const bpe_vocab & v , const std::vector<int> & ids , std::string & out , int first_special ) {
	out.clear();
	for ( size_t i = 0 ; i < ids.size() ; i++ ) {
		int id = ids[ i ];
		if ( ( id < 0 ) || ( id >= v.size() ) || ( id < first_special ) )
			continue;
		const std::string & p = v.piece[ id ];
		if ( ( p.size() == 6 ) && ( p.compare( 0 , 3 , "<0x" ) == 0 ) ) {
			out += (char) strtol( p.substr( 3 , 2 ).c_str() , NULL , 16 );
			continue;
		}
		for ( size_t k = 0 ; k < p.size() ; ) {
			if ( p.compare( k , 3 , BPE_SPACE ) == 0 ) {
				out += ' ';
				k += 3;
			}
			else {
				out += p[ k ];
				k++;
			}
		}
	}
	if ( ( out.size() > 0 ) && ( out[ 0 ] == ' ' ) )		/* the dummy prefix */
		out.erase( 0 , 1 );
}

#endif /* _GIM_ASSISTANT_BPE_H_ */
