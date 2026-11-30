//
//  reply_model.h  -  the reply of gim_assistant from the GRU (fase 4): vocabulary, replay of the context, sampling.
//
//  Format of a message for the network, as in scripts/train_gru.py: <BOS> words <EOS>. A reply starts with <BOS> and
//  is sampled word by word (temperature and top_k from assistente.conf, SAMPLING) until <EOS> or max_words.
//  The state of the network is rebuilt for each message from the lines still in the context (the limit of
//  context.h): the network cannot forget a single turn, so it is replayed from the kept ones.
//
#ifndef _GIM_ASSISTANT_REPLY_MODEL_H_
#define _GIM_ASSISTANT_REPLY_MODEL_H_

#include <stdio.h>
#include <string.h>
#include <math.h>
#include "gim_tokenizer.h"
#include "escape.h"
#include "context.h"
#include "gru_model.h"

#define RM_PAD			0
#define RM_UNK			1
#define RM_BOS			2
#define RM_EOS			3
struct reply_model {
	gru_model_obj *		net;		/* the loaded network, NULL when the program answers with the echo */
	gim_string_obj *	words;		/* the vocabulary: words[i] is the word of index i */
	int					n;			/* number of words (7000) */
	unsigned int		seed;		/* state of the random generator (fixed, so a run can be repeated) */
	gim_tokenizer_obj	tok;
	float				temperature;	/* from assistente.conf (SAMPLING) or --temperature */
	int					top_k;			/* the sampling keeps the top_k most probable words */
	int					max_words;		/* a reply has at most max_words words */
};

/* the vocabulary file: one word per line, the first four are the special tokens of train_gru.py */
static bool rm_load_vocab( const char * path , reply_model & rm ) {
	FILE * f = fopen( path , "rb" );
	if ( f == NULL )
		return false;
	int cap = 8192;
	rm.words = new gim_string_obj[ cap ];		/* objects: created with new, as the rest of Gim */
	static char line[ 512 ];
	rm.n = 0;
	while ( fgets( line , sizeof( line ) , f ) != NULL && rm.n < cap ) {
		size_t l = strlen( line );
		while ( ( l > 0 ) && ( ( line[ l - 1 ] == '\n' ) || ( line[ l - 1 ] == '\r' ) ) )
			line[ --l ] = '\0';
		rm.words[ rm.n++ ].set( line );
	}
	fclose( f );
	return rm.n >= 4 && strcmp( rm.words[ RM_PAD ].c_str() , "<PAD>" ) == 0 && strcmp( rm.words[ RM_EOS ].c_str() , "<EOS>" ) == 0;
}

static void rm_free( reply_model & rm ) {
	delete rm.net;
	delete [] rm.words;
	rm.net = NULL;
	rm.words = NULL;
}

static int rm_word_id( reply_model & rm , const char * w ) {
	for ( int i = 0 ; i < rm.n ; i++ )
		if ( strcmp( rm.words[ i ].c_str() , w ) == 0 )
			return i;
	return RM_UNK;
}

/* feeds one message: <BOS> words <EOS>. The text is raw (unescaped). */
static void rm_feed_message( reply_model & rm , const char * text ) {
	rm.net->step( RM_BOS );
	rm.tok.set_line( text );
	gim_string_obj word;
	while ( rm.tok.next_word( word ) == __GIM_OK )
		rm.net->step( rm_word_id( rm , word.c_str() ) );
	rm.net->step( RM_EOS );
}

/* context replay: one line of the context (escaped) is fed as a message */
static void rm_replay_line( void * c , char role , const char * escaped , size_t len ) {
	(void) role;
	reply_model * rm = (reply_model *) c;
	gim_string_obj raw;
	if ( ! assist_unescape( escaped , len , raw ) )
		return;
	rm_feed_message( *rm , raw.c_str() );
}

static float rm_uniform( reply_model & rm ) {
	rm.seed = rm.seed * 1664525u + 1013904223u;
	return (float) ( rm.seed >> 8 ) / 16777216.0f;
}

/* Samples the reply after the messages already fed. out gets the words separated by spaces (lower case, as the
   vocabulary). Returns the number of words; 0 when the network ends at once. */
static int rm_generate( reply_model & rm , gim_string_obj & out ) {
	out.clean();
	int V = rm.n;
	float * score = (float *) gim_memory->Alloc( sizeof( float ) * V , __GIM_MEM_OTHER , __GIM_HIDE );
	float * copy = (float *) gim_memory->Alloc( sizeof( float ) * V , __GIM_MEM_OTHER , __GIM_HIDE );
	float * prob = (float *) gim_memory->Alloc( sizeof( float ) * V , __GIM_MEM_OTHER , __GIM_HIDE );
	if ( score == NULL || copy == NULL || prob == NULL ) {
		gim_error->set( GIM_ERROR_CRITICAL , "rm_generate" , "not enough memory for the sampling" , __GIM_NOT_OK );
		if ( score ) gim_memory->Unlock_and_free( score );
		if ( copy ) gim_memory->Unlock_and_free( copy );
		if ( prob ) gim_memory->Unlock_and_free( prob );
		return 0;
	}
	int words = 0;
	rm.net->step( RM_BOS );
	while ( words < rm.max_words ) {
		const float * lg = rm.net->logits();
		for ( int i = 0 ; i < V ; i++ ) {
			score[ i ] = lg[ i ];
			copy[ i ] = lg[ i ];
		}
		score[ RM_PAD ] = score[ RM_UNK ] = score[ RM_BOS ] = -1e30f;
		copy[ RM_PAD ] = copy[ RM_UNK ] = copy[ RM_BOS ] = -1e30f;
		/* the threshold: the value of the top_k-th best score */
		float thr = -1e30f , best = -1e30f;
		for ( int k = 0 ; k < rm.top_k && k < V ; k++ ) {
			int m = 0;
			for ( int i = 1 ; i < V ; i++ )
				if ( copy[ i ] > copy[ m ] )
					m = i;
			if ( k == 0 )
				best = copy[ m ];
			thr = copy[ m ];
			copy[ m ] = -1e30f;
		}
		float sum = 0.0f;
		for ( int i = 0 ; i < V ; i++ ) {
			prob[ i ] = 0.0f;
			if ( score[ i ] >= thr ) {
				prob[ i ] = expf( ( score[ i ] - best ) / rm.temperature );
				sum += prob[ i ];
			}
		}
		float u = rm_uniform( rm ) * sum;
		int chosen = RM_EOS;
		float acc = 0.0f;
		for ( int i = 0 ; i < V ; i++ ) {
			acc += prob[ i ];
			if ( prob[ i ] > 0.0f && u <= acc ) {
				chosen = i;
				break;
			}
		}
		if ( chosen == RM_EOS )
			break;
		if ( words > 0 )
			out.cat( " " );
		out.cat( rm.words[ chosen ].c_str() );
		words++;
		rm.net->step( chosen );
	}
	gim_memory->Unlock_and_free( score );
	gim_memory->Unlock_and_free( copy );
	gim_memory->Unlock_and_free( prob );
	return words;
}

#endif /* _GIM_ASSISTANT_REPLY_MODEL_H_ */
