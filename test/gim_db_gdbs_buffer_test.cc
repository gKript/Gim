//
// gim_db_gdbs_buffer_test.cc
//
// init_from_gdbs_buffer() creates a database from a GDBS script held in memory, for example a script packed in a GKDP.
// Test: the same script is run from a file and from a GKDP item (take()); the exports must be identical.
// Also: a buffer with a bad record fails, and a buffer whose last line has no line feed works.
// Run it from a scratch folder: it writes its files in the current folder.
// Build: see the comment at the end of this file.

#include <stdio.h>
#include <string.h>
#include <string>
#include "gim.h"

static int failures = 0;

static void check( bool ok , const char * what ) {
	if ( ok )
		printf( "ok:   %s\n" , what );
	else {
		failures++;
		printf( "FAIL: %s\n" , what );
	}
}

/* the script: a database with the table prezzi, then the records (the names of the databases are given by the caller) */
static std::string script_text( const char * db , const std::string & records , bool final_newline ) {
	std::string s = std::string( "CREATE DB " ) + db + ";\nSET DB PERMANENT;\nCREATE TABLE prezzi;\nPIN TABLE prezzi;\n"
		"ADD FIELD 1 INT codice;\nSET FIELD 1 KEY;\nADD FIELD 2 FLOAT costo;\nADD FIELD 3 BOOL attivo;\nADD FIELD 4 STRING nome;\n"
		"UNPIN TABLE;\n" + records;
	if ( ! final_newline && ! s.empty() && s[ s.size() - 1 ] == '\n' )
		s.erase( s.size() - 1 );
	return s;
}

static std::string export_of( gim_db_obj * d , const char * csv ) {
	char sha[ 65 ];
	if ( d->export_csv( "prezzi" , csv , sha ) != __GIM_OK )
		return "<export failed>";
	std::string text;
	FILE * f = fopen( csv , "rb" );
	if ( f ) {
		char buf[ 1024 ];
		size_t r;
		while ( ( r = fread( buf , 1 , sizeof( buf ) , f ) ) > 0 )
			text.append( buf , r );
		fclose( f );
	}
	remove( csv );
	return text;
}

static void write_all( const char * name , const std::string & s ) {
	FILE * f = fopen( name , "wb" );
	fwrite( s.data() , 1 , s.size() , f );
	fclose( f );
}

int main( void ) {
	gim_set_application_name( "dbgdbsbuffer" );
	gim_obj gim;
	gim_error->set_min_type( GIM_ERROR_CRITICAL );

	/* start clean: only the folders of the test databases are removed */
	const char * home = gim_environ->GetKeySTR( "DBGDBSBUFFER" , "home" );
	if ( home != NULL && strlen( home ) > 0 ) {
		const char * names[ 4 ] = { "dst_buf_a" , "dst_file_a" , "dst_buf_bad" , "dst_buf_nonl" };
		for ( int i = 0 ; i < 4 ; i++ ) {
			char dir[ 1200 ];
			snprintf( dir , sizeof( dir ) , "%s%s" , home , names[ i ] );
			gim_directory_obj old;
			old.remove_tree( dir );
		}
	}

	const std::string records =
		"INSERT prezzi codice 1 costo 3.5 attivo true nome uno;\n"
		"INSERT prezzi codice 2 costo 12 attivo false nome due;\n"
		"INSERT prezzi codice 3 costo 0.25 attivo 1 nome tre;\n";

	/* 1. the script in a GKDP gives the same database as the script in a file */
	system( "mkdir buf_dir 2>nul" );
	write_all( "buf_dir/script.gdbs" , script_text( "dst_buf_a" , records , true ) );
	gim_gkdp_obj * w = new gim_gkdp_obj;
	w->New( "buf.gkp" , __GIM_SUN );
	w->set_prg( "gdbs_buffer_test" , 1 , 0 , 0 );
	w->new_path( "buf_dir" );
	w->write();
	delete w;

	gim_gkdp_obj * gk = new gim_gkdp_obj;
	gk->open( "buf.gkp" );
	_gim_gkdp * item = gk->take( "script.gdbs" );
	check( item != NULL , "1. the script is an item of the package" );
	gim_db_obj * from_buf = new gim_db_obj;
	check( from_buf->init_from_gdbs_buffer( item ? item->data : NULL , item ? (_gim_Uint32) item->size : 0 ) == __GIM_OK , "1. the script in the buffer runs" );
	std::string text_buf = export_of( from_buf , "dst_buf_a.csv" );
	delete from_buf;
	if ( item )
		gk->leave( item );
	gk->close();
	delete gk;

	write_all( "file_a.gdbs" , script_text( "dst_file_a" , records , true ) );
	gim_db_obj * from_file = new gim_db_obj;
	check( from_file->init_from_gdbs( "file_a.gdbs" ) == __GIM_OK , "1. the same script from a file runs" );
	std::string text_file = export_of( from_file , "dst_file_a.csv" );
	delete from_file;
	remove( "file_a.gdbs" );
	check( text_buf == text_file && text_buf.find( "uno" ) != std::string::npos , "1. the buffer and the file give the same records" );
	if ( text_buf != text_file )
		printf( "--- buffer:\n%s--- file:\n%s" , text_buf.c_str() , text_file.c_str() );

	/* 2. a bad record in the buffer fails the script */
	std::string bad = script_text( "dst_buf_bad" , "INSERT prezzi codice 1 costo abc attivo true nome x;\n" , true );
	gim_db_obj * b = new gim_db_obj;
	check( b->init_from_gdbs_buffer( bad.data() , (_gim_Uint32) bad.size() ) == __GIM_ERROR , "2. a FLOAT that is not a number fails the buffer script" );
	delete b;

	/* 3. the last line of the buffer has no line feed: it is still run */
	std::string nonl = script_text( "dst_buf_nonl" , "INSERT prezzi codice 7 costo 1.5 attivo YES nome fine;" , false );
	gim_db_obj * n = new gim_db_obj;
	check( n->init_from_gdbs_buffer( nonl.data() , (_gim_Uint32) nonl.size() ) == __GIM_OK , "3. a last line without line feed runs" );
	std::string text_nonl = export_of( n , "dst_buf_nonl.csv" );
	delete n;
	check( text_nonl.find( "fine" ) != std::string::npos , "3. the record of the last line is in the database" );

	/* 4. a NULL buffer is refused */
	gim_db_obj * z = new gim_db_obj;
	check( z->init_from_gdbs_buffer( NULL , 0 ) == __GIM_ERROR , "4. a NULL buffer is refused" );
	delete z;

	remove( "buf.gkp" );
	remove( "buf_dir/script.gdbs" );
	printf( "\n%s: %d failure(s)\n" , failures ? "FAILED" : "ALL OK" , failures );
	return failures ? 1 : 0;
}

/*
	Compile as for gim_db_script_types_test.cc (MinGW, Windows), with the libgim.a of this machine's build folder:
	  g++ -std=c++17 -I build_e/stage/gim test/gim_db_gdbs_buffer_test.cc build_e/libgim.a -static \
	      -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32 \
	      -o <folder>/gim_db_gdbs_buffer_test.exe
*/
