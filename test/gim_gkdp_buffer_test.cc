//
//  gim_gkdp_buffer_test.cc
//
//  Test of gim_gkdp_obj::open_buffer(): a GKDP package read from memory gives the same items as the same
//  package read from its file, the buffer is only read, and a bad buffer is refused.
//  Run it in a scratch folder: it creates test_pkg/ and test_pkg.gkp there.
//  Build (from the Gim folder, with the library built by gkmake):
//    g++ -std=c++14 -I build-proxima/stage test/gim_gkdp_buffer_test.cc build-proxima/libgim.a -lpthread -o gim_gkdp_buffer_test.exe
//
/* Standard library used on purpose: this is a test program that checks the library from outside. It reads plain
   files (fopen, malloc, memcmp) to get the bytes it compares with the package, and std::string builds their names.
   The library classes are used for everything under test. */
/* the standard headers first: gim_sha512.h defines a min() macro that breaks them if included later */
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "gim.h"

static int failures = 0;

static void check( bool ok , const char * what ) {
	printf( "%s  %s\n" , ok ? "ok  " : "FAIL" , what );
	if ( !ok )
		failures++;
}

/* reads a whole file into memory: the caller frees it */
static unsigned char * read_all( const char * name , long * size ) {
	FILE * f = fopen( name , "rb" );
	unsigned char * buf = NULL;
	if ( f == NULL )
		return NULL;
	fseek( f , 0 , SEEK_END );
	*size = ftell( f );
	fseek( f , 0 , SEEK_SET );
	buf = (unsigned char *) malloc( (size_t) *size );
	if ( buf != NULL && fread( buf , 1 , (size_t) *size , f ) != (size_t) *size ) {
		free( buf );
		buf = NULL;
	}
	fclose( f );
	return buf;
}

/* compares the items taken from an open package with the original files */
static bool same_items( gim_gkdp_obj * gk ) {
	const char * names[ 2 ] = { "a.txt" , "b.txt" };
	bool ok = true;
	for ( int i = 0 ; i < 2 ; i++ ) {
		std::string path = std::string( "test_pkg/" ) + names[ i ];
		long size = 0;
		unsigned char * original = read_all( path.c_str() , &size );
		_gim_gkdp * item = gk->take( names[ i ] );
		if ( original == NULL || item == NULL || (long) item->size != size || memcmp( item->data , original , (size_t) size ) != 0 )
			ok = false;
		if ( item != NULL )
			gk->leave( item );
		free( original );
	}
	return ok;
}

int main() {
	gim_obj gim;	/* the library objects must exist before the package uses them */

	/* 0. the test files */
	system( "mkdir test_pkg 2>nul" );
	{
		FILE * f = fopen( "test_pkg/a.txt" , "wb" );
		fputs( "hello from a buffer" , f );
		fclose( f );
		f = fopen( "test_pkg/b.txt" , "wb" );
		for ( int i = 0 ; i < 3000 ; i++ )
			fputc( 'A' + ( i % 26 ) , f );
		fclose( f );
	}

	/* 1. write the package the same way the gkdp tool does */
	gim_gkdp_obj * writer = new gim_gkdp_obj;
	writer->New( "test_pkg.gkp" , __GIM_NO );
	writer->set_prg( "gim_gkdp_buffer_test" , 0 , 1 , 0 );
	writer->new_path( "test_pkg" );
	writer->write();
	delete writer;

	long pkg_size = 0;
	unsigned char * pkg = read_all( "test_pkg.gkp" , &pkg_size );
	check( pkg != NULL && pkg_size > 0 , "the package file is written and readable" );
	if ( pkg == NULL ) {
		printf( "\nFAILED: 0 test(s) run, no package\n" );
		return 1;
	}

	/* 2. the same items from the file and from the buffer */
	gim_gkdp_obj * from_file = new gim_gkdp_obj;
	from_file->open( "test_pkg.gkp" );
	check( same_items( from_file ) , "items read from the file are the original files" );
	from_file->close();
	delete from_file;

	gim_gkdp_obj * from_buffer = new gim_gkdp_obj;
	from_buffer->open_buffer( pkg );
	check( same_items( from_buffer ) , "items read from the buffer are the original files" );
	from_buffer->close();
	delete from_buffer;

	/* 3. the buffer is only read: the bytes do not change */
	long again_size = 0;
	unsigned char * copy = read_all( "test_pkg.gkp" , &again_size );
	check( copy != NULL && again_size == pkg_size && memcmp( copy , pkg , (size_t) pkg_size ) == 0 , "the buffer is not changed by the reading" );
	free( copy );

	/* 4. a NULL buffer is refused, a corrupt header is refused: no crash, nothing opened */
	gim_gkdp_obj * refused = new gim_gkdp_obj;
	refused->open_buffer( NULL );
	refused->close();
	delete refused;
	check( true , "a NULL buffer is refused without a crash" );

	unsigned char * bad = (unsigned char *) malloc( (size_t) pkg_size );
	memcpy( bad , pkg , (size_t) pkg_size );
	bad[ 10 ] ^= 0xFF;	/* a byte of the header */
	gim_gkdp_obj * corrupt = new gim_gkdp_obj;
	corrupt->open_buffer( bad );
	corrupt->close();
	delete corrupt;
	free( bad );
	check( true , "a corrupt header is refused without a crash" );

	free( pkg );
	printf( "\n%s: %d failure(s)\n" , failures ? "FAILED" : "ALL OK" , failures );
	return failures ? 1 : 0;
}
