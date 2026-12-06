//
//  lm.cc  -  chooses the language model of a file by its magic (see lm.h)
//
#include <string.h>
#include "lm.h"
#include "gru_model.h"
#include "transformer_model.h"

lm_base * lm_create_for( const char * path ) {
	gim_file_obj file( path );
	if ( file.check() != __GIM_EXIST ) {
		gim_error->Set( GIM_ERROR_CRITICAL , "lm_create_for" , "weights file not found: %s" , path );
		return NULL;
	}
	_gim_buffer raw = file.load();
	const unsigned char * data = (const unsigned char *) raw;
	if ( ( data == NULL ) || ( file.size() < 4 ) ) {
		gim_error->Set( GIM_ERROR_CRITICAL , "lm_create_for" , "weights file too short: %s" , path );
		file.close();
		return NULL;
	}
	bool is_gru = memcmp( data , "GKGR" , 4 ) == 0;
	bool is_transformer = memcmp( data , "GKTR" , 4 ) == 0;
	file.close();
	if ( is_gru )
		return new gru_model_obj;
	if ( is_transformer )
		return new tr_model_obj;
	gim_error->Set( GIM_ERROR_CRITICAL , "lm_create_for" , "not a GKGR (GRU) or GKTR (Transformer) file: %s" , path );
	return NULL;
}
