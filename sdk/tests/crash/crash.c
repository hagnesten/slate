#include "../../slate_plugin.h"

volatile int* crash_nowhere = 0;

void crash_rows ( void* user, int first, int last ) {
	( void ) user;

	if ( first == 0 && last > 0 )
		*crash_nowhere = 1;
}

int crash_render ( const slate_host* host, const slate_frame* frame ) {
	if ( frame->values [ 0 ] [ 0 ] >= 1.0f )
		*crash_nowhere = 1;
	else
		host->parallel ( crash_rows, 0, frame->source->height );

	return 1;
}

int crash_run ( const slate_host* host, const char* arguments, char* result, int room ) {
	( void ) host;
	( void ) arguments;
	( void ) result;
	( void ) room;

	*crash_nowhere = 2;

	return 1;
}

void crash_draw ( const slate_host* host, const slate_ui_calls* calls, slate_ui* ui ) {
	( void ) host;

	calls->heading ( ui, "Crash" );

	if ( calls->button ( ui, "Crash now" ) )
		*crash_nowhere = 3;
}

const slate_panel crash_panels [ 1 ] = {
	{ "test_crash_panel", "Crash panel", "Crashes on purpose when its button is pressed.", crash_draw }
};

int crash_use ( const slate_host* host, const slate_tool_event* event ) {
	( void ) host;

	if ( event->step == SLATE_TOOL_DRAG )
		*crash_nowhere = 4;

	return 1;
}

const slate_tool crash_tools [ 1 ] = {
	{ "test_crash_tool", "Crash tool", "Crashes on purpose while dragging.", crash_use }
};

const slate_param crash_params [ 1 ] = {
	{ "where", "0 crashes in a worker thread, 1 on the calling thread", SLATE_NUMBER, { 0.0f }, 0.0f, 1.0f }
};

const slate_effect crash_effects [ 1 ] = {
	{ "test_crash", "Test Crash", "Plugins", "Crashes on purpose, to test that Slate catches crashing plugins.", crash_params, 1, crash_render }
};

const slate_action crash_actions [ 1 ] = {
	{ "test_crash_action", "Crash on purpose", "Crashes on purpose, to test that Slate catches crashing plugins.", 0, 0, 0, crash_run }
};

int crash_command ( const slate_host* host, const char* argument ) {
	( void ) host;

	if ( argument && argument [ 0 ] == 'n' )
		*crash_nowhere = 5;

	return 1;
}

const slate_descriptor crash_descriptor = { SLATE_PLUGIN_VERSION, SLATE_PLUGIN_HIDE, 0, crash_command, 0, "Crashes on purpose when run with the argument now.", 0, "Crash on run", 0 };

const slate_plugin crash_plugin = { SLATE_PLUGIN_VERSION, "Test Crash", "Crashes on purpose for Slate's tests.", crash_effects, 1, crash_actions, 1, 0, 0, crash_panels, 1, 0, 0, crash_tools, 1, 0, 0, 0, 0, 0, 0, &crash_descriptor };

SLATE_EXPORT const slate_plugin* slate_plugin_main ( const slate_host* host ) {
	return host->version >= SLATE_PLUGIN_VERSION ? &crash_plugin : 0;
}