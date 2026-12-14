#include "plugins/plugin_scripts/plugin_scripts.h"
#include "plugins/plugin_panels/plugin_panels.h"
#include "plugins/plugin_menus/plugin_menus.h"
#include "plugins/plugin_tools/plugin_tools.h"
#include "plugins/plugin_layers/plugin_layers.h"
#include "actions/registry/registry.h"
#include "script/runner/runner.h"
#include "comp/project/project.h"
#include "host/files/files.h"
#include "host/clock/clock.h"
#include "base/strings/strings.h"

plugins::script_state plugins::scripts_now;

bool plugins::script_folder ( const char* path ) {
	base::writer manifest;

	manifest.add ( path ).add ( "/plugin.json" );

	return host::file_exists ( manifest.get ( ) );
}

bool plugins::script_manifest_read ( const char* folder, base::json& out, base::writer& problem ) {
	base::writer path;
	base::list < uint8_t > bytes;

	path.add ( folder ).add ( "/plugin.json" );

	if ( !host::read_file ( path.get ( ), bytes ) ) {
		problem.add ( "cannot read " ).add ( path.get ( ) );

		return false;
	}

	if ( !base::json_parse ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), out ) || out.kind != base::json_kind::OBJECT ) {
		problem.add ( "plugin.json is not a JSON object" );

		return false;
	}

	if ( !base::json_text ( out, "name", "" ) [ 0 ] ) {
		problem.add ( "plugin.json has no name" );

		return false;
	}

	return true;
}

bool plugins::script_action_apply ( int32_t plugin, const base::json& entry, base::writer& problem ) {
	const char* name = base::json_text ( entry, "name", "" );
	const char* file = base::json_text ( entry, "script", "" );
	script::language which = script::language::SSC;

	if ( !name [ 0 ] || !file [ 0 ] ) {
		problem.add ( "every action needs a name and a script" );

		return false;
	}

	if ( !script::language_of_file ( file, which ) ) {
		problem.add ( "the script for " ).add ( name ).add ( " must end in .ssc, .py, .js or .jsx" );

		return false;
	}

	script_action* found = nullptr;

	for ( script_action& each : scripts_now.actions )
		if ( base::equal ( each.name, name ) )
			found = &each;

	if ( found && found->plugin != plugin ) {
		problem.add ( "another plugin already has an action named " ).add ( name );

		return false;
	}

	if ( !found && actions::registry_find ( name ) ) {
		problem.add ( "an action named " ).add ( name ).add ( " already exists" );

		return false;
	}

	if ( !found ) {
		found = &scripts_now.actions.emplace ( );
		found->plugin = plugin;
		found->name = plugin_keep ( name );
	}

	found->title = plugin_keep ( base::json_text ( entry, "title", name ) );
	found->about = plugin_keep ( base::json_text ( entry, "about", "" ) );
	found->script = base::text ( file );
	found->changes = base::json_flag ( entry, "changes", true );
	found->missing = false;

	actions::action* made = nullptr;

	for ( actions::action& each : actions::registry_now )
		if ( base::equal ( each.name, found->name ) )
			made = &each;

	if ( !made ) {
		made = &actions::registry_add ( found->name, found->title, "Plugin", found->about, script_action_run, found->changes );
		made->from_plugin = true;
	}

	made->title = found->title;
	made->about = found->about;
	made->changes = found->changes;
	made->arg_count = 0;

	const base::json* given = base::json_find ( entry, "arguments" );

	for ( int32_t i = 0; given && given->kind == base::json_kind::ARRAY && i < given->items.count ( ); i++ ) {
		const base::json& one = given->items [ i ];
		const char* argument = base::json_text ( one, "name", "" );

		if ( argument [ 0 ] )
			actions::with_text ( *made, plugin_keep ( argument ), base::json_flag ( one, "required", false ), plugin_keep ( base::json_text ( one, "about", "" ) ) );
	}

	return true;
}

void plugins::script_panels_apply ( int32_t plugin, const base::json& manifest ) {
	const base::json* entries = base::json_find ( manifest, "panels" );

	panel_forget_script ( plugin );

	for ( int32_t i = 0; entries && entries->kind == base::json_kind::ARRAY && i < entries->items.count ( ) && i < 16; i++ )
		panel_add_script ( plugin, entries->items [ i ] );

	plugins_now.loaded [ plugin ].panels = panel_count ( plugin );

	const base::json* items = base::json_find ( manifest, "menus" );

	menu_forget_script ( plugin );

	for ( int32_t i = 0; items && items->kind == base::json_kind::ARRAY && i < items->items.count ( ) && i < 32; i++ ) {
		const base::json& one = items->items [ i ];
		const base::json* given = base::json_find ( one, "arguments" );
		base::json arguments;
		base::writer wrong;

		if ( given )
			arguments = *given;

		if ( !menu_add ( plugin, base::json_text ( one, "name", "" ), base::json_text ( one, "menu", "" ), base::json_text ( one, "group", "" ), base::json_text ( one, "title", "" ), base::json_text ( one, "action", "" ), arguments, wrong ) )
			plugins_now.loaded [ plugin ].problem = base::text ( wrong.get ( ) );
	}

	plugins_now.loaded [ plugin ].menu_items = menu_count ( plugin );

	const base::json* tools = base::json_find ( manifest, "tools" );

	tool_forget_script ( plugin );

	for ( int32_t i = 0; tools && tools->kind == base::json_kind::ARRAY && i < tools->items.count ( ) && i < 16; i++ )
		tool_add_script ( plugin, tools->items [ i ] );

	plugins_now.loaded [ plugin ].tools = tool_count ( plugin );

	const base::json* types = base::json_find ( manifest, "layer_types" );

	layer_type_forget_script ( plugin );

	for ( int32_t i = 0; types && types->kind == base::json_kind::ARRAY && i < types->items.count ( ) && i < 16; i++ ) {
		const base::json& one = types->items [ i ];
		const base::json* given = base::json_find ( one, "settings" );
		base::json settings;
		base::writer wrong;

		if ( given )
			settings = *given;

		if ( !layer_type_add ( plugin, base::json_text ( one, "name", "" ), base::json_text ( one, "title", "" ), base::json_text ( one, "about", "" ), base::json_text ( one, "effect", "" ), settings, wrong ) )
			plugins_now.loaded [ plugin ].problem = base::text ( wrong.get ( ) );
	}

	plugins_now.loaded [ plugin ].layer_types = layer_type_count ( plugin );
}

bool plugins::script_plugin_load ( const char* folder, base::writer& problem ) {
	base::json manifest;

	plugin_host_fill ( );
	actions::registry_fill ( );

	for ( const plugin_record& each : plugins_now.loaded )
		if ( each.path.is ( folder ) )
			return true;

	if ( !script_manifest_read ( folder, manifest, problem ) )
		return false;

	if ( plugin_find ( base::json_text ( manifest, "name", "" ) ) >= 0 ) {
		problem.add ( "a plugin named " ).add ( base::json_text ( manifest, "name", "" ) ).add ( " is already loaded" );

		return false;
	}

	plugin_record& made = plugins_now.loaded.emplace ( );
	int32_t index = plugins_now.loaded.count ( ) - 1;
	base::writer manifest_path;

	manifest_path.add ( folder ).add ( "/plugin.json" );
	made.path = base::text ( folder );
	made.name = base::text ( base::json_text ( manifest, "name", "" ) );
	made.about = base::text ( base::json_text ( manifest, "about", "" ) );
	made.script = true;
	made.stamp = host::file_stamp ( manifest_path.get ( ) );

	const base::json* entries = base::json_find ( manifest, "actions" );

	for ( int32_t i = 0; entries && entries->kind == base::json_kind::ARRAY && i < entries->items.count ( ); i++ ) {
		base::writer wrong;

		if ( script_action_apply ( index, entries->items [ i ], wrong ) ) {
			plugins_now.loaded [ index ].actions++;
		} else {
			plugins_now.loaded [ index ].problem = base::text ( wrong.get ( ) );
			problem.add ( wrong.get ( ) );
		}
	}

	script_panels_apply ( index, manifest );

	return true;
}

bool plugins::script_action_run ( const base::json& args, base::json& result, base::writer& error ) {
	const char* name = actions::registry_running ? actions::registry_running->name : "";
	script_action* found = nullptr;

	for ( script_action& each : scripts_now.actions )
		if ( base::equal ( each.name, name ) )
			found = &each;

	if ( !found || found->plugin < 0 || found->plugin >= plugins_now.loaded.count ( ) ) {
		error.add ( "no script plugin has that action" );

		return false;
	}

	plugin_record& record = plugins_now.loaded [ found->plugin ];

	if ( !record.enabled ) {
		error.add ( "the plugin " ).add ( record.name.get ( ) ).add ( " is turned off" );

		return false;
	}

	if ( found->missing ) {
		error.add ( "the action " ).add ( found->name ).add ( " is no longer in plugin.json" );

		return false;
	}

	base::writer path;
	base::list < uint8_t > bytes;
	script::language which = script::language::SSC;

	path.add ( record.path.get ( ) ).letter ( '/' ).add ( found->script.get ( ) );

	if ( !script::language_of_file ( path.get ( ), which ) || !host::read_file ( path.get ( ), bytes ) ) {
		error.add ( "cannot read " ).add ( path.get ( ) );

		return false;
	}

	bytes.push ( 0 );
	record.calls++;

	script::run_report report;
	bool changes = found->changes;

	if ( changes )
		comp::history_now.holding++;

	bool ran = script::run_source ( which, reinterpret_cast < const char* > ( bytes.data ( ) ), path.get ( ), 0, report, &args );

	if ( changes )
		comp::history_now.holding--;

	base::json_put ( result, "output", report.output.size ( ) ? report.output.get ( ) : "" );
	base::json_put ( result, "last", report.last.size ( ) ? report.last.get ( ) : "" );
	base::json_put ( result, "steps", static_cast < double > ( report.steps ) );

	if ( !ran ) {
		error.add ( report.output.size ( ) ? report.output.get ( ) : "" ).add ( report.error.size ( ) ? report.error.get ( ) : "the script failed" );

		return false;
	}

	return true;
}

int32_t plugins::script_reload ( ) {
	int32_t changed = 0;

	for ( int32_t p = 0; p < plugins_now.loaded.count ( ); p++ ) {
		if ( !plugins_now.loaded [ p ].script )
			continue;

		base::writer manifest_path;

		manifest_path.add ( plugins_now.loaded [ p ].path.get ( ) ).add ( "/plugin.json" );

		int64_t stamp = host::file_stamp ( manifest_path.get ( ) );

		if ( stamp == plugins_now.loaded [ p ].stamp )
			continue;

		base::json manifest;
		base::writer problem;

		plugins_now.loaded [ p ].stamp = stamp;
		changed++;

		if ( !script_manifest_read ( plugins_now.loaded [ p ].path.get ( ), manifest, problem ) ) {
			plugins_now.loaded [ p ].problem = base::text ( problem.get ( ) );

			continue;
		}

		plugins_now.loaded [ p ].about = base::text ( base::json_text ( manifest, "about", "" ) );
		plugins_now.loaded [ p ].problem = base::text ( "" );

		for ( script_action& each : scripts_now.actions )
			if ( each.plugin == p )
				each.missing = true;

		int32_t count = 0;
		const base::json* entries = base::json_find ( manifest, "actions" );

		for ( int32_t i = 0; entries && entries->kind == base::json_kind::ARRAY && i < entries->items.count ( ); i++ ) {
			base::writer wrong;

			if ( script_action_apply ( p, entries->items [ i ], wrong ) )
				count++;
			else
				plugins_now.loaded [ p ].problem = base::text ( wrong.get ( ) );
		}

		plugins_now.loaded [ p ].actions = count;
		script_panels_apply ( p, manifest );
	}

	scripts_now.reloads += changed;

	return changed;
}

void plugins::script_tick ( ) {
	double now = host::seconds_now ( );

	if ( now - scripts_now.checked < 1.0 )
		return;

	scripts_now.checked = now;
	script_reload ( );
}