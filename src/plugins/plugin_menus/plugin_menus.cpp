#include "plugins/plugin_menus/plugin_menus.h"
#include "studio/menus/menus.h"
#include "comp/project/project.h"
#include "base/strings/strings.h"

plugins::menu_item_state plugins::menu_items_now;

const char* plugins::menu_place ( const char* menu ) {
	for ( int32_t i = 0; menu && i < studio::menu_room; i++ )
		if ( base::equal_loose ( menu, studio::menu_order [ i ] ) )
			return studio::menu_order [ i ];

	return nullptr;
}

actions::action* plugins::menu_action ( const char* name ) {
	for ( actions::action& each : actions::registry_now )
		if ( base::equal ( each.name, name ) )
			return &each;

	return nullptr;
}

bool plugins::menu_add ( int32_t plugin, const char* name, const char* menu, const char* group, const char* title, const char* action, const base::json& arguments, base::writer& problem ) {
	const char* place = menu_place ( menu );

	if ( !name || !name [ 0 ] || !action || !action [ 0 ] ) {
		problem.add ( "every menu item needs a name and an action" );

		return false;
	}

	if ( !place ) {
		problem.add ( "the menu item " ).add ( name ).add ( " names no menu; use File, Edit, Composition, Layer, Effect, Animation, View, Window or Help" );

		return false;
	}

	menu_entry* found = nullptr;

	for ( menu_entry& each : menu_items_now.entries )
		if ( base::equal ( each.name, name ) )
			found = &each;

	if ( found && found->plugin != plugin ) {
		problem.add ( "another plugin already has a menu item named " ).add ( name );

		return false;
	}

	if ( !found && menu_action ( name ) ) {
		problem.add ( "an action named " ).add ( name ).add ( " already exists" );

		return false;
	}

	if ( !found ) {
		found = &menu_items_now.entries.emplace ( );
		found->plugin = plugin;
		found->name = plugin_keep ( name );
	}

	found->menu = place;
	found->action = plugin_keep ( action );
	found->arguments = arguments;
	found->missing = false;

	if ( found->arguments.kind != base::json_kind::OBJECT ) {
		found->arguments = base::json ( );
		found->arguments.kind = base::json_kind::OBJECT;
	}

	actions::action* made = menu_action ( found->name );

	if ( !made ) {
		made = &actions::registry_add ( found->name, "", place, "", menu_run, true );
		made->from_plugin = true;
	}

	const actions::action* target = menu_action ( found->action );
	base::writer about;

	made->changes = !target || target->changes;

	about.add ( "Menu item from a plugin; runs " ).add ( found->action ).add ( "." );
	made->menu = place;
	made->title = plugin_keep ( title && title [ 0 ] ? title : name );
	made->group = group && group [ 0 ] ? plugin_keep ( group ) : nullptr;
	made->about = plugin_keep ( about.get ( ) );

	return true;
}

bool plugins::menu_add_native ( int32_t plugin, int32_t part, base::writer& problem ) {
	const slate_menu_item& one = plugins_now.loaded [ plugin ].table->menu_items [ part ];
	base::json arguments;
	const char* text = one.arguments && one.arguments [ 0 ] ? one.arguments : "{}";

	if ( !base::json_parse ( text, base::length ( text ), arguments ) || arguments.kind != base::json_kind::OBJECT ) {
		problem.add ( "the arguments of menu item " ).add ( one.name ? one.name : "" ).add ( " are not a JSON object" );

		return false;
	}

	return menu_add ( plugin, one.name, one.menu, one.group, one.title, one.action, arguments, problem );
}

void plugins::menu_forget_script ( int32_t plugin ) {
	for ( menu_entry& each : menu_items_now.entries ) {
		if ( each.plugin != plugin )
			continue;

		actions::action* made = menu_action ( each.name );

		each.missing = true;

		if ( made )
			made->menu = "Plugin";
	}
}

int32_t plugins::menu_count ( int32_t plugin ) {
	int32_t count = 0;

	for ( const menu_entry& each : menu_items_now.entries )
		if ( each.plugin == plugin && !each.missing )
			count++;

	return count;
}

bool plugins::menu_run ( const base::json& args, base::json& result, base::writer& error ) {
	const char* name = actions::registry_running ? actions::registry_running->name : "";
	const menu_entry* found = nullptr;

	for ( const menu_entry& each : menu_items_now.entries )
		if ( base::equal ( each.name, name ) )
			found = &each;

	if ( !found || found->missing ) {
		error.add ( "the menu item " ).add ( name ).add ( " is no longer in its plugin" );

		return false;
	}

	if ( found->plugin < 0 || found->plugin >= plugins_now.loaded.count ( ) || !plugins_now.loaded [ found->plugin ].enabled ) {
		error.add ( "the plugin of the menu item " ).add ( name ).add ( " is turned off" );

		return false;
	}

	base::json given = found->arguments;

	for ( int32_t i = 0; args.kind == base::json_kind::OBJECT && i < args.keys.count ( ); i++ )
		base::json_set ( given, args.keys [ i ].get ( ) ) = args.items [ i ];

	const actions::action* kept = actions::registry_running;
	bool changes = kept && kept->changes;

	if ( changes )
		comp::history_now.holding++;

	bool fine = actions::registry_call ( found->action, given, result, error );

	if ( changes )
		comp::history_now.holding--;

	actions::registry_running = kept;

	return fine;
}