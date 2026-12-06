//
//  transformer_model.cc  -  loads a .gktr file and runs the Transformer one token at a time (see transformer_model.h)
//
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "transformer_model.h"

/* the file layout written by scripts/export_tr.py */
static const unsigned char GKTR_MAGIC[ 4 ] = { 'G' , 'K' , 'T' , 'R' };
static const uint32_t GKTR_VERSION = 1;
static const size_t GKTR_HEADER = 32;		/* magic, version, V, D, L, HEADS, FF, MAXLEN */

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

/* the size of the i-th tensor of the file: 0 E, 1 P, then 16 per layer, then lnfg, lnfb, Wout, bout */
static void tensor_size( int i , int V , int D , int FF , int M , int L , int * rows , int * cols ) {
	if ( i == 0 ) { *rows = V;  *cols = D;  return; }
	if ( i == 1 ) { *rows = M;  *cols = D;  return; }
	int last = 2 + 16 * L;
	if ( i >= last ) {
		int k = i - last;
		if ( k == 0 || k == 1 ) { *rows = D;  *cols = 1; }
		else if ( k == 2 )      { *rows = V;  *cols = D; }
		else                    { *rows = V;  *cols = 1; }
		return;
	}
	switch ( ( i - 2 ) % 16 ) {
		case 0:  case 1:  case 10: case 11:                  *rows = D;  *cols = 1;  break;	/* ln1g ln1b ln2g ln2b */
		case 2:  case 4:  case 6:  case 8:                   *rows = D;  *cols = D;  break;	/* Wq Wk Wv Wo */
		case 3:  case 5:  case 7:  case 9:  case 15:         *rows = D;  *cols = 1;  break;	/* bq bk bv bo b2 */
		case 12:                                             *rows = FF; *cols = D;  break;	/* W1 */
		case 13:                                             *rows = FF; *cols = 1;  break;	/* b1 */
		default:                                             *rows = D;  *cols = FF; break;	/* W2 */
	}
}

/* out = b + W * in, with W of rows x cols, row by row (the row of a Linear is the output) */
static void matvec( const float * W , int rows , int cols , const float * in , const float * b , float * out ) {
	for ( int i = 0 ; i < rows ; i++ ) {
		const float * w = W + (size_t) i * cols;
		float s = b[ i ];
		for ( int j = 0 ; j < cols ; j++ )
			s += w[ j ] * in[ j ];
		out[ i ] = s;
	}
}

/* LayerNorm over n values, eps 1e-5 as torch.nn.LayerNorm */
static void layer_norm( const float * in , const float * g , const float * b , float * out , int n ) {
	float mean = 0.0f , var = 0.0f;
	for ( int i = 0 ; i < n ; i++ )
		mean += in[ i ];
	mean /= (float) n;
	for ( int i = 0 ; i < n ; i++ )
		var += ( in[ i ] - mean ) * ( in[ i ] - mean );
	var /= (float) n;
	float inv = 1.0f / sqrtf( var + 1e-5f );
	for ( int i = 0 ; i < n ; i++ )
		out[ i ] = ( in[ i ] - mean ) * inv * g[ i ] + b[ i ];
}

/* GELU, tanh approximation as torch.nn.functional.gelu(approximate="tanh") */
static float gelu_tanh( float x ) {
	const float c = 0.7978845608028654f;		/* sqrt(2/pi) */
	return 0.5f * x * ( 1.0f + tanhf( c * ( x + 0.044715f * x * x * x ) ) );
}

tr_model_obj::tr_model_obj( void ) {
	params = NULL;
	cache = NULL;
	work = NULL;
	lay = NULL;
	hist = NULL;
	E = P = lnfg = lnfb = Wout = bout = NULL;
	x = y = q = o = t1 = hid = att = out = NULL;
	V = D = L = HEADS = FF = M = 0;
	len = 0;
	is_ready = __GIM_NO;
}

tr_model_obj::~tr_model_obj( void ) {
	if ( params != NULL )
		gim_memory->Unlock_and_free( params );
	if ( cache != NULL )
		gim_memory->Unlock_and_free( cache );
	if ( work != NULL )
		gim_memory->Unlock_and_free( work );
	if ( lay != NULL )
		gim_memory->Unlock_and_free( lay );
	if ( hist != NULL )
		gim_memory->Unlock_and_free( hist );
}

_gim_flag tr_model_obj::load( const char * path ) {
	is_ready = __GIM_NO;
	if ( ! host_is_little_endian() ) {
		gim_error->set( GIM_ERROR_CRITICAL , "tr_model_obj::load" , "the weights are read as little-endian: this host is not" , __GIM_NOT_OK );
		return __GIM_NOT_OK;
	}
	gim_file_obj file( path );
	if ( file.check() != __GIM_EXIST ) {
		gim_error->Set( GIM_ERROR_CRITICAL , "tr_model_obj::load" , "weights file not found: %s" , path );
		return __GIM_NOT_OK;
	}
	_gim_buffer raw = file.load();
	const unsigned char * data = (const unsigned char *) raw;
	size_t n = file.size();
	if ( ( data == NULL ) || ( n < GKTR_HEADER + 32 ) ) {
		gim_error->Set( GIM_ERROR_CRITICAL , "tr_model_obj::load" , "weights file too short: %s" , path );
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
		gim_error->Set( GIM_ERROR_CRITICAL , "tr_model_obj::load" , "SHA-256 of the weights does not match: the file is damaged or incomplete (%s)" , path );
		file.close();
		return __GIM_NOT_OK;
	}
	if ( memcmp( data , GKTR_MAGIC , 4 ) != 0 || le32( data + 4 ) != GKTR_VERSION ) {
		gim_error->Set( GIM_ERROR_CRITICAL , "tr_model_obj::load" , "not a GKTR version 1 file: %s" , path );
		file.close();
		return __GIM_NOT_OK;
	}
	int nV = (int) le32( data + 8 ) , nD = (int) le32( data + 12 ) , nL = (int) le32( data + 16 );
	int nH = (int) le32( data + 20 ) , nFF = (int) le32( data + 24 ) , nM = (int) le32( data + 28 );
	if ( nV <= 0 || nV > 100000 || nD <= 0 || nD > 4096 || nL <= 0 || nL > 64 || nH <= 0 || nH > 64 ||
		 ( nD % nH ) != 0 || nFF <= 0 || nFF > 16384 || nM <= 0 || nM > 4096 ) {
		gim_error->set( GIM_ERROR_CRITICAL , "tr_model_obj::load" , "sizes out of range" , __GIM_NOT_OK );
		file.close();
		return __GIM_NOT_OK;
	}
	int count = 2 + 16 * nL + 4;
	size_t total = 0;
	for ( int i = 0 ; i < count ; i++ ) {
		int r , c;
		tensor_size( i , nV , nD , nFF , nM , nL , &r , &c );
		total += (size_t) r * c;
	}
	/* allocations: the weights, the layers, the cache (keys and values), the working arrays, the tokens */
	params = (float *) gim_memory->Alloc( total * sizeof( float ) , __GIM_MEM_OTHER , __GIM_HIDE );
	lay = (layer *) gim_memory->Alloc( sizeof( layer ) * nL , __GIM_MEM_OTHER , __GIM_HIDE );
	cache = (float *) gim_memory->Alloc( sizeof( float ) * 2 * (size_t) nL * nM * nD , __GIM_MEM_OTHER , __GIM_HIDE );
	work = (float *) gim_memory->Alloc( sizeof( float ) * ( 5 * (size_t) nD + nFF + nM + nV ) , __GIM_MEM_OTHER , __GIM_HIDE );
	hist = (int *) gim_memory->Alloc( sizeof( int ) * nM , __GIM_MEM_OTHER , __GIM_HIDE );
	float ** ptr = (float **) gim_memory->Alloc( sizeof( float * ) * count , __GIM_MEM_OTHER , __GIM_HIDE );
	if ( params == NULL || lay == NULL || cache == NULL || work == NULL || hist == NULL || ptr == NULL ) {
		gim_error->set( GIM_ERROR_CRITICAL , "tr_model_obj::load" , "not enough memory for the model" , __GIM_NOT_OK );
		if ( ptr != NULL ) gim_memory->Unlock_and_free( ptr );
		file.close();
		return __GIM_NOT_OK;
	}
	/* the tensors, in the order of the file */
	float * cursor = params;
	size_t pos = GKTR_HEADER;
	for ( int i = 0 ; i < count ; i++ ) {
		int r , c;
		tensor_size( i , nV , nD , nFF , nM , nL , &r , &c );
		if ( pos + 8 > body ) {
			gim_error->set( GIM_ERROR_CRITICAL , "tr_model_obj::load" , "weights file ends before the tensors" , __GIM_NOT_OK );
			goto failed;
		}
		int rows = (int) le32( data + pos ) , cols = (int) le32( data + pos + 4 );
		pos += 8;
		if ( ( rows != r ) || ( cols != c ) ) {
			gim_error->set( GIM_ERROR_CRITICAL , "tr_model_obj::load" , "a tensor does not have the size of the layout" , __GIM_NOT_OK );
			goto failed;
		}
		size_t cnt = (size_t) r * c;
		if ( pos + 4 * cnt > body ) {
			gim_error->set( GIM_ERROR_CRITICAL , "tr_model_obj::load" , "weights file ends inside a tensor" , __GIM_NOT_OK );
			goto failed;
		}
		ptr[ i ] = cursor;
		for ( size_t k = 0 ; k < cnt ; k++ )
			cursor[ k ] = f32_le( data + pos + 4 * k );
		pos += 4 * cnt;
		cursor += cnt;
	}
	if ( pos != body ) {
		gim_error->set( GIM_ERROR_CRITICAL , "tr_model_obj::load" , "extra bytes after the tensors" , __GIM_NOT_OK );
		goto failed;
	}
	/* the pointers of the model */
	V = nV;  D = nD;  L = nL;  HEADS = nH;  FF = nFF;  M = nM;
	E = ptr[ 0 ];
	P = ptr[ 1 ];
	for ( int l = 0 ; l < nL ; l++ ) {
		int b = 2 + 16 * l;
		lay[ l ].ln1g = ptr[ b + 0 ];  lay[ l ].ln1b = ptr[ b + 1 ];
		lay[ l ].Wq = ptr[ b + 2 ];    lay[ l ].bq = ptr[ b + 3 ];
		lay[ l ].Wk = ptr[ b + 4 ];    lay[ l ].bk = ptr[ b + 5 ];
		lay[ l ].Wv = ptr[ b + 6 ];    lay[ l ].bv = ptr[ b + 7 ];
		lay[ l ].Wo = ptr[ b + 8 ];    lay[ l ].bo = ptr[ b + 9 ];
		lay[ l ].ln2g = ptr[ b + 10 ]; lay[ l ].ln2b = ptr[ b + 11 ];
		lay[ l ].W1 = ptr[ b + 12 ];   lay[ l ].b1 = ptr[ b + 13 ];
		lay[ l ].W2 = ptr[ b + 14 ];   lay[ l ].b2 = ptr[ b + 15 ];
	}
	lnfg = ptr[ count - 4 ];
	lnfb = ptr[ count - 3 ];
	Wout = ptr[ count - 2 ];
	bout = ptr[ count - 1 ];
	x = work;
	y = x + nD;
	q = y + nD;
	o = q + nD;
	t1 = o + nD;
	hid = t1 + nD;
	att = hid + nFF;
	out = att + nM;
	gim_memory->Unlock_and_free( ptr );
	file.close();
	reset();
	is_ready = __GIM_YES;
	return __GIM_OK;

failed:
	gim_memory->Unlock_and_free( ptr );
	file.close();
	return __GIM_NOT_OK;
}

void tr_model_obj::reset( void ) {
	len = 0;
}

_gim_flag tr_model_obj::ready( void ) const {
	return is_ready;
}

int tr_model_obj::vocabulary( void ) const {
	return V;
}

int tr_model_obj::layers( void ) const {
	return L;
}

int tr_model_obj::dimension( void ) const {
	return D;
}

int tr_model_obj::maxlen( void ) const {
	return M;
}

const float * tr_model_obj::logits( void ) const {
	return out;
}

void tr_model_obj::step( int token ) {
	if ( ! is_ready )
		return;
	if ( ( token < 0 ) || ( token >= V ) ) {
		gim_error->Set( GIM_ERROR_WARNING , "tr_model_obj::step" , "token %d out of range (vocabulary %d)" , token , V );
		return;
	}
	if ( len >= M )
		rebuild();
	forward( token , true );
}

/* the sequence is longer than the positions of the model: the last half is kept, and the cache is filled again
   with it (positions start again from zero) */
void tr_model_obj::rebuild( void ) {
	int keep = M / 2;
	memmove( hist , hist + ( len - keep ) , sizeof( int ) * keep );
	len = 0;
	for ( int i = 0 ; i < keep ; i++ )
		forward( hist[ i ] , false );
}

/* one token at position len: the new key and value go to the cache, the output of the layers goes to x */
void tr_model_obj::forward( int token , bool want_logits ) {
	int t = len;
	hist[ t ] = token;
	const float * Et = E + (size_t) token * D;
	const float * Pt = P + (size_t) t * D;
	for ( int d = 0 ; d < D ; d++ )
		x[ d ] = Et[ d ] + Pt[ d ];
	int dh = D / HEADS;
	float scale = 1.0f / sqrtf( (float) dh );
	for ( int l = 0 ; l < L ; l++ ) {
		const layer & Ly = lay[ l ];
		float * Keys = cache + (size_t) l * M * D;
		float * Vals = cache + ( (size_t) L * M + (size_t) l * M ) * D;
		layer_norm( x , Ly.ln1g , Ly.ln1b , y , D );
		matvec( Ly.Wq , D , D , y , Ly.bq , q );
		matvec( Ly.Wk , D , D , y , Ly.bk , Keys + (size_t) t * D );
		matvec( Ly.Wv , D , D , y , Ly.bv , Vals + (size_t) t * D );
		/* attention of each head over the positions 0..t (causal) */
		for ( int h = 0 ; h < HEADS ; h++ ) {
			const float * qh = q + h * dh;
			float mx = -1e30f;
			for ( int j = 0 ; j <= t ; j++ ) {
				const float * kj = Keys + (size_t) j * D + h * dh;
				float s = 0.0f;
				for ( int e = 0 ; e < dh ; e++ )
					s += qh[ e ] * kj[ e ];
				att[ j ] = s * scale;
				if ( att[ j ] > mx )
					mx = att[ j ];
			}
			float sum = 0.0f;
			for ( int j = 0 ; j <= t ; j++ ) {
				att[ j ] = expf( att[ j ] - mx );
				sum += att[ j ];
			}
			float * oh = o + h * dh;
			for ( int e = 0 ; e < dh ; e++ )
				oh[ e ] = 0.0f;
			for ( int j = 0 ; j <= t ; j++ ) {
				float a = att[ j ] / sum;
				const float * vj = Vals + (size_t) j * D + h * dh;
				for ( int e = 0 ; e < dh ; e++ )
					oh[ e ] += a * vj[ e ];
			}
		}
		matvec( Ly.Wo , D , D , o , Ly.bo , t1 );
		for ( int d = 0 ; d < D ; d++ )
			x[ d ] += t1[ d ];
		layer_norm( x , Ly.ln2g , Ly.ln2b , y , D );
		matvec( Ly.W1 , FF , D , y , Ly.b1 , hid );
		for ( int f = 0 ; f < FF ; f++ )
			hid[ f ] = gelu_tanh( hid[ f ] );
		matvec( Ly.W2 , D , FF , hid , Ly.b2 , t1 );
		for ( int d = 0 ; d < D ; d++ )
			x[ d ] += t1[ d ];
	}
	len = t + 1;
	if ( want_logits ) {
		layer_norm( x , lnfg , lnfb , y , D );
		matvec( Wout , V , D , y , bout , out );
	}
}
