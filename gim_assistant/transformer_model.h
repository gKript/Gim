//
//  transformer_model.h  -  the small causal Transformer of gim_assistant: loads the .gktr file written by
//  scripts/export_tr.py (the layout is in its header) and gives the scores of the next token, one token at a time.
//  The keys and the values of the past tokens are kept (a cache), so one step costs the size of one token, not of the
//  whole conversation. The state is kept in the object: reset() starts a new conversation.
//
//  Storage: the weights, the cache and the working arrays are allocated with gim_memory (the buffers of Gim). The math
//  is written here in plain loops: Gim has no class for matrix products. Not thread-safe: one model per thread.
//
#ifndef _GIM_ASSISTANT_TRANSFORMER_MODEL_H_
#define _GIM_ASSISTANT_TRANSFORMER_MODEL_H_

#include "lm.h"

class tr_model_obj : public lm_base {
	public:
		tr_model_obj( void );
		~tr_model_obj( void );
		_gim_flag		load		( const char * path );
		void			reset		( void );
		void			step		( int token );
		const float *	logits		( void ) const;
		int				vocabulary	( void ) const;
		_gim_flag		ready		( void ) const;
		int				layers		( void ) const;		/*!< L */
		int				dimension	( void ) const;		/*!< D */
		int				maxlen		( void ) const;		/*!< the longest sequence (positions) */
	private:
		struct layer {
			float * ln1g , * ln1b;
			float * Wq , * bq , * Wk , * bk , * Wv , * bv , * Wo , * bo;
			float * ln2g , * ln2b;
			float * W1 , * b1 , * W2 , * b2;
		};
		void			forward		( int token , bool want_logits );
		void			rebuild		( void );
		float *			params;		/*!< all the weights, in one block */
		float *			cache;		/*!< keys and values: 2 x L x maxlen x D */
		float *			work;		/*!< working arrays, in one block */
		layer *			lay;		/*!< the layers (pointers into params) */
		float *			E , * P;	/*!< embedding V x D, positions maxlen x D */
		float *			lnfg , * lnfb;
		float *			Wout , * bout;
		float *			x , * y , * q , * o , * t1 , * hid , * att , * out;	/*!< working arrays */
		int *			hist;		/*!< the tokens of the conversation (maxlen) */
		int				V , D , L , HEADS , FF , M;
		int				len;		/*!< tokens in the cache */
		_gim_flag		is_ready;
};

#endif /* _GIM_ASSISTANT_TRANSFORMER_MODEL_H_ */
