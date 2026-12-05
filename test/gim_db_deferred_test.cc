//
// gim_db_deferred_test.cc
//
// Tests of the deferred mode of gim_db_obj for PERMANENT databases (set_deferred, flush, destructor, import_csv).
// The content on disk must be the same as with the immediate mode, and a database reopened from disk must give the same
// export (checked with the SHA-256 of export_csv). The database names dfrA..dfrE are removed by test/db_records/run_db_records.ps1.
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

static const int ROWS = 300;

/* creates a database with a table clienti (codice INT KEY, nome STRING) through a GDBS script */
static gim_db_obj * make_db( const char * db ) {
	char file[ 64 ];
	snprintf( file , sizeof( file ) , "%s.gdbs" , db );
	FILE * f = fopen( file , "wb" );
	fprintf( f , "CREATE DB %s;\nSET DB PERMANENT;\nCREATE TABLE clienti;\nPIN TABLE clienti;\nADD FIELD 1 INT codice;\nSET FIELD 1 KEY;\nADD FIELD 2 STRING nome;\nUNPIN TABLE;\n" , db );
	fclose( f );
	gim_db_obj * d = new gim_db_obj;
	d->init_from_gdbs( file );
	remove( file );
	return d;
}

static bool insert( gim_db_obj * d , int codice ) {
	char c[ 16 ] , n[ 32 ];
	snprintf( c , sizeof( c ) , "%d" , codice );
	snprintf( n , sizeof( n ) , "nome %d" , codice );
	const char * fields[ 2 ] = { "codice" , "nome" };
	const char * values[ 2 ] = { c , n };
	return d->insert_record( "clienti" , 2 , fields , values ) == __GIM_OK;
}

static bool fill( gim_db_obj * d ) {
	for ( int i = 1 ; i <= ROWS ; i++ )
		if ( ! insert( d , i ) )
			return false;
	return true;
}

static std::string sha_of_export( gim_db_obj * d , const char * csv ) {
	char sha[ 65 ];
	if ( d->export_csv( "clienti" , csv , sha ) != __GIM_OK )
		return "";
	return sha;
}

/* reopens a PERMANENT database from disk and returns the SHA of its export */
static std::string sha_after_reopen( const char * db , const char * csv ) {
	gim_db_obj * r = new gim_db_obj;
	std::string sha;
	if ( r->read( db ) == __GIM_OK )
		sha = sha_of_export( r , csv );
	delete r;
	return sha;
}

int main( void ) {
	gim_set_application_name( "dbdeferred" );
	gim_obj gim;
	gim_error->set_min_type( GIM_ERROR_CRITICAL );

	/* start clean: the databases of an earlier run would be reused by CREATE DB. Only the folders of the test databases
	   are removed: the folder of the application must stay, it is where the databases are created. */
	const char * home = gim_environ->GetKeySTR( "DBDEFERRED" , "home" );
	if ( home != NULL && strlen( home ) > 0 ) {
		const char * names[ 5 ] = { "dfrA" , "dfrB" , "dfrC" , "dfrD" , "dfrE" };
		for ( int i = 0 ; i < 5 ; i++ ) {
			char dir[ 1200 ];
			snprintf( dir , sizeof( dir ) , "%s%s" , home , names[ i ] );
			gim_directory_obj old;
			old.remove_tree( dir );
		}
	}

	/* 1. reference: the immediate mode, every insert on disk */
	gim_db_obj * ref = make_db( "dfrA" );
	check( fill( ref ) , "1. immediate: 300 inserts accepted" );
	std::string s_ref = sha_of_export( ref , "dfr_ref.csv" );
	check( ! s_ref.empty() , "1. immediate: export works" );
	delete ref;
	check( sha_after_reopen( "dfrA" , "dfr_ref_re.csv" ) == s_ref , "1. immediate: reopened from disk gives the same export" );

	/* 2. deferred mode with an explicit flush() */
	gim_db_obj * d = make_db( "dfrB" );
	d->set_deferred( __GIM_YES );
	check( d->is_deferred() == __GIM_YES , "2. deferred: mode is on" );
	check( fill( d ) , "2. deferred: 300 inserts accepted" );
	check( sha_of_export( d , "dfr_def.csv" ) == s_ref , "2. deferred: the export in memory equals the immediate one" );
	d->flush();
	delete d;
	check( sha_after_reopen( "dfrB" , "dfr_def_re.csv" ) == s_ref , "2. deferred + flush(): reopened from disk gives the same export" );

	/* 3. deferred mode and no flush(): the destructor must write the pending changes */
	gim_db_obj * e = make_db( "dfrC" );
	e->set_deferred( __GIM_YES );
	check( fill( e ) , "3. deferred without flush: 300 inserts accepted" );
	delete e;
	check( sha_after_reopen( "dfrC" , "dfr_c_re.csv" ) == s_ref , "3. destructor writes the pending changes" );

	/* 4. set_deferred(NO) writes at once */
	gim_db_obj * f = make_db( "dfrD" );
	f->set_deferred( __GIM_YES );
	check( fill( f ) , "4. deferred: 300 inserts accepted" );
	f->set_deferred( __GIM_NO );
	check( f->is_deferred() == __GIM_NO , "4. set_deferred(NO) turns the mode off" );
	delete f;
	check( sha_after_reopen( "dfrD" , "dfr_d_re.csv" ) == s_ref , "4. set_deferred(NO) writes the pending changes" );

	/* 5. import_csv: deferred inside, the mode of the caller is restored, the file is the same */
	{
		FILE * csv = fopen( "dfr_in.csv" , "wb" );
		fprintf( csv , "codice,nome\n" );
		for ( int i = 1 ; i <= ROWS ; i++ )
			fprintf( csv , "%d,nome %d\n" , i , i );
		fclose( csv );
	}
	gim_db_obj * g = make_db( "dfrE" );
	int imported = 0;
	char sha_in[ 65 ];
	check( g->import_csv( "clienti" , "dfr_in.csv" , &imported , sha_in ) == __GIM_OK && imported == ROWS , "5. import_csv accepts the 300 rows" );
	check( g->is_deferred() == __GIM_NO , "5. import_csv restores the mode of the caller (off)" );
	check( sha_of_export( g , "dfr_imp.csv" ) == s_ref , "5. the imported table exports the same content" );
	delete g;
	check( sha_after_reopen( "dfrE" , "dfr_e_re.csv" ) == s_ref , "5. the imported table is on disk after the import" );
	remove( "dfr_in.csv" );

	printf( "\n%s: %d failure(s)\n" , failures ? "FAILED" : "ALL OK" , failures );
	return failures ? 1 : 0;
}

/*
	Compile as for gim_list_test.cc (MinGW, Windows), with the libgim.a of this machine's build folder:
	  g++ -std=c++17 -I build_e/stage/gim test/gim_db_deferred_test.cc build_e/libgim.a -static \
	      -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32 \
	      -o <folder>/gim_db_deferred_test.exe
*/
