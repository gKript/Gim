//
//  gru_model.cc  -  loads a .gkgr file and runs the GRU one word at a time (see gru_model.h)
//
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "gru_model.h"

/* the file layout of SYNC/FORMATO_PESI_GRU.md */
static const unsigned char GKGR_MAGIC[ 4 ] = { 'G' , 'K' , 'G' , 'R' };
static const uint32_t GKGR_VERSION = 1;

static uint32_t le32( const unsigned char * p ) {
	return (uint32_t) p[ 0 ] | ( (uint32_t) p[ 1 ] << 8 ) | ( (uint32_t) p[ 2 ] << 16 ) | ( (uint32_t) p[ 3 ] << 24 );
}

/* a float32 stored little-endian: read as an integer, then the same bits as a float (the host must be little-endian) */
static float f32_le( const unsigned char * p ) {
	uint32_t u = le32( p );
	float f;
	memcpy( &f , &u , sizeof( f ) );
	return f;
}

static bool host_is_little_endian( void ) {
	uint32_t one = 1;
	unsigned char b;
	memcpy( &b , &one , 1 );
	return b == 1;
}

static float sigmoid_f( float x ) {
	return 1.0f / ( 1.0f + expf( -x ) );
}

gru_model_obj::gru_model_obj( void ) {
	params = NULL;
	work = NULL;
	E = Wz = Uz = bz = Wr = Ur = br = Wh = Uh = bh = Wo = bo = NULL;
	h = z = r = hc = out = NULL;
	V = D = H = 0;
	is_ready = __GIM_NO;
}

gru_model_obj::~gru_model_obj( void ) {
	if ( params != NULL )
		gim_memory->Unlock_and_free( params );
	if ( work != NULL )
		gim_memory->Unlock_and_free( work );
}

_gim_flag gru_model_obj::load( const char * path ) {
	is_ready = __GIM_NO;
	if ( ! host_is_little_endian() ) {
		gim_error->set( GIM_ERROR_CRITICAL , "gru_model_obj::load" , "the weights are read as little-endian: this host is not" , __GIM_NOT_OK );
		return __GIM_NOT_OK;
	}
	gim_file_obj file( path );
	if ( file.check() != __GIM_EXIST ) {
		gim_error->Set( GIM_ERROR_CRITICAL , "gru_model_obj::load" , "weights file not found: %s" , path );
		return __GIM_NOT_OK;
	}
	_gim_buffer raw = file.load();
	const unsigned char * data = (const unsigned char *) raw;
	size_t n = file.size();
	if ( ( data == NULL ) || ( n < 20 + 32 ) ) {
		gim_error->Set( GIM_ERROR_CRITICAL , "gru_model_obj::load" , "weights file too short: %s" , path );
		file.close();
		return __GIM_NOT_OK;
	}
	/* the SHA-256 trailer over everything before it */
	size_t body = n - 32;
	sha2_context ctx;
	gim_sha256_obj sha;
	unsigned char digest[ 32 ];
	sha.SHA256_init( &ctx );
	sha.SHA256_update( &ctx , (unsigned char *) data , (int) body );
	sha.SHA256_final( &ctx , digest );
	if ( memcmp( digest , data + body , 32 ) != 0 ) {
		gim_error->Set( GIM_ERROR_CRITICAL , "gru_model_obj::load" , "SHA-256 of the weights does not match: the file is damaged or incomplete (%s)" , path );
		file.close();
		return __GIM_NOT_OK;
	}
	if ( memcmp( data , GKGR_MAGIC , 4 ) != 0 || le32( data + 4 ) != GKGR_VERSION ) {
		gim_error->Set( GIM_ERROR_CRITICAL , "gru_model_obj::load" , "not a GKGR version 1 file: %s" , path );
		file.close();
		return __GIM_NOT_OK;
	}
	int nV = (int) le32( data + 8 ) , nD = (int) le32( data + 12 ) , nH = (int) le32( data + 16 );
	if ( nV <= 0 || nD <= 0 || nH <= 0 || nV > 100000 || nD > 4096 || nH > 4096 ) {
		gim_error->set( GIM_ERROR_CRITICAL , "gru_model_obj::load" , "sizes out of range" , __GIM_NOT_OK );
		file.close();
		return __GIM_NOT_OK;
	}

	/* the 12 tensors, in the order of the format: name, rows, cols */
	struct spec { int rows , cols; };
	const spec expect[ 12 ] = {
		{ nV , nD } , { nH , nD } , { nH , nH } , { nH , 1 } ,
		{ nH , nD } , { nH , nH } , { nH , 1 } ,
		{ nH , nD } , { nH , nH } , { nH , 1 } ,
		{ nV , nH } , { nV , 1 } };
	size_t total = 0;
	for ( int t = 0 ; t < 12 ; t++ )
		total += (size_t) expect[ t ].rows * expect[ t ].cols;

	params = (float *) gim_memory->Alloc( total * sizeof( float ) , __GIM_MEM_OTHER , __GIM_HIDE );
	if ( params == NULL ) {
		gim_error->set( GIM_ERROR_CRITICAL , "gru_model_obj::load" , "not enough memory for the weights" , __GIM_NOT_OK );
		file.close();
		return __GIM_NOT_OK;
	}
	float * dst[ 12 ];
	float * cursor = params;
	for ( int t = 0 ; t < 12 ; t++ ) {
		dst[ t ] = cursor;
		cursor += (size_t) expect[ t ].rows * expect[ t ].cols;
	}
	size_t pos = 20;
	for ( int t = 0 ; t < 12 ; t++ ) {
		if ( pos + 8 > body ) {
			gim_error->set( GIM_ERROR_CRITICAL , "gru_model_obj::load" , "weights file ends before the tensors" , __GIM_NOT_OK );
			goto failed;
		}
		int rows = (int) le32( data + pos ) , cols = (int) le32( data + pos + 4 );
		pos += 8;
		if ( ( rows != expect[ t ].rows ) || ( cols != expect[ t ].cols ) ) {
			gim_error->set( GIM_ERROR_CRITICAL , "gru_model_obj::load" , "a tensor does not have the size of the header" , __GIM_NOT_OK );
			goto failed;
		}
		size_t count = (size_t) rows * cols;
		if ( pos + 4 * count > body ) {
			gim_error->set( GIM_ERROR_CRITICAL , "gru_model_obj::load" , "weights file ends inside a tensor" , __GIM_NOT_OK );
			goto failed;
		}
		for ( size_t i = 0 ; i < count ; i++ )
			dst[ t ][ i ] = f32_le( data + pos + 4 * i );
		pos += 4 * count;
	}
	if ( pos != body ) {
		gim_error->set( GIM_ERROR_CRITICAL , "gru_model_obj::load" , "extra bytes before the trailer" , __GIM_NOT_OK );
		goto failed;
	}
	file.close();

	E = dst[ 0 ];  Wz = dst[ 1 ];  Uz = dst[ 2 ];  bz = dst[ 3 ];
	Wr = dst[ 4 ]; Ur = dst[ 5 ];  br = dst[ 6 ];
	Wh = dst[ 7 ]; Uh = dst[ 8 ];  bh = dst[ 9 ];
	Wo = dst[ 10 ]; bo = dst[ 11 ];
	V = nV;  D = nD;  H = nH;

	work = (float *) gim_memory->Alloc( ( 4 * (size_t) H + (size_t) V ) * sizeof( float ) , __GIM_MEM_OTHER , __GIM_HIDE );
	if ( work == NULL ) {
		gim_error->set( GIM_ERROR_CRITICAL , "gru_model_obj::load" , "not enough memory for the working arrays" , __GIM_NOT_OK );
		return __GIM_NOT_OK;
	}
	h   = work;
	z   = h + H;
	r   = z + H;
	hc  = r + H;
	out = hc + H;
	reset();
	is_ready = __GIM_YES;
	gim_error->Set( GIM_ERROR_MESSAGE , "gru_model_obj::load" , "weights loaded: V=%d D=%d H=%d" , V , D , H );
	return __GIM_OK;

failed:
	file.close();
	gim_memory->Unlock_and_free( params );
	params = NULL;
	return __GIM_NOT_OK;
}

void gru_model_obj::reset( void ) {
	if ( h != NULL )
		memset( h , 0 , sizeof( float ) * H );
	compute_logits();
}

const float * gru_model_obj::logits( void ) const {
	return out;
}

int gru_model_obj::vocabulary( void ) const {
	return V;
}

int gru_model_obj::embedding( void ) const {
	return D;
}

int gru_model_obj::hidden( void ) const {
	return H;
}

_gim_flag gru_model_obj::ready( void ) const {
	return is_ready;
}

void gru_model_obj::step( int token ) {
	if ( ! is_ready ) {
		gim_error->set( GIM_ERROR_CRITICAL , "gru_model_obj::step" , "the model is not loaded" , __GIM_NOT_OK );
		return;
	}
	if ( ( token < 0 ) || ( token >= V ) ) {
		gim_error->Set( GIM_ERROR_CRITICAL , "gru_model_obj::step" , "word index %d out of the vocabulary (0..%d)" , token , V - 1 );
		return;
	}
	const float * x = E + (size_t) token * D;
	/* z and r use the old state; the candidate's input part is computed here too */
	for ( int i = 0 ; i < H ; i++ ) {
		float az = bz[ i ] , ar = br[ i ] , ah = bh[ i ];
		const float * wz = Wz + (size_t) i * D;
		const float * wr = Wr + (size_t) i * D;
		const float * wh = Wh + (size_t) i * D;
		for ( int j = 0 ; j < D ; j++ ) {
			az += wz[ j ] * x[ j ];
			ar += wr[ j ] * x[ j ];
			ah += wh[ j ] * x[ j ];
		}
		const float * uz = Uz + (size_t) i * H;
		const float * ur = Ur + (size_t) i * H;
		for ( int j = 0 ; j < H ; j++ ) {
			az += uz[ j ] * h[ j ];
			ar += ur[ j ] * h[ j ];
		}
		z[ i ] = sigmoid_f( az );
		r[ i ] = sigmoid_f( ar );
		hc[ i ] = ah;
	}
	/* the candidate uses r * h: the state is still the old one here */
	for ( int i = 0 ; i < H ; i++ ) {
		const float * uh = Uh + (size_t) i * H;
		float acc = hc[ i ];
		for ( int j = 0 ; j < H ; j++ )
			acc += uh[ j ] * ( r[ j ] * h[ j ] );
		hc[ i ] = tanhf( acc );
	}
	/* new state: (1 - z) * h + z * hc */
	for ( int i = 0 ; i < H ; i++ )
		h[ i ] = ( 1.0f - z[ i ] ) * h[ i ] + z[ i ] * hc[ i ];
	compute_logits();
}

void gru_model_obj::compute_logits( void ) {
	for ( int k = 0 ; k < V ; k++ ) {
		const float * wo = Wo + (size_t) k * H;
		float acc = bo[ k ];
		for ( int j = 0 ; j < H ; j++ )
			acc += wo[ j ] * h[ j ];
		out[ k ] = acc;
	}
}
