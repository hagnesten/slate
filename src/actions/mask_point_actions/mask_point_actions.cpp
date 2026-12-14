#include "actions/mask_point_actions/mask_point_actions.h"
#include "actions/mask_actions/mask_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "comp/mask_edit/mask_edit.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void actions::describe_points ( const comp::bezier& path, base::json& out ) {
	base::json& points = base::json_set ( out, "points" );

	points.kind = base::json_kind::ARRAY;

	for ( int32_t i = 0; i < comp::bezier_count ( path ); i++ ) {
		base::json& point = base::json_add ( points );
		const float* p = path.values.data ( ) + i * 6;
		float in [ 2 ] = { p [ 0 ] + p [ 2 ], p [ 1 ] + p [ 3 ] };
		float out_handle [ 2 ] = { p [ 0 ] + p [ 4 ], p [ 1 ] + p [ 5 ] };

		point.kind = base::json_kind::OBJECT;
		base::json_put ( point, "x", static_cast < double > ( p [ 0 ] ) );
		base::json_put ( point, "y", static_cast < double > ( p [ 1 ] ) );
		args_put_values ( point, "in", in, 2 );
		args_put_values ( point, "out", out_handle, 2 );
	}

	base::json_put ( out, "closed", path.closed );
}

comp::mask* actions::mask_open_pen ( comp::layer& on ) {
	for ( int32_t i = on.masks.count ( ) - 1; i >= 0; i-- )
		if ( on.masks [ i ].form.is ( "path" ) && !on.masks [ i ].path.closed )
			return &on.masks [ i ];

	return nullptr;
}

bool actions::mask_point_move ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	comp::mask* chosen = on ? args_mask ( *on, args, error ) : nullptr;
	comp::bezier path;

	if ( !chosen )
		return false;

	comp::mask_points ( *chosen, in->time, path );

	double index = base::json_number ( args, "index", 0.0 );
	const char* part = base::json_text ( args, "part", "vertex" );
	comp::point_part which = comp::point_part::VERTEX;

	if ( index < 1.0 || index > static_cast < double > ( comp::bezier_count ( path ) ) ) {
		error.add ( "index must be from 1 to " ).number ( comp::bezier_count ( path ) ).add ( ", the mask's point count" );

		return false;
	}

	if ( base::equal ( part, "in" ) )
		which = comp::point_part::IN;
	else if ( base::equal ( part, "out" ) )
		which = comp::point_part::OUT;
	else if ( !base::equal ( part, "vertex" ) ) {
		error.add ( "part must be vertex, in or out" );

		return false;
	}

	comp::bezier_set_part ( path, static_cast < int32_t > ( index ) - 1, which, static_cast < float > ( base::json_number ( args, "x", 0.0 ) ), static_cast < float > ( base::json_number ( args, "y", 0.0 ) ), base::json_flag ( args, "linked", true ) );
	comp::mask_store ( *chosen, in->time, path );
	base::json_put ( result, "mask", chosen->name.get ( ) );
	describe_points ( path, result );

	return true;
}

bool actions::mask_point_add ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	comp::mask* chosen = on ? args_mask ( *on, args, error ) : nullptr;
	comp::bezier path;

	if ( !chosen )
		return false;

	comp::mask_points ( *chosen, in->time, path );

	int32_t count = comp::bezier_count ( path );
	int32_t segment = 0;
	float t = 0.5f;

	if ( base::json_find ( args, "segment" ) ) {
		double wanted = base::json_number ( args, "segment", 1.0 );
		int32_t segments = path.closed ? count : count - 1;

		t = static_cast < float > ( base::json_number ( args, "t", 0.5 ) );

		if ( wanted < 1.0 || wanted > static_cast < double > ( segments ) || t <= 0.0f || t >= 1.0f ) {
			error.add ( "segment must be from 1 to " ).number ( segments ).add ( " and t between 0 and 1" );

			return false;
		}

		segment = static_cast < int32_t > ( wanted ) - 1;
	} else {
		float x = static_cast < float > ( base::json_number ( args, "x", 0.0 ) );
		float y = static_cast < float > ( base::json_number ( args, "y", 0.0 ) );
		float reach = static_cast < float > ( base::json_number ( args, "reach", 8.0 ) );

		if ( !base::json_find ( args, "x" ) || !base::json_find ( args, "y" ) || !comp::bezier_nearest ( path, x, y, reach, segment, t ) ) {
			error.add ( "give segment (and t), or x and y within reach of the mask's outline" );

			return false;
		}
	}

	comp::bezier_split ( path, segment, t );
	comp::mask_store ( *chosen, in->time, path );
	base::json_put ( result, "mask", chosen->name.get ( ) );
	base::json_put ( result, "added", static_cast < double > ( segment + 2 ) );
	describe_points ( path, result );

	return true;
}

bool actions::mask_point_remove ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	comp::mask* chosen = on ? args_mask ( *on, args, error ) : nullptr;
	comp::bezier path;

	if ( !chosen )
		return false;

	comp::mask_points ( *chosen, in->time, path );

	double index = base::json_number ( args, "index", 0.0 );
	int32_t count = comp::bezier_count ( path );

	if ( index < 1.0 || index > static_cast < double > ( count ) ) {
		error.add ( "index must be from 1 to " ).number ( count );

		return false;
	}

	if ( count <= ( path.closed ? 3 : 2 ) ) {
		error.add ( "a mask needs at least " ).number ( path.closed ? 3 : 2 ).add ( " points; delete the mask instead" );

		return false;
	}

	comp::bezier_remove ( path, static_cast < int32_t > ( index ) - 1 );
	comp::mask_store ( *chosen, in->time, path );
	base::json_put ( result, "mask", chosen->name.get ( ) );
	describe_points ( path, result );

	return true;
}

bool actions::mask_pen ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !on )
		return false;

	float x = static_cast < float > ( base::json_number ( args, "x", 0.0 ) );
	float y = static_cast < float > ( base::json_number ( args, "y", 0.0 ) );
	float reach = static_cast < float > ( base::json_number ( args, "reach", 8.0 ) );
	comp::mask* open = mask_open_pen ( *on );
	comp::bezier path;

	if ( !open ) {
		base::writer name;

		name.add ( "Mask " ).number ( on->masks.count ( ) + 1 );
		on->masks.push ( comp::mask_make ( name.get ( ), "path", 0.0f, 0.0f, 0.0f, 0.0f ) );
		open = &on->masks.back ( );
		open->path.closed = false;
	}

	comp::mask_points ( *open, in->time, path );
	path.closed = false;

	int32_t count = comp::bezier_count ( path );
	bool closing = count >= 3 && comp::bezier_vertex_near ( path, x, y, reach ) == 0;

	if ( closing ) {
		path.closed = true;
	} else {
		const float point [ 6 ] = { x, y, 0.0f, 0.0f, 0.0f, 0.0f };

		for ( float value : point )
			path.values.push ( value );

		if ( base::json_find ( args, "out_x" ) && base::json_find ( args, "out_y" ) )
			comp::bezier_set_part ( path, count, comp::point_part::OUT, static_cast < float > ( base::json_number ( args, "out_x", x ) ), static_cast < float > ( base::json_number ( args, "out_y", y ) ), true );
	}

	comp::mask_store ( *open, in->time, path );
	open->path.closed = path.closed;
	base::json_put ( result, "mask", open->name.get ( ) );
	describe_points ( path, result );

	return true;
}

void actions::mask_point_actions_add ( ) {
	action& move = registry_add ( "mask_point_move", "Move mask point", "Layer", "Moves one point of a mask, or one of its curve handles, to a place in the layer's own pixels. A rectangle or ellipse mask turns into a path the first time a point moves. A path with keyed shapes gets a shape key at the playhead.", mask_point_move, true );

	with_text ( move, "comp", false, "Composition name; the open one when left out" );
	with_text ( move, "layer", false, "Layer name or number; the selected layer when left out" );
	with_text ( move, "mask", false, "Mask name or number from 1; the only mask when left out" );
	with_number ( move, "index", true, "Which point, counting from 1" );
	with_text ( move, "part", false, "vertex, in (the handle toward the previous point) or out; vertex when left out" );
	with_number ( move, "x", true, "New place across, in layer pixels" );
	with_number ( move, "y", true, "New place down, in layer pixels" );
	with_flag ( move, "linked", false, "For handles: keep the opposite handle in line, as a smooth point; true when left out" );

	action& add = registry_add ( "mask_point_add", "Add mask point", "Layer", "Adds a point to a mask's outline without changing its shape, either on a numbered segment at t, or where the outline passes nearest to x, y.", mask_point_add, true );

	with_text ( add, "comp", false, "Composition name; the open one when left out" );
	with_text ( add, "layer", false, "Layer name or number; the selected layer when left out" );
	with_text ( add, "mask", false, "Mask name or number from 1; the only mask when left out" );
	with_number ( add, "segment", false, "Which segment, counting from 1 (from point 1 to point 2 is segment 1)" );
	with_number ( add, "t", false, "How far along the segment, between 0 and 1; 0.5 when left out" );
	with_number ( add, "x", false, "Or a place near the outline, across, in layer pixels" );
	with_number ( add, "y", false, "Down, in layer pixels" );
	with_number ( add, "reach", false, "How close x, y must be to the outline, in layer pixels; 8 when left out" );

	action& remove = registry_add ( "mask_point_remove", "Delete mask point", "Layer", "Removes one point from a mask. A closed mask keeps at least three points, an open one two.", mask_point_remove, true );

	with_text ( remove, "comp", false, "Composition name; the open one when left out" );
	with_text ( remove, "layer", false, "Layer name or number; the selected layer when left out" );
	with_text ( remove, "mask", false, "Mask name or number from 1; the only mask when left out" );
	with_number ( remove, "index", true, "Which point, counting from 1" );

	action& pen = registry_add ( "mask_pen", "Pen", "Layer", "Draws a mask point by point like the pen tool: the first click starts a new open path mask, each click adds a point, and a click on the first point closes it. Give out_x, out_y to drag a curve handle out of the new point.", mask_pen, true );

	with_text ( pen, "comp", false, "Composition name; the open one when left out" );
	with_text ( pen, "layer", false, "Layer name or number; the selected layer when left out" );
	with_number ( pen, "x", true, "Point across, in layer pixels" );
	with_number ( pen, "y", true, "Point down, in layer pixels" );
	with_number ( pen, "out_x", false, "Where the outgoing curve handle is dragged to, across" );
	with_number ( pen, "out_y", false, "Where the outgoing curve handle is dragged to, down" );
	with_number ( pen, "reach", false, "How close to the first point closes the path, in layer pixels; 8 when left out" );
}