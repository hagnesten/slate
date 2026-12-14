#include "plugins/plugin_actions/plugin_actions.h"
#include "plugins/plugin_guard/plugin_guard.h"
#include "plugins/plugin_effect/plugin_effect.h"
#include "plugins/plugin_scripts/plugin_scripts.h"
#include "plugins/plugin_panels/plugin_panels.h"
#include "plugins/plugin_menus/plugin_menus.h"
#include "plugins/plugin_tools/plugin_tools.h"
#include "plugins/plugin_layers/plugin_layers.h"
#include "actions/args/args.h"
#include "comp/project/project.h"
#include "actions/registry/registry.h"
#include "host/heap/heap.h"
#include "base/strings/strings.h"

void plugins::plugin_run_call ( void* user ) {
	plugin_run* job = static_cast < plugin_run* > ( user );

	job->answer = job->action->run ( &plugins_now.host, job->arguments, job->result, job->room );
}

void plugins::plugin_action_add ( int32_t plugin, int32_t part ) {
	const slate_action& one = plugins_now.loaded [ plugin ].table->actions [ part ];
	actions::action& made = actions::registry_add ( one.name, one.title ? one.title : one.name, "Plugin", one.about ? one.about : "", plugin_action_run, one.changes != 0 );

	made.from_plugin = true;

	for ( int32_t i = 0; i < one.argument_count && one.arguments; i++ )
		actions::with_text ( made, one.arguments [ i ].name, one.arguments [ i ].required != 0, one.arguments [ i ].about ? one.arguments [ i ].about : "" );
}

bool plugins::plugin_action_run ( const base::json& args, base::json& result, base::writer& error ) {
	const char* name = actions::registry_running ? actions::registry_running->name : "";

	for ( int32_t p = 0; p < plugins_now.loaded.count ( ); p++ ) {
		plugin_record& record = plugins_now.loaded [ p ];

		for ( int32_t i = 0; record.table && i < record.actions; i++ ) {
			const slate_action& one = record.table->actions [ i ];

			if ( !base::equal ( one.name, name ) )
				continue;

			if ( !record.enabled ) {
				error.add ( "the plugin " ).add ( record.name.get ( ) ).add ( " is turned off" );

				return false;
			}

			base::writer given;
			char* answer = static_cast < char* > ( host::heap_take ( plugin_answer_room ) );
			plugin_run job;
			uint32_t signal = 0;

			if ( !answer ) {
				error.add ( "out of memory" );

				return false;
			}

			answer [ 0 ] = 0;
			base::json_write ( args, given );
			job.action = &one;
			job.arguments = given.size ( ) ? given.get ( ) : "{}";
			job.result = answer;
			job.room = plugin_answer_room;
			plugins_now.pending_crash = 0;
			record.calls++;

			bool changes = actions::registry_running && actions::registry_running->changes;

			if ( changes )
				comp::history_now.holding++;

			bool finished = guard_run ( plugin_run_call, &job, signal );

			if ( changes )
				comp::history_now.holding--;

			if ( !finished || plugins_now.pending_crash ) {
				plugin_fail ( p, "action", one.name, finished ? plugins_now.pending_signal : signal );
				plugins_now.pending_crash = 0;
				error.add ( record.problem.get ( ) );
				host::heap_give ( answer );

				return false;
			}

			answer [ plugin_answer_room - 1 ] = 0;

			bool parsed = base::json_parse ( answer, base::length ( answer ), result ) && result.kind == base::json_kind::OBJECT;

			if ( job.answer == 0 || !parsed ) {
				error.add ( job.answer == 0 && answer [ 0 ] ? answer : "the plugin action failed" );
				host::heap_give ( answer );

				return false;
			}

			host::heap_give ( answer );

			return true;
		}
	}

	error.add ( "no plugin has that action" );

	return false;
}

void plugins::plugin_describe ( const plugin_record& from, base::json& out ) {
	base::json_put ( out, "name", from.name.get ( ) ? from.name.get ( ) : "" );
	base::json_put ( out, "path", from.path.get ( ) ? from.path.get ( ) : "" );
	base::json_put ( out, "about", from.about.get ( ) ? from.about.get ( ) : "" );
	base::json_put ( out, "enabled", from.enabled );
	base::json_put ( out, "crashed", from.crashed );
	base::json_put ( out, "effects", static_cast < double > ( from.effects ) );
	base::json_put ( out, "actions", static_cast < double > ( from.actions ) );
	base::json_put ( out, "importers", static_cast < double > ( from.importers ) );
	base::json_put ( out, "calls", static_cast < double > ( from.calls ) );
	base::json_put ( out, "problem", from.problem.get ( ) ? from.problem.get ( ) : "" );
	base::json_put ( out, "kind", from.script ? "script" : "native" );

	base::json& panels = base::json_set ( out, "panels" );
	int32_t self = plugin_find ( from.name.get ( ) );

	panels.kind = base::json_kind::ARRAY;

	for ( const panel_entry& each : panels_now.entries ) {
		if ( each.missing || each.plugin != self || self < 0 )
			continue;

		base::json_add ( panels ) = base::json ( );
		panels.items.back ( ).kind = base::json_kind::STRING;
		panels.items.back ( ).string = base::text ( each.name );
	}

	base::json& items = base::json_set ( out, "menu_items" );

	items.kind = base::json_kind::ARRAY;

	for ( const menu_entry& each : menu_items_now.entries ) {
		if ( each.missing || each.plugin != self || self < 0 )
			continue;

		base::json_add ( items ) = base::json ( );
		items.items.back ( ).kind = base::json_kind::STRING;
		items.items.back ( ).string = base::text ( each.name );
	}

	base::json& tool_names = base::json_set ( out, "tools" );

	tool_names.kind = base::json_kind::ARRAY;

	for ( const tool_entry& each : tools_now.entries ) {
		if ( each.missing || each.plugin != self || self < 0 )
			continue;

		base::json_add ( tool_names ) = base::json ( );
		tool_names.items.back ( ).kind = base::json_kind::STRING;
		tool_names.items.back ( ).string = base::text ( each.name );
	}

	base::json& type_names = base::json_set ( out, "layer_types" );

	type_names.kind = base::json_kind::ARRAY;

	for ( const layer_type_entry& each : layer_types_now.entries ) {
		if ( each.missing || each.plugin != self || self < 0 )
			continue;

		base::json_add ( type_names ) = base::json ( );
		type_names.items.back ( ).kind = base::json_kind::STRING;
		type_names.items.back ( ).string = base::text ( each.action );
	}

	base::json& names = base::json_set ( out, "adds" );

	names.kind = base::json_kind::ARRAY;

	if ( from.script ) {
		for ( const script_action& each : scripts_now.actions ) {
			if ( each.missing || plugin_find ( from.name.get ( ) ) != each.plugin )
				continue;

			base::json_add ( names ) = base::json ( );
			names.items.back ( ).kind = base::json_kind::STRING;
			names.items.back ( ).string = base::text ( each.name );
		}

		return;
	}

	if ( !from.table )
		return;

	for ( int32_t i = 0; i < from.effects; i++ ) {
		base::writer one;

		one.add ( "fx_" ).add ( from.table->effects [ i ].name );
		base::json_add ( names ) = base::json ( );
		names.items.back ( ).kind = base::json_kind::STRING;
		names.items.back ( ).string = base::text ( one.get ( ) );
	}

	for ( int32_t i = 0; i < from.actions; i++ ) {
		base::json_add ( names ) = base::json ( );
		names.items.back ( ).kind = base::json_kind::STRING;
		names.items.back ( ).string = base::text ( from.table->actions [ i ].name );
	}
}

bool plugins::plugin_list ( const base::json& args, base::json& result, base::writer& error ) {
	base::json& loaded = base::json_set ( result, "plugins" );
	base::json& failed = base::json_set ( result, "failed" );

	loaded.kind = base::json_kind::ARRAY;
	failed.kind = base::json_kind::ARRAY;

	for ( const plugin_record& each : plugins_now.loaded )
		plugin_describe ( each, base::json_add ( loaded ) );

	for ( const plugin_record& each : plugins_now.failed )
		plugin_describe ( each, base::json_add ( failed ) );

	return true;
}

bool plugins::plugin_load_action ( const base::json& args, base::json& result, base::writer& error ) {
	const char* path = base::json_text ( args, "path", "" );

	if ( !path [ 0 ] ) {
		error.add ( "give the path of a .slx plugin" );

		return false;
	}

	if ( !plugin_load ( path, error ) )
		return false;

	for ( const plugin_record& each : plugins_now.loaded ) {
		if ( each.path.is ( path ) ) {
			plugin_describe ( each, result );

			return true;
		}
	}

	return true;
}

bool plugins::plugin_enable ( const base::json& args, base::json& result, base::writer& error ) {
	const char* name = base::json_text ( args, "plugin", "" );
	int32_t at = plugin_find ( name );

	if ( at < 0 ) {
		error.add ( "no plugin named " ).add ( name ).add ( " is loaded" );

		return false;
	}

	plugin_record& record = plugins_now.loaded [ at ];

	record.enabled = base::json_flag ( args, "on", !record.enabled );

	if ( record.enabled ) {
		record.crashed = false;
		record.problem = base::text ( "" );
	}

	plugin_describe ( record, result );

	return true;
}

bool plugins::plugin_reload ( const base::json& args, base::json& result, base::writer& error ) {
	base::json_put ( result, "changed", static_cast < double > ( script_reload ( ) ) );

	return plugin_list ( args, result, error );
}

bool plugins::plugin_log ( const base::json& args, base::json& result, base::writer& error ) {
	base::json_put ( result, "log", plugins_now.log.size ( ) ? plugins_now.log.get ( ) : "" );
	base::json_put ( result, "crashes", static_cast < double > ( guard_now.crashes ) );

	if ( base::json_flag ( args, "clear", false ) )
		plugins_now.log.clear ( );

	return true;
}

bool plugins::plugin_panel_press ( const base::json& args, base::json& result, base::writer& error ) {
	const char* name = base::json_text ( args, "panel", "" );
	const char* item = base::json_text ( args, "item", "" );
	int32_t at = panel_find ( name );

	if ( at < 0 ) {
		error.add ( "no plugin panel named " ).add ( name );

		return false;
	}

	if ( !item [ 0 ] ) {
		error.add ( "give the label of the button or checkbox to press" );

		return false;
	}

	slate_ui ui;
	base::writer answer;

	ui.area = draw::rect { 0.0f, 0.0f, 320.0f, 4096.0f };
	ui.drawing = false;
	ui.pressed = item;

	if ( !panel_run ( at, ui, answer ) ) {
		error.add ( answer.size ( ) ? answer.get ( ) : "the panel failed" );

		return false;
	}

	if ( !ui.hit ) {
		error.add ( "the panel " ).add ( name ).add ( " has no item labeled " ).add ( item );

		return false;
	}

	base::json_put ( result, "panel", panels_now.entries [ at ].name );
	base::json_put ( result, "item", item );
	base::json_put ( result, "pressed", true );

	if ( answer.size ( ) > 0 ) {
		base::json made;

		if ( base::json_parse ( answer.get ( ), answer.size ( ), made ) )
			base::json_set ( result, "result" ) = made;
	}

	return true;
}

bool plugins::plugin_tool_use ( const base::json& args, base::json& result, base::writer& error ) {
	const char* name = base::json_text ( args, "tool", "" );
	int32_t at = tool_find ( name );

	if ( at < 0 ) {
		error.add ( "no plugin tool named " ).add ( name );

		return false;
	}

	comp::composition* in = actions::args_comp ( args, error );

	if ( !in )
		return false;

	slate_tool_event event;
	base::writer answer;
	float x = static_cast < float > ( base::json_number ( args, "x", 0.0 ) );
	float y = static_cast < float > ( base::json_number ( args, "y", 0.0 ) );
	float to_x = static_cast < float > ( base::json_number ( args, "to_x", x ) );
	float to_y = static_cast < float > ( base::json_number ( args, "to_y", y ) );
	bool fine = true;

	event.start_x = x;
	event.start_y = y;
	event.time = in->time;
	event.shift = base::json_flag ( args, "shift", false ) ? 1 : 0;
	event.width = in->width;
	event.height = in->height;

	for ( int32_t step = SLATE_TOOL_PRESS; fine && step <= SLATE_TOOL_RELEASE; step++ ) {
		event.step = step;
		event.x = step == SLATE_TOOL_PRESS ? x : to_x;
		event.y = step == SLATE_TOOL_PRESS ? y : to_y;
		fine = tool_step ( at, event, answer );
	}

	if ( !fine ) {
		error.add ( answer.size ( ) ? answer.get ( ) : "the tool failed" );

		return false;
	}

	base::json_put ( result, "tool", tools_now.entries [ at ].name );
	base::json_put ( result, "output", answer.size ( ) ? answer.get ( ) : "" );

	return true;
}

void plugins::plugin_actions_add ( ) {
	actions::action& tool = actions::registry_add ( "plugin_tool_use", "Use a plugin tool", "Plugin", "Uses a viewer tool a plugin added, the same as pressing in the viewer at x and y, dragging to to_x and to_y and letting go, as one undo step. Points are in composition pixels.", plugin_tool_use, false );

	actions::with_text ( tool, "tool", true, "The tool's name or title, as plugin_list reports it" );
	actions::with_text ( tool, "comp", false, "Composition name; the open one when left out" );
	actions::with_number ( tool, "x", true, "Where the press starts, in composition pixels from the left" );
	actions::with_number ( tool, "y", true, "Where the press starts, in composition pixels from the top" );
	actions::with_number ( tool, "to_x", false, "Where the drag ends; x when left out" );
	actions::with_number ( tool, "to_y", false, "Where the drag ends; y when left out" );
	actions::with_flag ( tool, "shift", false, "true holds Shift down" );

	actions::action& press = actions::registry_add ( "plugin_panel_press", "Press a plugin panel item", "Plugin", "Presses a button or flips a checkbox in a panel a plugin added, the same as clicking it in the Plugin panels view. Script panels run the action the button names and return its result.", plugin_panel_press, true );

	actions::with_text ( press, "panel", true, "The panel's name or title, as plugin_list reports it" );
	actions::with_text ( press, "item", true, "The label of the button or checkbox" );
	actions::registry_add ( "plugin_list", "List plugins", "Plugin", "Lists the plugins Slate has loaded with what each adds, whether it is on, how often it ran and its last problem, and the plugin files that could not be loaded and why.", plugin_list, false );
	actions::with_text ( actions::registry_add ( "plugin_load", "Load a plugin", "Plugin", "Loads a .slx plugin file, or a script plugin folder with a plugin.json, and adds what it brings. Plugins in the plugins folder next to Slate load by themselves at start.", plugin_load_action, false ), "path", true, "The .slx file or the script plugin's folder" );
	actions::registry_add ( "plugin_reload", "Reload script plugins", "Plugin", "Reads the plugin.json of every script plugin again when it changed, adding, updating or dropping its actions. Slate also does this by itself once a second while it runs; scripts themselves are read fresh on every run.", plugin_reload, false );

	actions::action& enable = actions::registry_add ( "plugin_enable", "Turn a plugin on or off", "Plugin", "Turns a plugin's effects and actions on or off. A plugin that crashed is turned off; turning it on again clears the problem.", plugin_enable, false );

	actions::with_text ( enable, "plugin", true, "The plugin's name, as plugin_list reports it" );
	actions::with_flag ( enable, "on", false, "true turns it on, false off; switches when left out" );
	actions::with_flag ( actions::registry_add ( "plugin_log", "Plugin messages", "Plugin", "Returns what plugins wrote to Slate's log and how many plugin crashes were caught.", plugin_log, false ), "clear", false, "true empties the log afterwards" );
}