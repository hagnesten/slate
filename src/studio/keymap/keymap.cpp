#include "studio/keymap/keymap.h"
#include "templates/custom/custom.h"
#include "actions/registry/registry.h"
#include "host/files/files.h"
#include "host/heap/heap.h"
#include "base/json/json.h"
#include "base/strings/strings.h"

studio::keymap_state studio::keymap_now;

const char* studio::keymap_keep ( const char* text ) {
	int32_t size = text ? base::length ( text ) : 0;
	char* made = static_cast < char* > ( host::heap_take ( static_cast < size_t > ( size + 1 ) ) );

	if ( !made )
		return "";

	for ( int32_t i = 0; i < size; i++ )
		made [ i ] = text [ i ];

	made [ size ] = 0;

	return made;
}

void studio::keymap_capture_defaults ( ) {
	if ( keymap_now.captured )
		return;

	actions::registry_fill ( );
	keymap_now.captured = true;

	for ( const actions::action& each : actions::registry_now ) {
		keymap_entry& made = keymap_now.defaults.emplace ( );

		made.name = each.name;
		made.keys = each.keys;
	}
}

const char* studio::keymap_default ( const char* name ) {
	keymap_capture_defaults ( );

	for ( const keymap_entry& each : keymap_now.defaults )
		if ( base::equal ( each.name, name ) )
			return each.keys;

	return nullptr;
}

void studio::keymap_name ( const shortcut& keys, base::writer& out ) {
	const host::key codes [ 13 ] = { host::key::REMOVE, host::key::LEFT, host::key::RIGHT, host::key::UP, host::key::DOWN, host::key::HOME, host::key::END, host::key::ENTER, host::key::SPACE, host::key::PAGE_UP, host::key::PAGE_DOWN, host::key::TAB, host::key::BACKSPACE };
	const char* names [ 13 ] = { "Delete", "Left", "Right", "Up", "Down", "Home", "End", "Enter", "Space", "PageUp", "PageDown", "Tab", "Backspace" };
	int32_t code = static_cast < int32_t > ( keys.code );

	if ( keys.ctrl )
		out.add ( "Ctrl+" );

	if ( keys.shift )
		out.add ( "Shift+" );

	for ( int32_t i = 0; i < 13; i++ ) {
		if ( keys.code == codes [ i ] ) {
			out.add ( names [ i ] );

			return;
		}
	}

	if ( code >= 112 && code <= 123 ) {
		out.letter ( 'F' ).number ( code - 111 );

		return;
	}

	if ( ( code >= 'A' && code <= 'Z' ) || ( code >= '0' && code <= '9' ) )
		out.letter ( static_cast < char > ( code ) );
}

bool studio::keymap_normal ( const char* given, base::writer& out ) {
	const char* names [ 20 ] = { "Ctrl", "Shift", "Delete", "Left", "Right", "Up", "Down", "Home", "End", "Enter", "Space", "PageUp", "PageDown", "Tab", "Backspace", "F10", "F11", "F12", "F1", "F2" };
	base::writer tidy;
	int32_t at = 0;
	int32_t total = given ? base::length ( given ) : 0;

	while ( at < total ) {
		int32_t end = at;
		base::writer part;
		bool named = false;

		while ( end < total && given [ end ] != '+' )
			end++;

		part.add ( given + at, end - at );

		for ( const char* one : names ) {
			if ( base::equal_loose ( part.get ( ), one ) ) {
				tidy.add ( one );
				named = true;

				break;
			}
		}

		if ( !named ) {
			for ( int32_t i = 0; i < part.size ( ); i++ )
				tidy.letter ( part.get ( ) [ i ] >= 'a' && part.get ( ) [ i ] <= 'z' ? static_cast < char > ( part.get ( ) [ i ] - 32 ) : part.get ( ) [ i ] );
		}

		if ( end < total )
			tidy.letter ( '+' );

		at = end + 1;
	}

	shortcut keys = shortcut_parse ( tidy.get ( ) );

	if ( !keys.known )
		return false;

	keymap_name ( keys, out );

	return out.size ( ) > 0;
}

const actions::action* studio::keymap_holder ( const char* keys, const char* except ) {
	shortcut wanted = shortcut_parse ( keys );

	if ( !wanted.known )
		return nullptr;

	for ( const actions::action& each : actions::registry_now ) {
		shortcut held = shortcut_parse ( each.keys );

		if ( held.known && held.code == wanted.code && held.ctrl == wanted.ctrl && held.shift == wanted.shift && !base::equal ( each.name, except ) )
			return &each;
	}

	return nullptr;
}

void studio::keymap_file ( base::writer& out ) {
	out.add ( keymap_now.folder.get ( ) ).add ( "/shortcuts.json" );
}

void studio::keymap_open ( const char* folder ) {
	base::writer where;

	keymap_capture_defaults ( );

	for ( const keymap_entry& each : keymap_now.defaults )
		for ( actions::action& one : actions::registry_now )
			if ( base::equal ( one.name, each.name ) )
				one.keys = each.keys;

	keymap_now.open = false;
	keymap_now.folder = base::text ( "" );

	if ( folder )
		where.add ( folder );
	else
		templates::custom_default_folder ( where );

	if ( !where.get ( ) [ 0 ] )
		return;

	keymap_now.folder = base::text ( where.get ( ) );
	keymap_now.open = true;
	keymap_apply ( nullptr );
}

void studio::keymap_apply ( const char* only ) {
	base::writer path;
	base::list < uint8_t > file;
	base::json whole;

	if ( !keymap_now.open )
		return;

	keymap_file ( path );

	if ( !host::read_file ( path.get ( ), file ) || !base::json_parse ( reinterpret_cast < const char* > ( file.data ( ) ), file.count ( ), whole ) )
		return;

	const base::json* list = base::json_find ( whole, "shortcuts" );

	for ( int32_t i = 0; list && list->kind == base::json_kind::OBJECT && i < list->keys.count ( ); i++ ) {
		const char* name = list->keys [ i ].get ( );
		const base::json& value = list->items [ i ];
		base::writer normal;

		if ( only && !base::equal ( only, name ) )
			continue;

		for ( actions::action& one : actions::registry_now ) {
			if ( !base::equal ( one.name, name ) || value.kind != base::json_kind::STRING )
				continue;

			if ( value.string.empty ( ) )
				one.keys = nullptr;
			else if ( keymap_normal ( value.string.get ( ), normal ) )
				one.keys = keymap_keep ( normal.get ( ) );
		}
	}
}

void studio::keymap_adopt ( actions::action& one ) {
	bool known = false;

	keymap_capture_defaults ( );

	for ( keymap_entry& each : keymap_now.defaults ) {
		if ( base::equal ( each.name, one.name ) ) {
			each.keys = one.keys;
			known = true;
		}
	}

	if ( !known ) {
		keymap_entry& made = keymap_now.defaults.emplace ( );

		made.name = one.name;
		made.keys = one.keys;
	}

	keymap_apply ( one.name );
}

void studio::keymap_keep_absent ( base::json& list ) {
	base::writer path;
	base::list < uint8_t > file;
	base::json whole;

	keymap_file ( path );

	if ( !host::read_file ( path.get ( ), file ) || !base::json_parse ( reinterpret_cast < const char* > ( file.data ( ) ), file.count ( ), whole ) )
		return;

	const base::json* saved = base::json_find ( whole, "shortcuts" );

	for ( int32_t i = 0; saved && saved->kind == base::json_kind::OBJECT && i < saved->keys.count ( ); i++ ) {
		const char* name = saved->keys [ i ].get ( );
		bool present = false;

		for ( const actions::action& each : actions::registry_now )
			present = present || base::equal ( each.name, name );

		if ( !present && saved->items [ i ].kind == base::json_kind::STRING )
			base::json_put ( list, name, saved->items [ i ].string.get ( ) );
	}
}

bool studio::keymap_store ( ) {
	base::json whole;
	base::json list;
	base::writer text;
	base::writer path;

	if ( !keymap_now.open )
		return false;

	keymap_capture_defaults ( );
	whole.kind = base::json_kind::OBJECT;
	list.kind = base::json_kind::OBJECT;
	base::json_put ( whole, "slate_shortcuts", 1.0 );

	for ( const actions::action& each : actions::registry_now ) {
		const char* start = keymap_default ( each.name );
		bool same = ( !start && !each.keys ) || ( start && each.keys && base::equal ( start, each.keys ) );

		if ( !same )
			base::json_put ( list, each.name, each.keys ? each.keys : "" );
	}

	keymap_keep_absent ( list );
	base::json_set ( whole, "shortcuts" ) = list;
	base::json_write ( whole, text );
	host::make_folder ( keymap_now.folder.get ( ) );
	keymap_file ( path );

	return host::write_file ( path.get ( ), text.get ( ), base::length ( text.get ( ) ) );
}