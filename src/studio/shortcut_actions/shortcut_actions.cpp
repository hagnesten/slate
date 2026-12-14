#include "studio/shortcut_actions/shortcut_actions.h"
#include "studio/keymap/keymap.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

actions::action* studio::shortcut_action ( const char* name ) {
	for ( actions::action& each : actions::registry_now )
		if ( base::equal ( each.name, name ) )
			return &each;

	return nullptr;
}

bool studio::shortcut_change ( actions::action& which, const char* keys, bool replace, base::json& result, base::writer& error ) {
	base::writer normal;

	keymap_capture_defaults ( );

	if ( keys && keys [ 0 ] ) {
		if ( !keymap_normal ( keys, normal ) ) {
			error.add ( "keys must be a key with optional Ctrl+ and Shift+, such as Ctrl+Shift+K, F5, Delete or PageDown" );

			return false;
		}

		const actions::action* holder = keymap_holder ( normal.get ( ), which.name );

		if ( holder && !replace ) {
			error.add ( normal.get ( ) ).add ( " already runs " ).add ( holder->name ).add ( "; pass replace=true to move it" );

			return false;
		}

		if ( holder ) {
			actions::action* taken = shortcut_action ( holder->name );

			if ( taken ) {
				base::json_put ( result, "freed", taken->name );
				taken->keys = nullptr;
			}
		}

		which.keys = keymap_keep ( normal.get ( ) );
	} else {
		which.keys = nullptr;
	}

	base::json_put ( result, "action", which.name );
	base::json_put ( result, "keys", which.keys ? which.keys : "" );
	base::json_put ( result, "saved", keymap_store ( ) );

	return true;
}

bool studio::shortcut_set ( const base::json& args, base::json& result, base::writer& error ) {
	const char* name = base::json_text ( args, "action", "" );
	actions::action* which = shortcut_action ( name );

	if ( !which ) {
		error.add ( "no action named " ).add ( name );

		return false;
	}

	return shortcut_change ( *which, base::json_text ( args, "keys", "" ), base::json_flag ( args, "replace", false ), result, error );
}

bool studio::shortcut_reset ( const base::json& args, base::json& result, base::writer& error ) {
	const char* name = base::json_text ( args, "action", "" );
	int32_t changed = 0;

	keymap_capture_defaults ( );

	if ( name [ 0 ] && !shortcut_action ( name ) ) {
		error.add ( "no action named " ).add ( name );

		return false;
	}

	for ( actions::action& each : actions::registry_now ) {
		if ( name [ 0 ] && !base::equal ( each.name, name ) )
			continue;

		const char* start = keymap_default ( each.name );
		bool same = ( !start && !each.keys ) || ( start && each.keys && base::equal ( start, each.keys ) );

		if ( same )
			continue;

		each.keys = start;
		changed++;
	}

	base::json_put ( result, "reset", static_cast < double > ( changed ) );
	base::json_put ( result, "saved", keymap_store ( ) );

	return true;
}

bool studio::shortcut_list ( const base::json& args, base::json& result, base::writer& error ) {
	base::json& list = base::json_set ( result, "shortcuts" );
	bool changed_only = base::json_flag ( args, "changed", false );

	keymap_capture_defaults ( );
	list.kind = base::json_kind::ARRAY;

	for ( const actions::action& each : actions::registry_now ) {
		const char* start = keymap_default ( each.name );
		bool same = ( !start && !each.keys ) || ( start && each.keys && base::equal ( start, each.keys ) );

		if ( !each.keys && same )
			continue;

		if ( changed_only && same )
			continue;

		base::json& made = base::json_add ( list );

		made.kind = base::json_kind::OBJECT;
		base::json_put ( made, "action", each.name );
		base::json_put ( made, "title", each.title ? each.title : "" );
		base::json_put ( made, "keys", each.keys ? each.keys : "" );
		base::json_put ( made, "default", start ? start : "" );
		base::json_put ( made, "changed", !same );
	}

	return true;
}

void studio::shortcut_actions_add ( ) {
	actions::action& set = actions::registry_add ( "shortcut_set", "Set a shortcut", "Edit", "Gives an action a keyboard shortcut, or takes its shortcut away with keys left empty. A shortcut already used by another action is refused unless replace=true, which moves it. Changes are saved for the next start.", shortcut_set, false );

	actions::with_text ( set, "action", true, "The action's name, such as layer_duplicate" );
	actions::with_text ( set, "keys", false, "Ctrl+, Shift+ and a key: a letter, a digit, F1 to F12, Delete, Left, Right, Up, Down, Home, End, Enter, Space, PageUp, PageDown, Tab or Backspace; empty clears it" );
	actions::with_flag ( set, "replace", false, "true takes the keys from the action that has them" );

	actions::with_text ( actions::registry_add ( "shortcut_reset", "Reset shortcuts", "Edit", "Puts one action's shortcut, or every shortcut, back to Slate's default.", shortcut_reset, false ), "action", false, "The action; every action when left out" );
	actions::with_flag ( actions::registry_add ( "shortcut_list", "List shortcuts", "Edit", "Lists every action that has a shortcut, with Slate's default and whether it was changed.", shortcut_list, false ), "changed", false, "true lists only the changed ones" );
}