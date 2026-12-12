#include "templates/custom/custom.h"
#include "host/environment/environment.h"
#include "host/files/files.h"
#include "base/json/json.h"
#include "base/strings/strings.h"

templates::custom_state templates::custom_now;

void templates::custom_default_folder ( base::writer& out ) {
	char found [ 1024 ];

	if ( host::environment_read ( "APPDATA", found, 1024 ) && found [ 0 ] ) {
		out.add ( found ).add ( "/Slate" );

		return;
	}

	if ( host::environment_read ( "XDG_CONFIG_HOME", found, 1024 ) && found [ 0 ] ) {
		out.add ( found ).add ( "/slate" );

		return;
	}

	if ( host::environment_read ( "HOME", found, 1024 ) && found [ 0 ] )
		out.add ( found ).add ( "/.config/slate" );
}

void templates::custom_file ( base::writer& out ) {
	out.add ( custom_now.folder.get ( ) ).add ( "/templates.json" );
}

void templates::custom_slug ( const char* title, base::writer& out ) {
	bool gap = false;
	int32_t made = 0;

	for ( int32_t i = 0; title [ i ] && made < 48; i++ ) {
		char each = title [ i ];
		bool letter = ( each >= 'a' && each <= 'z' ) || ( each >= '0' && each <= '9' );

		if ( each >= 'A' && each <= 'Z' ) {
			each = static_cast < char > ( each + 32 );
			letter = true;
		}

		if ( !letter ) {
			gap = made > 0;

			continue;
		}

		if ( gap ) {
			out.letter ( '_' );
			made++;
		}

		out.letter ( each );
		made++;
		gap = false;
	}
}

void templates::custom_open ( const char* folder ) {
	base::writer where;
	base::writer path;
	base::list < uint8_t > file;
	base::json whole;

	custom_now = custom_state { };

	if ( folder )
		where.add ( folder );
	else
		custom_default_folder ( where );

	if ( !where.get ( ) [ 0 ] )
		return;

	custom_now.folder = base::text ( where.get ( ) );
	custom_now.open = true;
	custom_file ( path );

	if ( !host::read_file ( path.get ( ), file ) || !base::json_parse ( reinterpret_cast < const char* > ( file.data ( ) ), file.count ( ), whole ) )
		return;

	const base::json* list = base::json_find ( whole, "templates" );

	for ( int32_t i = 0; list && list->kind == base::json_kind::ARRAY && i < list->items.count ( ); i++ ) {
		const base::json& each = list->items [ i ];
		const base::json* body = base::json_find ( each, "comp" );
		base::writer text;

		if ( !body || !base::json_text ( each, "name", "" ) [ 0 ] )
			continue;

		base::json_write ( *body, text );

		custom& made = custom_now.items.emplace ( );

		made.name = base::text ( base::json_text ( each, "name", "" ) );
		made.title = base::text ( base::json_text ( each, "title", made.name.get ( ) ) );
		made.group = base::text ( base::json_text ( each, "group", "Mine" ) );
		made.about = base::text ( base::json_text ( each, "about", "" ) );
		made.body = base::text ( text.get ( ) );
	}
}

void templates::custom_close ( ) {
	custom_now = custom_state { };
}

bool templates::custom_store ( ) {
	base::json whole;
	base::json list;
	base::writer text;
	base::writer path;

	if ( !custom_now.open )
		return false;

	whole.kind = base::json_kind::OBJECT;
	list.kind = base::json_kind::ARRAY;
	base::json_put ( whole, "slate_templates", 1.0 );

	for ( const custom& each : custom_now.items ) {
		base::json body;

		if ( !base::json_parse ( each.body.get ( ), base::length ( each.body.get ( ) ), body ) )
			continue;

		base::json made;

		made.kind = base::json_kind::OBJECT;
		base::json_put ( made, "name", each.name.get ( ) );
		base::json_put ( made, "title", each.title.get ( ) );
		base::json_put ( made, "group", each.group.get ( ) );
		base::json_put ( made, "about", each.about.get ( ) );
		base::json_set ( made, "comp" ) = body;
		base::json_add ( list ) = made;
	}

	base::json_set ( whole, "templates" ) = list;
	base::json_write ( whole, text );
	host::make_folder ( custom_now.folder.get ( ) );
	custom_file ( path );

	return host::write_file ( path.get ( ), text.get ( ), base::length ( text.get ( ) ) );
}

templates::custom* templates::custom_find ( const char* name ) {
	for ( custom& each : custom_now.items )
		if ( each.name.is ( name ) || base::equal_loose ( each.title.get ( ), name ) )
			return &each;

	return nullptr;
}

bool templates::custom_remove ( const char* name ) {
	base::list < custom > kept;
	bool found = false;

	for ( const custom& each : custom_now.items ) {
		if ( each.name.is ( name ) || base::equal_loose ( each.title.get ( ), name ) )
			found = true;
		else
			kept.push ( each );
	}

	if ( found )
		custom_now.items = kept;

	return found;
}