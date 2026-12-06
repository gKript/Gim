// Test of the comments at the end of a line: keys and sections must survive a Write() followed by a Read(),
// in the three lexicons.

#include <stdio.h>
#include <gim/gim.h>

static int failures = 0;

static void check( bool ok , int lex , const char * what ) {
	printf( "%s  lex %d: %s\n" , ok ? "ok  " : "FAIL" , lex , what );
	if ( ! ok )
		failures++;
}

static bool is( _gim_prsr * p , const char * section , const char * key , const char * value ) {
	return p->ExistKey( section , key ) == __GIM_EXIST && strcmp( p->GetKeySTR( section , key ) , value ) == 0;
}

int main() {
	gim_set_application_name( "gim_prsr_inline_test" );
	gim_obj * gim = new gim_obj;
	const int lex[] = { __LEX_A , __LEX_B , __LEX_C };
	char section_comment[] = "about the section: a = b, [x] <y> {z}";

	for ( int l = 0 ; l < 3 ; l++ ) {
		remove( "inline.conf" );
		_gim_kvalue * kv = new _gim_kvalue;
		kv->Up( "inline.conf" , "probe" );
		kv->SetLex( lex[ l ] );
		kv->AddSection( "one" );
		kv->AddKey( "one" , "first" , "OFF" );
		kv->AddKey( "one" , "second" , "two words" );
		kv->AddKey( "one" , "third" , "3" );
		kv->AddSection( "two" );
		kv->AddKey( "two" , "last" , "yes" );
		kv->AddKeyComment( "one" , "first" , PRSR_INLINE , "inline: a = b, [x] <y> {z} (w) # again" );
		kv->AddKeyComment( "one" , "second" , PRSR_INLINE , "inline too" );
		kv->AddKeyComment( "one" , "third" , PRSR_BEFORE , "before: <y> = [x]" );
		kv->AddSectionComment( "two" , PRSR_INLINE , section_comment );
		kv->Write();
		kv->Down();
		delete kv;

		_gim_prsr * p = new _gim_prsr;
		p->SetLex( lex[ l ] );
		check( p->Read( "inline.conf" ) == __GIM_OK , l , "the file is read" );
		check( is( p , "one" , "first" , "OFF" ) , l , "key with an inline comment" );
		check( is( p , "one" , "second" , "two words" ) , l , "value with spaces, then a comment" );
		check( is( p , "one" , "third" , "3" ) , l , "key after a comment line" );
		check( is( p , "two" , "last" , "yes" ) , l , "section with an inline comment" );
		p->Down();
		delete p;
	}
	remove( "inline.conf" );
	printf( "\n%s (%d failures)\n" , failures ? "FAILED" : "ALL OK" , failures );
	delete gim;
	return failures ? 1 : 0;
}

/*
	Build (MinGW, Windows) with the libgim.a of this machine's build folder, as for the other tests:
	  g++ -std=c++17 -I build_e/stage -I include test/gim_prsr_inline_comment_test.cc build_e/libgim.a -static \
	      -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32 \
	      -o <folder>/gim_prsr_inline_comment_test.exe
	Run it with no arguments, in a folder where it can write.
*/
