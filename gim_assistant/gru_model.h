//
//  gru_model.h  -  the GRU of gim_assistant: loads the .gkgr file (SYNC/FORMATO_PESI_GRU.md) and gives the scores
//  of the next word, one word at a time. The state is kept in the object: reset() starts a new conversation.
//
//  Storage: the weights and the working arrays are allocated with gim_memory (the buffers of Gim). The math is written
//  here in plain loops: Gim has no class for matrix products. Not thread-safe: one model per thread.
//
#ifndef _GIM_ASSISTANT_GRU_MODEL_H_
#define _GIM_ASSISTANT_GRU_MODEL_H_

#include "lm.h"

class gru_model_obj : public lm_base {
	public:
		gru_model_obj( void );
		~gru_model_obj( void );
		/*! Loads a .gkgr file: checks magic, version, sizes and the SHA-256 trailer, then copies the 12 tensors.
			\param path	the file
			\return		__GIM_OK, or __GIM_NOT_OK (the reason is logged)
		*/
		_gim_flag		load		( const char * path );
		/*! Starts a new conversation: the state goes back to zero. */
		void			reset		( void );
		/*! Reads one word (its index in the vocabulary) and updates the state. Out-of-range indexes are refused (logged). */
		void			step		( int token );
		/*! The scores of the next word, one per word of the vocabulary (valid after load()). */
		const float *	logits		( void ) const;
		int				vocabulary	( void ) const;	/*!< V */
		int				embedding	( void ) const;	/*!< D */
		int				hidden		( void ) const;	/*!< H */
		/*! The model is loaded and usable. */
		_gim_flag		ready		( void ) const;
	private:
		void			compute_logits	( void );
		float *			params;		/*!< all the weights, in one block */
		float *			work;		/*!< state and working arrays, in one block */
		float *			E;			/*!< embedding, V x D */
		float *			Wz , * Uz , * bz;
		float *			Wr , * Ur , * br;
		float *			Wh , * Uh , * bh;
		float *			Wo , * bo;
		float *			h;			/*!< the state, H */
		float *			z;			/*!< update gate, H */
		float *			r;			/*!< reset gate, H */
		float *			hc;			/*!< candidate, H */
		float *			out;		/*!< scores, V */
		int				V , D , H;
		_gim_flag		is_ready;
};

#endif /* _GIM_ASSISTANT_GRU_MODEL_H_ */
