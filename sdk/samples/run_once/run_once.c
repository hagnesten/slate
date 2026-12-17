#include "../../slate_plugin.h"

int run_once_runs = 0;

int run_once_init ( const slate_host* host ) {
	host->log ( "Run Once: init" );

	return SLATE_PLUGIN_KEEP;
}

int run_once_add ( char* out, int used, const char* text ) {
	while ( *text && used + 1 < 64 )
		out [ used++ ] = *text++;

	out [ used ] = 0;

	return used;
}

int run_once_run ( const slate_host* host, const char* argument ) {
	char line [ 64 ];
	char digit [ 2 ];
	int used = 0;

	( void ) argument;

	run_once_runs++;
	digit [ 0 ] = ( char ) ( '0' + ( run_once_runs > 9 ? 9 : run_once_runs ) );
	digit [ 1 ] = 0;
	used = run_once_add ( line, used, "Run Once: run " );
	used = run_once_add ( line, used, digit );
	run_once_add ( line, used, " since loading" );
	host->log ( line );

	return 1;
}

void run_once_term ( const slate_host* host ) {
	host->log ( "Run Once: term, unloading" );
}

SLATE_EXPORT const slate_descriptor slate_plugin_descriptor = {
	SLATE_PLUGIN_VERSION,
	SLATE_PLUGIN_UNLOAD,
	run_once_init,
	run_once_run,
	run_once_term,
	"Counts its runs since it was loaded, and is unloaded after every run.",
	"Marked SLATE_PLUGIN_UNLOAD: Slate calls term and unloads it after each run and loads it again for the next one, so its count starts over every time.",
	"Run Once",
	0
};