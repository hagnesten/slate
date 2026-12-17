#include "../../slate_plugin.h"

int decline_same ( const char* a, const char* b ) {
	while ( *a && *a == *b ) {
		a++;
		b++;
	}

	return *a == *b;
}

int decline_init ( const slate_host* host ) {
	const char* wanted = host->version >= 2 ? host->option ( "decline" ) : 0;

	if ( wanted && decline_same ( wanted, "load" ) )
		return SLATE_PLUGIN_KEEP;

	host->log ( "Sample Decline: not loading; start Slate with --plugin-option decline:load to load it" );

	return SLATE_PLUGIN_SKIP;
}

int decline_run ( const slate_host* host, const char* argument ) {
	( void ) argument;

	host->log ( "Sample Decline: loaded because the decline option said load" );

	return 1;
}

SLATE_EXPORT const slate_descriptor slate_plugin_descriptor = {
	SLATE_PLUGIN_VERSION,
	0,
	decline_init,
	decline_run,
	0,
	"Declines to load unless a plugin option asks for it.",
	"Its init returns SLATE_PLUGIN_SKIP, so Slate unloads it and lists it as skipped, unless Slate was started with --plugin-option decline:load or plugin_option name=decline value=load was run before loading it.",
	"Sample Decline",
	0
};