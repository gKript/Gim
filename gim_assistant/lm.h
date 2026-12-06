//
//  lm.h  -  the common interface of the language models of gim_assistant: the GRU (gru_model.h, file .gkgr) and the
//           small Transformer (transformer_model.h, file .gktr). The reply code (reply_model.h) only uses this.
//
//  One call of step() reads one token (a subword piece, see bpe.h) and updates the model; logits() gives the scores of
//  the next token. reset() starts a new conversation. The file says which model it is (its first four bytes).
//
#ifndef _GIM_ASSISTANT_LM_H_
#define _GIM_ASSISTANT_LM_H_

#include "gim.h"

class lm_base {
	public:
		virtual ~lm_base( void ) {}
		/*! Loads the weights of the file. Returns __GIM_OK, or __GIM_NOT_OK (the reason is logged). */
		virtual _gim_flag		load		( const char * path ) = 0;
		/*! Starts a new conversation: the state goes back to the beginning. */
		virtual void			reset		( void ) = 0;
		/*! Reads one token and updates the state. Out-of-range tokens are refused (logged). */
		virtual void			step		( int token ) = 0;
		/*! The scores of the next token, one per token of the vocabulary (valid after step() and load()). */
		virtual const float *	logits		( void ) const = 0;
		/*! The number of tokens of the vocabulary (V). */
		virtual int				vocabulary	( void ) const = 0;
		/*! The model is loaded and usable. */
		virtual _gim_flag		ready		( void ) const = 0;
};

/*! Creates the model that the file is of, by its magic: GKGR gives a GRU, GKTR a Transformer. The model is NOT loaded
	yet (call load()). Returns NULL if the file is not of a known kind (the reason is logged). Delete it when done. */
lm_base * lm_create_for( const char * path );

#endif /* _GIM_ASSISTANT_LM_H_ */
