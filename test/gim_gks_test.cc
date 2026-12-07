// Test of gim_expr_obj and gim_gks_obj: arithmetic, texts, errors, blocks, variables, commands.

#include <stdio.h>
#include <string.h>
#include <gim/gim.h>

static int failures = 0;

static void check( bool ok , const char * what ) {
	if ( ! ok ) {
		printf( "FAIL  %s\n" , what );
		failures++;
	}
}

static gim_expr_obj * ex;

/* the expression gives this text */
static void is( const char * text , const char * expected ) {
	gim_value_obj v;
	gim_string_obj out;
	if ( ex->evaluate( text , v ) != __GIM_OK ) {
		printf( "FAIL  %s  -> error: %s\n" , text , ex->error() );
		failures++;
		return;
	}
	v.to_text( out );
	if ( out.equal( expected ) != __GIM_YES ) {
		printf( "FAIL  %s  -> %s (expected %s)\n" , text , out.c_str() , expected );
		failures++;
	}
}

/* the expression is refused */
static void bad( const char * text ) {
	gim_value_obj v;
	if ( ex->evaluate( text , v ) == __GIM_OK || ex->error()[ 0 ] == '\0' ) {
		printf( "FAIL  accepted: %s\n" , text );
		failures++;
	}
}

/* the expression is refused with exactly this reason */
static void says( const char * text , const char * reason ) {
	gim_value_obj v;
	if ( ex->evaluate( text , v ) == __GIM_OK || strcmp( ex->error() , reason ) != 0 ) {
		printf( "FAIL  %s  -> \"%s\" (expected \"%s\")\n" , text , ex->error() , reason );
		failures++;
	}
}

/* the examples of the documentation (include/gim_expr.h, include/gim_gks.h) */
struct prices { double price; _gim_Llong qty; };

static _gim_flag my_vars( const char * name , gim_value_obj & out , void * data ) {
	prices * p = (prices *) data;
	gim_string_obj wanted( name );
	if ( wanted.equal( "price" ) == __GIM_YES ) { out.set_real( p->price ); return __GIM_OK; }
	if ( wanted.equal( "qty" ) == __GIM_YES )   { out.set_int( p->qty );    return __GIM_OK; }
	return __GIM_NOT_OK;
}

static _gim_flag twice( gim_value_obj * args , int , gim_value_obj & out , gim_string_obj & why , void * ) {
	if ( args[ 0 ].type() == GIM_VALUE_TEXT ) {
		why.set( "a number is wanted" );
		return __GIM_NOT_OK;
	}
	out.set_int( args[ 0 ].integer() * 2 );
	return __GIM_OK;
}

static _gim_flag sum_all( gim_value_obj * args , int n , gim_value_obj & out , gim_string_obj & , void * ) {
	_gim_Llong s = 0;
	for ( int k = 0 ; k < n ; k++ )
		s += args[ k ].integer();
	out.set_int( s );
	return __GIM_OK;
}

static _gim_flag answer( gim_value_obj * , int , gim_value_obj & out , gim_string_obj & , void * ) {
	out.set_int( 42 );
	return __GIM_OK;
}

static _gim_flag cmd_count( gim_gks_obj & gks , int argc , char ** , void * ) {
	gim_value_obj n;
	n.set_int( argc - 1 );
	gks.set( "count" , n );
	return __GIM_OK;
}

static gim_string_obj written;

static void out( const char * line , void * ) {
	written.cat( line );
	written.cat( "|" );
}

static gim_string_obj args;

static _gim_flag take( gim_gks_obj & , int argc , char ** argv , void * ) {
	for ( int i = 0 ; i < argc ; i++ ) {
		args.cat( "[" );
		args.cat( argv[ i ] );
		args.cat( "]" );
	}
	return __GIM_OK;
}

static _gim_flag broken( gim_gks_obj & , int , char ** , void * ) {
	return __GIM_NOT_OK;
}

/* runs the script and compares what echo wrote */
static void runs( gim_gks_obj & s , const char * text , const char * expected , const char * what ) {
	written.clean();
	_gim_flag r = s.run_text( text , "t" );
	if ( r != __GIM_OK || written.equal( expected ) != __GIM_YES ) {
		printf( "FAIL  %s: wrote \"%s\" , error \"%s\"\n" , what , written.c_str() , s.error() );
		failures++;
	}
}

/* the script fails at this line, and what was written before is this */
static void stops( gim_gks_obj & s , const char * text , const char * at , const char * expected , const char * what ) {
	written.clean();
	_gim_flag r = s.run_text( text , "t" );
	if ( r == __GIM_OK || strncmp( s.error() , at , strlen( at ) ) != 0 || written.equal( expected ) != __GIM_YES ) {
		printf( "FAIL  %s: wrote \"%s\" , error \"%s\"\n" , what , written.c_str() , s.error() );
		failures++;
	}
}

/* the test starts itself as the "other program": no external tool is needed */
static int child( int argc , char ** argv ) {
	const char * what = argc > 2 ? argv[ 2 ] : "";
	if ( strcmp( what , "exit" ) == 0 )
		return atoi( argv[ 3 ] );
	if ( strcmp( what , "big" ) == 0 )
		for ( int i = 0 ; i < 4000 ; i++ )
			printf( "%05d ---------------------------------------------\n" , i );
	else if ( strcmp( what , "err" ) == 0 )
		fprintf( stderr , "on stderr\n" );
	else if ( strcmp( what , "noeol" ) == 0 )
		printf( "one\ntwo" );		/* text mode: Windows writes CR LF */
	else if ( strcmp( what , "wait" ) == 0 ) {
		printf( "ready\n" );
		fflush( stdout );
		time_t end = time( NULL ) + 30;
		while ( time( NULL ) < end )
			;
	}
	else
		for ( int i = 2 ; i < argc ; i++ )
			printf( "[%s]\n" , argv[ i ] );
	return 0;
}

static int big_lines = 0;
static void count_line( const char * , void * ) { big_lines++; }
static void stop_line( const char * line , void * ) {
	written.cat( line );
	raise( SIGINT );
}

int main( int argc , char ** argv ) {
	if ( argc > 1 && strcmp( argv[ 1 ] , "--child" ) == 0 )
		return child( argc , argv );
	gim_set_application_name( "gim_gks_test" );
	gim_obj * gim = new gim_obj;

	ex = new gim_expr_obj;
	is( "1 + 2 * 3" , "7" );
	is( "(1 + 2) * 3" , "9" );
	is( "10 - 4 - 3" , "3" );
	is( "8 / 2" , "4" );
	is( "7 / 2" , "3.5" );
	is( "17 % 5" , "2" );
	is( "-3 + -(2 - 5)" , "0" );
	is( "1.5 * 2" , "3" );
	is( "0.1 + 0.2 < 0.31" , "1" );
	is( "4000000000 * 3" , "12000000000" );
	is( "\"ab\" + \"cd\"" , "abcd" );
	is( "\"a\\\"b\"" , "a\"b" );
	is( "\"abc\" == \"abc\" and 2 >= 2" , "1" );
	is( "not 1 == 2" , "1" );
	is( "false and 1 / 0 == 1" , "0" );
	is( "true or $nothing == 1" , "1" );
	is( "min(4, 2, 9) + max(1, 3)" , "5" );
	is( "abs(-4) + round(2.5) + int(-2.7)" , "5" );
	is( "len(\"ciao\") * 2" , "8" );
	is( "\"n=\" + str(12)" , "n=12" );
	is( "num(\"12\") + num(\"0.5\")" , "12.5" );
	bad( "1 / 0" );
	bad( "5 % 0" );
	bad( "1.5 % 2" );
	bad( "9223372036854775807 + 1" );
	bad( "99999999999999999999" );
	bad( "\"a\" * 3" );
	bad( "\"a\" + 3" );
	bad( "\"1\" == 1" );
	bad( "1 +" );
	bad( "(1" );
	bad( "1 2" );
	bad( "$missing" );
	bad( "n + 1" );
	bad( "nope(1)" );
	bad( "num(\"12abc\")" );
	bad( "12abc" );
	bad( "" );
	bool yes = false;
	check( ex->condition( "\"x\"" , yes ) == __GIM_NOT_OK , "a text is not a condition" );
	{
		char deep[ 2000 ];
		memset( deep , '(' , 1999 );
		deep[ 1999 ] = '\0';
		bad( deep );
	}

	/* the page of the expressions */
	is( "2 - -3" , "5" );
	is( "\"B\" < \"a\"" , "1" );
	is( "\"10\" < \"9\"" , "1" );
	is( "1 == 1.0" , "1" );
	is( "-7 % 3" , "-1" );
	is( "7 % -3" , "1" );
	is( "abs(-1.5)" , "1.5" );
	is( "round(-2.5)" , "-3" );
	is( "int(9.99)" , "9" );
	is( "len(\"\")" , "0" );
	is( "len(\"città\")" , "6" );
	is( "str(1.5 * 2)" , "3" );
	is( "num(\"-0.5\")" , "-0.5" );
	is( "\"n=\" + str(12)" , "n=12" );
	{
		gim_value_obj v;
		check( ex->evaluate( "min(1, 2.5)" , v ) == __GIM_OK && v.type() == GIM_VALUE_INT && v.integer() == 1 , "min keeps the type" );
		check( ex->evaluate( "1.5 * 2" , v ) == __GIM_OK && v.type() == GIM_VALUE_REAL , "3 written, but REAL" );
		check( ex->evaluate( "9223372036854775807 * 1.0 + 1" , v ) == __GIM_OK , "large numbers as decimals" );
	}
	bad( "num(\" 12\")" );
	bad( ".5" );
	bad( "5." );
	bad( "false and (1 +" );
	bad( "false and nope(1)" );
	says( "5 / 0" , "division by zero" );
	says( "5 % 0" , "division by zero" );
	says( "9223372036854775807 + 1" , "integer overflow" );
	says( "99999999999999999999" , "number out of range" );
	says( "12abc" , "wrong number" );
	says( "\"1\" == 1" , "cannot compare a text with a number: use num() or str()" );
	says( "\"a\" + 3" , "\"+\" wants numbers (+ also joins two texts: use str() for a number)" );
	says( "1.5 % 2" , "\"%\" wants two integers" );
	says( "$x" , "unknown variable \"x\"" );
	says( "x + 1" , "\"x\" is not known: a variable is written $x" );
	says( "nope(1)" , "unknown function nope()" );
	says( "abs(1, 2)" , "wrong number of arguments for abs()" );
	says( "num(\"abc\")" , "num(): \"abc\" is not a number" );
	says( "(1 + 2" , "missing \")\"" );
	says( "1 +" , "the expression is incomplete" );
	says( "1 2" , "unexpected \"2\"" );
	says( "1 < 2 < 3" , "unexpected \"< 3\"" );
	says( "\"abc" , "text without the closing quote" );
	{
		bool yes = true;
		ex->condition( "\"x\"" , yes );
		check( strcmp( ex->error() , "a text is not a condition: compare it, for example != \"\"" ) == 0 , "message of a text condition" );
	}
	{
		prices p = { 2.5 , 4 };
		ex->variables( my_vars , &p );
		is( "$price * $qty" , "10" );
		is( "$price * 4 > 9" , "1" );
		bad( "${qty}0 + 1" );
		is( "$qty > 0 and 10 / $qty > 1" , "1" );
		p.qty = 0;
		is( "$qty > 0 and 10 / $qty > 1" , "0" );		/* the guard of the page: no division by zero */
		ex->variables( NULL , NULL );
	}
	check( ex->function( "twice" , 1 , twice ) == __GIM_OK , "function()" );
	check( ex->function( "sum" , -1 , sum_all ) == __GIM_OK , "function() with any number of arguments" );
	check( ex->function( "answer" , 0 , answer ) == __GIM_OK , "function() without arguments" );
	check( ex->function( "many" , GIM_EXPR_MAX_ARGS + 1 , answer ) == __GIM_NOT_OK , "function() with too many arguments" );
	is( "twice(21)" , "42" );
	is( "sum(1, 2, 3, 4)" , "10" );
	is( "answer() / 2" , "21" );
	says( "twice(\"x\")" , "twice(): a number is wanted" );
	says( "twice(1, 2)" , "wrong number of arguments for twice()" );
	says( "sum()" , "wrong number of arguments for sum()" );
	check( ex->function( "len" , -1 , sum_all ) == __GIM_OK , "a builtin replaced" );
	is( "len(1, 2)" , "3" );
	delete ex;

	gim_gks_obj * s = new gim_gks_obj;
	s->output( out );
	s->command( "take" , take );
	s->command( "broken" , broken );
	check( s->command( "if" , take ) == __GIM_NOT_OK , "a word of the language is not a command" );

	runs( *s , "let n = 2 + 3\necho n is $n" , "n is 5|" , "let and echo" );
	runs( *s , "# comment\n\n  echo \"a # b\"  # tail\necho ${n}x $$5" , "a # b|5x $5|" , "comments and dollars" );
	runs( *s , "if $n > 3\n echo big\nelse\n echo small\nend\necho after" , "big|after|" , "if true" );
	runs( *s , "if $n > 30\n echo big\nelse\n echo small\nend" , "small|" , "if false" );
	runs( *s , "if false\n echo no\nend\necho yes" , "yes|" , "if without else" );
	runs( *s , "let i = 0\nwhile $i < 3\n if $i == 1\n  echo one\n else\n  echo $i\n end\n let i = $i + 1\nend" , "0|one|2|" , "while with if inside" );
	runs( *s , "echo a\r\nexit 4\r\necho b\r\n" , "a|" , "exit, CRLF" );
	check( s->exit_code() == 4 , "exit code" );
	runs( *s , "echo ok" , "ok|" , "run again" );
	check( s->exit_code() == 0 , "exit code reset" );

	args.clean();
	runs( *s , "let name = \"two words\"\ntake $name \"x $name\" C:\\dir\\file \"\" a\"b c\"d" , "" , "command words" );
	check( args.equal( "[take][two words][x two words][C:\\dir\\file][][ab cd]" ) == __GIM_YES , "arguments of a command" );

	stops( *s , "echo a\nbroken\necho b" , "t:2:" , "a|" , "a failed command stops" );
	runs( *s , "try broken\necho $status\necho $status" , "1|0|" , "try and status" );
	runs( *s , "try let x = 1 / 0\necho $status" , "1|" , "try let" );
	stops( *s , "echo a\nnothing here" , "t:2:" , "a|" , "unknown command" );
	stops( *s , "echo $zzz" , "t:1:" , "" , "unknown variable" );
	stops( *s , "echo a\nif 1\necho b" , "t:2:" , "" , "missing end: nothing runs" );
	stops( *s , "echo a\nend" , "t:2:" , "" , "end alone: nothing runs" );
	stops( *s , "while 1\nelse\nend" , "t:2:" , "" , "else in a while" );
	stops( *s , "let = 3" , "t:1:" , "" , "let without name" );
	stops( *s , "echo \"open" , "t:1:" , "" , "open quote" );

	gim_value_obj v;
	s->set_text( "who" , "Gim" );
	runs( *s , "echo $who\nlet answer = 6 * 7" , "Gim|" , "variable set by the program" );
	check( s->get( "answer" , v ) == __GIM_OK && v.integer() == 42 , "variable read by the program" );

	if ( gim_file_manager->exist( "t.gks" ) == __GIM_EXIST )
		gim_file_manager->DELETE( "t.gks" );
	{
		gim_file_obj f( "t.gks" , __GIM_FILE_POINTER , __GIM_WRITE );
		f.put( "let a = 20" );
		f.put( "echo from file $a" );
		f.close();
	}
	written.clean();
	check( s->run_file( "t.gks" ) == __GIM_OK && written.equal( "from file 20|" ) == __GIM_YES , "run_file" );
	gim_file_manager->DELETE( "t.gks" );
	check( s->run_file( "missing.gks" ) == __GIM_NOT_OK && s->error()[ 0 ] != '\0' , "missing file" );

	gim->signals->trap_stop();
	raise( SIGINT );
	stops( *s , "while 1\nend" , "t:1:" , "" , "a stop request ends an endless loop" );
	gim->signals->release();

	/* the page of the GKS scripts */
	runs( *s , "# order.gks: a small order\nlet price = 12\nlet qty   = 3\nlet total = $price * $qty\n\necho total is $total\n"
			   "if $total > 30\n  log warning big order: $total\nelse\n  echo small order\nend" , "total is 36|" , "first script" );
	runs( *s , "let a = \"12\"\nlet b = 12\necho $a $b\nif $b > 10\n  echo big\nend\nlet c = num($a) + 1\necho $c" ,
		  "12 12|big|13|" , "the two faces of the dollar" );
	stops( *s , "let a = \"12\"\nif $a > 10\nend" , "t:2:" , "" , "a text compared with a number" );
	runs( *s , "let n = 5\necho $n$n ${n}x $$5" , "55 5x $5|" , "dollars glued" );
	runs( *s , "let i = 0\nwhile $i < 3\n  if $i == 1\n    echo one\n  else\n    echo $i\n  end\n  let i = $i + 1\nend\necho done" ,
		  "0|one|2|done|" , "the script of the jumps" );
	args.clean();
	runs( *s , "let src = \"C:/data/a.txt\"\nlet name = \"report\"\ntake   $src   \"my files/$name.txt\"   -q" , "" , "a line to argv" );
	check( args.equal( "[take][C:/data/a.txt][my files/report.txt][-q]" ) == __GIM_YES , "argv of the picture" );
	args.clean();
	runs( *s , "take C:\\data\\a.txt \"D:\\backup copies\\a.txt\"" , "" , "Windows paths" );
	check( args.equal( "[take][C:\\data\\a.txt][D:\\backup copies\\a.txt]" ) == __GIM_YES , "Windows paths in argv" );
	args.clean();
	runs( *s , "let who = \"Anna Rossi\"\ntake $who" , "" , "a value with spaces" );
	check( args.equal( "[take][Anna Rossi]" ) == __GIM_YES , "a value with spaces is one word" );
	s->command( "count" , cmd_count );
	runs( *s , "count a b c\necho there are $count words" , "there are 3 words|" , "a command that answers" );
	s->expressions().function( "twice" , 1 , twice );
	runs( *s , "let x = twice(21)\necho $x" , "42|" , "a function for the expressions" );
	runs( *s , "echo \"a # b\"   # a comment" , "a # b|" , "a comment after quotes" );
	runs( *s , "try echo ok\nlog warning only in the log" , "ok|" , "try on echo, log warning" );
	runs( *s , "exit\necho no" , "" , "exit alone" );
	check( s->exit_code() == 0 , "exit alone gives 0" );
	stops( *s , "If 1" , "t:1: unknown command \"If\"" , "" , "the words are lower case" );
	stops( *s , "try if 1\nend" , "t:1: try wants a command or let" , "" , "try on a block" );
	stops( *s , "exit 1.5" , "t:1: exit wants an integer" , "" , "exit with a decimal" );
	stops( *s , "let 1x = 2" , "t:1: write: let name = expression" , "" , "let with a digit" );
	stops( *s , "let x == 2" , "t:1: write: let name = expression" , "" , "let with ==" );
	stops( *s , "echo $" , "t:1: wrong variable name after \"$\" (write $$ for a dollar)" , "" , "a lonely dollar" );
	stops( *s , "let y = 1 / 0" , "t:1: division by zero" , "" , "an error of an expression" );
	stops( *s , "if 1\nelse\nelse\nend" , "t:3: else without its if" , "" , "a second else" );
	{
		gim_value_obj v;
		v.set_int( 5 );
		s->set( "limit" , v );
		runs( *s , "echo $who $limit\nlet answer = 6 * 7" , "Anna Rossi 5|" , "variables of the program" );
		check( s->get( "answer" , v ) == __GIM_OK && v.integer() == 42 , "answer read back" );
	}

	/* lists, for, run */
	{
		gim_expr_obj * keep = ex;
		ex = new gim_expr_obj;
		is( "[1, \"a\", [2, 3]]" , "1 a 2 3" );
		is( "len([])" , "0" );
		is( "len([1, [2, 3]])" , "2" );
		is( "[10, 20, 30][2]" , "20" );
		is( "[[1, 2], [3, 4]][2][1] + 1" , "4" );
		is( "len(push([1], 2))" , "2" );
		is( "false and [1][9] == 1" , "0" );
		bad( "[1, 2] + 1" );
		bad( "1 + [1]" );
		bad( "[1] == [1]" );
		bad( "-[1]" );
		bad( "not [1]" );
		bad( "num([1])" );
		bad( "abs([1])" );
		bad( "min(1, [2])" );
		bad( "push(1, 2)" );
		bad( "[1][0]" );
		bad( "[1][2]" );
		bad( "[1][4294967297]" );
		bad( "[1][1.0]" );
		bad( "5[1]" );
		bad( "[1" );
		delete ex;
		ex = keep;
	}
	s = new gim_gks_obj;
	s->output( out );
	s->command( "take" , take );
	runs( *s , "let a = [1, 2]\nlet b = push($a, 3)\nlet n = len($a)\nlet m = len($b)\necho $n $m $b" , "2 3 1 2 3|" , "a list is a value" );
	runs( *s , "let a = [[7, 8], 9]\nlet a = $a[1]\necho $a" , "7 8|" , "a list takes its own item" );
	runs( *s , "for x in [\"a\", \"b\"]\n  for y in [1, 2]\n    echo $x$y\n  end\nend" , "a1|a2|b1|b2|" , "nested for" );
	runs( *s , "for x in []\n  echo no\nend\necho yes" , "yes|" , "for on an empty list" );
	runs( *s , "let l = [1, 2]\nfor x in $l\n  let l = push($l, $x)\nend\necho $l" , "1 2 1 2|" , "for works on a copy" );
	runs( *s , "let i = 0\nwhile $i < 2\n  for x in [5]\n    echo $x\n  end\n  let i = $i + 1\nend" , "5|5|" , "for inside while" );
	stops( *s , "for x in 3\nend" , "t:1: for wants a list" , "" , "for on a number" );
	stops( *s , "for x of [1]\nend" , "t:1: write: for name in list" , "" , "for without in" );
	stops( *s , "try for x in [1]\nend" , "t:1: try wants a command or let" , "" , "try on for" );
	check( s->command( "for" , take ) == __GIM_NOT_OK && s->command( "run" , take ) == __GIM_NOT_OK , "for and run are words" );
	/* the examples of the pages about lists */
	args.clean();
	runs( *s , "let files = [\"a.txt\", \"b.txt\"]\nlet files = push($files, \"c.txt\")\nlet first = $files[1]\nfor f in $files\n  echo $f\nend\ntake $files...\necho $first $f" ,
		  "a.txt|b.txt|c.txt|a.txt c.txt|" , "the script of the lists page" );
	check( args.equal( "[take][a.txt][b.txt][c.txt]" ) == __GIM_YES , "argv of the lists page" );
	args.clean();
	runs( *s , "let f = [\"a b\", \"c\"]\nlet e = []\ntake $f $f... ${f}... $e... \"$f...\"" , "" , "spread" );
	check( args.equal( "[take][a b c][a b][c][a b][c][a b c...]" ) == __GIM_YES , "argv of the spread" );
	runs( *s , "let n = 3\necho loading $n..." , "loading 3...|" , "dots after a number stay" );
	stops( *s , "let f = [1]\necho $f[1]" , "t:2: an item of a list is taken with let" , "" , "index in a line" );
	{
		const char * files[] = { "r_child.gks" , "r_self.gks" };
		for ( int k = 0 ; k < 2 ; k++ )
			if ( gim_file_manager->exist( files[ k ] ) == __GIM_EXIST )
				gim_file_manager->DELETE( files[ k ] );
		{
			gim_file_obj f( files[ 0 ] , __GIM_FILE_POINTER , __GIM_WRITE );
			f.put( "echo child $v" );
			f.put( "let w = 2" );
			f.put( "exit 7" );
			f.put( "echo never" );
			f.close();
			gim_file_obj g( files[ 1 ] , __GIM_FILE_POINTER , __GIM_WRITE );
			g.put( "run r_self.gks" );
			g.close();
		}
		runs( *s , "let v = 1\nrun r_child.gks\necho back $w\nfor x in [1, 2]\n  run r_child.gks\nend" , "child 1|back 2|child 1|child 1|" , "run" );
		check( s->exit_code() == 0 , "exit of a child does not reach the parent" );
		stops( *s , "run r_self.gks" , "t:1:" , "" , "a script that runs itself ends" );
		stops( *s , "run nothing.gks" , "t:1: nothing.gks: the script does not exist" , "" , "run a missing script" );
		runs( *s , "try run nothing.gks\necho $status" , "1|" , "try run" );
		for ( int k = 0 ; k < 2 ; k++ )
			gim_file_manager->DELETE( files[ k ] );
	}
	delete s;

	/* elif */
	s = new gim_gks_obj;
	s->output( out );
	{
		const char * chain = "if $n == 1\n echo one\nelif $n == 2\n echo two\nelif $n == 3\n echo three\nelse\n echo more\nend\necho .";
		const char * results[] = { "one|.|" , "two|.|" , "three|.|" , "more|.|" };
		for ( int k = 0 ; k < 4 ; k++ ) {
			gim_value_obj v;
			v.set_int( k + 1 );
			s->set( "n" , v );
			runs( *s , chain , results[ k ] , "if elif else" );
		}
	}
	runs( *s , "if false\nelif false\n echo no\nend\necho ." , ".|" , "elif without else" );
	runs( *s , "if true\n echo a\nelif $nothing\nend" , "a|" , "an elif after a true branch is not read" );
	stops( *s , "if 1\nelse\nelif 1\nend" , "t:3: elif without its if" , "" , "elif after else" );
	/* exec and capture */
	stops( *s , "exec x" , "t:1: unknown command \"exec\"" , "" , "exec is off until asked" );
	s->add_process();
	s->set_text( "self" , argv[ 0 ] );
	runs( *s , "exec $self --child \"two words\" \"say \\\"hi\\\"\" a&b %PATH% \"\" \"C:\\my dir\\\\\" >x |" ,
		  "[two words]|[say \"hi\"]|[a&b]|[%PATH%]|[]|[C:\\my dir\\]|[>x]|[|]|" , "arguments arrive as written" );
	runs( *s , "echo $exit\ntry exec $self --child exit 6\necho $exit $status\ntry exec $self --child exit 255\necho $exit" , "0|6 1|255|" , "exit codes" );
	stops( *s , "exec $self --child exit 6" , "t:1: the command \"exec\" failed" , "" , "a code that is not 0 stops" );
	runs( *s , "try exec no_such_program_here\necho $exit $status" , "-1 1|" , "a program that does not exist" );
	runs( *s , "try exec something.bat\necho $exit" , "-1|" , "a .bat is refused" );
	runs( *s , "exec $self --child err" , "on stderr|" , "stderr arrives" );
	runs( *s , "exec $self --child noeol" , "one|two|" , "last line without end" );
	runs( *s , "let l = capture($self, \"--child\", [\"a\", \"b c\"])\nlet n = len($l)\necho $n $l" , "2 [a] [b c]|" , "capture" );
	runs( *s , "let l = capture($self, \"--child\", \"exit\", 3)\nlet n = len($l)\necho $n $exit" , "0 3|" , "capture keeps going with a code" );
	stops( *s , "let l = capture(\"no_such_program_here\")" , "t:1: capture(): the program cannot be started" , "" , "capture of nothing" );
	delete s;
	{
		char * line[] = { argv[ 0 ] , (char *) "--child" , (char *) "big" , NULL };
		int code = -1;
		check( gim_process_obj::run( line , count_line , NULL , code ) == GIM_PROCESS_EXITED && code == 0 && big_lines == 4000 , "200 KB without a block" );
		line[ 2 ] = (char *) "wait";
		written.clean();
		gim->signals->trap_stop();
		time_t from = time( NULL );
		check( gim_process_obj::run( line , stop_line , NULL , code ) == GIM_PROCESS_STOPPED && code == -1 && time( NULL ) - from < 10 , "a stop kills the program" );
		gim->signals->release();
	}

	/* the additions to the Gim classes made for GKS */
	{
		_gim_Llong i = 7;
		double d = 7;
		gim_string_obj zero( "0" ) , wrong( "12abc" ) , huge( "99999999999999999999" ) , real( "-3.5" ) , exponent( "1e3" );
		check( zero.parse_int( i ) == __GIM_OK && i == 0 , "parse_int: zero is a number" );
		i = 7;
		check( wrong.parse_int( i ) == __GIM_NOT_OK && i == 7 , "parse_int: wrong text, value unchanged" );
		check( huge.parse_int( i ) == __GIM_NOT_OK && i == 7 , "parse_int: out of range" );
		check( real.parse_float( d ) == __GIM_OK && d == -3.5 , "parse_float" );
		check( exponent.parse_float( d ) == __GIM_NOT_OK && d == -3.5 , "parse_float: no exponent" );

		int a = 1 , b = 2;		/* members the list must not free */
		gim_list_obj * list = new gim_list_obj;
		list->add_item( &a );
		list->add_item( &b );
		list->clear();
		check( list->items() == 0 , "clear: empty list" );
		list->add_item( &b );
		check( list->items() == 1 && list->get_item( 1 ) == &b , "clear: the list is used again" );
		list->clear();
		delete list;
	}
	printf( "\n%s (%d failures)\n" , failures ? "FAILED" : "ALL OK" , failures );
	delete gim;
	return failures ? 1 : 0;
}

/*
	Build (MinGW, Windows) with the libgim.a of this machine's build folder, as for the other tests:
	  g++ -std=c++17 -I build_e/stage -I include test/gim_gks_test.cc build_e/libgim.a -static \
	      -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32 \
	      -o <folder>/gim_gks_test.exe
	Run it with no arguments, in a folder where it can write.
*/
