#include "actions/shape_actions/shape_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "comp/parts/parts.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

comp::layer* actions::shape_layer ( const base::json& args, base::writer& error, comp::composition*& in ) {
	in = args_comp ( args, error );

	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;

	if ( on && on->kind != comp::layer_kind::SHAPE ) {
		error.add ( "'" ).add ( on->name.get ( ) ).add ( "' is not a shape layer" );

		return nullptr;
	}

	return on;
}

bool actions::shape_part_add ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	comp::layer* on = shape_layer ( args, error, in );
	const char* form = base::json_text ( args, "shape", "rectangle" );
	const char* merge = base::json_text ( args, "merge", "add" );
	comp::shape_part made;

	if ( !on )
		return false;

	bool known = base::equal ( form, "rectangle" ) || base::equal ( form, "ellipse" ) || base::equal ( form, "star" ) || base::equal ( form, "polygon" ) || base::equal ( form, "path" );

	if ( !known || comp::merge_find ( merge ) < 0 || on->parts.count ( ) >= 32 ) {
		error.add ( "shape must be rectangle, ellipse, star, polygon or path, merge add, subtract, intersect or exclude, and a layer holds up to 32 parts" );

		return false;
	}

	made.form = base::text ( form );
	made.merge = base::text ( merge );
	made.x = static_cast < float > ( base::json_number ( args, "x", 0.0 ) );
	made.y = static_cast < float > ( base::json_number ( args, "y", 0.0 ) );
	made.width = static_cast < float > ( base::clamp ( base::json_number ( args, "width", 100.0 ), 0.0, 30000.0 ) );
	made.height = static_cast < float > ( base::clamp ( base::json_number ( args, "height", made.width ), 0.0, 30000.0 ) );
	made.roundness = static_cast < float > ( base::clamp ( base::json_number ( args, "roundness", 0.0 ), 0.0, 10000.0 ) );
	made.points = static_cast < int32_t > ( base::clamp ( base::json_number ( args, "points", 5.0 ), 3.0, 128.0 ) );
	made.inner = static_cast < float > ( base::clamp ( base::json_number ( args, "inner", 50.0 ), 1.0, 100.0 ) );

	if ( made.form.is ( "path" ) && !comp::bezier_parse ( base::json_text ( args, "points_list", "" ), made.path ) ) {
		error.add ( "a path part needs points_list, such as \"0,0 100,0 50,80\"" );

		return false;
	}

	on->parts.push ( made );
	base::json_put ( result, "layer", on->name.get ( ) );
	base::json_put ( result, "parts", static_cast < double > ( on->parts.count ( ) ) );

	return true;
}

bool actions::shape_part_remove ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	comp::layer* on = shape_layer ( args, error, in );
	int32_t number = static_cast < int32_t > ( base::json_number ( args, "part", 0.0 ) );

	if ( !on )
		return false;

	if ( number == 0 ) {
		on->parts.clear ( );
	} else if ( number >= 1 && number <= on->parts.count ( ) ) {
		on->parts.remove_at ( number - 1 );
	} else {
		error.add ( "part must be a number from 1 to " ).number ( on->parts.count ( ) ).add ( ", or 0 for all" );

		return false;
	}

	base::json_put ( result, "parts", static_cast < double > ( on->parts.count ( ) ) );

	return true;
}

bool actions::shape_operator ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	comp::layer* on = shape_layer ( args, error, in );
	const char* const names [ 6 ] = { "offset", "zig_size", "zig_ridges", "twist", "wiggle_size", "wiggle_detail" };
	const char* const properties [ 6 ] = { "offset_path", "zig_size", "zig_ridges", "twist", "wiggle_size", "wiggle_detail" };
	const float rests [ 6 ] = { 0.0f, 0.0f, 5.0f, 0.0f, 0.0f, 2.0f };
	int32_t set = 0;

	if ( !on )
		return false;

	for ( int32_t i = 0; i < 6; i++ ) {
		if ( !base::json_find ( args, names [ i ] ) )
			continue;

		float value [ 4 ] = { static_cast < float > ( base::clamp ( base::json_number ( args, names [ i ], rests [ i ] ), -10000.0, 10000.0 ) ), 0.0f, 0.0f, 0.0f };
		comp::property* found = comp::layer_property ( *on, properties [ i ] );

		if ( !found ) {
			on->properties.push ( comp::property_make ( properties [ i ], 1, rests [ i ] ) );
			found = &on->properties.back ( );
		}

		if ( found->keys.empty ( ) )
			comp::property_set ( *found, value );
		else
			comp::property_set_key ( *found, in->time, value );

		set++;
	}

	if ( set == 0 ) {
		error.add ( "give at least one of offset, zig_size, zig_ridges, twist, wiggle_size or wiggle_detail" );

		return false;
	}

	base::json_put ( result, "layer", on->name.get ( ) );
	base::json_put ( result, "set", static_cast < double > ( set ) );

	return true;
}

bool actions::shape_path_key ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	comp::layer* on = shape_layer ( args, error, in );
	comp::path_key made;

	if ( !on )
		return false;

	made.time = base::json_number ( args, "time", in->time );

	if ( !on->form.is ( "path" ) || !comp::bezier_parse ( base::json_text ( args, "points", "" ), made.shape ) ) {
		error.add ( "path keyframes go on pen path layers, with points such as \"0,0 100,0 50,80\"" );

		return false;
	}

	if ( on->path_keys.empty ( ) && comp::bezier_count ( on->path ) == comp::bezier_count ( made.shape ) && made.time > 0.0 ) {
		comp::path_key& first = on->path_keys.emplace ( );

		first.time = 0.0;
		first.shape = on->path;
	}

	int32_t at = 0;

	while ( at < on->path_keys.count ( ) && on->path_keys [ at ].time < made.time - 0.0001 )
		at++;

	if ( at < on->path_keys.count ( ) && base::absolute ( static_cast < float > ( on->path_keys [ at ].time - made.time ) ) < 0.0001f ) {
		on->path_keys [ at ] = made;
	} else {
		on->path_keys.emplace ( );

		for ( int32_t i = on->path_keys.count ( ) - 1; i > at; i-- )
			on->path_keys [ i ] = on->path_keys [ i - 1 ];

		on->path_keys [ at ] = made;
	}

	base::json_put ( result, "layer", on->name.get ( ) );
	base::json_put ( result, "keys", static_cast < double > ( on->path_keys.count ( ) ) );

	return true;
}

void actions::shape_actions_add ( ) {
	action& part = registry_add ( "shape_part_add", "Add shape to layer", "Layer", "Adds another shape to a shape layer as part of one group, merged with what is already there by adding, subtracting, intersecting or excluding.", shape_part_add, true );

	with_text ( part, "comp", false, "Composition name; the open one when left out" );
	with_text ( part, "layer", false, "Shape layer; the selected layer when left out" );
	with_text ( part, "shape", false, "rectangle, ellipse, star, polygon or path; rectangle when left out" );
	with_text ( part, "merge", false, "add, subtract, intersect or exclude; add when left out" );
	with_number ( part, "x", false, "Center across, from the layer's anchor" );
	with_number ( part, "y", false, "Center down, from the layer's anchor" );
	with_number ( part, "width", false, "Width in pixels" );
	with_number ( part, "height", false, "Height in pixels; the width when left out" );
	with_number ( part, "roundness", false, "Corner radius for rectangles" );
	with_number ( part, "points", false, "Points of a star or sides of a polygon" );
	with_number ( part, "inner", false, "Inner radius of a star in percent" );
	with_text ( part, "points_list", false, "For a path part, its points as x,y pairs" );

	action& drop = registry_add ( "shape_part_remove", "Remove shape from layer", "Layer", "Takes one added shape off a shape layer, or all of them with part 0.", shape_part_remove, true );

	with_text ( drop, "layer", false, "Shape layer; the selected layer when left out" );
	with_number ( drop, "part", true, "Part number from 1, or 0 for all" );

	action& change = registry_add ( "shape_operator", "Path operators", "Layer", "Reshapes a shape layer's outline: offset path grows or shrinks it, zig zag adds ridges, twist turns it more toward the edge, and wiggle paths shakes its points over time. Every value keyframes.", shape_operator, true );

	with_text ( change, "comp", false, "Composition name; the open one when left out" );
	with_text ( change, "layer", false, "Shape layer; the selected layer when left out" );
	with_number ( change, "offset", false, "Pixels to grow the outline by, or shrink with a negative number" );
	with_number ( change, "zig_size", false, "Height of zig zag ridges in pixels" );
	with_number ( change, "zig_ridges", false, "Ridges per side" );
	with_number ( change, "twist", false, "Turn at the outer edge in degrees" );
	with_number ( change, "wiggle_size", false, "How far points wander, in pixels" );
	with_number ( change, "wiggle_detail", false, "How fast points wander" );

	action& morph = registry_add ( "shape_path_key", "Path keyframe", "Animation", "Keyframes the points of a pen path layer so its shape changes over time; keys with the same number of points blend into each other.", shape_path_key, true );

	with_text ( morph, "comp", false, "Composition name; the open one when left out" );
	with_text ( morph, "layer", false, "Pen path layer; the selected layer when left out" );
	with_number ( morph, "time", false, "Time in seconds; the playhead when left out" );
	with_text ( morph, "points", true, "Points as x,y pairs, such as \"0,0 100,0 50,80\"" );
}