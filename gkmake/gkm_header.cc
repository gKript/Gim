/***************************************************************************
 *            gkmake_heder.c
 *
 *  Tue May  9 10:18:12 2006
 *  Copyright (C) 2006-2026 AsYntote
 *  asyntote@gkript.org
 ****************************************************************************/

/*
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
 
#include "gkm_main.h"


void hand_shake( void ) {
  puts  ( "  gkmake -   -   -   gKript make\n" );
  printf( "  Version-   -   -   %s\n" , GKMAKE_VERSION );  
  puts  ( "  Author -   -   -   asyntote [gKript.org]" );
  puts  ( "  Web    -   -   -   www.gkript.org\n" );
}
 

void print_help( void ) {
	puts( "  Project description:" );
	puts( "   -R    -   -   -   Delete the configuration file." ); 
	puts( "   -N (name) -   -   The project name." ); 
	puts( "   -A (name) -   -   The author's name." ); 
	puts( "   -P (prefix)   -   The prefix for the project." );
	puts( "   -I (path) -   -   Includes path." );
	puts( "   -H (YES/NO)   -   Project header file generation." );
	puts( "   -F (name) -   -   Header file name." );
	puts( "   -E (command)  -   The command for the editor you prefere to use." );
	puts( "   -D (path) -   -   Documentation path." );
	puts( "   -X (command)  -   Documentation command." );
	puts( "   -S (YES/NO)   -   Always use SUDO to install the project. Save this decision on the configuration file." );
	puts( "   -C (YES/NO)   -   Always clean before make the project (default NO: incremental build). Save this decision on the configuration file." );
	puts( "   -T ([1-n]/NO) -   Make the project in multi thread with the specify cores number. Save this decision on the configuration file." );
	puts( "   -M (number >= 0)  Total build number." );
	puts( "   -B (number >= 0)  Succesful build number." );
	puts( "   -K (folder)       Build folder of this project, saved in ~/.gim/gKmake/build.conf (default: build-<host>)." );
	puts( "   -m (command)      The make command for a project with a Makefile, saved for this machine in ~/.gim/gKmake/build.conf (default: make)." );
	puts( "   -V (NAME=VALUE)   Environment variable for the builds of this project, saved in ~/.gim/gKmake/build.conf (for example -V XC8=path)." );
	puts( "   -g (target)       Makefile target to run in this build only, e.g. -g check-wdt: make check-wdt BUILD_DIR=... (not saved)." );
	puts( "" );
	puts( "  Build configurations:" );
	puts( "   -t ([1-n])-   -   Make the project in multi thread with the specify cores number." );
	puts( "   -c    -   -   -   Clean before make." );
	puts( "   -n    -   -   -   Distclean for the project." );
	puts( "   -z    -   -   -   Generate the the project tarball." );
	puts( "   -d    -   -   -   Build the documentation." );
	puts( "   -i    -   -   -   Install the project." );
	puts( "   -s    -   -   -   Use SUDO to install." );
	puts( "   -a    -   -   -   Launch autotools." );
//	puts( "   -g    -   -   -   Prepare the project to be committed/pushed" );
	puts( "" );
	puts( "  Build details:" );
	puts( "   -o    -   -   -   Print the configuration file for this project." );
	puts( "   -e    -   -   -   Edit the configuration file for this project." );
	puts( "   -q    -   -   -   Status of the build environment: folders, cmake cache, tools copy, PATH. Exit 1 if something does not add up." );
	puts( "   -p    -   -   -   Progress lines for a front end: GKM_PHASE and GKM_PROGRESS on the standard output." );
	puts( "   -h    -   -   -   Print this help text." );
	puts( "" );
	puts( "  Exit codes (for scripts and front ends):" );
	puts( "   0   -   Everything done, no warnings." );
	puts( "   1   -   Configure, compile, link or install failed." );
	puts( "   2   -   The documentation failed (Doxygen, Graphviz)." );
	puts( "   5   -   The build was interrupted (Ctrl+C)." );
	puts( "   6   -   The build is done, but with warnings." );
	puts( "   3   -   Nothing to build here: no CMakeLists.txt and no Makefile." );
	puts( "   4   -   A tool the build needs is not in the PATH (cmake, or doxygen for -d)." );
	puts( "" );
	puts( "  Example :" );
	puts( "         gkmake -Ngkmake -Aasyntote -PGKM -P4" );
	puts( "" );
}


void	make_header( void ) {
	header->append("/***************************************************************************\n" );
	header->append(" *            %s\n" , gkmake.header_file_name );
	header->append(" *\n" );
	header->append(" *  %s\n" , gkmake.last_build );
	header->append(" *  Copyright (C) 2006-2026 %s\n" , gkmake.author  );
	header->append(" *  gkmake version : %s\n" , GKMAKE_VERSION );
	header->append(" *  asyntote@gkript.org\n" );
	header->append(" ***************************************************************************\n" );
	header->append(" *\n" );
	header->append(" *\n" );
	header->append(" *  This program is free software; you can redistribute it and/or modify\n" );
	header->append(" *  it under the terms of the GNU General Public License as published by\n" );
	header->append(" *  the Free Software Foundation; either version 3 of the License, or\n" );
	header->append(" *  (at your option) any later version.\n" );
	header->append(" *\n" );
	header->append(" *  This program is distributed in the hope that it will be useful,\n" );
	header->append(" *  but WITHOUT ANY WARRANTY; without even the implied warranty of\n" );
	header->append(" *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the\n" );
	header->append(" *  GNU General Public License for more details.\n" );
	header->append(" *\n" );
	header->append(" *  You should have received a copy of the GNU General Public License\n" );
	header->append(" *  along with this program.  If not, see <https://www.gnu.org/licenses/>.\n" );
	header->append(" */\n" );
	header->append("\n" );
	header->append("    /*!\n" );
	header->append("        \\version   gkmake %s\n" , GKMAKE_VERSION );
	header->append("        \\brief     File generated by gkmake<BR>\n" );
	header->append("                   gkmake is an opensource project release under the terms<BR>\n" );
	header->append("                   of the GNU General Public License v3<BR>\n" );
	header->append("                   Distribuite with GIM static library<BR><BR>\n" );
	header->append("                   http://www.gkript.org<BR>\n" );
	header->append("    */\n" );
	header->append("\n\n" );
	header->append( "#ifndef\t%s_GKMAKE_VERSIONING\n", gkmake.prefix );
	header->append( "#define\t%s_GKMAKE_VERSIONING\n\n", gkmake.prefix );
	header->append( "   #define %s_AUTHOR                       \"%s\"\n", gkmake.prefix , gkmake.author );
	header->append( "   #define %s_GKMAKE_TOTAL_BUILD           %d\n", gkmake.prefix , gkmake.prj_sum_total_build );
	header->append( "   #define %s_GKMAKE_BUILD                 %d\n", gkmake.prefix , gkmake.prj_sum_ok_build );
	header->append( "   #define %s_GKMAKE_LAST_BUILD            \"%s\"\n", gkmake.prefix , gkmake.last_build );
	header->append( "   #define %s_GKMAKE_RELEASE               \"%s\"\n\n", gkmake.prefix , GKMAKE_VERSION );
	header->append( "#endif\n\n" );
}


void gkmake_status ( void ) {
	puts("\n");
	printf( "Prefix: 				%s\n" , gkmake.prefix );
	printf( "Include path:			%s\n" , gkmake.include_path );
	printf( "Project name:			%s\n" , gkmake.prj_name );
	printf( "Aothor:				%s\n" , gkmake.author );
	printf( "Documentation:			%s\n" , gkmake.documentation );
	printf( "Documentation command:	%s\n" , gkmake.doc_command );
	printf( "Last build:			%s\n" , gkmake.last_build );
	printf( "Sudo:					%d\n" , gkmake.sudo );
	printf( "Parallel:				%d\n" , gkmake.parallel );
	printf( "Clean:					%d\n" , gkmake.clean );
	printf( "Header file:			%d\n" , gkmake.header_file );
	printf( "Header file name:		%s\n" , gkmake.header_file_name );
	printf( "Editor command:		%s\n" , gkmake.editor_command );
	printf( "Premake script:		%s\n" , gkmake.premake_script );
	printf( "Post make script:		%s\n" , gkmake.postmake_script );
	printf( "Total build:			%d\n" , gkmake.tot_build );
	printf( "OK build:				%d\n" , gkmake.ok_build );
	printf( "Core number to use:	%d\n" , gkmake.num_core );
	puts("\n");
}


char * str_up( char * line , int len ) {
	static char	* tmp = NULL;
	int		a = 0;
	char	c = 0;
	tmp = strdup( line );
	for ( a = 0 ; a < len ; a++ ) {
		c = tmp[a];
		tmp[a] = toupper(c);
	}
	return tmp;
}

char * str_down ( char * line , int len ) {
	static char	* tmp = NULL;
	int		a = 0;
	char	c = 0;
	tmp = strdup( line );
	for ( a = 0 ; a < len ; a++ ) {
		c = tmp[a];
		tmp[a] = tolower(c);
	}
	return tmp;
}


int gkmake_exist ( char * fname ) {
	FILE    * fp;

	if ( ( fp = fopen( fname , "r" ) ) ) {
		fclose( fp );
		return 1; 
	}
	return 0;
}


