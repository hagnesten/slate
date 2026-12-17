#include "actions/mask_actions/mask_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "comp/mask_edit/mask_edit.h"
#include "base/strings/strings.h"

comp::mask* actions::args_mask ( comp::layer& on, const base::json& args, base::writer& error ) {
	const char* key = base::json_text ( args, "mask", "" );
	int64_t number = 0;

	for ( comp::mask& each : on.masks )
		if ( each.name.is ( key ) )
			return &each;

	if ( base::parse_whole ( key, number ) && number >= 1 && number <= on.masks.count ( ) )
		return &on.masks [ static_cast < int32_t > ( number - 1 ) ];

	if ( !key [ 0 ] && on.masks.count ( ) == 1 )
		return &on.masks [ 0 ];

	error.add ( "layer '" ).add ( on.name.get ( ) ).add ( "' has no mask '" ).add ( key ).add ( "'; it has " ).number ( on.masks.count ( ) );

	return nullptr;
}

void actions::describe_mask ( const comp::mask& from, int32_t index, double time, base::json& out ) {
	float place [ 2 ] = { comp::mask_value ( from, "position", time, 0 ), comp::mask_value ( from, "position", time, 1 ) };
	float size [ 2 ] = { comp::mask_value ( from, "size", time, 0 ), comp::mask_value ( from, "size", time, 1 ) };

	base::json_put ( out, "index", static_cast < double > ( index + 1 ) );
	base::json_put ( out, "name", from.name.get ( ) );
	base::json_put ( out, "shape", from.form.get ( ) );
	base::json_put ( out, "mode", from.mode.get ( ) );
	base::json_put ( out, "inverted", from.inverted );
	base::json_put ( out, "feather", static_cast < double > ( comp::mask_value ( from, "feather", time ) ) );
	base::json_put ( out, "opacity", static_cast < double > ( comp::mask_value ( from, "opacity", time ) ) );
	base::json_put ( out, "expansion", static_cast < double > ( comp::mask_value ( from, "expansion", time ) ) );
	args_put_values ( out, "position", place, 2 );
	args_put_values ( out, "size", size, 2 );

	comp::bezier points;

	comp::mask_points ( from, time, points );
	args_put_values ( out, "points", points.values.data ( ), points.values.count ( ) );
	base::json_put ( out, "closed", from.form.is ( "path" ) ? from.path.closed : true );
}

bool actions::mask_add ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	base::writer made_name;

	if ( !on )
		return false;

	const char* form = base::json_text ( args, "shape", base::json_find ( args, "points" ) ? "path" : "rectangle" );
	const char* mode = base::json_text ( args, "mode", "add" );
	const char* name = base::json_text ( args, "name", "" );
	float anchor [ 4 ] = { };

	comp::property_at ( *comp::layer_property ( *on, "anchor" ), in->time, anchor );

	float x = static_cast < float > ( base::json_number ( args, "x", anchor [ 0 ] ) );
	float y = static_cast < float > ( base::json_number ( args, "y", anchor [ 1 ] ) );
	float fallback_w = on->width > 0.0f ? on->width * 0.5f : 400.0f;
	float fallback_h = on->height > 0.0f ? on->height * 0.5f : 400.0f;
	float width = static_cast < float > ( base::json_number ( args, "width", fallback_w ) );
	float height = static_cast < float > ( base::json_number ( args, "height", base::json_find ( args, "width" ) ? width : fallback_h ) );

	if ( !base::equal ( form, "rectangle" ) && !base::equal ( form, "ellipse" ) && !base::equal ( form, "path" ) ) {
		error.add ( "shape must be rectangle, ellipse or path" );

		return false;
	}

	if ( !comp::mask_mode_known ( mode ) ) {
		error.add ( "mode must be add, subtract, intersect, difference, lighten, darken or none" );

		return false;
	}

	if ( !name [ 0 ] ) {
		made_name.add ( "Mask " ).number ( on->masks.count ( ) + 1 );
		name = made_name.get ( );
	}

	comp::mask made = comp::mask_make ( name, form, base::equal ( form, "path" ) ? 0.0f : x, base::equal ( form, "path" ) ? 0.0f : y, width, height );
	float feather = static_cast < float > ( base::json_number ( args, "feather", 0.0 ) );
	float roundness = static_cast < float > ( base::json_number ( args, "roundness", 0.0 ) );

	if ( base::equal ( form, "path" ) && !comp::bezier_parse ( base::json_text ( args, "points", "" ), made.path ) ) {
		error.add ( "a path mask needs 'points' such as \"100,100 400,120 300,380\"; each point is x,y or x,y,in_x,in_y,out_x,out_y" );

		return false;
	}

	made.mode = base::text ( mode );
	made.inverted = base::json_flag ( args, "inverted", false );
	comp::property_set ( *comp::mask_property ( made, "feather" ), &feather );
	comp::property_set ( *comp::mask_property ( made, "roundness" ), &roundness );
	on->masks.push ( made );
	describe_mask ( on->masks.back ( ), on->masks.count ( ) - 1, in->time, result );

	return true;
}

bool actions::mask_path_key ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	comp::mask* found = on ? args_mask ( *on, args, error ) : nullptr;

	if ( !found )
		return false;

	double time = base::json_number ( args, "time", in->time );
	comp::bezier path;

	if ( !found->form.is ( "path" ) || time < 0.0 || time > in->duration || !comp::bezier_parse ( base::json_text ( args, "points", "" ), path ) ) {
		error.add ( "path keyframes need a path mask, a time inside the composition and 'points' such as \"100,100 400,120 300,380\"" );

		return false;
	}

	if ( !found->shapes.empty ( ) && comp::bezier_count ( found->shapes [ 0 ].path ) != comp::bezier_count ( path ) ) {
		error.add ( "every path keyframe needs the same number of points as the first, " ).number ( comp::bezier_count ( found->shapes [ 0 ].path ) );

		return false;
	}

	path.closed = found->path.closed;
	comp::mask_set_shape ( *found, time, path );
	base::json_put ( result, "mask", found->name.get ( ) );
	base::json_put ( result, "time", time );
	base::json_put ( result, "keys", static_cast < double > ( found->shapes.count ( ) ) );

	return true;
}

bool actions::mask_feather_points ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	comp::mask* found = on ? args_mask ( *on, args, error ) : nullptr;

	if ( !found )
		return false;

	base::list < float > given;
	int32_t count = comp::bezier_count ( found->path );

	if ( !found->form.is ( "path" ) || !args_groups ( base::json_text ( args, "feathers", "" ), 1, 1000, given ) || given.count ( ) != count ) {
		error.add ( "give 'feathers' as one width in pixels per path point, separated by semicolons; this mask has " ).number ( count ).add ( " points" );

		return false;
	}

	for ( float each : given ) {
		if ( each < 0.0f || each > 1000.0f ) {
			error.add ( "each feather must be 0 to 1000 pixels" );

			return false;
		}
	}

	found->point_feather = given;
	base::json_put ( result, "mask", found->name.get ( ) );
	base::json_put ( result, "points", static_cast < double > ( count ) );

	return true;
}

bool actions::mask_set ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	comp::mask* found = on ? args_mask ( *on, args, error ) : nullptr;

	if ( !found )
		return false;

	const char* mode = base::json_text ( args, "mode", found->mode.get ( ) );
	const char* names [ 4 ] = { "feather", "opacity", "expansion", "roundness" };
	bool pointed = base::json_find ( args, "points" ) != nullptr;
	comp::bezier given;

	if ( !comp::mask_mode_known ( mode ) ) {
		error.add ( "mode must be add, subtract, intersect, difference, lighten, darken or none" );

		return false;
	}

	if ( pointed && !comp::bezier_parse ( base::json_text ( args, "points", "" ), given ) ) {
		error.add ( "'points' needs at least two points such as \"100,100 400,120 300,380\"; each point is x,y or x,y,in_x,in_y,out_x,out_y" );

		return false;
	}

	if ( pointed ) {
		given.closed = base::json_flag ( args, "closed", found->form.is ( "path" ) ? found->path.closed : true );
		comp::mask_store ( *found, in->time, given );
	}

	found->mode = base::text ( mode );
	found->inverted = base::json_flag ( args, "inverted", found->inverted );

	if ( base::json_find ( args, "name" ) )
		found->name = base::text ( base::json_text ( args, "name", "" ) );

	for ( int32_t i = 0; i < 4; i++ ) {
		comp::property* each = comp::mask_property ( *found, names [ i ] );
		float value = static_cast < float > ( base::json_number ( args, names [ i ], 0.0 ) );

		if ( !base::json_find ( args, names [ i ] ) )
			continue;

		if ( each->keys.empty ( ) )
			comp::property_set ( *each, &value );
		else
			comp::property_set_key ( *each, in->time, &value );
	}

	for ( int32_t pair = 0; pair < 2; pair++ ) {
		comp::property* each = comp::mask_property ( *found, pair == 0 ? "position" : "size" );
		float value [ 4 ] = { };

		comp::property_at ( *each, in->time, value );

		if ( !base::json_find ( args, pair == 0 ? "x" : "width" ) && !base::json_find ( args, pair == 0 ? "y" : "height" ) )
			continue;

		value [ 0 ] = static_cast < float > ( base::json_number ( args, pair == 0 ? "x" : "width", value [ 0 ] ) );
		value [ 1 ] = static_cast < float > ( base::json_number ( args, pair == 0 ? "y" : "height", value [ 1 ] ) );

		if ( each->keys.empty ( ) )
			comp::property_set ( *each, value );
		else
			comp::property_set_key ( *each, in->time, value );
	}

	int32_t index = 0;

	for ( int32_t i = 0; i < on->masks.count ( ); i++ )
		if ( &on->masks [ i ] == found )
			index = i;

	describe_mask ( *found, index, in->time, result );

	return true;
}

bool actions::mask_remove ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	comp::mask* found = on ? args_mask ( *on, args, error ) : nullptr;

	if ( !found )
		return false;

	base::json_put ( result, "removed", found->name.get ( ) );

	for ( int32_t i = 0; i < on->masks.count ( ); i++ ) {
		if ( &on->masks [ i ] != found )
			continue;

		on->masks.remove_at ( i );

		break;
	}

	base::json_put ( result, "masks", static_cast < double > ( on->masks.count ( ) ) );

	return true;
}

bool actions::mask_list ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !on )
		return false;

	double time = base::json_number ( args, "time", in->time );

	base::json_put ( result, "layer", on->name.get ( ) );

	base::json& masks = base::json_set ( result, "masks" );

	masks.kind = base::json_kind::ARRAY;

	for ( int32_t i = 0; i < on->masks.count ( ); i++ )
		describe_mask ( on->masks [ i ], i, time, base::json_add ( masks ) );

	return true;
}

void actions::mask_actions_add ( ) {
	action& keyed = registry_add ( "mask_path_key", "Mask path keyframe", "Layer", "Keys the shape of a path mask at a time, so the path morphs between its keyframes point by point.", mask_path_key, true );

	with_text ( keyed, "comp", false, "Composition name; the open one when left out" );
	with_text ( keyed, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( keyed, "mask", false, "Mask name or number from 1; the only mask when left out" );
	with_number ( keyed, "time", false, "When, in seconds; the playhead when left out" );
	with_text ( keyed, "points", true, "The path's points at that time, the same count as its other keyframes" );

	action& soft = registry_add ( "mask_feather_points", "Feather mask points", "Layer", "Gives each point of a path mask its own feather width, blended along the edges between them.", mask_feather_points, true );

	with_text ( soft, "comp", false, "Composition name; the open one when left out" );
	with_text ( soft, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( soft, "mask", false, "Mask name or number from 1; the only mask when left out" );
	with_text ( soft, "feathers", true, "One feather width in pixels per point, separated by semicolons" );

	action& add = registry_add ( "mask_add", "New mask", "Layer", "Adds a mask to a layer: a rectangle, an ellipse, or a path through the points you give. Coordinates are in the layer's own space.", mask_add, true );

	with_text ( add, "comp", false, "Composition name; the open one when left out" );
	with_text ( add, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( add, "name", false, "Mask name" );
	with_text ( add, "shape", false, "rectangle, ellipse or path" );
	with_number ( add, "x", false, "Center x; the layer's anchor when left out" );
	with_number ( add, "y", false, "Center y" );
	with_number ( add, "width", false, "Width in pixels" );
	with_number ( add, "height", false, "Height in pixels" );
	with_text ( add, "points", false, "Path points: \"x,y x,y ...\", or x,y,in_x,in_y,out_x,out_y for curves" );
	with_text ( add, "mode", false, "add, subtract, intersect, difference, lighten, darken or none" );
	with_number ( add, "feather", false, "Edge softness in pixels" );
	with_number ( add, "roundness", false, "Corner radius for rectangles" );
	with_flag ( add, "inverted", false, "Keep the outside instead of the inside" );

	action& set = registry_add ( "mask_set", "Mask settings", "Layer", "Changes a mask's mode, feather, opacity, expansion, position, size or path. Animated values get a keyframe at the playhead.", mask_set, true );

	with_text ( set, "comp", false, "Composition name; the open one when left out" );
	with_text ( set, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( set, "mask", false, "Mask name or number; may be left out when the layer has one mask" );
	with_text ( set, "name", false, "New name" );
	with_text ( set, "mode", false, "add, subtract, intersect, difference, lighten, darken or none" );
	with_flag ( set, "inverted", false, "Keep the outside instead of the inside" );
	with_number ( set, "feather", false, "Edge softness in pixels" );
	with_number ( set, "opacity", false, "Strength, 0 to 100" );
	with_number ( set, "expansion", false, "Grow the mask by this many pixels; negative shrinks it" );
	with_number ( set, "roundness", false, "Corner radius for rectangles" );
	with_number ( set, "x", false, "Center x" );
	with_number ( set, "y", false, "Center y" );
	with_number ( set, "width", false, "Width in pixels" );
	with_number ( set, "height", false, "Height in pixels" );
	with_text ( set, "points", false, "New path points in the layer's space; a rectangle or ellipse mask becomes a path" );
	with_flag ( set, "closed", false, "With points: false leaves the path open" );

	action& remove = registry_add ( "mask_remove", "Delete mask", "Layer", "Removes a mask from a layer.", mask_remove, true );

	with_text ( remove, "comp", false, "Composition name; the open one when left out" );
	with_text ( remove, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( remove, "mask", false, "Mask name or number; may be left out when the layer has one mask" );

	action& list = registry_add ( "mask_list", "List masks", "Layer", "Lists a layer's masks with their settings and path points at the playhead.", mask_list, false );

	with_text ( list, "comp", false, "Composition name; the open one when left out" );
	with_text ( list, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_number ( list, "time", false, "Time in seconds; the playhead when left out" );
}