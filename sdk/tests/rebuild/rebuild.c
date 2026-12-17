#include "../../slate_plugin.h"

#ifndef REBUILD_WORD
#define REBUILD_WORD "first"
#endif

int rebuild_run ( const slate_host* host, const char* argument ) {
	( void ) argument;

	host->log ( "Rebuild Test: " REBUILD_WORD );

	return 1;
}

int rebuild_word ( const slate_host* host, const char* arguments, char* result, int room ) {
	const char* text = "{\"word\": \"" REBUILD_WORD "\"}";
	int used = 0;

	( void ) host;
	( void ) arguments;

	while ( text [ used ] && used + 1 < room ) {
		result [ used ] = text [ used ];
		used++;
	}

	result [ used ] = 0;

	return 1;
}

const slate_action rebuild_actions [ 1 ] = {
	{ "rebuild_word", "Rebuild word", "Returns the word the test plugin was built with.", 0, 0, 0, rebuild_word }
};

const slate_descriptor rebuild_descriptor = { SLATE_PLUGIN_VERSION, 0, 0, rebuild_run, 0, "Logs the word it was built with.", 0, "Rebuild Test", 0 };

const slate_plugin rebuild_plugin = { SLATE_PLUGIN_VERSION, "Rebuild Test", "Built twice by Slate's tests to check that plugin_reload loads the new build.", 0, 0, rebuild_actions, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, &rebuild_descriptor };

SLATE_EXPORT const slate_plugin* slate_plugin_main ( const slate_host* host ) {
	return host->version >= SLATE_PLUGIN_VERSION ? &rebuild_plugin : 0;
}