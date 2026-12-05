//
// gim_db_script_types_test.cc
//
// A GDBS script INSERT must store the same values as insert_record() for every field type:
// FLOAT was lost (the case was empty), BOOL was stored as TRUE/FALSE from "true"/"false" and undefined for other text.
// Test: the same records are added by a script and by the API to two PERMANENT databases; the exports must be identical.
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

/* a database with the table prezzi (codice INT KEY, costo FLOAT, attivo BOOL, nome STRING), built from the script lines */
static gim_db_obj * open_db( const char * name , const std::string & lines ) {
	char file[ 64 ];
	snprintf( file , sizeof( file ) , "%s.gdbs" , name );
	FILE * f = fopen( file , "wb" );
	fprintf( f , "CREATE DB %s;\nSET DB PERMANENT;\nCREATE TABLE prezzi;\nPIN TABLE prezzi;\nADD FIELD 1 INT codice;\nSET FIELD 1 KEY;\n"
				 "ADD FIELD 2 FLOAT costo;\nADD FIELD 3 BOOL attivo;\nADD FIELD 4 STRING nome;\nUNPIN TABLE;\n" , name );
	fputs( lines.c_str() , f );
	fclose( f );
	gim_db_obj * d = new gim_db_obj;
	d->init_from_gdbs( file );
	remove( file );
	return d;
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

int main( void ) {
	gim_set_application_name( "dbscripttypes" );
	gim_obj gim;
	gim_error->set_min_type( GIM_ERROR_CRITICAL );

	/* start clean: a database left by an earlier run would make CREATE DB reuse its fields ("Key already exists").
	   Only the folders of the test databases are removed: the folder of the application must stay. */
	const char * home = gim_environ->GetKeySTR( "DBSCRIPTTYPES" , "home" );
	if ( home != NULL && strlen( home ) > 0 ) {
		const char * names[ 5 ] = { "dst_script" , "dst_api" , "dst_bad" , "dst_two" , "dst_nounpin" };
		for ( int i = 0 ; i < 5 ; i++ ) {
			char dir[ 1200 ];
			snprintf( dir , sizeof( dir ) , "%s%s" , home , names[ i ] );
			gim_directory_obj old;
			old.remove_tree( dir );
		}
	}

	/* 1. the script and the API store the same values (FLOAT and BOOL included) */
	std::string script =
		"INSERT prezzi codice 1 costo 3.5 attivo true nome uno;\n"
		"INSERT prezzi codice 2 costo 12 attivo false nome due;\n"
		"INSERT prezzi codice 3 costo 0.25 attivo 1 nome tre;\n";
	gim_db_obj * s = open_db( "dst_script" , script );
	std::string from_script = export_of( s , "dst_script.csv" );
	delete s;

	gim_db_obj * a = open_db( "dst_api" , "" );
	const char * fields[ 4 ] = { "codice" , "costo" , "attivo" , "nome" };
	const char * r1[ 4 ] = { "1" , "3.5" , "YES" , "uno" };
	const char * r2[ 4 ] = { "2" , "12" , "NO" , "due" };
	const char * r3[ 4 ] = { "3" , "0.25" , "YES" , "tre" };
	check( a->insert_record( "prezzi" , 4 , fields , r1 ) == __GIM_OK , "1. api: first record" );
	check( a->insert_record( "prezzi" , 4 , fields , r2 ) == __GIM_OK , "1. api: second record" );
	check( a->insert_record( "prezzi" , 4 , fields , r3 ) == __GIM_OK , "1. api: third record" );
	std::string from_api = export_of( a , "dst_api.csv" );
	delete a;
	check( from_script == from_api , "1. the script exports the same text as the API (FLOAT and BOOL included)" );
	if ( from_script != from_api ) {
		printf("--- script:\n%s--- api:\n%s", from_script.c_str() , from_api.c_str() );
	}

	/* 2. a FLOAT that is not a number refuses the record; a BOOL that is not a boolean refuses it too */
	gim_db_obj * b = open_db( "dst_bad" , "INSERT prezzi codice 1 costo abc attivo true nome x;\nINSERT prezzi codice 2 costo 1.5 attivo maybe nome y;\nINSERT prezzi codice 3 costo 2.5 attivo YES nome z;\n" );
	std::string bad = export_of( b , "dst_bad.csv" );
	delete b;
	check( bad.find( ",z" ) != std::string::npos , "2. the valid record of the same script is stored" );
	if ( bad.find( ",z" ) == std::string::npos )
		printf("--- export of the bad-value script:\n%s---\n" , bad.c_str() );
	check( bad.find( ",x" ) == std::string::npos && bad.find( ",y" ) == std::string::npos , "2. the records with a bad FLOAT or BOOL are refused" );

	/* 3. a script with two tables and UNPIN TABLE: every table has its own fields and its own records */
	{
		FILE * f = fopen( "dst_two.gdbs" , "wb" );
		fprintf( f , "CREATE DB dst_two;\nSET DB PERMANENT;\n"
					 "CREATE TABLE uno;\nPIN TABLE uno;\nADD FIELD 1 INT a;\nSET FIELD 1 KEY;\nUNPIN TABLE;\n"
					 "CREATE TABLE due;\nPIN TABLE due;\nADD FIELD 1 INT b;\nADD FIELD 2 STRING c;\nSET FIELD 1 KEY;\nUNPIN TABLE;\n"
					 "INSERT uno a 1;\nINSERT uno a 2;\nINSERT due b 10 c x;\nINSERT due b 11 c y;\nINSERT due b 12 c z;\n" );
		fclose( f );
		gim_db_obj * d = new gim_db_obj;
		check( d->init_from_gdbs( "dst_two.gdbs" ) == __GIM_OK , "3. two tables with UNPIN: the script works" );
		remove( "dst_two.gdbs" );
		_gim_db_table * t1 = d->seek_table( (char *) "uno" );
		_gim_db_table * t2 = d->seek_table( (char *) "due" );
		check( t1 != NULL && t1->fields_number == 1 && t1->items == 2 , "3. table uno: 1 field, 2 records" );
		check( t2 != NULL && t2->fields_number == 2 && t2->items == 3 , "3. table due: 2 fields, 3 records" );
		delete d;
	}

	/* 4. a script that forgets UNPIN TABLE stops at the second PIN TABLE, with an error: the first table keeps its fields
	      (it used to collect the fields of all the tables, and every INSERT was skipped with a warning) */
	{
		FILE * f = fopen( "dst_nounpin.gdbs" , "wb" );
		fprintf( f , "CREATE DB dst_nounpin;\nSET DB PERMANENT;\n"
					 "CREATE TABLE uno;\nPIN TABLE uno;\nADD FIELD 1 INT a;\nSET FIELD 1 KEY;\n"
					 "CREATE TABLE due;\nPIN TABLE due;\nADD FIELD 1 INT b;\nADD FIELD 2 STRING c;\nSET FIELD 1 KEY;\n"
					 "INSERT due b 10 c x;\n" );
		fclose( f );
		gim_db_obj * d = new gim_db_obj;
		check( d->init_from_gdbs( "dst_nounpin.gdbs" ) == __GIM_ERROR , "4. a script without UNPIN TABLE fails" );
		remove( "dst_nounpin.gdbs" );
		_gim_db_table * t1 = d->seek_table( (char *) "uno" );
		check( t1 != NULL && t1->fields_number == 1 , "4. the first table keeps its own field (it did not collect the others)" );
		delete d;
	}

	printf( "\n%s: %d failure(s)\n" , failures ? "FAILED" : "ALL OK" , failures );
	return failures ? 1 : 0;
}

/*
	Compile as for gim_list_test.cc (MinGW, Windows), with the libgim.a of this machine's build folder:
	  g++ -std=c++17 -I build_e/stage/gim test/gim_db_script_types_test.cc build_e/libgim.a -static \
	      -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32 \
	      -o <folder>/gim_db_script_types_test.exe
*/
