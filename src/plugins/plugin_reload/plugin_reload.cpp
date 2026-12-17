#include "plugins/plugin_reload/plugin_reload.h"
#include "plugins/plugin_command/plugin_command.h"
#include "plugins/plugin_library/plugin_library.h"
#include "plugins/plugin_panels/plugin_panels.h"
#include "plugins/plugin_tools/plugin_tools.h"
#include "plugins/plugin_menus/plugin_menus.h"
#include "plugins/plugin_layers/plugin_layers.h"
#include "fx/catalog/catalog.h"
#include "host/files/files.h"
#include "host/places/places.h"
#include "base/strings/strings.h"

bool plugins::reload_table_parts ( const slate_plugin* table ) {
	if ( !table )
		return false;

	return table->effect_count > 0 || table->action_count > 0 || table->importer_count > 0 || table->panel_count > 0 || table->menu_item_count > 0 || table->tool_count > 0 || table->layer_type_count > 0 || table->exporter_count > 0 || table->movie_importer_count > 0;
}

bool plugins::reload_parts ( int32_t plugin ) {
	return reload_table_parts ( plugins_now.loaded [ plugin ].table );
}

void plugins::reload_release ( int32_t plugin ) {
	if ( !plugins_now.loaded [ plugin ].library )
		return;

	command_term ( plugin );

	plugin_record& record = plugins_now.loaded [ plugin ];

	library_close ( record.library, record.shadow.get ( ) );
	record.library = nullptr;
	record.descriptor = nullptr;
	record.shadow = base::text ( "" );
}

void plugins::reload_sleep ( int32_t plugin ) {
	if ( !plugins_now.loaded [ plugin ].library )
		return;

	reload_release ( plugin );
	plugins_now.loaded [ plugin ].table = nullptr;
	plugins_now.loaded [ plugin ].sleeping = true;
}

void plugins::reload_detach ( int32_t plugin ) {
	plugin_record& record = plugins_now.loaded [ plugin ];

	for ( fx::kind& each : fx::catalog_now )
		if ( each.plugin == plugin )
			each.plugin_part = -1;

	for ( panel_entry& each : panels_now.entries )
		if ( each.plugin == plugin && !each.script )
			each.missing = true;

	for ( tool_entry& each : tools_now.entries )
		if ( each.plugin == plugin && each.part >= 0 )
			each.missing = true;

	menu_forget_script ( plugin );
	layer_type_forget_script ( plugin );
	record.table = nullptr;
	record.effects = 0;
	record.actions = 0;
	record.importers = 0;
	record.panels = 0;
	record.menu_items = 0;
	record.tools = 0;
	record.layer_types = 0;
	record.exporters = 0;
	record.movie_importers = 0;
}

bool plugins::reload_begin ( int32_t plugin, plugin_opened& opened, base::writer& problem ) {
	int32_t answer = SLATE_PLUGIN_KEEP;

	plugin_adopt ( plugin, opened );

	if ( !command_init ( plugin, answer, problem ) || answer == SLATE_PLUGIN_SKIP ) {
		plugin_record& left = plugins_now.loaded [ plugin ];

		if ( problem.size ( ) == 0 )
			problem.add ( "the plugin declined: its init returned SLATE_PLUGIN_SKIP" );

		library_close ( left.library, left.shadow.get ( ) );
		left.library = nullptr;
		left.descriptor = nullptr;
		left.table = nullptr;
		left.shadow = base::text ( "" );
		left.sleeping = true;

		return false;
	}

	plugins_now.loaded [ plugin ].answer = answer;
	plugin_attach ( plugin );

	return true;
}

bool plugins::reload_wake ( int32_t plugin, base::writer& problem ) {
	if ( plugins_now.loaded [ plugin ].library )
		return true;

	base::text path = plugins_now.loaded [ plugin ].path;
	base::text action = plugins_now.loaded [ plugin ].action;
	plugin_opened opened;
	base::writer slug;
	base::writer wanted;

	if ( !plugin_open ( path.get ( ), opened, problem ) )
		return false;

	if ( !plugin_check ( opened, plugin, problem ) ) {
		plugin_shut ( opened );

		return false;
	}

	if ( opened.descriptor )
		command_slug ( opened.descriptor->name, slug );

	wanted.add ( command_prefix ).add ( slug.get ( ) );

	if ( !opened.descriptor || reload_table_parts ( opened.table ) || !action.is ( wanted.get ( ) ) ) {
		plugin_shut ( opened );
		problem.add ( "the file changed and now adds more than its command; run plugin_reload to load the new build" );

		return false;
	}

	return reload_begin ( plugin, opened, problem );
}

bool plugins::reload_changed ( int32_t plugin ) {
	const plugin_record& record = plugins_now.loaded [ plugin ];

	return !record.script && !record.path.empty ( ) && host::file_stamp ( record.path.get ( ) ) != record.built;
}

bool plugins::reload_one ( int32_t plugin, base::writer& problem ) {
	plugin_record& record = plugins_now.loaded [ plugin ];

	if ( record.script ) {
		problem.add ( "script plugins are read again by themselves when their plugin.json changes" );

		return false;
	}

	if ( record.flags & SLATE_PLUGIN_FIX ) {
		problem.add ( record.name.get ( ) ).add ( " is fixed in memory (SLATE_PLUGIN_FIX), so it stays loaded until Slate closes" );

		return false;
	}

	if ( !host::file_exists ( record.path.get ( ) ) ) {
		problem.add ( "the plugin file " ).add ( record.path.get ( ) ).add ( " is gone" );

		return false;
	}

	base::text path = record.path;
	plugin_opened opened;

	reload_release ( plugin );
	reload_detach ( plugin );
	plugins_now.loaded [ plugin ].sleeping = true;

	if ( !plugin_open ( path.get ( ), opened, problem ) || !plugin_check ( opened, plugin, problem ) ) {
		plugin_record& left = plugins_now.loaded [ plugin ];

		plugin_shut ( opened );
		left.enabled = false;
		left.problem = base::text ( problem.get ( ) );

		return false;
	}

	plugin_record& fresh = plugins_now.loaded [ plugin ];

	fresh.enabled = true;
	fresh.crashed = false;
	fresh.reloads++;

	if ( !reload_begin ( plugin, opened, problem ) ) {
		plugins_now.loaded [ plugin ].enabled = false;
		plugins_now.loaded [ plugin ].problem = base::text ( problem.get ( ) );

		return false;
	}

	if ( plugins_now.loaded [ plugin ].answer == SLATE_PLUGIN_OK && command_lazy ( plugin ) )
		reload_sleep ( plugin );

	return true;
}

int32_t plugins::reload_all ( bool every, base::json& reloaded, base::json& problems ) {
	int32_t count = 0;

	for ( int32_t i = 0; i < plugins_now.loaded.count ( ); i++ ) {
		const plugin_record& record = plugins_now.loaded [ i ];

		if ( record.script || record.path.empty ( ) || ( !every && !reload_changed ( i ) ) )
			continue;

		base::text name = record.name;
		base::writer problem;

		if ( reload_one ( i, problem ) ) {
			base::json_add ( reloaded ) = base::json ( );
			reloaded.items.back ( ).kind = base::json_kind::STRING;
			reloaded.items.back ( ).string = name;
			count++;
		} else {
			base::json_put ( problems, name.get ( ), problem.get ( ) );
		}
	}

	return count;
}

void plugins::reload_close_all ( ) {
	base::writer root;

	for ( int32_t i = 0; i < plugins_now.loaded.count ( ); i++ )
		if ( !plugins_now.loaded [ i ].script && plugins_now.loaded [ i ].library )
			reload_release ( i );

	library_root ( root );
	host::remove_folder ( root.get ( ) );
}