#include "shell/app/app.h"
#include "platform/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const char* shell::argument_after ( const platform::arguments& given, const char* name ) {
	for ( int32_t i = 1; i + 1 < given.count; i++ )
		if ( base::equal ( given.items [ i ], name ) )
			return given.items [ i + 1 ];

	return nullptr;
}

bool shell::argument_has ( const platform::arguments& given, const char* name ) {
	for ( int32_t i = 1; i < given.count; i++ )
		if ( base::equal ( given.items [ i ], name ) )
			return true;

	return false;
}

int32_t shell::run ( const platform::arguments& given ) {
	if ( argument_has ( given, "--version" ) ) {
		base::writer line;

		platform::print ( line.add ( "Slate " ).add ( version ).add ( "\n" ).get ( ) );

		return 0;
	}

	return 0;
}