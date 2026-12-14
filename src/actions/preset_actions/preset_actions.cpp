#include "actions/preset_actions/preset_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "fx/catalog/catalog.h"
#include "host/files/files.h"
#include "base/strings/strings.h"

comp::effect_preset* actions::preset_find ( const char* name ) {
	for ( comp::effect_preset& each : comp::project_now.presets )
		if ( each.name.is ( name ) )
			return &each;

	return nullptr;
}

void actions::preset_describe ( const comp::effect_preset& from, base::json& out ) {
	base::json& kinds = base::json_set ( out, "effects" );
	int32_t keys = 0;

	base::json_put ( out, "name", from.name.get ( ) );
	base::json_put ( out, "about", from.about.empty ( ) ? "" : from.about.get ( ) );
	kinds.kind = base::json_kind::ARRAY;

	for ( const comp::effect& each : from.effects ) {
		base::json& one = base::json_add ( kinds );

		one.kind = base::json_kind::STRING;
		one.string = each.kind;

		for ( const comp::property& setting : each.properties )
			keys += setting.keys.count ( );
	}

	base::json_put ( out, "keys", static_cast < double > ( keys ) );
}

bool actions::preset_save ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	const char* name = base::json_text ( args, "name", "" );

	if ( !on )
		return false;

	if ( !name [ 0 ] ) {
		error.add ( "give the preset a name" );

		return false;
	}

	if ( on->effects.empty ( ) ) {
		error.add ( "the layer " ).add ( on->name.get ( ) ).add ( " has no effects to save" );

		return false;
	}

	comp::effect_preset made;

	made.name = base::text ( name );
	made.about = base::text ( base::json_text ( args, "about", "" ) );
	made.effects = on->effects;
	comp::preset_shift ( made, -in->time );

	comp::effect_preset* found = preset_find ( name );

	if ( found )
		*found = made;
	else
		comp::project_now.presets.push ( made );

	preset_describe ( made, result );
	base::json_put ( result, "replaced", found != nullptr );

	return true;
}

bool actions::preset_apply ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	const char* name = base::json_text ( args, "name", "" );

	if ( !on )
		return false;

	comp::effect_preset* found = preset_find ( name );

	if ( !found ) {
		error.add ( "no preset named " ).add ( name ).add ( "; preset_list lists them" );

		return false;
	}

	for ( const comp::effect& each : found->effects ) {
		if ( !fx::catalog_find ( each.kind.get ( ) ) ) {
			error.add ( "the preset uses the effect " ).add ( each.kind.get ( ) ).add ( ", which is not loaded" );

			return false;
		}
	}

	comp::effect_preset placed = *found;

	comp::preset_shift ( placed, in->time );

	for ( const comp::effect& each : placed.effects )
		on->effects.push ( each );

	base::json_put ( result, "layer", on->name.get ( ) );
	base::json_put ( result, "added", static_cast < double > ( placed.effects.count ( ) ) );
	base::json_put ( result, "effects", static_cast < double > ( on->effects.count ( ) ) );

	return true;
}

bool actions::preset_list ( const base::json& args, base::json& result, base::writer& error ) {
	base::json& list = base::json_set ( result, "presets" );

	list.kind = base::json_kind::ARRAY;

	for ( const comp::effect_preset& each : comp::project_now.presets )
		preset_describe ( each, base::json_add ( list ) );

	return true;
}

bool actions::preset_remove ( const base::json& args, base::json& result, base::writer& error ) {
	const char* name = base::json_text ( args, "name", "" );

	for ( int32_t i = 0; i < comp::project_now.presets.count ( ); i++ ) {
		if ( !comp::project_now.presets [ i ].name.is ( name ) )
			continue;

		comp::project_now.presets.remove_at ( i );
		base::json_put ( result, "removed", name );

		return true;
	}

	error.add ( "no preset named " ).add ( name );

	return false;
}

bool actions::preset_export ( const base::json& args, base::json& result, base::writer& error ) {
	const char* name = base::json_text ( args, "name", "" );
	const char* path = base::json_text ( args, "path", "" );
	comp::effect_preset* found = preset_find ( name );

	if ( !found ) {
		error.add ( "no preset named " ).add ( name );

		return false;
	}

	if ( !base::ends_loose ( path, ".slp" ) ) {
		error.add ( "the path must end in .slp" );

		return false;
	}

	base::json made;
	base::writer text;

	made.kind = base::json_kind::OBJECT;
	base::json_put ( made, "slate_preset", 1.0 );
	comp::preset_write ( *found, made );
	base::json_write ( made, text );

	if ( !host::write_file ( path, text.get ( ), text.size ( ) ) ) {
		error.add ( "could not write " ).add ( path );

		return false;
	}

	base::json_put ( result, "path", path );
	preset_describe ( *found, result );

	return true;
}

bool actions::preset_import ( const base::json& args, base::json& result, base::writer& error ) {
	const char* path = base::json_text ( args, "path", "" );
	base::list < uint8_t > bytes;
	base::json read;
	comp::effect_preset made;

	if ( !host::read_file ( path, bytes ) ) {
		error.add ( "could not read " ).add ( path );

		return false;
	}

	if ( !base::json_parse ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), read ) || base::json_number ( read, "slate_preset", 0.0 ) != 1.0 || !comp::preset_read ( read, made ) ) {
		error.add ( path ).add ( " is not a Slate effect preset" );

		return false;
	}

	const char* rename = base::json_text ( args, "name", "" );

	if ( rename [ 0 ] )
		made.name = base::text ( rename );

	comp::effect_preset* found = preset_find ( made.name.get ( ) );

	if ( found )
		*found = made;
	else
		comp::project_now.presets.push ( made );

	preset_describe ( made, result );
	base::json_put ( result, "replaced", found != nullptr );

	return true;
}

void actions::preset_actions_add ( ) {
	action& save = registry_add ( "preset_save", "Save effect preset", "Effect", "Saves a layer's effects, with their settings, keyframes and expressions, as a named preset in the project. Keyframe times are kept relative to the playhead, so applying the preset later starts its animation at the playhead then.", preset_save, true );

	with_text ( save, "comp", false, "Composition name; the open one when left out" );
	with_text ( save, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( save, "name", true, "Name of the preset; an existing preset with that name is replaced" );
	with_text ( save, "about", false, "One line about what the preset does" );

	action& apply = registry_add ( "preset_apply", "Apply effect preset", "Effect", "Adds a preset's effects to the end of a layer's effects, with its animation starting at the playhead.", preset_apply, true );

	with_text ( apply, "comp", false, "Composition name; the open one when left out" );
	with_text ( apply, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( apply, "name", true, "Name of the preset" );

	registry_add ( "preset_list", "List effect presets", "Effect", "Lists the project's effect presets with their effects and how many keyframes they hold.", preset_list, false );
	with_text ( registry_add ( "preset_remove", "Remove effect preset", "Effect", "Deletes an effect preset from the project.", preset_remove, true ), "name", true, "Name of the preset" );

	action& out = registry_add ( "preset_export", "Export effect preset", "Effect", "Writes an effect preset to a .slp file so other projects can import it.", preset_export, false );

	with_text ( out, "name", true, "Name of the preset" );
	with_text ( out, "path", true, "File to write, ending in .slp" );

	action& in = registry_add ( "preset_import", "Import effect preset", "Effect", "Reads an effect preset from a .slp file into the project.", preset_import, true );

	with_text ( in, "path", true, "The .slp file" );
	with_text ( in, "name", false, "Name to give it; the name stored in the file when left out" );

	const char* const names [ 6 ] = { "preset_save", "preset_apply", "preset_list", "preset_remove", "preset_export", "preset_import" };

	for ( action& each : registry_now )
		for ( const char* one : names )
			if ( base::equal ( each.name, one ) )
				each.group = "Presets";
}