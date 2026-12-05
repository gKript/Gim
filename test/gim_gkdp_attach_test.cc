//
// gim_gkdp_attach_test.cc
//
// Tests of gim_gkdp_obj::update(), attach(), detach() and open_attached(), and of the item counter of a package
// built with set_manual()/add() (update() builds its packages that way).
// Run it from a scratch folder: it writes its files in the current folder.
// Build: see the comment at the end of this file.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include "gim.h"	// after the standard headers: gim.h defines min and max as macros

static int failures = 0;

static void check( bool ok , const char * what ) {
	printf( "%s  %s\n" , ok ? "ok  " : "FAIL" , what );
	if ( ! ok )
		failures++;
}

static std::string read_all( const char * name ) {
	std::string s;
	FILE * f = fopen( name , "rb" );
	if ( f == NULL )
		return "<missing>";
	char buf[ 4096 ];
	size_t r;
	while ( ( r = fread( buf , 1 , sizeof( buf ) , f ) ) > 0 )
		s.append( buf , r );
	fclose( f );
	return s;
}

static void write_all( const char * name , const std::string & s ) {
	FILE * f = fopen( name , "wb" );
	fwrite( s.data() , 1 , s.size() , f );
	fclose( f );
}

/* the content of an item of an open package, or "<none>" */
static std::string item( gim_gkdp_obj * gk , const char * name ) {
	_gim_gkdp * it = gk->take( name );
	if ( it == NULL )
		return "<none>";
	std::string s( it->data , it->size );
	gk->leave( it );
	return s;
}

/* builds a package from the folder pkg_dir (a.txt and b.txt) */
static void build( const char * file , _gim_flag crypt , const char * password ) {
	gim_gkdp_obj * w = new gim_gkdp_obj;
	if ( password )
		w->set_password( password );
	w->New( file , crypt );
	w->set_prg( "attach_test" , 1 , 2 , 3 );
	w->new_path( "pkg_dir" );
	w->write();
	delete w;
}

int main( void ) {
	gim_set_application_name( "gkdpattach" );
	gim_obj gim;
	gim_error->set_min_type( GIM_ERROR_CRITICAL );

	system( "mkdir pkg_dir 2>nul" );
	const std::string A = "contenuto di a" , B( 3000 , 'B' ) , A2 = "a aggiornato, piu' lungo di prima" , C = "un file nuovo";
	write_all( "pkg_dir/a.txt" , A );
	write_all( "pkg_dir/b.txt" , B );

	/* 1. update of a plain package: replace a.txt, then add c.txt */
	build( "plain.gkp" , __GIM_SUN , NULL );
	gim_gkdp_obj * gk = new gim_gkdp_obj;
	check( gk->update( "plain.gkp" , "a.txt" , A2.data() , (int) A2.size() ) == __GIM_OK , "1. update replaces a.txt" );
	check( gk->update( "plain.gkp" , "c.txt" , C.data() , (int) C.size() ) == __GIM_OK , "1. update adds c.txt" );
	gk->open( "plain.gkp" );
	check( item( gk , "a.txt" ) == A2 , "1. a.txt has the new content" );
	check( item( gk , "b.txt" ) == B , "1. b.txt is unchanged" );
	check( item( gk , "c.txt" ) == C , "1. c.txt is there (the item counter of a manual package is written)" );
	gk->close();
	delete gk;

	/* 2. update of an encrypted package, with its password */
	build( "fog.gkp" , __GIM_FOG , "segreto" );
	gk = new gim_gkdp_obj;
	gk->set_password( "segreto" );
	check( gk->update( "fog.gkp" , "b.txt" , C.data() , (int) C.size() ) == __GIM_OK , "2. update of an encrypted package" );
	gk->open( "fog.gkp" );
	check( item( gk , "a.txt" ) == A , "2. a.txt decrypts to the original" );
	check( item( gk , "b.txt" ) == C , "2. b.txt decrypts to the new content" );
	gk->close();
	delete gk;

	/* 3. attach to an executable, read it from there, detach it */
	std::string exe;
	for ( int i = 0 ; i < 5000 ; i++ )
		exe += (char) ( ( i * 37 ) & 0xFF );
	write_all( "prog.bin" , exe );
	const std::string pkg = read_all( "plain.gkp" );
	check( gim_gkdp_obj::attach( "prog.bin" , "plain.gkp" ) == __GIM_OK , "3. attach" );
	check( read_all( "prog.bin" ).size() == exe.size() + pkg.size() + 24 , "3. the executable grew by the package and the 24 bytes trailer" );
	check( gim_gkdp_obj::attach( "prog.bin" , "plain.gkp" ) == __GIM_NOT_OK , "3. a second attach is refused" );
	gk = new gim_gkdp_obj;
	check( gk->open_attached( "prog.bin" ) == __GIM_OK , "3. open_attached finds the package" );
	check( item( gk , "a.txt" ) == A2 && item( gk , "c.txt" ) == C , "3. the items read from the executable are right" );
	gk->close();
	check( gim_gkdp_obj::detach( "prog.bin" , "out.gkp" ) == __GIM_OK , "3. detach" );
	check( read_all( "prog.bin" ) == exe , "3. the executable has its own bytes again, exactly" );
	check( read_all( "out.gkp" ) == pkg , "3. the detached package is the same as the attached one" );
	check( gim_gkdp_obj::detach( "prog.bin" , NULL ) == __GIM_NOT_OK , "3. detach of an executable with no package is refused" );
	check( gk->open_attached( "prog.bin" ) == __GIM_NOT_OK , "3. open_attached of an executable with no package is refused" );
	delete gk;

	/* 4. only GKDP packages are attached */
	write_all( "not_a_package.bin" , "just text" );
	check( gim_gkdp_obj::attach( "prog.bin" , "not_a_package.bin" ) == __GIM_NOT_OK , "4. a file that is not a GKDP is refused" );
	check( read_all( "prog.bin" ) == exe , "4. the executable is not touched" );

	/* 5. change an attached package: detach, update, attach again */
	check( gim_gkdp_obj::attach( "prog.bin" , "plain.gkp" ) == __GIM_OK , "5. attach" );
	check( gim_gkdp_obj::detach( "prog.bin" , "work.gkp" ) == __GIM_OK , "5. detach to a file" );
	gk = new gim_gkdp_obj;
	check( gk->update( "work.gkp" , "a.txt" , A.data() , (int) A.size() ) == __GIM_OK , "5. update the detached file" );
	check( gim_gkdp_obj::attach( "prog.bin" , "work.gkp" ) == __GIM_OK , "5. attach it again" );
	check( gk->open_attached( "prog.bin" ) == __GIM_OK && item( gk , "a.txt" ) == A , "5. the executable carries the updated item" );
	gk->close();
	delete gk;

	const char * junk[] = { "plain.gkp" , "fog.gkp" , "prog.bin" , "out.gkp" , "work.gkp" , "not_a_package.bin" , "pkg_dir/a.txt" , "pkg_dir/b.txt" };
	for ( const char * j : junk )
		remove( j );
	printf( "\n%s: %d failure(s)\n" , failures ? "FAILED" : "ALL OK" , failures );
	return failures ? 1 : 0;
}

/*
	Compile with the libgim.a of this machine's build folder (MinGW, Windows):
	  g++ -std=c++17 -I build_e/stage/gim test/gim_gkdp_attach_test.cc build_e/libgim.a -static \
	      -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32 \
	      -o <folder>/gim_gkdp_attach_test.exe
	Run it from that folder.
*/
