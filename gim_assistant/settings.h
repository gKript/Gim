//
//  settings.h  -  the parameters of gim_assistant, kept in assistente.conf in the folder of the application
//
//  File (written by gim_prsr_obj, see --save-config):
//    < assistente_configuration
//    [ MODEL     file = <path of the .gkgr>   vocab = <path of the vocabulary>      ("none" = echo)
//    [ SAMPLING  temperature = 0.8   top_k = 20   max_words = 40
//    [ CONTEXT   limit = 2000                                                        (bytes, as in context.h)
//  A missing key, or a value out of range, gives the default, with a warning. The command line overrides the file.
//
#ifndef _GIM_ASSISTANT_SETTINGS_H_
#define _GIM_ASSISTANT_SETTINGS_H_

#include <stdio.h>
#include <string.h>
#include "gim.h"

#define SET_FILE_NAME	"assistente.conf"
#define SET_TITLE		"assistente_configuration"
#define SET_NONE		"none"

struct assist_settings {
	char	model[ 1024 ];		/* the .gkgr file, SET_NONE for the echo */
	char	vocab[ 1024 ];		/* the vocabulary file */
	float	temperature;		/* 0.05 .. 5 */
	int		top_k;				/* 1 .. 7000 */
	int		max_words;			/* 1 .. 200 */
	int		limit;				/* the context, in bytes: 100 .. 100000 */
};

static void settings_defaults( assist_settings & s ) {
	snprintf( s.model , sizeof( s.model ) , "%s" , SET_NONE );
	snprintf( s.vocab , sizeof( s.vocab ) , "%s" , SET_NONE );
	s.temperature = 0.8f;
	s.top_k = 20;
	s.max_words = 40;
	s.limit = 2000;
}

/* the path of assistente.conf: the folder of the application (environment.conf, section ASSISTENTE) */
static bool settings_path( char * out , size_t size ) {
	const char * home = gim_environ->GetKeySTR( "ASSISTENTE" , "home" );
	if ( ( home == NULL ) || ( strlen( home ) == 0 ) )
		return false;
	snprintf( out , size , "%s%s" , home , SET_FILE_NAME );
	return true;
}

static bool settings_valid( const assist_settings & s ) {
	return ( s.temperature >= 0.05f ) && ( s.temperature <= 5.0f ) && ( s.top_k >= 1 ) && ( s.top_k <= 7000 ) &&
		   ( s.max_words >= 1 ) && ( s.max_words <= 200 ) && ( s.limit >= 100 ) && ( s.limit <= 100000 );
}

/* writes the whole file with the values of s (through gim_prsr_obj) */
static bool settings_save( const assist_settings & s ) {
	char path[ 1200 ];
	if ( ! settings_path( path , sizeof( path ) ) )
		return false;
	gim_prsr_obj * conf = new gim_prsr_obj;
	conf->Up( path , SET_TITLE );
	conf->SetLex( __LEX_A );
	conf->AddSection( "MODEL" );
	conf->AddKey( "MODEL" , "file" , s.model );
	conf->AddKey( "MODEL" , "vocab" , s.vocab );
	conf->AddSection( "SAMPLING" );
	conf->AddKey( "SAMPLING" , "temperature" , s.temperature );
	conf->AddKey( "SAMPLING" , "top_k" , s.top_k );
	conf->AddKey( "SAMPLING" , "max_words" , s.max_words );
	conf->AddSection( "CONTEXT" );
	conf->AddKey( "CONTEXT" , "limit" , s.limit );
	bool ok = ( conf->Write() == __GIM_OK );
	conf->Down();
	delete conf;
	return ok;
}

/* reads the file; a file that does not exist is created with the defaults */
static void settings_load( assist_settings & s ) {
	settings_defaults( s );
	char path[ 1200 ];
	if ( ! settings_path( path , sizeof( path ) ) ) {
		fprintf( stderr , "gim_assistant: no folder for the application in environment.conf: the defaults are used\n" );
		return;
	}
	if ( gim_file_manager->exist( path ) != __GIM_EXIST ) {
		settings_save( s );
		return;
	}
	gim_prsr_obj * conf = new gim_prsr_obj;
	conf->SetLex( __LEX_A );
	if ( conf->Read( path ) == __GIM_OK ) {
		if ( conf->ExistKey( "MODEL" , "file" ) == __GIM_EXIST )
			snprintf( s.model , sizeof( s.model ) , "%s" , conf->GetKeySTR( "MODEL" , "file" ) );
		if ( conf->ExistKey( "MODEL" , "vocab" ) == __GIM_EXIST )
			snprintf( s.vocab , sizeof( s.vocab ) , "%s" , conf->GetKeySTR( "MODEL" , "vocab" ) );
		if ( conf->ExistKey( "SAMPLING" , "temperature" ) == __GIM_EXIST )
			s.temperature = conf->GetKeyFLT( "SAMPLING" , "temperature" );
		if ( conf->ExistKey( "SAMPLING" , "top_k" ) == __GIM_EXIST )
			s.top_k = conf->GetKeyINT( "SAMPLING" , "top_k" );
		if ( conf->ExistKey( "SAMPLING" , "max_words" ) == __GIM_EXIST )
			s.max_words = conf->GetKeyINT( "SAMPLING" , "max_words" );
		if ( conf->ExistKey( "CONTEXT" , "limit" ) == __GIM_EXIST )
			s.limit = conf->GetKeyINT( "CONTEXT" , "limit" );
	}
	else
		fprintf( stderr , "gim_assistant: cannot read %s: the defaults are used\n" , path );
	conf->Down();
	delete conf;
	if ( ! settings_valid( s ) ) {
		fprintf( stderr , "gim_assistant: a value in %s is out of range: the defaults are used for the sampling and context values\n" , path );
		assist_settings d;
		settings_defaults( d );
		snprintf( d.model , sizeof( d.model ) , "%s" , s.model );
		snprintf( d.vocab , sizeof( d.vocab ) , "%s" , s.vocab );
		s = d;
	}
}

#endif /* _GIM_ASSISTANT_SETTINGS_H_ */
