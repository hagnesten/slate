#include "actions/look_actions/look_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "comp/project/project.h"
#include "media/color/cube/cube.h"
#include "fx/tools/tools.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool actions::lut_apply ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	const char* key = base::json_text ( args, "lut", "" );
	const fx::kind* known = fx::catalog_find ( "lut" );

	if ( !on || !known )
		return false;

	const comp::footage* source = comp::project_find_footage ( key );

	if ( !source || !media::lut_ready ( source->look ) ) {
		error.add ( "no lookup table '" ).add ( key ).add ( "'; import a .cube file first with footage_import" );

		return false;
	}

	comp::effect made = comp::effect_make ( *known );
	float which [ 4 ] = { static_cast < float > ( source->id ), 0.0f, 0.0f, 0.0f };
	float amount [ 4 ] = { static_cast < float > ( base::clamp ( base::json_number ( args, "amount", 100.0 ), 0.0, 100.0 ) ), 0.0f, 0.0f, 0.0f };

	comp::property_set ( *comp::effect_property ( made, "source" ), which );
	comp::property_set ( *comp::effect_property ( made, "amount" ), amount );
	on->effects.push ( made );
	base::json_put ( result, "layer", on->name.get ( ) );
	base::json_put ( result, "lut", source->name.get ( ) );
	base::json_put ( result, "size", static_cast < double > ( source->look.size ) );
	base::json_put ( result, "curve", static_cast < double > ( source->look.line ) );
	base::json_put ( result, "effects", static_cast < double > ( on->effects.count ( ) ) );

	return true;
}

bool actions::lut_export ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	const char* path = base::json_text ( args, "path", "" );
	int32_t length = base::length ( path );
	int32_t size = static_cast < int32_t > ( base::json_number ( args, "size", 33.0 ) );
	media::lut table;
	draw::canvas grid;
	base::writer text;

	if ( !on )
		return false;

	if ( length < 6 || !base::equal_loose ( path + length - 5, ".cube" ) || size < 2 || size > 65 ) {
		error.add ( "path must end in .cube and size must be 2 to 65" );

		return false;
	}

	if ( on->effects.empty ( ) ) {
		error.add ( "layer '" ).add ( on->name.get ( ) ).add ( "' has no effects to bake into a lookup table" );

		return false;
	}

	media::lut_identity ( table, size );
	draw::canvas_size ( grid, size * size, size );
	fx::tones_ready ( );

	for ( int32_t i = 0; i < size * size * size; i++ ) {
		float* pixel = grid.rgba.data ( ) + i * 4;

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = fx::linear ( table.rgb [ i * 3 + c ] );

		pixel [ 3 ] = 1.0f;
	}

	for ( int32_t i = 0; i < on->effects.count ( ); i++ )
		comp::effect_apply ( on->effects [ i ], in->time, static_cast < uint32_t > ( i ), grid );

	for ( int32_t i = 0; i < size * size * size; i++ )
		for ( int32_t c = 0; c < 3; c++ )
			table.rgb [ i * 3 + c ] = fx::encoded ( grid.rgba [ i * 4 + c ] );

	media::cube_write ( table, on->name.get ( ), text );

	if ( !host::write_file ( path, text.get ( ), text.size ( ) ) ) {
		error.add ( "could not write " ).add ( path );

		return false;
	}

	base::json_put ( result, "path", path );
	base::json_put ( result, "size", static_cast < double > ( size ) );
	base::json_put ( result, "effects", static_cast < double > ( on->effects.count ( ) ) );

	return true;
}

bool actions::transition_add ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	const char* key = base::json_text ( args, "kind", "linear_wipe" );
	const char* side = base::json_text ( args, "at", "in" );
	const fx::kind* known = fx::catalog_find ( key );

	if ( !on )
		return false;

	if ( !known || !base::equal ( known->group, "Transition" ) ) {
		error.add ( "no transition '" ).add ( key ).add ( "'; the kinds are:" );

		for ( const fx::kind& each : fx::catalog_now )
			if ( base::equal ( each.group, "Transition" ) )
				error.add ( " " ).add ( each.name );

		return false;
	}

	double seconds = base::json_number ( args, "seconds", 0.5 );
	bool entering = base::equal ( side, "in" );

	if ( ( !entering && !base::equal ( side, "out" ) ) || seconds <= 0.0 || seconds > on->out_point - on->in_point ) {
		error.add ( "'at' must be in or out, and 'seconds' above 0 and no longer than the layer" );

		return false;
	}

	comp::effect made = comp::effect_make ( *known );
	comp::property* progress = comp::effect_property ( made, "progress" );
	float shown [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
	float gone [ 4 ] = { 100.0f, 0.0f, 0.0f, 0.0f };
	double from = entering ? on->in_point : on->out_point - seconds;

	comp::keyframe& first = comp::property_set_key ( *progress, from, entering ? gone : shown );

	first.mode_in = comp::key_mode_from ( "ease" );
	first.mode_out = comp::key_mode_from ( "ease" );

	comp::keyframe& second = comp::property_set_key ( *progress, from + seconds, entering ? shown : gone );

	second.mode_in = comp::key_mode_from ( "ease" );
	second.mode_out = comp::key_mode_from ( "ease" );
	on->effects.push ( made );
	base::json_put ( result, "layer", on->name.get ( ) );
	base::json_put ( result, "transition", known->name );
	base::json_put ( result, "from", from );
	base::json_put ( result, "to", from + seconds );
	base::json_put ( result, "effects", static_cast < double > ( on->effects.count ( ) ) );

	return true;
}

void actions::look_actions_add ( ) {
	action& change = registry_add ( "transition_add", "Add transition", "Effect", "Brings a layer in or takes it out with a wipe, dissolve or slide, keyframed for you at the layer's start or end.", transition_add, true );

	with_text ( change, "comp", false, "Composition name; the open one when left out" );
	with_text ( change, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( change, "kind", false, "linear_wipe, radial_wipe, iris_wipe, blinds, checker_wipe, dissolve, gradient_wipe, slide or barn_doors" );
	with_text ( change, "at", false, "in for the layer's start, out for its end; in when left out" );
	with_number ( change, "seconds", false, "Length of the transition; 0.5 when left out" );

	action& apply = registry_add ( "lut_apply", "Apply LUT", "Effect", "Grades a layer through an imported .cube lookup table.", lut_apply, true );

	with_text ( apply, "comp", false, "Composition name; the open one when left out" );
	with_text ( apply, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( apply, "lut", true, "Name of an imported .cube file" );
	with_number ( apply, "amount", false, "Strength in percent" );

	action& bake = registry_add ( "lut_export", "Export look as LUT", "Effect", "Bakes a layer's color effects into a .cube lookup table that other programs and cameras can load.", lut_export, false );

	with_text ( bake, "comp", false, "Composition name; the open one when left out" );
	with_text ( bake, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( bake, "path", true, "File to write, ending in .cube" );
	with_number ( bake, "size", false, "Points per side, 2 to 65; 33 when left out" );
}