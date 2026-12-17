#include "studio/app/app.h"
#include "actions/api_docs/api_docs.h"
#include "script/runner/runner.h"
#include "script/jit/jit_run/jit_run.h"
#include "plugins/plugin_host/plugin_host.h"
#include "plugins/plugin_command/plugin_command.h"
#include "plugins/plugin_library/plugin_library.h"
#include "plugins/plugin_reload/plugin_reload.h"
#include "studio/theme/theme.h"
#include "studio/keymap/keymap.h"
#include "studio/scale/scale.h"
#include "studio/frame/frame.h"
#include "studio/capture/capture.h"
#include "studio/audit/audit.h"
#include "studio/session/session.h"
#include "studio/view_actions/view_actions.h"
#include "studio/menus/menus.h"
#include "studio/watch/watch.h"
#include "studio/record/record.h"
#include "studio/finder/finder.h"
#include "studio/stage/stage.h"
#include "studio/script_folders/script_folders.h"
#include "studio/script_ui/script_ui.h"
#include "actions/registry/registry.h"
#include "proof/runner/runner.h"
#include "mcp/server/server.h"
#include "actions/script/script.h"
#include "host/files/files.h"
#include "host/clock/clock.h"
#include "templates/custom/custom.h"
#include "workbench/views/thumbs/thumbs.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const char* studio::argument_after ( const host::arguments& given, const char* name ) {
	for ( int32_t i = 1; i + 1 < given.count; i++ )
		if ( base::equal ( given.items [ i ], name ) )
			return given.items [ i + 1 ];

	return nullptr;
}

bool studio::argument_has ( const host::arguments& given, const char* name ) {
	for ( int32_t i = 1; i < given.count; i++ )
		if ( base::equal ( given.items [ i ], name ) )
			return true;

	return false;
}

double studio::argument_number ( const host::arguments& given, const char* name, double otherwise ) {
	const char* text = argument_after ( given, name );
	double value = otherwise;

	if ( text && !base::parse_number ( text, value ) )
		return otherwise;

	return value;
}

void studio::plugin_options_read ( const host::arguments& given ) {
	for ( int32_t i = 1; i + 1 < given.count; i++ )
		if ( base::equal ( given.items [ i ], "--plugin-option" ) )
			plugins::option_parse ( given.items [ i + 1 ] );
}

int32_t studio::run ( const host::arguments& given ) {
	int32_t code = run_main ( given );

	plugins::reload_close_all ( );

	return code;
}

int32_t studio::run_main ( const host::arguments& given ) {
	session_now.launched = host::seconds_now ( );
	actions::registry_more = view_actions_add;
	script_ui_start ( );

	if ( argument_has ( given, "--version" ) ) {
		base::writer line;

		host::print ( line.add ( "Slate " ).add ( version ).add ( "\n" ).get ( ) );

		return 0;
	}

	if ( argument_after ( given, "--docs" ) )
		return actions::api_docs_write ( argument_after ( given, "--docs" ) ) ? 0 : 1;

	if ( argument_has ( given, "--self-test" ) ) {
		plugins::libraries_now.root = base::text ( "build/plugin_copies" );

		return proof::run_all ( argument_after ( given, "--only" ) ) == 0 ? 0 : 1;
	}

	plugin_options_read ( given );

	bool showing = argument_after ( given, "--capture" ) || argument_after ( given, "--record" ) || argument_has ( given, "--audit" ) || argument_has ( given, "--smoke-window" ) || argument_has ( given, "--draw-time" );

	if ( argument_after ( given, "--templates" ) )
		templates::custom_open ( argument_after ( given, "--templates" ) );
	else if ( !showing )
		templates::custom_open ( nullptr );

	if ( !showing )
		keymap_open ( argument_after ( given, "--templates" ) );

	if ( !argument_has ( given, "--no-plugins" ) )
		plugins::plugin_scan_defaults ( );

	if ( !argument_has ( given, "--no-plugins" ) && !showing )
		plugins::plugin_scan_user ( keymap_now.folder.get ( ) );

	if ( argument_has ( given, "--mcp" ) && !argument_has ( given, "--window" ) )
		return mcp::server_run ( );

	const char* script = argument_after ( given, "--run" );
	const char* script_file = argument_after ( given, "--script" );
	base::list < uint8_t > script_text;
	script::language coded = script::language::SSC;

	if ( argument_has ( given, "--interpret" ) )
		script::jit_now.on = false;

	if ( script_file && script::language_of_file ( script_file, coded ) ) {
		script::run_report report;
		bool ran = script::run_file ( script_file, static_cast < int64_t > ( argument_number ( given, "--steps", static_cast < double > ( script::default_steps ) ) ), report );

		if ( report.output.size ( ) )
			host::print_reply ( report.output.get ( ), report.output.size ( ) );

		if ( !ran ) {
			base::writer line;

			host::print ( line.add ( report.error.size ( ) ? report.error.get ( ) : "the script failed" ).add ( "\n" ).get ( ) );

			return 1;
		}

		if ( !argument_after ( given, "--capture" ) && !argument_has ( given, "--pace" ) && !argument_has ( given, "--draw-time" ) )
			return 0;

		script_file = nullptr;
	}

	if ( script_file && !host::read_file ( script_file, script_text ) )
		return 1;

	if ( script_file ) {
		script_text.push ( 0 );
		script = reinterpret_cast < const char* > ( script_text.data ( ) );
	}

	if ( script ) {
		base::writer out;
		int32_t failed = actions::script_run ( script, out );

		host::print ( out.get ( ) );

		if ( failed != 0 || ( !argument_after ( given, "--capture" ) && !argument_has ( given, "--pace" ) && !argument_has ( given, "--draw-time" ) ) )
			return failed == 0 ? 0 : 1;
	}

	if ( argument_after ( given, "--record" ) )
		return argument_after ( given, "--out" ) && record_demo ( argument_after ( given, "--record" ), argument_after ( given, "--out" ) ) ? 0 : 1;

	if ( argument_has ( given, "--audit" ) ) {
		base::writer report;
		int32_t found = audit_all ( report );

		report.number ( found ).add ( " spacing problems in 126 layouts\n" );
		host::print ( report.get ( ) );

		return found == 0 ? 0 : 1;
	}

	if ( argument_has ( given, "--draw-time" ) ) {
		base::writer report;

		scale_set ( static_cast < float > ( argument_number ( given, "--scale", 1.0 ) ) );
		capture_time ( static_cast < int32_t > ( argument_number ( given, "--width", 1920.0 ) ), static_cast < int32_t > ( argument_number ( given, "--height", 1080.0 ) ), report );
		host::print ( report.get ( ) );

		return 0;
	}

	const char* capture = argument_after ( given, "--capture" );

	if ( capture ) {
		const char* wanted = argument_after ( given, "--workspace" );

		workbench::thumbs_now.eager = true;

		theme_set ( !argument_has ( given, "--light" ) );
		scale_set ( static_cast < float > ( argument_number ( given, "--scale", 1.0 ) ) );

		for ( int32_t i = 0; wanted && i < workspace_count; i++ )
			if ( base::equal_loose ( wanted, workspace_names [ i ] ) )
				frame_now.active = static_cast < workspace > ( i );

		const char* menu = argument_after ( given, "--menu" );
		const char* find = argument_after ( given, "--finder" );

		stage_forget ( );
		menus_gather ( );

		for ( int32_t i = 0; menu && i < menus_now.count; i++ )
			if ( base::equal_loose ( menu, menus_now.names [ i ] ) )
				menus_now.open = i;

		menus_now.group = argument_after ( given, "--submenu" );

		if ( find ) {
			finder_open ( );
			field_set ( finder_now.text, find );
		}

		capture_plan plan;
		const char* spot = argument_after ( given, "--click" ) ? argument_after ( given, "--click" ) : argument_after ( given, "--drag" ) ? argument_after ( given, "--drag" ) : argument_after ( given, "--pointer" );

		plan.path = capture;
		plan.width = static_cast < int32_t > ( argument_number ( given, "--width", 1920.0 ) );
		plan.height = static_cast < int32_t > ( argument_number ( given, "--height", 1080.0 ) );
		plan.pointing = spot && capture_spot ( spot, plan.x, plan.y );
		plan.click = plan.pointing && argument_after ( given, "--click" );
		plan.drag = plan.pointing && !plan.click && argument_after ( given, "--drag" ) && argument_after ( given, "--to" ) && capture_spot ( argument_after ( given, "--to" ), plan.to_x, plan.to_y );
		plan.hold = argument_has ( given, "--hold" );
		plan.wheel = static_cast < float > ( argument_number ( given, "--wheel", 0.0 ) );
		plan.wheel_ctrl = argument_has ( given, "--wheel-ctrl" );
		plan.frames = static_cast < int32_t > ( argument_number ( given, "--frames", 0.0 ) );
		plan.step = argument_number ( given, "--step", 1.0 / 60.0 );

		return capture_run ( plan ) ? 0 : 1;
	}

	theme_set ( !argument_has ( given, "--light" ) );

	if ( !argument_has ( given, "--smoke-window" ) && !argument_has ( given, "--pace" ) ) {
		script_folders_open ( argument_after ( given, "--scripts" ) );
		script_folders_startup ( );
	}

	watch_now.on = argument_has ( given, "--watch" );
	session_now.pacing = argument_has ( given, "--pace" );
	session_now.open_width = static_cast < int32_t > ( argument_number ( given, "--width", 1440.0 ) );
	session_now.open_height = static_cast < int32_t > ( argument_number ( given, "--height", 900.0 ) );
	host::print_to_errors = argument_has ( given, "--mcp" );

	return session_run ( session_now.pacing ? pace_warmup + pace_phases * pace_length + 2 : argument_has ( given, "--smoke-window" ) ? 30 : 0, argument_has ( given, "--mcp" ) );
}