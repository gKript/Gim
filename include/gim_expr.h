//
//  gim_expr.h
//
//  Gim - Generic Information Manager
//
//  [http://www.gkript.org]
//
/*#############################################################################

	Copyright (C) 2002-2026
	Danilo Zannoni (AsYntote) - Corrado Tumiati (SkyMatrix)

	This file is part of Gim library.

	Gim is free software; you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation; either version 3 of the License, or
	(at your option) any later version.

#############################################################################*/

/*!	\file		gim_expr.h
	\brief		Evaluation of expressions: numbers, texts, comparisons, logic (gim_expr_obj).
*/

#ifndef _GIM_EXPR_H_
#define _GIM_EXPR_H_

	#include "gim_base_header.h"
	#include "gim_string.h"
	#include "gim_list.h"

	/*! The kind of a value. */
	enum gim_value_type {
		GIM_VALUE_INT = 1 ,		/*!< 64 bit integer */
		GIM_VALUE_REAL ,		/*!< decimal number (double) */
		GIM_VALUE_TEXT ,		/*!< text */
		GIM_VALUE_LIST			/*!< list of values */
	};

	/*! The largest number of items of a list. */
	#define GIM_VALUE_MAX_ITEMS	10000
	/*! The largest number of lists one inside the other. */
	#define GIM_VALUE_MAX_LEVELS	16

	/*! \class	gim_value_obj
		\brief	A value of an expression: an integer, a decimal number, a text or a list of values.
		A copy of a list copies all its items.
	*/
	class gim_value_obj {
		public:
			gim_value_obj( void ) : kind( GIM_VALUE_INT ) , i( 0 ) , d( 0 ) , l( NULL ) {}
			gim_value_obj( const gim_value_obj & o ) : kind( GIM_VALUE_INT ) , i( 0 ) , d( 0 ) , l( NULL )	{ *this = o; }
			~gim_value_obj()							{ drop(); }
			gim_value_obj &	operator=( const gim_value_obj & o );
			void			set_int( _gim_Llong v )		{ kind = GIM_VALUE_INT; i = v; d = 0; s.clean(); drop(); }
			void			set_real( double v )		{ kind = GIM_VALUE_REAL; d = v; i = 0; s.clean(); drop(); }
			void			set_text( const char * v )	{ kind = GIM_VALUE_TEXT; i = 0; d = 0; s.set( v ); drop(); }
			/*! Makes the value an empty list. */
			void			set_list( void )			{ kind = GIM_VALUE_LIST; i = 0; d = 0; s.clean(); drop(); }
			/*! Adds a copy of @a v at the end of a list. @return __GIM_NOT_OK if this is not a list, or it would be too long or too deep */
			_gim_flag		push( const gim_value_obj & v );
			/*! The number of items of a list, 0 for any other value. */
			_gim_Uint32		count( void ) const;
			/*! The item at @a index, from 1; NULL outside the list. */
			const gim_value_obj *	at( _gim_Llong index ) const;
			/*! 0 for a value that is not a list, 1 for a list of plain values, and so on. */
			int				levels( void ) const;
			gim_value_type	type( void ) const			{ return kind; }
			_gim_Llong		integer( void ) const		{ return kind == GIM_VALUE_REAL ? (_gim_Llong) d : i; }
			double			real( void ) const			{ return kind == GIM_VALUE_REAL ? d : (double) i; }
			/*! Compares two texts, as strcmp does. */
			int				compare( const gim_value_obj & other ) const	{ return s.compare( other.s ); }
			/*! The length of a text. */
			_gim_Uint32		length( void )				{ return s.length(); }
			/*! The value as a text: numbers are formatted, a text is copied, the items of a list are joined by a space. */
			void			to_text( gim_string_obj & out );
			/*! The text of a GIM_VALUE_TEXT value, empty for a number. */
			const char *	text( void )				{ return s.c_str(); }
		private:
			gim_value_type	kind;
			_gim_Llong		i;
			double			d;
			gim_string_obj	s;
			gim_list_obj *	l;		/* of gim_value_obj, owned; only for a list */
			void			drop( void );
	};

	/*! Gives the value of the variable @a name. @return __GIM_OK, or __GIM_NOT_OK if there is no such variable */
	typedef _gim_flag ( * gim_expr_var_fn )( const char * name , gim_value_obj & out , void * data );

	/*! A function of an expression. @a args are the @a n arguments. On error write the reason in @a error and return __GIM_NOT_OK. */
	typedef _gim_flag ( * gim_expr_fn )( gim_value_obj * args , int n , gim_value_obj & out , gim_string_obj & error , void * data );

	/*! The largest number of arguments of a function. */
	#define GIM_EXPR_MAX_ARGS	16

	/*!	\class	gim_expr_obj
		\brief	Evaluates an expression written in a text.

		- Numbers: 12, 3.5. Texts: "abc" (escapes: \\" \\\\ \\n \\t). true is 1, false is 0.
		- Variables: $name or ${name}, given by the function set with variables().
		- Operators, from the weakest: or ; and ; not ; == != < <= > >= ; + - ; * / % ; unary -
		- Lists: [1, "a", [2, 3]] ; $list[1] is the first item (see \ref gimdoc_expr_lists).
		- Functions: min max abs round int len str num push, plus the ones added with function().

		Integers stay integers while the result is exact: 8/2 is 4, 7/2 is 3.5. % wants two integers.
		Nothing is converted by guess: a text is not a number (use num() and str()), + joins two texts.
		Overflow, division by zero and unknown names are errors. "and" and "or" do not evaluate the right side
		when the left side decides.
		@warning	Not thread-safe: one object per thread.
	*/
	class gim_expr_obj {
		public:
			gim_expr_obj( void );
			~gim_expr_obj();
			/*! Sets who gives the value of the variables. */
			void			variables( gim_expr_var_fn fn , void * data );
			/*! Adds a function, or replaces one added before. @a args < 0 means any number of arguments (at least one). */
			_gim_flag		function( const char * name , int args , gim_expr_fn fn , void * data = NULL );
			/*! Evaluates @a text into @a out. @return __GIM_OK, or __GIM_NOT_OK: see error() */
			_gim_flag		evaluate( const char * text , gim_value_obj & out );
			/*! Evaluates a condition: a number different from 0 is true; a text is an error. */
			_gim_flag		condition( const char * text , bool & out );
			/*! The reason of the last failure. */
			const char *	error( void )	{ return message.c_str(); }

		private:
			struct item {
				gim_string_obj	name;
				int				args;
				gim_expr_fn		fn;
				void *			data;
			};

			bool			fail( const char * fmt , ... );
			void			skip( void );
			bool			word( const char * w );
			bool			sign( const char * s );
			bool			read_name( gim_string_obj & name );
			bool			truth( gim_value_obj & v , bool & out );
			bool			or_expr( gim_value_obj & v , bool live );
			bool			and_expr( gim_value_obj & v , bool live );
			bool			not_expr( gim_value_obj & v , bool live );
			bool			compare( gim_value_obj & v , bool live );
			bool			sum( gim_value_obj & v , bool live );
			bool			product( gim_value_obj & v , bool live );
			bool			unary( gim_value_obj & v , bool live );
			bool			primary( gim_value_obj & v , bool live );
			bool			atom( gim_value_obj & v , bool live );
			bool			arithmetic( char op , gim_value_obj & a , gim_value_obj & b );
			bool			call( gim_string_obj & name , gim_value_obj & v , bool live );
			item *			find( const char * name );

			const char *	p;			/* next character to read */
			int				depth;
			gim_string_obj	message;
			gim_expr_var_fn	var_fn;
			void *			var_data;
			gim_list_obj *	functions;	/* of item, created at the first function() */

			gim_expr_obj( const gim_expr_obj & );
			gim_expr_obj & operator=( const gim_expr_obj & );
	};

	typedef class gim_expr_obj	_gim_expr;

/*!	\page	gimdoc_expr	Expressions

	A small, safe language for formulas and conditions written in a text: numbers, texts, comparisons, logic,
	variables and functions. \n
	Class: \ref gim_expr_obj. Values: \ref gim_value_obj. Header: gim_expr.h. Used by: \ref gimdoc_gks.

	\tableofcontents

	\section	gimdoc_expr_what	What it is for

	A program often has to read a formula or a condition that a person writes, not a programmer:
	"total > 30", "price * qty", "name != \"\"", "retries < 3 and not done". gim_expr_obj reads that text, checks it and
	gives its value. There is no compiler and nothing is run but the formula: a mistake in the text is an error with a
	reason, never a crash and never a command executed by accident.

	It is the expression part of the \ref gimdoc_gks "GKS scripts" (every \c let, \c if, \c while and \c exit goes through
	it), and it can be used on its own: a filter in a configuration file, a threshold chosen by the user, a computed field.

	\dot
	digraph expr_role {
		bgcolor="transparent";
		rankdir=LR;
		node [shape=box, style="rounded,filled", fillcolor="#e8f0fe", color="#5b7bb5", fontcolor="#1a2a44"];
		edge [color="#5b7bb5", fontcolor="#7f93b5", fontsize=9];
		text [label="text\n\"$price * 4 > 9\"", fillcolor="#fff4d6", color="#c99a2e"];
		ex [label="gim_expr_obj\nreads, checks,\ncomputes", fillcolor="#d9e7fb"];
		vars [label="your variables()\n$price = 2.5", fillcolor="#e6f4ea", color="#4a8f5c"];
		fns [label="your function()s\nand the builtin ones", fillcolor="#e6f4ea", color="#4a8f5c"];
		ok [label="value\nINT 1", fillcolor="#e6f4ea", color="#4a8f5c"];
		bad [label="__GIM_NOT_OK\nerror(): the reason", fillcolor="#fde8e8", color="#b54a4a"];
		text -> ex;
		vars -> ex [label="asked by name"];
		fns -> ex [label="called"];
		ex -> ok [label="evaluate()\ncondition()"];
		ex -> bad [label="a mistake", style=dashed];
	}
	\enddot

	\section	gimdoc_expr_before	Before you start

	- Create the ::gim_obj first: the texts of the values use the memory of Gim.
	- One object per thread: the evaluator keeps the reading position and the last error inside.
	- A value is an integer, a decimal number or a text (\ref gim_value_type). \b Nothing \b is \b converted \b by
	  \b guess: "1" is a text and 1 is a number, and they cannot be mixed. Use num() and str() to cross over.
	- Every failure leaves one reason in error(), the first one found, which is the nearest to the cause.

	\section	gimdoc_expr_tour	A tour in ten lines

	The left column is the text given to evaluate(), the right one is the value, as to_text() writes it.

	| Expression | Value | Why |
	|------------|-------|-----|
	| \c 1 \c + \c 2 \c * \c 3 | 7 | \c * comes before \c + |
	| \c (1 \c + \c 2) \c * \c 3 | 9 | parentheses first |
	| \c 8 \c / \c 2 | 4 | an exact division stays an integer |
	| \c 7 \c / \c 2 | 3.5 | a division that is not exact gives a decimal |
	| \c 2 \c - \c -3 | 5 | unary minus on the right side |
	| \c "ab" \c + \c "cd" | abcd | \c + joins two texts |
	| \c "n=" \c + \c str(12) | n=12 | a number becomes a text only with str() |
	| \c num("12") \c + \c num("0.5") | 12.5 | a text becomes a number only with num() |
	| \c not \c 1 \c == \c 2 | 1 | \c not is weaker than \c == : not (1 == 2) |
	| \c false \c and \c 1 \c / \c 0 \c == \c 1 | 0 | the right side of \c and is not computed |

	\section	gimdoc_expr_example	Using it from C++

	\subsection	gimdoc_expr_ex_eval	A formula

	\code{.cpp}
	gim_expr_obj ex;
	gim_value_obj v;
	gim_string_obj out;
	if ( ex.evaluate( "7 / 2" , v ) == __GIM_OK ) {
		v.to_text( out );                     // "3.5"
		double d = v.real();                  // 3.5; v.type() is GIM_VALUE_REAL
	}
	if ( ex.evaluate( "7 / 0" , v ) != __GIM_OK ) {
		gim_error->Set( GIM_ERROR_WARNING , "demo" , "%s" , ex.error() );   // "division by zero"
	}
	\endcode

	\subsection	gimdoc_expr_ex_cond	A condition

	condition() wants a number: 0 is false, any other number is true. A text is refused on purpose, so that a forgotten
	comparison does not pass unseen:
	\code{.cpp}
	bool yes = false;
	if ( ex.condition( "min(4, 2, 9) + max(1, 3) == 5" , yes ) == __GIM_OK && yes ) {
		// reached: 2 + 3 is 5
	}
	ex.condition( "\"x\"" , yes );            // __GIM_NOT_OK: "a text is not a condition: compare it, for example != """
	\endcode

	\subsection	gimdoc_expr_ex_vars	Variables

	The evaluator does not keep variables: it asks the program, with the function set by variables(), every time it meets
	\c $name or \c ${name}. The program answers with a value, or says that the name does not exist:
	\code{.cpp}
	struct prices { double price; _gim_Llong qty; };

	static _gim_flag my_vars( const char * name , gim_value_obj & out , void * data ) {
		prices * p = (prices *) data;
		gim_string_obj wanted( name );
		if ( wanted.equal( "price" ) == __GIM_YES ) { out.set_real( p->price ); return __GIM_OK; }
		if ( wanted.equal( "qty" ) == __GIM_YES )   { out.set_int( p->qty );    return __GIM_OK; }
		return __GIM_NOT_OK;                  // the expression fails: unknown variable "..."
	}
	...
	prices p = { 2.5 , 4 };
	ex.variables( my_vars , &p );
	ex.evaluate( "$price * $qty" , v );       // 10 (a decimal: 2.5 is decimal)
	ex.evaluate( "${qty}0 + 1" , v );         // refused: ${qty} is 4, and "4" followed by "0" is not an operator
	\endcode

	The braces only mark where the name ends. Names are made of letters, digits and \c _ , at most 63 characters, and
	after \c $ they may start with a digit: \c $1 is the first argument of a GKS script.

	\subsection	gimdoc_expr_ex_fn	Functions of your own

	A function receives its arguments already computed. It writes the result in \c out, or the reason of a failure in
	\c why and returns __GIM_NOT_OK; the evaluator then reports "name(): reason".
	\code{.cpp}
	static _gim_flag twice( gim_value_obj * args , int n , gim_value_obj & out , gim_string_obj & why , void * data ) {
		if ( args[ 0 ].type() == GIM_VALUE_TEXT ) {
			why.set( "a number is wanted" );
			return __GIM_NOT_OK;
		}
		out.set_int( args[ 0 ].integer() * 2 );
		return __GIM_OK;
	}

	static _gim_flag sum_all( gim_value_obj * args , int n , gim_value_obj & out , gim_string_obj & why , void * data ) {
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
	...
	ex.function( "twice" , 1 , twice );       // exactly one argument
	ex.function( "sum" , -1 , sum_all );      // any number of arguments, at least one
	ex.function( "answer" , 0 , answer );     // no arguments: answer()
	ex.evaluate( "twice(21)" , v );           // 42
	ex.evaluate( "sum(1, 2, 3, 4)" , v );     // 10
	ex.evaluate( "answer() / 2" , v );        // 21
	ex.evaluate( "twice(\"x\")" , v );        // refused: "twice(): a number is wanted"
	ex.evaluate( "twice(1, 2)" , v );         // refused: "wrong number of arguments for twice()"
	\endcode

	\note	A function added with function() is looked for \b before the builtin ones: a function called \c len replaces
			the builtin \c len for that object. function() with a name already added replaces it, too.

	\section	gimdoc_expr_syntax	The language

	\subsection	gimdoc_expr_values	Values

	| Kind | Type | Written as | Notes |
	|------|------|------------|-------|
	| integer | GIM_VALUE_INT | \c 12 , \c 0 , \c -3 | 64 bit, signed. A literal larger than 9223372036854775807 is an error |
	| decimal | GIM_VALUE_REAL | \c 3.5 , \c 0.25 | digits, a dot, digits. Write \c 0.5 , not \c .5 nor \c 5. ; no exponent: \c 1e3 is refused |
	| text | GIM_VALUE_TEXT | \c "abc" | between double quotes; the escapes are below |
	| truth | GIM_VALUE_INT | \c true , \c false | they are the integers 1 and 0 |
	| variable | any | \c $name , \c ${name} | given by the program (see variables()) |
	| call | any | \c name(a, b) | a builtin function or one added with function() |

	Escapes inside a text: backslash followed by \c n is a new line, by \c t a tab, by a double quote a double quote, by a
	backslash one backslash. A backslash before any other character is just that character.

	\subsection	gimdoc_expr_types	How the types meet

	\dot
	digraph expr_types {
		bgcolor="transparent";
		rankdir=LR;
		node [shape=box, style="rounded,filled", fontcolor="#1a2a44"];
		edge [fontsize=9, fontcolor="#7f93b5"];
		INT  [label="INT\n12", fillcolor="#e8f0fe", color="#5b7bb5"];
		REAL [label="REAL\n3.5", fillcolor="#e8f0fe", color="#5b7bb5"];
		TEXT [label="TEXT\n\"abc\"", fillcolor="#fff4d6", color="#c99a2e"];
		INT -> REAL [label="a division that is not exact,\nor any operation with a REAL", color="#5b7bb5"];
		REAL -> INT [label="round(), int()", color="#5b7bb5"];
		TEXT -> INT [label="num(\"12\")", color="#4a8f5c"];
		TEXT -> REAL [label="num(\"0.5\")", color="#4a8f5c"];
		INT -> TEXT [label="str()", color="#4a8f5c"];
		REAL -> TEXT [label="str()", color="#4a8f5c"];
		TEXT -> TEXT [label="+ joins", color="#c99a2e"];
	}
	\enddot

	| Left | Right | \c + \c - \c * | \c / | \c % | comparisons |
	|------|-------|----------------|------|------|-------------|
	| INT | INT | INT (overflow is an error) | INT when exact, REAL otherwise | INT | as numbers |
	| INT or REAL | REAL or INT | REAL | REAL | error: wants two integers | as numbers: \c 1 \c == \c 1.0 is true |
	| TEXT | TEXT | only \c + : joins | error | error | byte by byte, as strcmp |
	| TEXT | number | error | error | error | error: use num() or str() |

	\subsection	gimdoc_expr_prec	Operators and their strength

	From the weakest, which is computed last, to the strongest, which is computed first:

	\dot
	digraph expr_prec {
		bgcolor="transparent";
		rankdir=TB;
		node [shape=box, style="rounded,filled", fillcolor="#e8f0fe", color="#5b7bb5", fontcolor="#1a2a44", width=3.2];
		edge [color="#9aaccc", arrowsize=0.6, fontsize=9, fontcolor="#7f93b5"];
		l1 [label="or\nthe right side is not computed when the left is true"];
		l2 [label="and\nthe right side is not computed when the left is false"];
		l3 [label="not"];
		l4 [label="==   !=   <   <=   >   >=\none per level: 1 < 2 < 3 is an error"];
		l5 [label="+   -"];
		l6 [label="*   /   %"];
		l7 [label="unary -"];
		l8 [label="12   3.5   \"text\"   true   $name   f(...)   ( ... )", fillcolor="#e6f4ea", color="#4a8f5c"];
		l1 -> l2 -> l3 -> l4 -> l5 -> l6 -> l7 -> l8 [label=" each side is made of"];
	}
	\enddot

	Operators of the same level are computed from left to right: \c 10 \c - \c 4 \c - \c 3 is (10 - 4) - 3, that is 3.
	Comparisons do not chain: write \c 1 \c < \c $x \c and \c $x \c < \c 3 .

	This is how the expression <tt>$price * $qty > 100 and not $closed</tt> is read:

	\dot
	digraph expr_tree {
		bgcolor="transparent";
		node [shape=circle, style=filled, fillcolor="#e8f0fe", color="#5b7bb5", fontcolor="#1a2a44", width=0.55, fixedsize=false];
		edge [color="#5b7bb5", arrowsize=0.6];
		and [label="and", fillcolor="#d9e7fb"];
		gt [label=">"];
		not [label="not"];
		mul [label="*"];
		c100 [label="100", shape=box, style="rounded,filled", fillcolor="#e6f4ea", color="#4a8f5c"];
		price [label="$price", shape=box, style="rounded,filled", fillcolor="#fff4d6", color="#c99a2e"];
		qty [label="$qty", shape=box, style="rounded,filled", fillcolor="#fff4d6", color="#c99a2e"];
		closed [label="$closed", shape=box, style="rounded,filled", fillcolor="#fff4d6", color="#c99a2e"];
		and -> gt; and -> not;
		gt -> mul; gt -> c100;
		mul -> price; mul -> qty;
		not -> closed;
	}
	\enddot

	\subsection	gimdoc_expr_short	The side that is not computed

	\c and and \c or stop as soon as the result is known. The other side is still \b read, so its syntax must be right,
	but it is not \b computed:

	| Expression | Result | Why |
	|------------|--------|-----|
	| \c false \c and \c 1 \c / \c 0 \c == \c 1 | 0 | the division is never made |
	| \c true \c or \c $nothing \c == \c 1 | 1 | the variable is never asked |
	| \c false \c and \c (1 \c + | error | the syntax is checked anyway |
	| \c false \c and \c nope(1) | error | an unknown function is found while reading |

	This is the usual way to guard a value: <tt>$count > 0 and $total / $count > 10</tt> never divides by zero.

	\subsection	gimdoc_expr_builtin	Builtin functions

	| Function | Arguments | Result | Example |
	|----------|-----------|--------|---------|
	| \c min | one or more numbers | the smallest, with its own type | min(4, 2, 9) is 2; min(1, 2.5) is the integer 1 |
	| \c max | one or more numbers | the largest, with its own type | max(1, 3) is 3 |
	| \c abs | one number | the same type, without sign | abs(-4) is 4; abs(-1.5) is 1.5 |
	| \c round | one number | the nearest integer; halves go away from zero | round(2.5) is 3; round(-2.5) is -3 |
	| \c int | one number | the integer part | int(-2.7) is -2; int(9.99) is 9 |
	| \c len | one text or list | the length in bytes, or the number of items | len("ciao") is 4; a letter with an accent counts 2; len([7, 8]) is 2 |
	| \c push | a list and a value | a new list with the value at the end | push([1], 2) is [1, 2] |
	| \c str | any value | a text | str(12) is "12"; str(1.5 * 2) is "3" |
	| \c num | one text | the number written in the text, the whole text | num("12") is 12; num("-0.5") is -0.5; num(" 12") is an error |

	\section	gimdoc_expr_lists	Lists

	A list holds values of any kind, other lists included. It is written between square brackets, and an item is taken
	with its position, \b from \b 1:

	\verbatim
	[10, 20, 30][2]            20
	[[1, 2], [3, 4]][2][1]     3
	len(push([1], 2))          2
	\endverbatim

	A list is a value: a copy has its own items, and push() gives a new list. A list is not a number and not a text:
	arithmetic, comparisons and conditions refuse it. str() of a list joins its items with one space. At most 10000 items
	in a list (GIM_VALUE_MAX_ITEMS) and 16 lists one inside the other (GIM_VALUE_MAX_LEVELS). Every read of a list
	variable copies the list, so long lists are slow.

	\c num() accepts what \ref gim_string_obj::parse_int "parse_int()" or \ref gim_string_obj::parse_float "parse_float()"
	accept: an optional sign, digits, at most one dot, and nothing else, spaces included. On a number it gives the number
	back unchanged.

	\section	gimdoc_expr_numbers	Numbers in detail

	- Integers are 64 bit. \c + \c - \c * and unary \c - check the overflow: 9223372036854775807 + 1 is an error, not a
	  negative number.
	- \c % follows the sign of the left side, as in C: -7 % 3 is -1, 7 % -3 is 1.
	- Decimal numbers are \c double. A result too large to be represented is the error "number out of range", never an
	  infinite value.
	- A decimal number is written with up to 15 significant digits and without a trailing ".0": 1.5 * 2 is written "3", but
	  its type is still REAL. Use type() when the difference matters.
	- The dot is always the decimal separator, whatever the language of the system.
	- Rounding: round() and int() refuse a value that does not fit in a 64 bit integer.

	\section	gimdoc_expr_texts	Texts in detail

	- Texts are compared byte by byte: "B" < "a" (capital letters come first), and "10" < "9" (they are texts, not
	  numbers: compare num("10") and num("9") instead).
	- \c + is the only operator on texts, and only between two texts: "n=" + 12 is an error, "n=" + str(12) is "n=12".
	- An empty text is a valid text: \c len("") is 0, and \c $name \c != \c "" is the way to ask "is it set?".

	\section	gimdoc_expr_errors	Errors

	The message in error() is written for a person. The most common ones:

	| Message in error() | Example that gives it | What to do |
	|--------------------|-----------------------|------------|
	| division by zero | 5 / 0 , 5 % 0 | guard it: $n != 0 and 10 / $n > 1 |
	| integer overflow | 9223372036854775807 + 1 | use decimals: 9223372036854775807 * 1.0 + 1 |
	| number out of range | 99999999999999999999 | the literal does not fit in 64 bits |
	| wrong number | 12abc | a number glued to letters |
	| cannot compare a text with a number: use num() or str() | "1" == 1 | convert one side |
	| "+" wants numbers (+ also joins two texts: use str() for a number) | "a" + 3 | str(3) |
	| "%" wants two integers | 1.5 % 2 | int(1.5) % 2 |
	| unknown variable "x" | $x | the program did not give it |
	| "x" is not known: a variable is written $x | x + 1 | add the dollar |
	| unknown function nope() | nope(1) | check the name, or add it with function() |
	| wrong number of arguments for abs() | abs(1, 2) | |
	| num(): "abc" is not a number | num("abc") | check the text first |
	| a text is not a condition: compare it, for example != "" | condition("\"x\"") | |
	| missing ")" | (1 + 2 | |
	| the expression is incomplete | 1 + | |
	| unexpected "..." | 1 2 , 1 < 2 < 3 | an operator is missing, or comparisons are chained |
	| text without the closing quote | "abc | |
	| expression too deep | 2000 open parentheses | see the limits |

	\section	gimdoc_expr_threads	Threads

	Not thread-safe: one gim_expr_obj for each thread. Different objects do not share anything, so they can run at the
	same time. The functions given with variables() and function() are called in the thread that calls evaluate().

	\section	gimdoc_expr_limits	Limits

	- Parentheses, \c not and unary minus can be nested 200 levels deep.
	- A function can be called only within the first 20 levels of nesting (parentheses included): every level keeps its
	  arguments on the stack.
	- A function takes at most GIM_EXPR_MAX_ARGS (16) arguments; function() refuses a larger number.
	- Names of variables and functions: at most 63 characters.
	- The smallest 64 bit integer, -9223372036854775808, cannot be written as a literal: its digits alone do not fit.
	- The tests are in test/gim_gks_test.cc: every example of this page is checked there.
*/

#endif /* _GIM_EXPR_H_ */
