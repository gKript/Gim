//
// gim_file_load_test.cc
//
// Tests of gim_file_obj::load(): the loaded buffer has the file content and always ends with '\0'
// (one byte more than size()), with the three open methods. Before 2026-11-26 the buffer had exactly
// size() bytes and no terminator, so it could not be searched as a string.
// load() allocates the buffer in gim_memory and close() frees it: no unload() after close().
// Build: see the comment at the end of this file.

#include "gim.h"
#include <stdio.h>
#include <string.h>

gim_obj * gim;

static int failures = 0;

static void check( int ok , const char * what ) {
	if ( ok )
		printf( "ok:   %s\n" , what );
	else {
		failures++;
		printf( "FAIL: %s\n" , what );
	}
}

int main( int argc , char ** argv ) {
	const char * path = ( argc > 1 ) ? argv[ 1 ] : "gim_file_load_test.txt";
	char text[] = "first line\nCMAKE_HOME_DIRECTORY:INTERNAL=I:/GitHub Asy/Gim\nlast line";
	gim = new gim_obj;

	// flush() writes exactly the given bytes (put() with __GIM_FILE_POINTER appends a '\n')
	_gim_file out( path , __GIM_FILE_POINTER , __GIM_WRITE );
	check( out.flush( text , (int) strlen( text ) ) == __GIM_OK , "write the test file" );
	out.close();

	const _gim_flag methods[] = { __GIM_FILE_POINTER , __GIM_FILE_DESCRIPTOR , __GIM_FILE_MAPPING };
	const char * names[] = { "pointer" , "descriptor" , "mapping" };
	for ( int m = 0 ; m < 3 ; m++ ) {
		char what[128];
		_gim_file in( path , methods[ m ] , __GIM_READ );
		char * buf = in.load();
		sprintf( what , "%s: load returns a buffer" , names[ m ] );
		check( buf != NULL , what );
		if ( buf != NULL ) {
			sprintf( what , "%s: size is the text length (%u / %u)" , names[ m ] , (unsigned) in.size() , (unsigned) strlen( text ) );
			check( in.size() == strlen( text ) , what );
			sprintf( what , "%s: content is the text" , names[ m ] );
			check( memcmp( buf , text , strlen( text ) ) == 0 , what );
			sprintf( what , "%s: buffer ends with '\\0' at size()" , names[ m ] );
			check( buf[ in.size() ] == '\0' , what );
			sprintf( what , "%s: strstr finds the key" , names[ m ] );
			check( strstr( buf , "CMAKE_HOME_DIRECTORY:INTERNAL=" ) != NULL , what );
		}
		in.close();
	}

	// type(): a regular file with content, and a file of size 0
	{
		char epath[ 512 ];
		sprintf( epath , "%s.empty" , path );
		_gim_file e( epath , __GIM_FILE_POINTER , __GIM_WRITE );
		e.close();

		_gim_file t( path , __GIM_FILE_POINTER , __GIM_READ );
		check( t.type() == __GIM_REGULAR_FILE , "type: a file with content is __GIM_REGULAR_FILE" );
		t.close();

		_gim_file z( epath , __GIM_FILE_POINTER , __GIM_READ );
		check( z.type() == __GIM_EMPTY_FILE , "type: a file of size 0 is __GIM_EMPTY_FILE" );
		z.close();
		remove( epath );
	}

	// unload() then load(): the second load gives the text again, and unload() twice is harmless.
	// MAPPING is used: it copies from the map, so the position in the file does not matter.
	{
		_gim_file in( path , __GIM_FILE_MAPPING , __GIM_READ );
		char * first = in.load();
		check( first != NULL && memcmp( first , text , strlen( text ) ) == 0 , "unload: the first load gives the text" );
		in.unload();
		in.unload();
		char * second = in.load();
		check( second != NULL , "unload: load after unload returns a buffer" );
		check( second != NULL && memcmp( second , text , strlen( text ) ) == 0 , "unload: the load after unload gives the text" );
		check( second != NULL && second[ in.size() ] == '\0' , "unload: the buffer after unload still ends with '\\0'" );
		in.close();
	}

	// close() twice: the second call is refused (the item is gone), it does not free the buffer again
	{
		_gim_file c( path , __GIM_FILE_MAPPING , __GIM_READ );
		check( c.load() != NULL , "close twice: the file is loaded" );
		c.close();
		c.close();
		check( 1 , "close twice: the second close returns (no crash, no double free)" );

		// after close() every accessor gives an empty answer (no read of freed memory)
		check( c.name() == NULL , "closed: name() is NULL" );
		check( c.size() == 0 , "closed: size() is 0" );
		check( c.size( 0 ) == 0 , "closed: size(offset) is 0" );
		check( c.load() == NULL , "closed: load() is NULL" );
		check( c.buffer() == NULL , "closed: buffer() is NULL" );
		check( c.fp() == NULL , "closed: fp() is NULL" );
		check( c.fd() == -1 , "closed: fd() is -1" );
		check( c.fm() == NULL , "closed: fm() is NULL" );
		check( c.type() == __GIM_FILE_UNKNOWN , "closed: type() is __GIM_FILE_UNKNOWN" );
		check( c.flush( text , 3 ) == __GIM_NOT_OK , "closed: flush() is refused" );
		check( c.put( "x" ) == __GIM_NOT_OK , "closed: put() is refused" );
		c.unload();
		check( 1 , "closed: unload() returns" );
	}

	// flush() on the file manager: a NULL buffer and a NULL handler are both refused
	{
		char fpath[ 512 ];
		sprintf( fpath , "%s.flush" , path );
		_gim_handler * h = gim->file_manager->open( fpath , __GIM_FILE_POINTER , __GIM_WRITE );
		check( h != NULL , "flush: the test file is opened for writing" );
		if ( h != NULL ) {
			check( gim->file_manager->flush( h , NULL , 3 ) == __GIM_NOT_OK , "flush: a NULL buffer is refused" );
			check( gim->file_manager->flush( NULL , text , 3 ) == __GIM_NOT_OK , "flush: a NULL handler is refused" );
			gim->file_manager->close( h );
		}
		remove( fpath );
	}

	remove( path );
	printf( "\n%s (%d failures)\n" , failures ? "FAILED" : "ALL OK" , failures );
	delete gim;
	return failures ? 1 : 0;
}

/*
	Compile as for gim_list_test.cc (MinGW, Windows), with the libgim.a of this machine's build folder:
	  g++ -std=c++17 -I include test/gim_file_load_test.cc build_e/libgim.a -static \
	      -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32 \
	      -o <folder>/gim_file_load_test.exe
	Run it with the path of a temporary file as argument (default: gim_file_load_test.txt in the current folder).
*/
