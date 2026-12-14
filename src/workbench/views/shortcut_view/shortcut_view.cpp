#include "workbench/views/shortcut_view/shortcut_view.h"
#include "workbench/views/inspector/inspector.h"
#include "studio/keymap/keymap.h"
#include "studio/command/command.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/button/button.h"
#include "studio/widgets/label/label.h"
#include "studio/widgets/scroller/scroller.h"
#include "studio/audit/audit.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "actions/registry/registry.h"
#include "draw/icons/icons.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/json/json.h"
#include "base/math/math.h"

workbench::shortcut_view_state workbench::shortcut_view_now;

void workbench::shortcut_view_apply ( const char* action, const char* keys, bool replace ) {
	base::json args;
	base::json result;
	base::writer error;

	args.kind = base::json_kind::OBJECT;
	base::json_put ( args, "action", action );
	base::json_put ( args, "keys", keys ? keys : "" );
	base::json_put ( args, "replace", replace );

	if ( actions::registry_call ( "shortcut_set", args, result, error ) ) {
		base::writer said;

		said.add ( keys && keys [ 0 ] ? keys : "No shortcut" ).add ( keys && keys [ 0 ] ? " now runs this" : " for this action now" );
		shortcut_view_now.message = base::text ( said.get ( ) );
		shortcut_view_now.failed = false;
		shortcut_view_now.pending = base::text ( "" );

		return;
	}

	shortcut_view_now.message = base::text ( error.get ( ) );
	shortcut_view_now.failed = true;
	shortcut_view_now.pending = base::text ( keys ? keys : "" );
}

bool workbench::shortcut_view_capture ( ) {
	for ( host::window_key& each : studio::stage_now.keys ) {
		if ( each.used )
			continue;

		each.used = true;

		if ( each.code == host::key::ESCAPE ) {
			shortcut_view_now.capturing = false;
			shortcut_view_now.message = base::text ( "Kept the old shortcut" );
			shortcut_view_now.failed = false;

			return true;
		}

		studio::shortcut keys;
		base::writer name;

		keys.code = each.code != host::key::NONE ? each.code : each.letter >= 'a' && each.letter <= 'z' ? static_cast < host::key > ( each.letter - 32 ) : static_cast < host::key > ( each.letter );
		keys.ctrl = each.ctrl;
		keys.shift = each.shift;
		studio::keymap_name ( keys, name );

		if ( !name.size ( ) || name.get ( ) [ name.size ( ) - 1 ] == '+' ) {
			shortcut_view_now.message = base::text ( "That key cannot be a shortcut; press a letter, a digit, F1 to F12 or a named key" );
			shortcut_view_now.failed = true;

			return true;
		}

		shortcut_view_now.capturing = false;
		shortcut_view_apply ( shortcut_view_now.chosen.get ( ), name.get ( ), false );

		return true;
	}

	return false;
}

void workbench::shortcut_view ( draw::rect area ) {
	draw::surface& target = *studio::stage_now.target;
	const char* search = studio::field_get ( shortcut_view_now.search );
	int32_t changed = 0;

	actions::registry_fill ( );
	studio::keymap_capture_defaults ( );

	for ( const actions::action& each : actions::registry_now ) {
		const char* start = studio::keymap_default ( each.name );

		changed += ( !start && !each.keys ) || ( start && each.keys && base::equal ( start, each.keys ) ) ? 0 : 1;
	}

	base::writer note;

	note.number ( changed ).add ( " changed" );

	draw::rect body = studio::pane ( area, "Shortcuts", note.get ( ), draw::icon::INSPECTOR );
	float tall = studio::px ( 28.0f );
	float gap = studio::px ( studio::gap );
	float pad = studio::px ( 12.0f );
	uint64_t id = studio::stage_id ( "shortcuts" );
	draw::rect bar = studio::cut_top ( body, tall + gap * 2.0f );
	const char* only_label = "Changed only";
	float only_wide = studio::button_width ( only_label );
	draw::rect only { bar.x + bar.w - gap - only_wide, bar.y + gap, only_wide, tall };
	draw::rect field_box { bar.x + gap, bar.y + gap, only.x - bar.x - gap * 2.0f, tall };

	studio::shortcuts_paused = shortcut_view_now.capturing;
	studio::stage_mark ( studio::stage_id ( "search", id ), field_box );
	studio::stage_mark ( studio::stage_id ( "only", id ), only );
	studio::field ( studio::stage_id ( "search", id ), field_box, shortcut_view_now.search, "Search actions", draw::icon::SEARCH );

	if ( studio::button ( studio::stage_id ( "only", id ), only, only_label, shortcut_view_now.changed_only ? studio::button_kind::PRIMARY : studio::button_kind::PLAIN ) )
		shortcut_view_now.changed_only = !shortcut_view_now.changed_only;

	studio::divider_across ( body.x, body.y, body.w );

	actions::action* chosen = nullptr;

	for ( actions::action& each : actions::registry_now )
		if ( shortcut_view_now.chosen.is ( each.name ) )
			chosen = &each;

	if ( chosen ) {
		draw::rect head = studio::cut_top ( body, tall );
		const char* start = studio::keymap_default ( chosen->name );
		base::writer facts;

		studio::label ( draw::rect { head.x + pad, head.y, head.w - pad * 2.0f, head.h }, chosen->title ? chosen->title : chosen->name, draw::type_role::STRONG, studio::ink ( studio::tone::INK ) );
		studio::label ( draw::rect { head.x + pad, head.y, head.w - pad * 2.0f, head.h }, chosen->name, draw::type_role::NUMBERS, studio::ink ( studio::tone::INK_FAINT ), studio::align::RIGHT );
		facts.add ( "Now " ).add ( chosen->keys ? chosen->keys : "none" ).add ( ", default " ).add ( start ? start : "none" );
		studio::label ( draw::rect { body.x + pad, studio::cut_top ( body, tall ).y, body.w - pad * 2.0f, tall }, facts.get ( ), draw::type_role::BODY, studio::ink ( studio::tone::INK_SOFT ) );

		draw::rect row = studio::cut_top ( body, tall + studio::px ( 4.0f ) );
		const char* labels [ 4 ] = { shortcut_view_now.capturing ? "Press keys now" : "Press new keys", "Clear", "Reset", "Move it here" };
		bool shown [ 4 ] = { true, chosen->keys != nullptr, true, !shortcut_view_now.pending.empty ( ) && shortcut_view_now.failed };
		float x = row.x + pad;

		for ( int32_t i = 0; i < 4; i++ ) {
			if ( !shown [ i ] )
				continue;

			float wide = studio::button_width ( labels [ i ] );
			draw::rect box { x, row.y + studio::px ( 2.0f ), wide, tall - studio::px ( 4.0f ) };
			uint64_t button_id = studio::stage_id ( static_cast < int64_t > ( i ), studio::stage_id ( "do", id ) );

			x += wide + studio::px ( 6.0f );
			studio::stage_mark ( button_id, box );

			if ( !studio::button ( button_id, box, labels [ i ], i == 0 && shortcut_view_now.capturing ? studio::button_kind::PRIMARY : studio::button_kind::PLAIN ) )
				continue;

			if ( i == 0 ) {
				shortcut_view_now.capturing = !shortcut_view_now.capturing;
				shortcut_view_now.message = base::text ( shortcut_view_now.capturing ? "Press the keys for this action, or Esc to keep the old ones" : "" );
				shortcut_view_now.failed = false;
			} else if ( i == 1 ) {
				shortcut_view_apply ( chosen->name, "", false );
			} else if ( i == 2 ) {
				base::json args;
				base::json result;
				base::writer error;

				args.kind = base::json_kind::OBJECT;
				base::json_put ( args, "action", chosen->name );
				actions::registry_call ( "shortcut_reset", args, result, error );
				shortcut_view_now.message = base::text ( "Back to the default" );
				shortcut_view_now.failed = false;
			} else {
				base::text keys = shortcut_view_now.pending;

				shortcut_view_apply ( chosen->name, keys.get ( ), true );
			}

			return;
		}

		if ( shortcut_view_now.capturing && shortcut_view_capture ( ) )
			return;

		if ( !shortcut_view_now.message.empty ( ) )
			studio::label ( draw::rect { body.x + pad, studio::cut_top ( body, tall ).y, body.w - pad * 2.0f, tall }, shortcut_view_now.message.get ( ), draw::type_role::BODY, studio::ink ( shortcut_view_now.failed ? studio::tone::RECORD : studio::tone::INK_SOFT ) );

		studio::cut_top ( body, studio::px ( 4.0f ) );
		studio::divider_across ( body.x, body.y, body.w );
	}

	base::list < actions::action* > rows;

	for ( actions::action& each : actions::registry_now ) {
		const char* start = studio::keymap_default ( each.name );
		bool same = ( !start && !each.keys ) || ( start && each.keys && base::equal ( start, each.keys ) );

		if ( shortcut_view_now.changed_only && same )
			continue;

		if ( search [ 0 ] && base::find_loose ( each.name, search ) < 0 && base::find_loose ( each.title ? each.title : "", search ) < 0 && base::find_loose ( each.keys ? each.keys : "", search ) < 0 )
			continue;

		rows.push ( &each );
	}

	float row_tall = studio::px ( 26.0f );
	float whole = row_tall * static_cast < float > ( rows.count ( ) );
	draw::rect kept = target.clip;

	if ( studio::stage_over ( body ) && studio::stage_now.mouse.wheel != 0.0f )
		shortcut_view_now.scroll -= studio::stage_now.mouse.wheel * row_tall * 3.0f;

	shortcut_view_now.scroll = base::round ( base::clamp ( shortcut_view_now.scroll, 0.0f, base::most ( whole - body.h, 0.0f ) ) );
	target.clip = draw::overlap ( kept, body );

	int32_t first = static_cast < int32_t > ( shortcut_view_now.scroll / row_tall );

	for ( int32_t i = base::most ( first, 0 ); i < rows.count ( ); i++ ) {
		float y = body.y - shortcut_view_now.scroll + row_tall * static_cast < float > ( i );

		if ( y > body.y + body.h )
			break;

		const actions::action& each = *rows [ i ];
		draw::rect row { body.x, y, body.w, row_tall };
		uint64_t row_id = studio::stage_id ( each.name, studio::stage_id ( "row", id ) );
		bool picked = shortcut_view_now.chosen.is ( each.name );
		const char* start = studio::keymap_default ( each.name );
		bool same = ( !start && !each.keys ) || ( start && each.keys && base::equal ( start, each.keys ) );
		float keys_wide = studio::px ( 120.0f );

		draw::fill ( target, row, studio::ink ( picked ? studio::tone::RAISED : studio::tone::HOVER, picked ? 1.0f : studio::stage_glow ( row_id, draw::overlap ( row, body ) ) * 0.6f ) );
		studio::audit_now.loose = row.y < body.y || row.y + row.h > body.y + body.h;
		studio::label ( draw::rect { row.x + pad, row.y, row.w - pad * 3.0f - keys_wide, row.h }, each.title ? each.title : each.name, draw::type_role::BODY, studio::ink ( studio::tone::INK ) );
		studio::label ( draw::rect { row.x + row.w - pad - keys_wide, row.y, keys_wide, row.h }, each.keys ? each.keys : "", draw::type_role::NUMBERS, studio::ink ( same ? studio::tone::INK_FAINT : studio::tone::ACCENT ), studio::align::RIGHT );
		studio::audit_now.loose = false;
		studio::stage_mark ( row_id, draw::overlap ( row, body ) );

		if ( studio::stage_pressed ( row_id, draw::overlap ( row, body ) ) ) {
			shortcut_view_now.chosen = base::text ( each.name );
			shortcut_view_now.capturing = false;
			shortcut_view_now.message = base::text ( "" );
			shortcut_view_now.pending = base::text ( "" );
		}
	}

	target.clip = kept;
	studio::scroll_bar ( studio::stage_id ( "scroll", id ), body, whole, shortcut_view_now.scroll, studio::scroll_way::DOWN );
}