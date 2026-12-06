/*
 * gim_getopt_test.cc - test of gim_getopt_obj (command line options, src/gim_getopt.cc).
 * Run: the exit code is 0 when all checks pass. Every failed check prints its line, so a failure can be found in the log.
 * It checks what include/gim_getopt.h promises: valid options, missing value, unknown option, the two modes of the
 * status (with and without a leading ':'), search(), and a second call of scanopt() on the same object.
 */

#include <stdio.h>
#include <string.h>
#include <gim/gim.h>

/* the allocations alive now: in gim_alloc_count.cc (link it with the --wrap options, see the end of this file) */
long alloc_live( void );

static int g_fail = 0;
static int g_pass = 0;

#define CHECK( cond ) do { if ( cond ) { g_pass++; } else { g_fail++; printf( "FAIL line %d: %s\n" , __LINE__ , #cond ); } } while ( 0 )

int main( void ) {
	gim_set_application_name( "gim_getopt_test" );
	gim_obj * gim = new gim_obj;

	/* 1. valid option, no value: one option found, no argument, no error */
	{
		char * argv[] = { (char *) "prog" , (char *) "-a" };
		gim_getopt_obj opt;
		opt.scanopt( 2 , argv , "a" );
		CHECK( opt.opt_members() == 1 );
		CHECK( opt.err_members() == 0 );
		CHECK( opt.errors_present() == __GIM_NO );
		opt.rewind();
		gim_option_item * it = opt.getoption();
		CHECK( it != NULL );
		if ( it != NULL ) {
			CHECK( it->option == 'a' );
			CHECK( it->argument == NULL );
			CHECK( it->status == __GIM_OPT_OK );
		}
	}

	/* 2. valid option with a value: the argument is copied */
	{
		char * argv[] = { (char *) "prog" , (char *) "-b" , (char *) "file.txt" };
		gim_getopt_obj opt;
		opt.scanopt( 3 , argv , "b:" );
		CHECK( opt.opt_members() == 1 );
		opt.rewind();
		gim_option_item * it = opt.getoption();
		CHECK( it != NULL );
		if ( it != NULL ) {
			CHECK( it->option == 'b' );
			CHECK( it->argument != NULL && strcmp( it->argument , "file.txt" ) == 0 );
			CHECK( it->status == __GIM_OPT_OK );
		}
	}

	/* 3. missing value, with the leading ':' -> __GIM_OPT_NO_ARG */
	{
		char * argv[] = { (char *) "prog" , (char *) "-b" };
		gim_getopt_obj opt;
		opt.scanopt( 2 , argv , ":b:" );
		CHECK( opt.opt_members() == 0 );
		CHECK( opt.err_members() == 1 );
		CHECK( opt.errors_present() == __GIM_YES );
		opt.rewind();
		gim_option_item * it = opt.geterror();
		CHECK( it != NULL );
		if ( it != NULL ) {
			CHECK( it->option == 'b' );
			CHECK( it->status == __GIM_OPT_NO_ARG );
		}
	}

	/* 4. missing value, WITHOUT the leading ':' -> __GIM_OPT_NOT_OK (the header says both missing and unknown give NOT_OK) */
	{
		char * argv[] = { (char *) "prog" , (char *) "-b" };
		gim_getopt_obj opt;
		opt.scanopt( 2 , argv , "b:" );
		CHECK( opt.err_members() == 1 );
		opt.rewind();
		gim_option_item * it = opt.geterror();
		CHECK( it != NULL );
		if ( it != NULL ) {
			CHECK( it->option == 'b' );
			CHECK( it->status == __GIM_OPT_NOT_OK );
		}
	}

	/* 5. unknown option, with the leading ':' -> __GIM_OPT_UNKNOWN */
	{
		char * argv[] = { (char *) "prog" , (char *) "-z" };
		gim_getopt_obj opt;
		opt.scanopt( 2 , argv , ":a" );
		CHECK( opt.opt_members() == 0 );
		CHECK( opt.err_members() == 1 );
		opt.rewind();
		gim_option_item * it = opt.geterror();
		CHECK( it != NULL );
		if ( it != NULL ) {
			CHECK( it->option == 'z' );
			CHECK( it->status == __GIM_OPT_UNKNOWN );
		}
	}

	/* 6. unknown option, WITHOUT the leading ':' -> __GIM_OPT_NOT_OK */
	{
		char * argv[] = { (char *) "prog" , (char *) "-z" };
		gim_getopt_obj opt;
		opt.scanopt( 2 , argv , "a" );
		CHECK( opt.err_members() == 1 );
		opt.rewind();
		gim_option_item * it = opt.geterror();
		CHECK( it != NULL );
		if ( it != NULL ) {
			CHECK( it->status == __GIM_OPT_NOT_OK );
		}
	}

	/* 7. search(): present options are found, an absent one is not, and search() does not move the current item */
	{
		char * argv[] = { (char *) "prog" , (char *) "-a" , (char *) "-b" , (char *) "v" };
		gim_getopt_obj opt;
		opt.scanopt( 4 , argv , "ab:" );
		CHECK( opt.search( 'a' ) == __GIM_YES );
		CHECK( opt.search( 'b' ) == __GIM_YES );
		CHECK( opt.search( 'c' ) == __GIM_NO );
		opt.rewind();
		gim_option_item * it = opt.getoption();
		CHECK( it != NULL && it->option == 'a' );
		opt.search( 'b' );
		it = opt.getoption();
		CHECK( it != NULL && it->option == 'a' );
	}

	/* 8. two calls of scanopt() on the same object: the lists must describe the second call only */
	{
		char * argv1[] = { (char *) "prog" , (char *) "-a" };
		char * argv2[] = { (char *) "prog" , (char *) "-b" };
		gim_getopt_obj opt;
		opt.scanopt( 2 , argv1 , "ab" );
		opt.scanopt( 2 , argv2 , "ab" );
		CHECK( opt.opt_members() == 1 );
		opt.rewind();
		gim_option_item * it = opt.getoption();
		CHECK( it != NULL && it->option == 'b' );
	}

	/* 9. no leak: the scans (their arguments, strdup, and their items) and the destructor leave nothing alive */
	{
		char * argv[] = { (char *) "prog" , (char *) "-a" , (char *) "-b" , (char *) "value-of-b" };
		const int rounds = 2000;
		long before = alloc_live();
		for ( int round = 0 ; round < rounds ; round++ ) {
			gim_getopt_obj opt;
			opt.scanopt( 4 , argv , "ab:" );
			opt.scanopt( 4 , argv , "ab:" );
		}
		long after = alloc_live();
		CHECK( after == before );
		if ( after != before )
			printf( "     allocations alive: before %ld, after %ld\n" , before , after );
	}

	printf( "gim_getopt_test: %d passed, %d failed\n" , g_pass , g_fail );
	delete gim;
	return ( g_fail == 0 ) ? 0 : 1;
}

/*
	Build (MinGW, Windows) with the libgim.a of this machine's build folder, as for gim_list_test.cc. The leak check
	(case 9) counts the allocations with gim_alloc_count.cc, so the --wrap options are needed:
	  g++ -std=c++17 -I build_e/stage -I include test/gim_getopt_test.cc test/gim_alloc_count.cc build_e/libgim.a -static \
	      -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free,--wrap=strdup \
	      -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32 \
	      -o <folder>/gim_getopt_test.exe
*/
