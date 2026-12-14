#include "plugins/plugin_layers/plugin_layers.h"
#include "actions/registry/registry.h"
#include "comp/project/project.h"
#include "base/strings/strings.h"

plugins::layer_type_state plugins::layer_types_now;

bool plugins::layer_type_add ( int32_t plugin, const char* name, const char* title, const char* about, const char* effect, const base::json& settings, base::writer& problem ) {
	if ( !name || !name [ 0 ] || !effect || !effect [ 0 ] ) {
		problem.add ( "every layer type needs a name and an effect" );

		return false;
	}

	base::writer action_name;
	base::writer effect_action;

	action_name.add ( "layer_add_" ).add ( name );
	effect_action.add ( "fx_" ).add ( effect );

	const actions::action* drawn = actions::registry_find ( effect_action.get ( ) );

	if ( !drawn ) {
		problem.add ( "the layer type " ).add ( name ).add ( " names the effect " ).add ( effect ).add ( ", which does not exist" );

		return false;
	}

	layer_type_entry* found = nullptr;

	for ( layer_type_entry& each : layer_types_now.entries )
		if ( base::equal ( each.name, name ) )
			found = &each;

	if ( found && found->plugin != plugin ) {
		problem.add ( "another plugin already has a layer type named " ).add ( name );

		return false;
	}

	if ( !found && actions::registry_find ( action_name.get ( ) ) ) {
		problem.add ( "an action named " ).add ( action_name.get ( ) ).add ( " already exists" );

		return false;
	}

	if ( !found ) {
		found = &layer_types_now.entries.emplace ( );
		found->plugin = plugin;
		found->name = plugin_keep ( name );
		found->action = plugin_keep ( action_name.get ( ) );
	}

	found->title = plugin_keep ( title && title [ 0 ] ? title : name );
	found->effect = plugin_keep ( effect );
	found->settings = settings;
	found->missing = false;

	actions::action* made = nullptr;

	for ( actions::action& each : actions::registry_now )
		if ( base::equal ( each.name, found->action ) )
			made = &each;

	if ( !made ) {
		made = &actions::registry_add ( found->action, "", "Layer", "", layer_type_run, true );
		made->from_plugin = true;
	}

	base::writer shown;
	base::writer said;

	shown.add ( "New " ).add ( found->title );
	said.add ( about && about [ 0 ] ? about : "Adds a layer drawn by a plugin." ).add ( " A plugin layer: a full-frame layer drawn by the effect " ).add ( effect ).add ( ", whose settings keyframe like any other." );
	made->menu = "Layer";
	made->group = "New plugin layer";
	made->title = plugin_keep ( shown.get ( ) );
	made->about = plugin_keep ( said.get ( ) );
	made->arg_count = 0;
	actions::with_text ( *made, "comp", false, "Composition name; the open one when left out" );
	actions::with_text ( *made, "name", false, "Layer name; the layer type's title when left out" );

	for ( int32_t i = 0; i < drawn->arg_count && made->arg_count < actions::arg_room; i++ )
		if ( !base::equal ( drawn->args [ i ].name, "layer" ) && !base::equal ( drawn->args [ i ].name, "comp" ) )
			made->args [ made->arg_count++ ] = drawn->args [ i ];

	return true;
}

void plugins::layer_type_forget_script ( int32_t plugin ) {
	for ( layer_type_entry& each : layer_types_now.entries ) {
		if ( each.plugin != plugin )
			continue;

		each.missing = true;

		for ( actions::action& made : actions::registry_now )
			if ( base::equal ( made.name, each.action ) )
				made.menu = "Plugin";
	}
}

int32_t plugins::layer_type_count ( int32_t plugin ) {
	int32_t count = 0;

	for ( const layer_type_entry& each : layer_types_now.entries )
		if ( each.plugin == plugin && !each.missing )
			count++;

	return count;
}

bool plugins::layer_type_run ( const base::json& args, base::json& result, base::writer& error ) {
	const char* running = actions::registry_running ? actions::registry_running->name : "";
	const layer_type_entry* found = nullptr;

	for ( const layer_type_entry& each : layer_types_now.entries )
		if ( base::equal ( each.action, running ) )
			found = &each;

	if ( !found || found->missing ) {
		error.add ( "the layer type of " ).add ( running ).add ( " is no longer in its plugin" );

		return false;
	}

	if ( found->plugin < 0 || found->plugin >= plugins_now.loaded.count ( ) || !plugins_now.loaded [ found->plugin ].enabled ) {
		error.add ( "the plugin of " ).add ( running ).add ( " is turned off" );

		return false;
	}

	const char* name = base::json_text ( args, "name", found->title );
	const char* comp = base::json_text ( args, "comp", "" );
	base::writer effect_action;
	base::json layer_args;
	base::json effect_args;
	base::json layer_made;
	base::json effect_made;

	effect_action.add ( "fx_" ).add ( found->effect );
	layer_args.kind = base::json_kind::OBJECT;
	effect_args.kind = base::json_kind::OBJECT;

	if ( comp [ 0 ] ) {
		base::json_put ( layer_args, "comp", comp );
		base::json_put ( effect_args, "comp", comp );
	}

	base::json_put ( layer_args, "name", name );
	base::json_put ( layer_args, "color", "#000000" );
	base::json_put ( effect_args, "layer", name );

	for ( int32_t i = 0; found->settings.kind == base::json_kind::OBJECT && i < found->settings.keys.count ( ); i++ )
		base::json_set ( effect_args, found->settings.keys [ i ].get ( ) ) = found->settings.items [ i ];

	for ( int32_t i = 0; args.kind == base::json_kind::OBJECT && i < args.keys.count ( ); i++ )
		if ( !args.keys [ i ].is ( "name" ) && !args.keys [ i ].is ( "comp" ) )
			base::json_set ( effect_args, args.keys [ i ].get ( ) ) = args.items [ i ];

	const actions::action* kept = actions::registry_running;

	comp::history_now.holding++;

	bool fine = actions::registry_call ( "layer_add_solid", layer_args, layer_made, error ) && actions::registry_call ( effect_action.get ( ), effect_args, effect_made, error );

	comp::history_now.holding--;
	actions::registry_running = kept;

	if ( !fine )
		return false;

	result = layer_made;
	base::json_set ( result, "plugin_layer" ) = effect_made;

	return true;
}