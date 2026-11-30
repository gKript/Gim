//  win_args.cc  -  command line arguments as UTF-8 (gim_assistant)
//
//  On Windows argv is in the ANSI code page (cp1252): a letter like é arrives as E9, not as UTF-8.
//  The command line is read again as UTF-16 and converted to UTF-8. This is the Windows API, so the file
//  does not include any header of Gim: windows.h defines macros (interface, DELETE) that clash with Gim's classes.
//
#ifdef _WIN32
	#include <windows.h>
	#include <shellapi.h>

	/* Argument i of the command line as UTF-8, in buf (size bytes). Returns the length, or 0 when it is not available. */
	extern "C" int assist_win_arg_utf8( int i , char * buf , int size ) {
		int wargc = 0;
		LPWSTR * wargv = CommandLineToArgvW( GetCommandLineW() , &wargc );
		if ( wargv == NULL )
			return 0;
		int n = 0;
		if ( i < wargc )
			n = WideCharToMultiByte( CP_UTF8 , 0 , wargv[ i ] , -1 , buf , size , NULL , NULL );
		LocalFree( wargv );
		return ( n > 0 ) ? n - 1 : 0;
	}
#else
	extern "C" int assist_win_arg_utf8( int , char * , int ) {
		return 0;
	}
#endif
