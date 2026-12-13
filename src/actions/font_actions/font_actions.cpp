#include "actions/font_actions/font_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "media/fonts/library/library.h"
#include "host/files/files.h"
#include "base/strings/strings.h"

bool actions::font_list ( const base::json& args, base::json& result, base::writer& error ) {
	const char* wanted = base::json_text ( args, "family", "" );
	int32_t most = static_cast < int32_t > ( base::json_number ( args, "most", 200.0 ) );
	base::json& list = base::json_set ( result, "families" );
	base::json* family = nullptr;
	int32_t shown = 0;
	int32_t total = 0;

	list.kind = base::json_kind::ARRAY;
	media::library_scan ( );

	for ( int32_t i = 0; i < media::library_now.entries.count ( ); i++ ) {
		const media::font_entry& each = media::library_now.entries [ i ];
		bool fresh = i == 0 || !media::library_now.entries [ i - 1 ].family.is ( each.family.get ( ) );

		if ( wanted [ 0 ] && base::find_loose ( each.family.get ( ), wanted ) < 0 )
			continue;

		if ( fresh ) {
			total++;
			family = nullptr;

			if ( shown >= most )
				continue;

			family = &base::json_add ( list );
			shown++;
			base::json_put ( *family, "family", each.family.get ( ) );
			base::json_set ( *family, "styles" ).kind = base::json_kind::ARRAY;
		}

		if ( !family )
			continue;

		base::json& style = base::json_add ( base::json_set ( *family, "styles" ) );

		style.kind = base::json_kind::STRING;
		style.string = each.style;
	}

	base::json_put ( result, "count", static_cast < double > ( total ) );

	return true;
}

bool actions::font_add ( const base::json& args, base::json& result, base::writer& error ) {
	const char* path = base::json_text ( args, "path", "" );
	int32_t before = 0;

	media::library_scan ( );
	before = media::library_now.entries.count ( );

	if ( !host::file_exists ( path ) ) {
		error.add ( "no file at '" ).add ( path ).add ( "'" );

		return false;
	}

	media::library_add_file ( path );

	int32_t added = media::library_now.entries.count ( ) - before;
	base::json& list = base::json_set ( result, "added" );

	list.kind = base::json_kind::ARRAY;

	for ( const media::font_entry& each : media::library_now.entries ) {
		if ( !each.path.is ( path ) )
			continue;

		base::json& made = base::json_add ( list );

		base::json_put ( made, "family", each.family.get ( ) );
		base::json_put ( made, "style", each.style.get ( ) );
	}

	if ( list.items.empty ( ) ) {
		error.add ( "'" ).add ( path ).add ( "' is not a TrueType or OpenType font, or its faces are already listed" );

		return false;
	}

	base::json_put ( result, "new", static_cast < double > ( added ) );

	return true;
}

bool actions::text_font ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	const char* family = base::json_text ( args, "family", "" );
	const char* style = base::json_text ( args, "style", "" );

	if ( !on )
		return false;

	if ( on->kind != comp::layer_kind::TEXT ) {
		error.add ( "'" ).add ( on->name.get ( ) ).add ( "' is not a text layer" );

		return false;
	}

	const media::font_entry* found = family [ 0 ] ? media::library_find ( family, style [ 0 ] ? style : nullptr ) : nullptr;

	if ( family [ 0 ] && !found ) {
		error.add ( "no installed font family '" ).add ( family ).add ( "'; font_list names them" );

		return false;
	}

	if ( found && style [ 0 ] && !found->style.is ( style ) && !base::equal_loose ( found->style.get ( ), style ) ) {
		error.add ( "'" ).add ( found->family.get ( ) ).add ( "' has no style '" ).add ( style ).add ( "'; font_list names its styles" );

		return false;
	}

	on->font = found ? found->family : base::text ( "" );
	on->font_style = found && style [ 0 ] ? found->style : base::text ( "" );
	base::json_put ( result, "layer", on->name.get ( ) );
	base::json_put ( result, "family", found ? found->family.get ( ) : "system" );
	base::json_put ( result, "style", found ? found->style.get ( ) : on->bold ? "Bold" : "Regular" );

	return true;
}

void actions::font_actions_add ( ) {
	action& list = registry_add ( "font_list", "List fonts", "Text", "Lists the font families installed on this computer with their styles, read by Slate's own TrueType and OpenType reader.", font_list, false );

	with_text ( list, "family", false, "Only families whose name contains this" );
	with_number ( list, "most", false, "Most families to list; 200 when left out" );

	with_text ( registry_add ( "font_add", "Add font file", "Text", "Adds a .ttf, .otf or .ttc file from any folder to this session's fonts without installing it, for fonts that travel with a project.", font_add, false ), "path", true, "Path to the font file" );

	action& set = registry_add ( "text_font", "Set font", "Text", "Sets a text layer's font family and style from the installed fonts. Leave the family out to go back to the system face.", text_font, true );

	with_text ( set, "comp", false, "Composition name; the open one when left out" );
	with_text ( set, "layer", false, "Text layer; the selected layer when left out" );
	with_text ( set, "family", false, "Font family from font_list, such as Georgia" );
	with_text ( set, "style", false, "Style such as Bold or Italic; the layer's bold switch picks Bold or Regular when left out" );
}