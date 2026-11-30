//
//  gim_db_printable_test.cc
//
//  The values of a database must be printable: printable ASCII and valid UTF-8 (letters with accents, symbols). A control
//  character (tab, new line, DEL, the C1 controls) or a byte that is not valid UTF-8 is refused by insert_record(),
//  update_record(), and by the INSERT of a GDBS script. The refused record is not stored. A database filled by script
//  INSERT lines and deleted leaves no allocation alive (the INSERT used to lose the record and its values).
//  Run it in a scratch folder: it writes its GDBS scripts there.
//  Build (from the Gim folder, with the library built by gkmake):
//    g++ -std=c++14 -I build-proxima/stage/gim test/gim_db_printable_test.cc test/gim_alloc_count.cc build-proxima/libgim.a -lpthread -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free,--wrap=strdup,--wrap=_Znwy,--wrap=_Znay,--wrap=_ZdlPv,--wrap=_ZdaPv,--wrap=_ZdlPvy,--wrap=_ZdaPvy -o gim_db_printable_test.exe
//
/* Standard library used on purpose: this is a test program that checks the library from outside. It writes the GDBS
   scripts with fopen, and the allocations are counted in gim_alloc_count.cc. The database is the library class under test. */
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "gim.h"

long alloc_live( void );

static int failures = 0;

static void check( bool ok , const char * what ) {
	printf( "%s  %s\n" , ok ? "ok  " : "FAIL" , what );
	fflush( stdout );
	if ( !ok )
		failures++;
}

/* a GDBS script: a database with one table (codice INT key, nome STRING), and the lines given */
static void write_script( const char * file , const char * db , const std::string & lines ) {
	FILE * f = fopen( file , "wb" );
	fprintf( f , "CREATE DB %s;\nSET DB VOLATILE;\nCREATE TABLE clienti;\nPIN TABLE clienti;\nADD FIELD 1 INT codice;\nSET FIELD 1 KEY;\nADD FIELD 2 STRING nome;\nUNPIN TABLE;\n" , db );
	fputs( lines.c_str() , f );
	fclose( f );
}

static gim_db_obj * open_db( const char * file , const char * db , const std::string & lines ) {
	write_script( file , db , lines );
	gim_db_obj * d = new gim_db_obj;
	d->init_from_gdbs( file );
	return d;
}

/* inserts the record (codice, nome): true if the database accepts it */
static bool insert( gim_db_obj * d , int codice , const char * nome ) {
	char c[16];
	snprintf( c , sizeof( c ) , "%d" , codice );
	const char * fields[ 2 ] = { "codice" , "nome" };
	const char * values[ 2 ] = { c , nome };
	return d->insert_record( "clienti" , 2 , fields , values ) == __GIM_OK;
}

int main() {
	gim_set_application_name( "dbprintable" );
	gim_obj gim;
	gim_error->set_min_type( GIM_ERROR_CRITICAL );

	/* 1. values accepted by insert_record */
	gim_db_obj * d = open_db( "dbp1.gdbs" , "dbp_one" , "" );
	check( insert( d , 1 , "Rossi" ) , "1. plain ASCII is accepted" );
	check( insert( d , 2 , "Rossi Mario & C. (50%) <a=b> #1" ) , "1. punctuation and spaces are accepted" );
	check( insert( d , 3 , "caff" "\xC3\xA8" ) , "1. a letter with an accent (UTF-8) is accepted" );
	check( insert( d , 4 , "\xE2\x82\xAC" "100" ) , "1. a 3 bytes UTF-8 character (euro sign) is accepted" );
	check( insert( d , 5 , "ok " "\xF0\x9F\x98\x80" ) , "1. a 4 bytes UTF-8 character is accepted" );

	/* 2. values refused by insert_record */
	check( !insert( d , 10 , "a\tb" ) , "2. a tab is refused" );
	check( !insert( d , 11 , "a\nb" ) , "2. a new line is refused" );
	check( !insert( d , 12 , "a\rb" ) , "2. a carriage return is refused" );
	check( !insert( d , 13 , "a\x01" "b" ) , "2. a control character is refused" );
	check( !insert( d , 14 , "a\x7F" "b" ) , "2. DEL is refused" );
	check( !insert( d , 15 , "a\xFF" "b" ) , "2. a byte that is not UTF-8 is refused" );
	check( !insert( d , 16 , "a\xC3" ) , "2. a UTF-8 sequence cut short is refused" );
	check( !insert( d , 17 , "a\xC0\x80" "b" ) , "2. an overlong UTF-8 form is refused" );
	check( !insert( d , 18 , "a\xC2\x80" "b" ) , "2. a C1 control character (U+0080) is refused" );
	check( !insert( d , 19 , "a\xED\xA0\x80" "b" ) , "2. a UTF-8 surrogate is refused" );
	check( !insert( d , 20 , "a\xF4\x90\x80\x80" "b" ) , "2. a character above U+10FFFF is refused" );

	/* 3. the refused record was not stored: the same key can still be inserted */
	check( insert( d , 10 , "good ten" ) , "3. after a refused insert the same KEY is still free" );
	check( insert( d , 14 , "good fourteen" ) , "3. the same for the KEY of the DEL record" );

	/* 4. update_record refuses a value that is not printable, and accepts a good one */
	{
		const _gim_db_cond cond[ 1 ] = { { "codice" , "=" , "1" } };
		const char * fields[ 1 ] = { "nome" };
		const char * bad[ 1 ] = { "x\ty" };
		const char * good[ 1 ] = { "Bianchi" };
		int updated = 0;
		check( d->update_record( "clienti" , 1 , cond , 1 , fields , bad , &updated ) != __GIM_OK , "4. update with a tab is refused" );
		updated = 0;
		check( d->update_record( "clienti" , 1 , cond , 1 , fields , good , &updated ) == __GIM_OK && updated == 1 , "4. update with a good value works" );
	}
	delete d;

	/* 5. a GDBS script INSERT with a control character is refused, the others of the script work */
	{
		std::string lines = "INSERT clienti codice 1 nome good;\nINSERT clienti codice 2 nome a\x01" "b;\nINSERT clienti codice 3 nome fine;\n";
		gim_db_obj * s = open_db( "dbp2.gdbs" , "dbp_two" , lines );
		check( !insert( s , 1 , "again" ) , "5. the first script INSERT was stored (its KEY is taken)" );
		check( insert( s , 2 , "free now" ) , "5. the script INSERT with a control character was refused (its KEY is free)" );
		check( !insert( s , 3 , "again" ) , "5. the INSERT after the refused one was stored" );
		delete s;
	}

	/* 6. a database filled by script INSERT lines and deleted leaves nothing alive, as an empty one */
	{
		std::string many;
		for ( int i = 0 ; i < 100 ; i++ ) {
			char l[ 64 ];
			snprintf( l , sizeof( l ) , "INSERT clienti codice %d nome x%d;\n" , i , i );
			many += l;
		}
		/* the first database of each kind is built before the count, to start the lazy parts of the library */
		gim_db_obj * w = open_db( "dbp3.gdbs" , "dbp_warm" , many );
		delete w;
		long before = alloc_live();
		gim_db_obj * e = open_db( "dbp4.gdbs" , "dbp_empty" , "" );
		delete e;
		long empty = alloc_live() - before;
		before = alloc_live();
		gim_db_obj * f = open_db( "dbp5.gdbs" , "dbp_full" , many );
		delete f;
		long full = alloc_live() - before;
		printf( "     alive after delete: %ld (empty database), %ld (100 script INSERT lines)\n" , empty , full );
		check( full == empty , "6. the 100 script INSERT lines leave nothing more alive than an empty database" );
	}

	/* 7. lengths: a value up to 255 characters (GIM_PRSR_VALUE_MAX) goes through import_csv and is stored */
	{
		gim_db_obj * L = open_db( "dbp6.gdbs" , "dbp6" , "" );
		std::string v200( 200 , 'z' ) , v255( 255 , 'x' ) , v256( 256 , 'y' );
		char sha[ 65 ];
		int imported = 0;
		FILE * f = fopen( "dbp6_ok.csv" , "wb" );
		fprintf( f , "codice,nome\n1,%s\n2,%s\n" , v200.c_str() , v255.c_str() );
		fclose( f );
		check( L->import_csv( "clienti" , "dbp6_ok.csv" , &imported , sha ) == __GIM_OK && imported == 2 , "7. import_csv accepts values of 200 and 255 characters" );
		/* export and look for the values: insert_record returns OK even when a value is not stored */
		check( L->export_csv( "clienti" , "dbp6_out.csv" , sha ) == __GIM_OK , "7. export after the import works" );
		std::string out;
		f = fopen( "dbp6_out.csv" , "rb" );
		if ( f ) {
			char buf[ 1024 ];
			size_t r;
			while ( ( r = fread( buf , 1 , sizeof( buf ) , f ) ) > 0 )
				out.append( buf , r );
			fclose( f );
		}
		check( out.find( v255 ) != std::string::npos && out.find( v200 ) != std::string::npos , "7. the values of 200 and 255 characters are stored whole" );
		f = fopen( "dbp6_long.csv" , "wb" );
		fprintf( f , "codice,nome\n3,%s\n" , v256.c_str() );
		fclose( f );
		check( L->import_csv( "clienti" , "dbp6_long.csv" , &imported , sha ) != __GIM_OK , "7. import_csv refuses a value of 256 characters" );
		delete L;
		remove( "dbp6_ok.csv" );
		remove( "dbp6_out.csv" );
		remove( "dbp6_long.csv" );
	}

	remove( "dbp6.gdbs" );
	remove( "dbp1.gdbs" );
	remove( "dbp2.gdbs" );
	remove( "dbp3.gdbs" );
	remove( "dbp4.gdbs" );
	remove( "dbp5.gdbs" );
	printf( "\n%s: %d failure(s)\n" , failures ? "FAILED" : "ALL OK" , failures );
	return failures ? 1 : 0;
}
