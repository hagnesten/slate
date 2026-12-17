#include "workbench/views/plugin_view/plugin_view.h"
#include "workbench/views/inspector/inspector.h"
#include "plugins/plugin_scripts/plugin_scripts.h"
#include "plugins/plugin_command/plugin_command.h"
#include "actions/registry/registry.h"
#include "studio/command/command.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/button/button.h"
#include "studio/widgets/label/label.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "host/file_pick/file_pick.h"
#include "host/window/window.h"
#include "draw/icons/icons.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

workbench::plugin_view_state workbench::plugin_view_now;

void workbench::plugin_view_load ( ) {
	base::list < base::text > chosen;

	if ( !host::pick_available ( ) || !host::pick_files ( host::window_now.handle, chosen ) )
		return;

	for ( const base::text& each : chosen ) {
		base::writer problem;
		bool fine = plugins::plugin_load ( each.get ( ), problem );

		plugin_view_now.message = base::text ( fine ? "" : problem.get ( ) );
		plugin_view_now.trouble = !fine;
	}
}

void workbench::plugin_view_reload ( ) {
	base::json none;
	base::json result;
	base::writer error;
	base::writer said;

	none.kind = base::json_kind::OBJECT;

	if ( !actions::registry_call ( "plugin_reload", none, result, error ) ) {
		plugin_view_now.message = base::text ( error.get ( ) );
		plugin_view_now.trouble = true;

		return;
	}

	const base::json* reloaded = base::json_find ( result, "reloaded" );
	const base::json* problems = base::json_find ( result, "problems" );
	int32_t count = reloaded ? reloaded->items.count ( ) : 0;
	int32_t wrong = problems ? problems->keys.count ( ) : 0;

	if ( count == 0 && wrong == 0 )
		said.add ( "No plugin changed on disk" );
	else
		said.add ( "Reloaded " ).number ( count ).add ( count == 1 ? " plugin" : " plugins" );

	if ( wrong > 0 )
		said.add ( ", " ).number ( wrong ).add ( " failed" );

	plugin_view_now.message = base::text ( said.get ( ) );
	plugin_view_now.trouble = wrong > 0;
}

void workbench::plugin_view_row ( draw::rect row, int32_t index, const plugins::plugin_record& record, int32_t kind ) {
	draw::surface& target = *studio::stage_now.target;
	bool failed = kind != plugin_row_loaded;
	bool skipped = kind == plugin_row_skipped;
	uint64_t id = studio::stage_id ( static_cast < int64_t > ( kind * 1000 + index ), studio::stage_id ( "plugin_rows" ) );
	bool chosen = !failed && plugin_view_now.chosen == index;
	float pad = studio::px ( 12.0f );
	float half = row.h * 0.5f;
	base::writer counts;
	studio::tone mark = skipped ? studio::tone::INK_FAINT : failed || record.crashed ? studio::tone::RECORD : record.enabled ? studio::tone::ACCENT : studio::tone::INK_FAINT;

	draw::fill ( target, row, studio::ink ( chosen ? studio::tone::RAISED : studio::tone::HOVER, chosen ? 1.0f : studio::stage_glow ( id, row ) * 0.6f ) );
	draw::icon_draw ( target, record.script ? draw::icon::SCRIPT : draw::icon::FX, row.x + pad, row.y + half * 0.5f - studio::px ( 8.0f ) + studio::px ( 4.0f ), studio::px ( 16.0f ), studio::ink ( mark ) );

	if ( skipped ) {
		counts.add ( "Skipped" );
	} else if ( failed ) {
		counts.add ( "Not loaded" );
	} else {
		bool any = false;

		if ( record.has_command ) {
			counts.add ( record.sleeping || !record.library ? "Command, asleep" : "Command" );
			any = true;
		}

		if ( record.effects > 0 ) {
			counts.number ( record.effects ).add ( record.effects == 1 ? " effect" : " effects" );
			any = true;
		}

		if ( record.actions > 0 ) {
			counts.add ( any ? ", " : "" ).number ( record.actions ).add ( record.actions == 1 ? " action" : " actions" );
			any = true;
		}

		if ( record.importers > 0 ) {
			counts.add ( any ? ", " : "" ).number ( record.importers ).add ( record.importers == 1 ? " importer" : " importers" );
			any = true;
		}

		if ( record.panels > 0 ) {
			counts.add ( any ? ", " : "" ).number ( record.panels ).add ( record.panels == 1 ? " panel" : " panels" );
			any = true;
		}

		if ( record.menu_items > 0 ) {
			counts.add ( any ? ", " : "" ).number ( record.menu_items ).add ( record.menu_items == 1 ? " menu item" : " menu items" );
			any = true;
		}

		if ( record.tools > 0 ) {
			counts.add ( any ? ", " : "" ).number ( record.tools ).add ( record.tools == 1 ? " tool" : " tools" );
			any = true;
		}

		if ( record.layer_types > 0 ) {
			counts.add ( any ? ", " : "" ).number ( record.layer_types ).add ( record.layer_types == 1 ? " layer type" : " layer types" );
			any = true;
		}

		if ( !any )
			counts.add ( "Adds nothing" );
	}

	float toggle_wide = failed ? 0.0f : studio::button_width ( record.enabled ? "On" : "Off" );
	draw::rect toggle { row.x + row.w - pad - toggle_wide, row.y + ( half - studio::px ( 24.0f ) ) * 0.5f + studio::px ( 4.0f ), toggle_wide, studio::px ( 24.0f ) };
	float text_x = row.x + pad + studio::px ( 28.0f );
	float text_w = toggle.x - text_x - pad;
	bool trouble = failed || record.crashed || ( !record.enabled && !record.problem.empty ( ) );
	const char* second = trouble ? record.problem.get ( ) : record.about.get ( );
	studio::tone said = trouble && !skipped ? studio::tone::RECORD : studio::tone::INK_SOFT;
	float name_wide = studio::label_width ( record.name.get ( ), draw::type_role::STRONG );
	float counts_wide = base::least ( studio::label_width ( counts.get ( ), draw::type_role::SMALL ), base::most ( text_w - name_wide - studio::px ( 12.0f ), text_w * 0.4f ) );

	studio::label ( draw::rect { text_x, row.y + studio::px ( 4.0f ), text_w - counts_wide - studio::px ( 12.0f ), half }, record.name.get ( ), draw::type_role::STRONG, studio::ink ( record.enabled || failed ? studio::tone::INK : studio::tone::INK_FAINT ) );
	studio::label ( draw::rect { text_x + text_w - counts_wide, row.y + studio::px ( 4.0f ), counts_wide, half }, counts.get ( ), draw::type_role::SMALL, studio::ink ( studio::tone::INK_FAINT ), studio::align::RIGHT );
	studio::label ( draw::rect { text_x, row.y + half - studio::px ( 2.0f ), text_w, half }, second, draw::type_role::BODY, studio::ink ( said ) );

	if ( !failed && studio::button ( studio::stage_id ( "toggle", id ), toggle, record.enabled ? "On" : "Off", record.enabled ? studio::button_kind::PRIMARY : studio::button_kind::PLAIN ) ) {
		plugins::plugin_record& changed = plugins::plugins_now.loaded [ index ];

		changed.enabled = !changed.enabled;

		if ( changed.enabled ) {
			changed.crashed = false;
			changed.problem = base::text ( "" );
		}
	} else if ( !failed && studio::stage_pressed ( id, draw::rect { row.x, row.y, toggle.x - row.x - studio::px ( 4.0f ), row.h } ) ) {
		plugin_view_now.chosen = index;
	}
}

void workbench::plugin_view_details ( draw::rect area, const plugins::plugin_record& record ) {
	float tall = studio::px ( 24.0f );
	float pad = studio::px ( 12.0f );
	base::writer calls;
	draw::rect head = studio::cut_top ( area, studio::px ( studio::row_default ) );

	inspector_caption ( head, "Details" );

	if ( record.has_command && record.enabled ) {
		float wide = studio::button_width ( "Run" );
		draw::rect press { head.x + head.w - pad - wide, head.y + ( head.h - studio::px ( 24.0f ) ) * 0.5f, wide, studio::px ( 24.0f ) };
		base::json none;

		none.kind = base::json_kind::OBJECT;

		if ( studio::button ( studio::stage_id ( "plugin_run_button" ), press, "Run", studio::button_kind::PLAIN ) )
			studio::command_run ( record.action.get ( ), none );
	}

	const char* names [ 6 ] = { "File", "Runs", "State", "Command", "Flags", "Help" };
	base::writer state;
	base::writer command;
	base::writer flags;
	const actions::action* action = record.has_command ? actions::registry_find ( record.action.get ( ) ) : nullptr;

	calls.number ( record.calls ).add ( record.calls == 1 ? " call" : " calls" );

	if ( record.has_command )
		calls.add ( ", " ).number ( record.runs ).add ( record.runs == 1 ? " run" : " runs" );

	state.add ( record.crashed ? "Turned off after a crash" : !record.enabled ? "Off" : record.script || record.library ? "On, loaded" : "On, asleep until its next run" );
	command.add ( record.command.get ( ) );

	if ( action && action->keys )
		command.add ( "  " ).add ( action->keys );

	plugins::command_flags ( record.flags, flags );

	const char* values [ 6 ] = { record.path.get ( ), calls.get ( ), state.get ( ), command.get ( ), flags.size ( ) ? flags.get ( ) : "None", record.help.get ( ) };
	int32_t shown = record.has_command ? ( record.help.empty ( ) ? 5 : 6 ) : 3;

	for ( int32_t i = 0; i < shown && area.h >= tall; i++ ) {
		draw::rect row = studio::cut_top ( area, tall );

		studio::label ( draw::rect { row.x + pad, row.y, studio::px ( 72.0f ), row.h }, names [ i ], draw::type_role::BODY, studio::ink ( studio::tone::INK_SOFT ) );
		studio::label ( draw::rect { row.x + pad + studio::px ( 80.0f ), row.y, row.w - pad * 2.0f - studio::px ( 80.0f ), row.h }, values [ i ], draw::type_role::BODY, studio::ink ( i == 2 && record.crashed ? studio::tone::RECORD : studio::tone::INK ) );
	}

	if ( record.script && area.h >= tall ) {
		int32_t index = plugins::plugin_find ( record.name.get ( ) );

		inspector_caption ( studio::cut_top ( area, studio::px ( studio::row_default ) ), "Adds" );

		for ( const plugins::script_action& each : plugins::scripts_now.actions ) {
			if ( each.plugin != index || each.missing || area.h < tall )
				continue;

			draw::rect row = studio::cut_top ( area, tall );

			studio::label ( draw::rect { row.x + pad, row.y, row.w * 0.45f, row.h }, each.title, draw::type_role::BODY, studio::ink ( studio::tone::INK ) );
			studio::label ( draw::rect { row.x, row.y, row.w - pad, row.h }, each.script.get ( ) ? each.script.get ( ) : "", draw::type_role::NUMBERS, studio::ink ( studio::tone::INK_FAINT ), studio::align::RIGHT );
		}

		return;
	}

	if ( !record.table || area.h < tall )
		return;

	inspector_caption ( studio::cut_top ( area, studio::px ( studio::row_default ) ), "Adds" );

	for ( int32_t i = 0; i < record.effects && area.h >= tall; i++ ) {
		draw::rect row = studio::cut_top ( area, tall );
		base::writer name;

		name.add ( "fx_" ).add ( record.table->effects [ i ].name );
		studio::label ( draw::rect { row.x + pad, row.y, row.w * 0.45f, row.h }, record.table->effects [ i ].title ? record.table->effects [ i ].title : name.get ( ), draw::type_role::BODY, studio::ink ( studio::tone::INK ) );
		studio::label ( draw::rect { row.x, row.y, row.w - pad, row.h }, name.get ( ), draw::type_role::NUMBERS, studio::ink ( studio::tone::INK_FAINT ), studio::align::RIGHT );
	}

	for ( int32_t i = 0; i < record.actions && area.h >= tall; i++ ) {
		draw::rect row = studio::cut_top ( area, tall );

		studio::label ( draw::rect { row.x + pad, row.y, row.w * 0.45f, row.h }, record.table->actions [ i ].title ? record.table->actions [ i ].title : record.table->actions [ i ].name, draw::type_role::BODY, studio::ink ( studio::tone::INK ) );
		studio::label ( draw::rect { row.x, row.y, row.w - pad, row.h }, record.table->actions [ i ].name, draw::type_role::NUMBERS, studio::ink ( studio::tone::INK_FAINT ), studio::align::RIGHT );
	}

	for ( int32_t i = 0; i < record.importers && area.h >= tall; i++ ) {
		draw::rect row = studio::cut_top ( area, tall );

		studio::label ( draw::rect { row.x + pad, row.y, row.w * 0.45f, row.h }, record.table->importers [ i ].name, draw::type_role::BODY, studio::ink ( studio::tone::INK ) );
		studio::label ( draw::rect { row.x, row.y, row.w - pad, row.h }, record.table->importers [ i ].endings ? record.table->importers [ i ].endings : "", draw::type_role::NUMBERS, studio::ink ( studio::tone::INK_FAINT ), studio::align::RIGHT );
	}
}

void workbench::plugin_view ( draw::rect area ) {
	base::writer note;
	int32_t loaded = plugins::plugins_now.loaded.count ( );
	int32_t failed = plugins::plugins_now.failed.count ( );
	int32_t skipped = plugins::plugins_now.skipped.count ( );

	note.number ( loaded ).add ( " loaded" );

	if ( failed > 0 )
		note.add ( ", " ).number ( failed ).add ( " failed" );

	if ( skipped > 0 )
		note.add ( ", " ).number ( skipped ).add ( " skipped" );

	draw::rect body = studio::pane ( area, "Plugins", note.get ( ), draw::icon::FX );
	float tall = studio::px ( studio::row_default );
	float gap = studio::px ( studio::gap );
	draw::rect bar = studio::cut_top ( body, tall + gap * 2.0f );
	float load_wide = studio::button_width ( "Load plugin", draw::icon::PLUS );
	float reload_wide = studio::button_width ( "Reload" );
	float words_x = bar.x + gap * 3.0f + load_wide + reload_wide;

	if ( studio::button ( studio::stage_id ( "plugin_load_button" ), draw::rect { bar.x + gap, bar.y + gap, load_wide, tall }, "Load plugin", studio::button_kind::PLAIN, draw::icon::PLUS ) )
		plugin_view_load ( );

	if ( studio::button ( studio::stage_id ( "plugin_reload_button" ), draw::rect { bar.x + gap * 2.0f + load_wide, bar.y + gap, reload_wide, tall }, "Reload", studio::button_kind::PLAIN ) )
		plugin_view_reload ( );

	if ( !plugin_view_now.message.empty ( ) )
		studio::label ( draw::rect { words_x, bar.y + gap, bar.x + bar.w - gap - words_x, tall }, plugin_view_now.message.get ( ), draw::type_role::BODY, studio::ink ( plugin_view_now.trouble ? studio::tone::RECORD : studio::tone::INK_SOFT ) );

	studio::divider_across ( body.x, body.y, body.w );

	if ( loaded == 0 && failed == 0 && skipped == 0 ) {
		studio::pane_hint ( body, "No plugins", "Put .slx, .dll or .so plugins in the plugins folder next to Slate or a project, or press Load plugin" );

		return;
	}

	if ( plugin_view_now.chosen >= loaded )
		plugin_view_now.chosen = loaded - 1;

	if ( plugin_view_now.chosen < 0 && loaded > 0 )
		plugin_view_now.chosen = 0;

	float row_tall = studio::px ( 48.0f );
	float details_tall = plugin_view_now.chosen >= 0 ? base::least ( base::round ( body.h * 0.4f ), studio::px ( 240.0f ) ) : 0.0f;
	draw::rect details = studio::cut_bottom ( body, details_tall );
	float whole = row_tall * static_cast < float > ( loaded + failed + skipped ) + ( failed > 0 ? tall : 0.0f ) + ( skipped > 0 ? tall : 0.0f );
	draw::surface& target = *studio::stage_now.target;
	draw::rect kept = target.clip;

	if ( studio::stage_over ( body ) && studio::stage_now.mouse.wheel != 0.0f )
		plugin_view_now.scroll -= studio::stage_now.mouse.wheel * row_tall;

	plugin_view_now.scroll = base::round ( base::clamp ( plugin_view_now.scroll, 0.0f, base::most ( whole - body.h, 0.0f ) ) );
	target.clip = draw::overlap ( kept, body );

	draw::rect list { body.x, body.y - plugin_view_now.scroll, body.w, whole };

	for ( int32_t i = 0; i < loaded; i++ )
		plugin_view_row ( studio::cut_top ( list, row_tall ), i, plugins::plugins_now.loaded [ i ], plugin_row_loaded );

	if ( failed > 0 ) {
		inspector_caption ( studio::cut_top ( list, tall ), "Could not load" );

		for ( int32_t i = 0; i < failed; i++ )
			plugin_view_row ( studio::cut_top ( list, row_tall ), i, plugins::plugins_now.failed [ i ], plugin_row_failed );
	}

	if ( skipped > 0 ) {
		inspector_caption ( studio::cut_top ( list, tall ), "Not Slate plugins" );

		for ( int32_t i = 0; i < skipped; i++ )
			plugin_view_row ( studio::cut_top ( list, row_tall ), i, plugins::plugins_now.skipped [ i ], plugin_row_skipped );
	}

	target.clip = kept;

	if ( details_tall > 0.0f && plugin_view_now.chosen >= 0 ) {
		studio::divider_across ( details.x, details.y, details.w );
		plugin_view_details ( details, plugins::plugins_now.loaded [ plugin_view_now.chosen ] );
	}
}