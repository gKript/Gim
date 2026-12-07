//
//  gim_gks.h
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

/*!	\file		gim_gks.h
	\brief		GKS - GKript Script: runs the scripts that drive Gim (gim_gks_obj). Project notes: SYNC/GKS_PROGETTO.md.
*/

#ifndef _GIM_GKS_H_
#define _GIM_GKS_H_

	#include "gim_base_header.h"
	#include "gim_string.h"
	#include "gim_list.h"
	#include "gim_expr.h"

	class gim_gks_obj;

	/*! A command added by the program. argv[0] is the name of the command; the variables are already replaced.
		@return __GIM_OK, or __GIM_NOT_OK to make the command fail (the script stops, unless it was written with try) */
	typedef _gim_flag ( * gim_gks_cmd_fn )( gim_gks_obj & gks , int argc , char ** argv , void * data );

	/*! Receives a line written by echo. */
	typedef void ( * gim_gks_out_fn )( const char * line , void * data );

	/*! The largest number of words of a command. */
	#define GIM_GKS_MAX_ARGS	128

	/*!	\class	gim_gks_obj
		\brief	Runs a GKS script: one command per line.

		- # starts a comment (outside quotes).
		- $name or ${name} is replaced by the value of the variable, also inside quotes; $$ is a dollar.
		  A value with spaces stays one word.
		- let name = expression ; if expression / else / end ; while expression / end (see gim_expr_obj)
		- if / elif expression / else / end
		- for name in list / end ; run file.gks
		- echo words ; log [warning] words ; exit [expression] ; try command
		- $list... , alone, gives one word for each item of a list.
		- every other word at the start of a line is a command added with command().

		A command that fails stops the script. With try the script goes on and $status is 1, otherwise 0.
		The blocks are checked before the first line runs. A stop request (gim->signals) ends the script.
		@warning	Not thread-safe: one object per thread.
	*/
	class gim_gks_obj {
		public:
			gim_gks_obj( void );
			~gim_gks_obj();
			/*! Adds a command, or replaces one added before. The words of the language cannot be used. */
			_gim_flag		command( const char * name , gim_gks_cmd_fn fn , void * data = NULL );
			/*! Sets who receives the lines of echo. Without it they go to the log of Gim. */
			void			output( gim_gks_out_fn fn , void * data = NULL );
			/*! Writes a line as echo does: for the commands of the program. */
			void			write( const char * line );
			/*! Lets the scripts start other programs: adds the command exec and the function capture(). Off until called. */
			void			add_process( void );
			/*! Runs the script in the file @a path. */
			_gim_flag		run_file( const char * path );
			/*! Runs the script in @a text; @a name is used in the error messages. */
			_gim_flag		run_text( const char * text , const char * name = "script" );
			/*! Sets a variable. */
			void			set( const char * name , gim_value_obj & value );
			/*! Sets a variable to a text. */
			void			set_text( const char * name , const char * value );
			/*! @return __GIM_OK if the variable exists, with its value in @a value */
			_gim_flag		get( const char * name , gim_value_obj & value );
			/*! The expressions of the script: use it to add functions. */
			gim_expr_obj &	expressions( void )	{ return expr; }
			/*! The value given to exit, 0 without it. */
			int				exit_code( void )	{ return code; }
			/*! "name:line: reason" of the last failure, empty after a good run. */
			const char *	error( void )		{ return message.c_str(); }

		private:
			struct variable {
				gim_string_obj	name;
				gim_value_obj	value;
			};
			struct entry {
				gim_string_obj	name;
				gim_gks_cmd_fn	fn;
				void *			data;
			};
			struct line;

			variable *		find_var( const char * name );
			entry *			find_command( const char * name );
			bool			prepare( line * lines , int n );
			bool			execute( line & l , const char * & why );
			bool			assign( const char * rest , const char * & why );
			bool			run_other( const char * rest , const char * & why );
			bool			words( const char * text , gim_list_obj & out , const char * & why );
			bool			expand( const char * & p , gim_string_obj & out , const char * & why );
			void			failed( int number , const char * why );

			gim_expr_obj	expr;
			gim_list_obj *	vars;
			gim_list_obj *	commands;
			gim_gks_out_fn	out_fn;
			void *			out_data;
			gim_string_obj	script;
			gim_string_obj	message;
			gim_string_obj	reason;
			int				code;
			bool			leaving;
			int				nest;		/* how many run are open */

			gim_gks_obj( const gim_gks_obj & );
			gim_gks_obj & operator=( const gim_gks_obj & );
	};

	typedef class gim_gks_obj	_gim_gks;

/*!	\page	gimdoc_gks	GKS scripts

	GKS (GKript Script) is the script language of Gim on the PC: one command per line, variables, conditions, loops,
	and the commands that the program decides to offer. \n
	Class: \ref gim_gks_obj. Expressions: \ref gimdoc_expr. Header: gim_gks.h. Runner: \ref gimdoc_tool_gimshell "gimshell".

	\tableofcontents

	\section	gimdoc_gks_what	What it is for

	A GKS script lets a person drive a program that uses Gim without writing C++: prepare a database, run the same
	checks every morning, repeat a sequence of steps on a list of files, describe a test. The language is deliberately
	small. It has a few words of its own; everything else is a command that the \b program adds, so a script can do
	exactly what its host allows and nothing more.

	\dot
	digraph gks_parts {
		bgcolor="transparent";
		rankdir=LR;
		node [shape=box, style="rounded,filled", fontcolor="#1a2a44"];
		edge [fontsize=9, fontcolor="#7f93b5", color="#5b7bb5"];
		script [label="script.gks\nlet, if, while,\necho, log, exit, try\n+ commands", fillcolor="#fff4d6", color="#c99a2e"];
		gks [label="gim_gks_obj", fillcolor="#d9e7fb", color="#5b7bb5"];
		expr [label="gim_expr_obj\nlet, if, while, exit", fillcolor="#e8f0fe", color="#5b7bb5"];
		cmds [label="commands of the program\ncommand(\"copy\", fn)", fillcolor="#e6f4ea", color="#4a8f5c"];
		out [label="echo\noutput() or the log", fillcolor="#e6f4ea", color="#4a8f5c"];
		log [label="log of Gim\nlog, errors", fillcolor="#e6f4ea", color="#4a8f5c"];
		script -> gks [label="run_file()\nrun_text()"];
		gks -> expr [label="expressions"];
		gks -> cmds [label="argc, argv"];
		gks -> out;
		gks -> log;
	}
	\enddot

	\section	gimdoc_gks_first	A first script

	\verbatim
	# order.gks: a small order
	let price = 12
	let qty   = 3
	let total = $price * $qty

	echo total is $total
	if $total > 30
	  log warning big order: $total
	else
	  echo small order
	end
	\endverbatim

	It writes "total is 36", then puts a warning "big order: 36" in the log of Gim. Indentation is free: it is only for
	the eye.

	\section	gimdoc_gks_rules	The rules of a line

	- One command per line. Empty lines are ignored. Windows line ends (CR LF) and the byte order mark of some editors are
	  accepted.
	- \c \# starts a comment, unless it is inside double quotes: <tt>echo "a # b"   # a comment</tt> writes "a # b".
	- The first word decides what the line is. The words of the language are lower case and must be written so:
	  \c If is not \c if, it is a command called "If".
	- \c else and \c end stand alone on their line.

	\section	gimdoc_gks_words	The words of the language

	| Line | What it does |
	|------|--------------|
	| \c let \c name \c = \c expression | computes the expression and stores it in the variable, with its type |
	| \c if \c expression | runs the lines up to \c else or \c end when the condition is true |
	| \c elif \c expression | tried when the conditions above were false; any number of them, before \c else |
	| \c else | the lines up to \c end run when every condition of the \c if was false |
	| \c while \c expression | runs the lines up to \c end again and again, while the condition is true; checked before each turn |
	| \c for \c name \c in \c expression | runs the lines up to \c end once for each item of the list, with the item in \c name |
	| \c run \c file | runs another script (see \ref gimdoc_gks_lists) |
	| \c end | closes the \c if, the \c while or the \c for |
	| \c echo \c words | writes the words, joined by one space, to the output of the program (output()), or to the log |
	| \c log \c words | writes the words in the log of Gim, as a message |
	| \c log \c warning \c words | the same, as a warning |
	| \c exit | stops the script, with exit code 0 |
	| \c exit \c expression | stops the script; the integer value is the exit code (exit_code()) |
	| \c try \c line | runs the line; if it fails, the script goes on and \c $status is 1 |
	| any other word | a command added by the program with command() |

	\section	gimdoc_gks_dollar	The two faces of the dollar

	A \c $ means two different things, and knowing which one is the key to GKS:

	| Where | What $name is | Example | Result |
	|-------|---------------|---------|--------|
	| after \c let, \c if, \c while, \c exit | a \b variable of the expression, with its type | <tt>if $n > 3</tt> | compares the number 5 with 3 |
	| in \c echo, \c log and in the words of a command | the \b text of the value, put in the line | <tt>echo n is $n</tt> | writes "n is 5" |

	In the first case the expression rules apply: a text and a number cannot be mixed, \c + between two texts joins them.
	In the second case everything becomes text, and the words are glued as written: <tt>echo $n$n</tt> writes "55".

	\verbatim
	let a = "12"            # a text
	let b = 12              # a number
	echo $a $b              # 12 12: in a line they look the same
	if $b > 10              # fine: a number
	  echo big
	end
	if $a > 10              # error: cannot compare a text with a number
	end
	let c = num($a) + 1     # 13: convert first
	\endverbatim

	Other forms of the dollar in the words of a line:

	| Written | Meaning |
	|---------|---------|
	| \c $name | the value of the variable; the name is made of letters, digits and _ |
	| \c ${name} | the same, when letters follow: <tt>${n}x</tt> is "5x", <tt>$nx</tt> is the variable \c nx |
	| \c $$ | a dollar sign: <tt>echo $$5</tt> writes "$5" |
	| \c $1 \c $2 ... | the arguments given to the script (see \ref gimdoc_gks_gimshell) |
	| \c $status | 0 when the last line run went well, 1 when it failed under \c try |

	\section	gimdoc_gks_cmdwords	How a command line becomes argc and argv

	\dot
	digraph gks_words {
		bgcolor="transparent";
		rankdir=TB;
		node [shape=box, style="rounded,filled", fontcolor="#1a2a44", fontname="monospace"];
		edge [color="#5b7bb5", fontsize=9, fontcolor="#7f93b5", fontname="Helvetica"];
		line [label="copy   $src   \"my files/$name.txt\"   -q", fillcolor="#fff4d6", color="#c99a2e"];
		vars [label="$src = C:/data/a.txt      $name = report", fillcolor="#e8f0fe", color="#5b7bb5"];
		argv [shape=record, fillcolor="#e6f4ea", color="#4a8f5c",
		      label="{argv[0]|copy}|{argv[1]|C:/data/a.txt}|{argv[2]|my files/report.txt}|{argv[3]|-q}"];
		line -> argv [label="split at the spaces outside quotes,\nreplace the variables, drop the quotes"];
		vars -> argv [style=dashed];
	}
	\enddot

	- Spaces separate the words; double quotes keep a group of words together, and they are removed.
	- Quotes can be glued to other characters: <tt>a"b c"d</tt> is one word, "ab cd". \c "" is an empty word.
	- Inside quotes, backslash-quote is a quote and two backslashes are one backslash. Outside quotes a backslash is an
	  ordinary character, so a Windows path needs no quotes and no doubled backslashes:
	  \verbatim
	copy C:\data\a.txt "D:\backup copies\a.txt"
	  \endverbatim
	- The value of a variable with spaces stays \b one word: with <tt>let who = "Anna Rossi"</tt>, <tt>greet $who</tt>
	  gives argc 2 and argv[1] "Anna Rossi".
	- A line has at most 127 words, the name of the command included.

	\section	gimdoc_gks_lists	Lists, for and run

	\verbatim
	let files = ["a.txt", "b.txt"]
	let files = push($files, "c.txt")
	let first = $files[1]
	for f in $files
	  echo $f
	end
	take $files...          # three words: a.txt b.txt c.txt
	\endverbatim

	- In a line \c $files is \b one word, the items joined by a space. \c $files... , alone and outside quotes, is one word
	  for each item; an empty list gives no word. After a variable that is not a list the dots are ordinary text.
	- An item cannot be taken inside a line (<tt>echo $files[1]</tt> is an error): use \c let first.
	- \c for works on a copy of the list made when the loop starts. The variable keeps the last item after the loop.
	- \c run uses the same variables, commands and functions. \c exit in the script that was run ends only that script.
	  The path is relative to the current folder. At most 16 scripts one inside the other.

	\section	gimdoc_gks_exec	Other programs: exec and capture()

	Off by default: the program that runs the scripts turns it on with add_process() (gimshell does).

	\verbatim
	try exec gkmake
	if $exit == 0
	  echo all good
	elif $exit == 6
	  log warning built, with warnings
	else
	  exit $exit
	end

	let lines = capture("git", "branch")     # a list, one item for each line
	for l in $lines
	  echo $l
	end
	\endverbatim

	- \c exec program arguments... runs the program and writes its lines like \c echo, while it runs. The line fails when
	  the exit code is not 0: use \c try when other codes are expected.
	- \c capture(program, arguments...) gives the lines as a list; a list argument gives one argument for each item.
	  It fails only when the program cannot be started, or writes more than 10000 lines.
	- \c $exit is the exit code of the last one, -1 when the program did not start or was stopped.
	- There is \b no shell: every argument arrives as written, so >, |, & and * are ordinary characters. stdout and
	  stderr arrive together. The program has no input. Windows .bat and .cmd files are refused. See \ref gim_process_obj.

	\section	gimdoc_gks_blocks	Blocks: if, elif, else, while, for, end

	Before the first line runs, the whole script is read and every \c if and \c while is matched with its \c else and its
	\c end. A script with a block left open, an \c end too many or an \c else out of place is refused \b before
	anything is done: a script never stops half done because of its own structure.

	The matching gives each block line the place to jump to. For this script:

	\verbatim
	 1  let i = 0
	 2  while $i < 3
	 3    if $i == 1
	 4      echo one
	 5    else
	 6      echo $i
	 7    end
	 8    let i = $i + 1
	 9  end
	10  echo done
	\endverbatim

	\dot
	digraph gks_jumps {
		bgcolor="transparent";
		rankdir=TB;
		node [shape=box, style="rounded,filled", fillcolor="#e8f0fe", color="#5b7bb5", fontcolor="#1a2a44", fontname="monospace", width=2.6];
		edge [color="#5b7bb5", fontsize=9, fontcolor="#7f93b5", fontname="Helvetica"];
		l1 [label="1  let i = 0"];
		l2 [label="2  while $i < 3", fillcolor="#d9e7fb"];
		l3 [label="3  if $i == 1", fillcolor="#d9e7fb"];
		l4 [label="4  echo one"];
		l5 [label="5  else", fillcolor="#fff4d6", color="#c99a2e"];
		l6 [label="6  echo $i"];
		l7 [label="7  end"];
		l8 [label="8  let i = $i + 1"];
		l9 [label="9  end", fillcolor="#fff4d6", color="#c99a2e"];
		l10 [label="10 echo done", fillcolor="#e6f4ea", color="#4a8f5c"];
		l1 -> l2;
		l2 -> l3 [label="true"];
		l3 -> l4 [label="true"];
		l4 -> l5;
		l6 -> l7 -> l8 -> l9;
		l3 -> l6 [label="false", color="#b54a4a", fontcolor="#b54a4a", style=dashed];
		l5 -> l8 [label="jump after end", color="#c99a2e", fontcolor="#c99a2e", style=dashed];
		l9 -> l2 [label="back to the while", color="#c99a2e", fontcolor="#c99a2e", style=dashed, constraint=false];
		l2 -> l10 [label="false", color="#b54a4a", fontcolor="#b54a4a", style=dashed];
	}
	\enddot

	It writes 0, one, 2 and done. Blocks can be nested up to 64 levels.

	\section	gimdoc_gks_fail	When a line fails

	A line fails when its command returns __GIM_NOT_OK, when an expression has an error, or when a variable is unknown.
	Without \c try the script stops there, and error() tells where and why. With \c try the script goes on, the failure
	is written in the log as a warning, and \c $status is 1.

	\verbatim
	try copy $src $dst
	if $status != 0
	  log warning copy failed, I go on without it
	end
	\endverbatim

	\warning	\c $status is set by \b every line that is run, \c echo and \c let included. Read it on the line right after
				the \c try: in <tt>try broken</tt> / <tt>echo $status</tt> / <tt>echo $status</tt> the first echo writes 1,
				the second 0, because the first echo went well.

	\c try works on commands, \c let, \c echo and \c log. It cannot be put on \c if, \c else, \c while, \c end or
	\c exit: such a line is refused before the script starts.

	\section	gimdoc_gks_run	What happens during a run

	\dot
	digraph gks_run {
		bgcolor="transparent";
		rankdir=TB;
		node [shape=box, style="rounded,filled", fillcolor="#e8f0fe", color="#5b7bb5", fontcolor="#1a2a44"];
		edge [color="#5b7bb5", fontsize=9, fontcolor="#7f93b5"];
		file [label="run_file(path)\nthe file is read with gim_file_obj"];
		text [label="run_text(text, name)"];
		split [label="split in lines\ncut the comments, find try"];
		prep [label="match if / else / while / end"];
		stop [label="stop requested?\n(gim_signal_obj)", shape=diamond, fillcolor="#fff4d6", color="#c99a2e"];
		kind [label="kind of line", shape=diamond, fillcolor="#fff4d6", color="#c99a2e"];
		cond [label="if / while:\nevaluate the condition,\njump or go on"];
		exec [label="let, echo, log, command:\nrun it, set $status"];
		fail [label="__GIM_NOT_OK\nerror() = name:line: reason", fillcolor="#fde8e8", color="#b54a4a"];
		ok [label="__GIM_OK\nexit_code()", fillcolor="#e6f4ea", color="#4a8f5c"];
		file -> text -> split -> prep;
		prep -> fail [label="a block does not match\n(nothing has run)", style=dashed, color="#b54a4a"];
		prep -> stop;
		stop -> fail [label="yes", style=dashed, color="#b54a4a"];
		stop -> kind [label="no"];
		kind -> cond;
		kind -> exec;
		kind -> ok [label="exit, or no more lines"];
		cond -> stop [label="next line"];
		exec -> stop [label="done, or failed under try"];
		exec -> fail [label="failed", style=dashed, color="#b54a4a"];
	}
	\enddot

	A stop request (Ctrl+C, a termination signal) is checked before every line, so even <tt>while true</tt> / <tt>end</tt>
	ends cleanly with "stopped by a signal". The program must have trapped the signals first: see
	\ref gim_signal_obj::trap_stop "trap_stop()".

	\section	gimdoc_gks_cpp	Using it from C++

	\subsection	gimdoc_gks_cpp_run	Running a script

	\code{.cpp}
	static void show( const char * line , void * ) {
		gim_error->Set( GIM_ERROR_MESSAGE , "demo" , "%s" , line );   // every echo arrives here
	}
	...
	gim_obj * gim = new gim_obj;
	gim->signals->trap_stop();                // Ctrl+C stops a script that loops forever
	gim_gks_obj gks;
	gks.output( show );
	if ( gks.run_file( "order.gks" ) != __GIM_OK )
		gim_error->Set( GIM_ERROR_CRITICAL , "demo" , "%s" , gks.error() );   // "order.gks:5: unknown variable \"qty\""
	else
		return gks.exit_code();               // the value given to exit, 0 without exit
	\endcode

	run_text() runs a script held in memory; its second argument is the name used in the messages:
	\code{.cpp}
	gks.run_text( "echo a\nexit 4\necho b" , "inline" );   // writes "a" only
	int code = gks.exit_code();                          // 4
	\endcode

	\subsection	gimdoc_gks_cpp_cmd	Adding a command

	A command receives the object that runs it, the words of the line and the pointer given to command(). argv[0] is
	the name of the command, the variables are already replaced and the quotes removed:
	\code{.cpp}
	static _gim_flag cmd_copy( gim_gks_obj & gks , int argc , char ** argv , void * data ) {
		if ( argc != 3 ) {
			gim_error->Set( GIM_ERROR_WARNING , "copy" , "use: copy <from> <to>" );
			return __GIM_NOT_OK;              // the line fails: "the command \"copy\" failed"
		}
		// ... copy argv[ 1 ] to argv[ 2 ] with gim_file_obj ...
		return __GIM_OK;
	}
	...
	gks.command( "copy" , cmd_copy );
	gks.command( "if" , cmd_copy );           // refused (__GIM_NOT_OK): a word of the language
	\endcode

	\subsection	gimdoc_gks_cpp_answer	A command that answers

	A command can give a result back to the script by setting a variable on the object it receives:
	\code{.cpp}
	static _gim_flag cmd_count( gim_gks_obj & gks , int argc , char ** argv , void * data ) {
		gim_value_obj n;
		n.set_int( argc - 1 );                // how many words were given
		gks.set( "count" , n );
		return __GIM_OK;
	}
	\endcode
	\verbatim
	count a b c
	echo there are $count words     # there are 3 words
	\endverbatim

	\subsection	gimdoc_gks_cpp_fn	Adding a function for the expressions

	The expressions of a script are a \ref gimdoc_expr "gim_expr_obj": expressions() gives it, so a function added there
	can be used in \c let, \c if, \c while and \c exit:
	\code{.cpp}
	gks.expressions().function( "twice" , 1 , twice );    // see the expressions page for twice()
	gks.run_text( "let x = twice(21)\necho $x" , "t" );     // 42
	\endcode

	\subsection	gimdoc_gks_cpp_vars	Exchanging variables

	\code{.cpp}
	gim_value_obj limit;
	limit.set_int( 5 );
	gks.set( "limit" , limit );               // the script can use $limit
	gks.set_text( "who" , "Gim" );            // a text variable
	gks.run_text( "echo $who $limit\nlet answer = 6 * 7" , "t" );   // writes "Gim 5"
	gim_value_obj v;
	if ( gks.get( "answer" , v ) == __GIM_OK )
		v.integer();                          // 42
	\endcode

	\note	The variables stay in the object from one run to the next: a second run_text() sees the variables of the
			first one. Use a new object for a clean start. The exit code and the error are cleared at each run.

	\section	gimdoc_gks_gimshell	Running a script with gimshell

	\c gimshell runs a script when its name is given on the command line, and leaves without showing the prompt:

	\verbatim
	gimshell report.gks shop orders
	\endverbatim

	- The words after the script are \c $1, \c $2 ... as \b texts, and \c $args is the list of all of them.
	- The commands of the shell are the commands of the script: \c db, \c table, \c insert, \c select, \c update,
	  \c delete, \c version, \c help. In a script they are written in lower case. \c exit is the one of the language.
	- \c echo writes on the screen.
	- The exit code of gimshell is the value given to \c exit, 0 at the end of the script, 1 when the script fails; the
	  reason of a failure is written on the screen.

	\verbatim
	# report.gks: shows the first records of a table
	# use: gimshell report.gks <database> <table>
	let n = len($args)
	if $n < 2
	  echo use: gimshell report.gks database table
	  exit 2
	end
	db use $1
	try select $2 limit 5
	if $status != 0
	  log warning the table $2 cannot be read
	  exit 1
	end
	echo done with $2
	\endverbatim

	Without arguments it writes the line of use and gives exit code 2. With a database that does not exist, \c db \c use
	fails on line 8 (it has no \c try), the script stops and gimshell writes
	<tt>gimshell: report.gks:8: the command "db" failed</tt>, with exit code 1.

	\warning	\c $1 is a text even when it looks like a number: <tt>let n = $1 + 1</tt> is an error,
				<tt>let n = num($1) + 1</tt> is right.

	\section	gimdoc_gks_errors	Errors

	error() has the form "name:line: reason"; the name is the path of the file, or the one given to run_text().

	| error() | Cause |
	|---------|-------|
	| t:2: the command "broken" failed | the command returned __GIM_NOT_OK, without try |
	| t:2: unknown command "nothing" | neither a word of the language nor a command added with command() |
	| t:1: unknown variable "zzz" | $zzz in a line, with no such variable |
	| t:1: division by zero | an error of an expression: see \ref gimdoc_expr_errors |
	| t:1: write: let name = expression | a let without a name, a name starting with a digit, or == instead of = |
	| t:1: exit wants an integer | exit 1.5 or exit "x" |
	| t:1: text without the closing quote | an open double quote in a line |
	| t:1: wrong variable name after "$" (write $$ for a dollar) | a $ followed by nothing usable |
	| t:1: too many words in a command | more than 127 words |
	| t:2: this block has no end | an if or a while without end; nothing ran |
	| t:2: end without if, while or for (end stands alone on its line) | an end too many, or something after end |
	| t:2: else without its if (else stands alone on its line) | else in a while, a second else, or something after else |
	| t:2: elif without its if | elif outside an if, or after its else |
	| t:1: for wants a list | for over a number or a text |
	| t:1: write: for name in list | a for without a name or without in |
	| t:2: an item of a list is taken with let | $list[1] inside a line |
	| t:1: too many scripts one inside the other | more than 16 run, often a script that runs itself |
	| t:1: try wants a command or let | try on a block line or on exit |
	| t:1: too many blocks one inside the other | more than 64 nested blocks |
	| t:1: stopped by a signal | a stop request arrived |
	| missing.gks: the script does not exist | run_file() on a missing file |

	Every failure is also written in the log of Gim, as a CRITICAL message of gim_gks_obj::run; a failure under \c try
	is written as a WARNING, with "(try)" at the end.

	\section	gimdoc_gks_threads	Threads

	Not thread-safe: one object per thread. The commands, the output function and the expression functions are called
	in the thread that runs the script.

	\warning	Do not call run_text() or run_file() of the \b same object from inside one of its commands: the running
				script would lose its state. Use another gim_gks_obj for a script inside a script.

	\section	gimdoc_gks_limits	Limits

	- At most 127 words in a line, the name of the command included (GIM_GKS_MAX_ARGS).
	- At most 64 blocks one inside the other.
	- Names of variables: at most 63 characters; \c let wants a name that starts with a letter or _.
	- No functions or procedures written in GKS: another script is called with \c run. The host program
	  adds what it needs, as commands and as expression functions.
	- The tests are in test/gim_gks_test.cc: every example of this page is checked there.
*/

#endif /* _GIM_GKS_H_ */
