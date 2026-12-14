#include "actions/handle_actions/handle_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "comp/handles/handles.h"
#include "comp/project/project.h"
#include "comp/snap/snap.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool actions::layer_handle ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;
	comp::handle_kind kind = comp::handle_kind::MOVE;
	comp::grip start;
	comp::grip moved;

	if ( !found )
		return false;

	if ( !comp::handle_find ( base::json_text ( args, "handle", "move" ), kind ) ) {
		error.add ( "handle must be move, anchor, rotate, top_left, top, top_right, right, bottom_right, bottom, bottom_left or left" );

		return false;
	}

	if ( !comp::handle_able ( *found ) ) {
		error.add ( "that layer has no handles on the picture; 3D layers, cameras, lights and sound move through their properties" );

		return false;
	}

	if ( found->locked ) {
		error.add ( "that layer is locked" );

		return false;
	}

	comp::grip_read ( *in, *found, in->time, start );

	float from_x = static_cast < float > ( base::json_number ( args, "from_x", start.position [ 0 ] ) );
	float from_y = static_cast < float > ( base::json_number ( args, "from_y", start.position [ 1 ] ) );
	float to_x = static_cast < float > ( base::json_number ( args, "to_x", from_x ) );
	float to_y = static_cast < float > ( base::json_number ( args, "to_y", from_y ) );

	if ( kind == comp::handle_kind::MOVE && base::json_flag ( args, "snap", false ) ) {
		base::list < float > xs;
		base::list < float > ys;
		base::list < float > none;
		float box [ 4 ];

		comp::layer_bounds ( *in, *found, in->time, box );
		box [ 0 ] += to_x - from_x;
		box [ 2 ] += to_x - from_x;
		box [ 1 ] += to_y - from_y;
		box [ 3 ] += to_y - from_y;
		comp::snap_targets ( *in, found->id, in->time, none, none, xs, ys );

		comp::snap_result snapped = comp::snap_box ( box, xs, ys, static_cast < float > ( base::json_number ( args, "reach", 8.0 ) ) );

		to_x += snapped.dx;
		to_y += snapped.dy;

		if ( snapped.hit_x )
			base::json_put ( result, "snapped_x", static_cast < double > ( snapped.line_x ) );

		if ( snapped.hit_y )
			base::json_put ( result, "snapped_y", static_cast < double > ( snapped.line_y ) );
	}

	comp::handle_move ( *in, *found, in->time, start, kind, from_x, from_y, to_x, to_y, base::json_flag ( args, "even", false ), moved );
	comp::grip_write ( *in, *found, moved );
	comp::project_now.selected = found->id;
	base::json_put ( result, "layer", found->name.get ( ) );
	args_put_values ( result, "position", moved.position, 2 );
	args_put_values ( result, "anchor", moved.anchor, 2 );
	args_put_values ( result, "scale", moved.scale, 2 );
	base::json_put ( result, "rotation", static_cast < double > ( moved.rotation [ 0 ] ) );

	return true;
}

bool actions::layer_handle_at ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );

	if ( !in )
		return false;

	float x = static_cast < float > ( base::json_number ( args, "x", 0.0 ) );
	float y = static_cast < float > ( base::json_number ( args, "y", 0.0 ) );
	comp::layer* picked = comp::handle_pick ( *in, in->time, x, y );
	const comp::layer* chosen = nullptr;

	for ( const comp::layer& each : in->layers )
		if ( each.id == comp::project_now.selected && comp::handle_able ( each ) )
			chosen = &each;

	comp::handle_kind kind = chosen ? comp::handle_hit ( *in, *chosen, in->time, x, y, static_cast < float > ( base::json_number ( args, "reach", 6.0 ) ), static_cast < float > ( base::json_number ( args, "reach", 6.0 ) ) * 3.0f ) : comp::handle_kind::NONE;

	base::json_put ( result, "layer", picked ? picked->name.get ( ) : "" );
	base::json_put ( result, "handle", comp::handle_names [ static_cast < int32_t > ( kind ) ] );

	return true;
}

void actions::handle_actions_add ( ) {
	action& handle = registry_add ( "layer_handle", "Drag a handle", "Layer", "Drags one of a layer's handles on the picture from one composition point to another, the same as dragging it in the viewer: move, the anchor point (the layer stays put), rotate around the anchor, or one of the eight box handles to scale around the anchor. Keyed properties get a key at the current time.", layer_handle, true );

	with_text ( handle, "comp", false, "Composition name; the open one when left out" );
	with_text ( handle, "layer", false, "Layer name or number; the selected layer when left out" );
	with_text ( handle, "handle", false, "move, anchor, rotate, top_left, top, top_right, right, bottom_right, bottom, bottom_left or left; move when left out" );
	with_number ( handle, "from_x", false, "Where the drag starts, in composition pixels; the layer's position when left out" );
	with_number ( handle, "from_y", false, "Where the drag starts, down" );
	with_number ( handle, "to_x", true, "Where the drag ends, in composition pixels" );
	with_number ( handle, "to_y", true, "Where the drag ends, down" );
	with_flag ( handle, "even", false, "The same as holding Shift: moves along one axis, scales corners evenly, turns in 45 degree steps" );
	with_flag ( handle, "snap", false, "For moves: snap the layer's edges and center to the frame's edges and center and to other layers" );
	with_number ( handle, "reach", false, "How close counts for snapping, in composition pixels; 8 when left out" );

	action& at = registry_add ( "layer_handle_at", "What is under a point", "Layer", "Reports the top layer under a composition point and which handle of the selected layer a press there would grab.", layer_handle_at, false );

	with_text ( at, "comp", false, "Composition name; the open one when left out" );
	with_number ( at, "x", true, "Composition pixel across" );
	with_number ( at, "y", true, "Composition pixel down" );
	with_number ( at, "reach", false, "How close to a handle counts, in composition pixels; 6 when left out" );
}