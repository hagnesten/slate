#include "../../slate_plugin.h"

typedef struct hello_text {
	char chars [ 512 ];
	int used;
} hello_text;

void hello_add ( hello_text* out, const char* text ) {
	while ( text && *text && out->used + 1 < ( int ) sizeof ( out->chars ) )
		out->chars [ out->used++ ] = *text++;

	out->chars [ out->used ] = 0;
}

void hello_quoted ( hello_text* out, const char* text ) {
	hello_add ( out, "\"" );

	while ( text && *text && out->used + 3 < ( int ) sizeof ( out->chars ) ) {
		if ( *text == '"' || *text == '\\' )
			out->chars [ out->used++ ] = '\\';

		if ( ( unsigned char ) *text >= 32 )
			out->chars [ out->used++ ] = *text;

		text++;
	}

	out->chars [ out->used ] = 0;
	hello_add ( out, "\"" );
}

int hello_init ( const slate_host* host ) {
	return host->version >= 2 ? SLATE_PLUGIN_OK : SLATE_PLUGIN_SKIP;
}

int hello_run ( const slate_host* host, const char* argument ) {
	const char* word = host->option ( "hello" );
	hello_text line;
	hello_text call;
	char answer [ 512 ];

	line.used = 0;
	call.used = 0;
	hello_add ( &line, word && word [ 0 ] ? word : "Hello" );
	hello_add ( &line, ", " );
	hello_add ( &line, argument && argument [ 0 ] ? argument : "world" );
	host->log ( line.chars );
	hello_add ( &call, "{\"name\": " );
	hello_quoted ( &call, line.chars );
	hello_add ( &call, ", \"text\": " );
	hello_quoted ( &call, line.chars );
	hello_add ( &call, ", \"size\": 96, \"color\": \"#ffffff\"}" );

	return host->call ( "layer_add_text", call.chars, answer, 512 );
}

SLATE_EXPORT const slate_descriptor slate_plugin_descriptor = {
	SLATE_PLUGIN_VERSION,
	SLATE_PLUGIN_NEEDS_COMP,
	hello_init,
	hello_run,
	0,
	"Adds a text layer that greets the argument.",
	"Run it from Edit > Plugins, with Ctrl+Shift+H, from the finder or with plugin_run name=\"Hello Slate\" arg=<who>. Start Slate with --plugin-option hello:<word> to change the greeting.",
	"Hello Slate",
	"Ctrl+Shift+H"
};