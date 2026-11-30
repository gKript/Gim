//
// gim_directory_remove_test.cc
//
// Tests of gim_directory_obj::remove_tree() and of gim_directory_obj::items(), and of the corrected
// gim_file_manager_obj::DELETE(). The test creates its folders in the current folder: run it from a scratch folder.
// Build: see the comment at the end of this file.

#include <stdio.h>
#include <string.h>
#include <string>
#include "gim.h"	// after the standard headers: gim.h defines min and max as macros

static int failures = 0;

static void check( bool ok , const char * what ) {
	if ( ok )
		printf( "ok:   %s\n" , what );
	else {
		failures++;
		printf( "FAIL: %s\n" , what );
	}
}

static void make_file( const char * path ) {
	FILE * f = fopen( path , "wb" );
	if ( f ) {
		fputs( "x" , f );
		fclose( f );
	}
}

static bool present( const char * path ) {
	return gim_file_manager->exist( path ) == __GIM_EXIST;
}

int main( void ) {
	gim_set_application_name( "dirremove" );
	gim_obj gim;
	gim_error->set_min_type( GIM_ERROR_CRITICAL );

	/* 1. the tree: rmtree_dir/{root.txt, a/f1.txt, a/b/f2.txt, a/b/c/f3.txt, d/} */
	mkdir( "rmtree_dir" , 0777 );
	mkdir( "rmtree_dir/a" , 0777 );
	mkdir( "rmtree_dir/a/b" , 0777 );
	mkdir( "rmtree_dir/a/b/c" , 0777 );
	mkdir( "rmtree_dir/d" , 0777 );
	make_file( "rmtree_dir/root.txt" );
	make_file( "rmtree_dir/a/f1.txt" );
	make_file( "rmtree_dir/a/b/f2.txt" );
	make_file( "rmtree_dir/a/b/c/f3.txt" );

	gim_directory_obj listing;
	listing.make( "rmtree_dir" );
	check( listing.items() == 3 , "1. items(): rmtree_dir has 3 entries (a, d, root.txt)" );

	/* 2. DELETE reports the result of the system */
	check( gim_file_manager->DELETE( "rmtree_dir/root.txt" ) == __GIM_OK , "2. DELETE of an existing file returns OK" );
	check( ! present( "rmtree_dir/root.txt" ) , "2. DELETE removed the file" );
	check( gim_file_manager->DELETE( "rmtree_dir/root.txt" ) == __GIM_NOT_OK , "2. DELETE of a file that is not there returns NOT_OK" );

	/* 3. remove_tree: nested folders and files go, and the folder too */
	gim_directory_obj remover;
	check( remover.remove_tree( "rmtree_dir" ) == __GIM_OK , "3. remove_tree of the tree returns OK" );
	check( ! present( "rmtree_dir" ) , "3. the folder is gone" );
	check( ! present( "rmtree_dir/a/b/c/f3.txt" ) , "3. the deepest file is gone" );
	check( ! present( "rmtree_dir/a/b/c" ) , "3. the deepest folder is gone" );

	/* 4. a folder that does not exist is not an error */
	check( remover.remove_tree( "rmtree_dir" ) == __GIM_OK , "4. remove_tree of a missing folder returns OK" );

	/* 5. an empty folder */
	mkdir( "rmtree_empty" , 0777 );
	check( remover.remove_tree( "rmtree_empty" ) == __GIM_OK , "5. remove_tree of an empty folder returns OK" );
	check( ! present( "rmtree_empty" ) , "5. the empty folder is gone" );

	gim_directory_obj empty;
	empty.make( "rmtree_missing_never_created" );
	check( empty.items() == 0 , "6. items() of a folder that does not exist is 0" );

	printf( "\n%s: %d failure(s)\n" , failures ? "FAILED" : "ALL OK" , failures );
	return failures ? 1 : 0;
}

/*
	Compile as for gim_list_test.cc (MinGW, Windows), with the libgim.a of this machine's build folder:
	  g++ -std=c++17 -I build_e/stage/gim test/gim_directory_remove_test.cc build_e/libgim.a -static \
	      -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32 \
	      -o <folder>/gim_directory_remove_test.exe
*/
