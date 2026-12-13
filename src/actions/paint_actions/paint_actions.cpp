#include "actions/paint_actions/paint_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void actions::describe_stroke ( const comp::stroke& from, int32_t index, base::json& out ) {
	base::json_put ( out, "index", static_cast < double > ( index + 1 ) );
	base::json_put ( out, "tool", comp::stroke_tool_names [ static_cast < int32_t > ( from.tool ) ] );
	base::json_put ( out, "points", static_cast < double > ( from.points.count ( ) / 2 ) );
	base::json_put ( out, "length", static_cast < double > ( comp::stroke_length ( from ) ) );
	base::json_put ( out, "size", static_cast < double > ( from.size ) );
	base::json_put ( out, "hardness", static_cast < double > ( from.hardness ) );
	base::json_put ( out, "opacity", static_cast < double > ( from.opacity ) );
	base::json_put ( out, "from", from.from );

	if ( from.to >= 0.0 )
		base::json_put ( out, "to", from.to );

	if ( from.write_on > 0.0 )
		base::json_put ( out, "write_on", from.write_on );

	if ( from.tool == comp::stroke_tool::BRUSH )
		args_put_values ( out, "color", from.color, 4 );

	if ( from.tool == comp::stroke_tool::CLONE )
		args_put_values ( out, "clone_offset", from.clone_offset, 2 );
}

bool actions::paint_stroke ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !on )
		return false;

	comp::stroke made;
	float values [ 4 ] = { };
	int32_t count = 0;
	const char* color = base::json_text ( args, "color", "" );
	const char* offset = base::json_text ( args, "clone_offset", "" );

	if ( on->kind == comp::layer_kind::CAMERA || on->kind == comp::layer_kind::LIGHT || on->kind == comp::layer_kind::AUDIO || on->kind == comp::layer_kind::EMPTY ) {
		error.add ( "'" ).add ( on->name.get ( ) ).add ( "' has no picture to paint on" );

		return false;
	}

	if ( !comp::stroke_tool_from ( base::json_text ( args, "tool", "brush" ), made.tool ) ) {
		error.add ( "tool must be brush, clone or eraser" );

		return false;
	}

	if ( !args_groups ( base::json_text ( args, "points", "" ), 2, 10000, made.points ) ) {
		error.add ( "'points' takes up to 10000 x,y pairs in the layer's own pixels, separated by semicolons" );

		return false;
	}

	made.size = static_cast < float > ( base::json_number ( args, "size", 20.0 ) );
	made.hardness = static_cast < float > ( base::json_number ( args, "hardness", 80.0 ) );
	made.opacity = static_cast < float > ( base::json_number ( args, "opacity", 100.0 ) );
	made.from = base::json_number ( args, "from", 0.0 );
	made.to = base::json_number ( args, "to", -1.0 );
	made.write_on = base::json_number ( args, "write_on", 0.0 );

	if ( made.size <= 0.0f || made.size > 2000.0f || made.hardness < 0.0f || made.hardness > 100.0f || made.opacity < 0.0f || made.opacity > 100.0f || made.from < 0.0 || ( made.to >= 0.0 && made.to <= made.from ) || made.write_on < 0.0 ) {
		error.add ( "size must be above 0 and up to 2000, hardness and opacity 0 to 100, 'to' after 'from', and write_on 0 or more" );

		return false;
	}

	if ( color [ 0 ] ) {
		if ( !args_values ( color, values, count ) || count < 3 ) {
			error.add ( "color takes #rrggbb or three numbers from 0 to 1" );

			return false;
		}

		for ( int32_t c = 0; c < count; c++ )
			made.color [ c ] = values [ c ];
	}

	if ( offset [ 0 ] ) {
		if ( !args_values ( offset, values, count ) || count != 2 ) {
			error.add ( "clone_offset takes x,y in the layer's own pixels" );

			return false;
		}

		made.clone_offset [ 0 ] = values [ 0 ];
		made.clone_offset [ 1 ] = values [ 1 ];
	} else if ( made.tool == comp::stroke_tool::CLONE ) {
		error.add ( "the clone tool needs a clone_offset: where to copy from, relative to the stroke" );

		return false;
	}

	on->strokes.push ( made );
	describe_stroke ( made, on->strokes.count ( ) - 1, result );
	base::json_put ( result, "strokes", static_cast < double > ( on->strokes.count ( ) ) );

	return true;
}

bool actions::paint_list ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !on )
		return false;

	base::json& list = base::json_set ( result, "strokes" );

	list.kind = base::json_kind::ARRAY;

	for ( int32_t i = 0; i < on->strokes.count ( ); i++ )
		describe_stroke ( on->strokes [ i ], i, base::json_add ( list ) );

	return true;
}

bool actions::paint_remove ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !on )
		return false;

	int32_t index = static_cast < int32_t > ( base::json_number ( args, "stroke", static_cast < double > ( on->strokes.count ( ) ) ) );

	if ( index < 1 || index > on->strokes.count ( ) ) {
		error.add ( "'" ).add ( on->name.get ( ) ).add ( "' has " ).number ( on->strokes.count ( ) ).add ( " strokes; give a stroke number from 1" );

		return false;
	}

	on->strokes.remove_at ( index - 1 );
	base::json_put ( result, "strokes", static_cast < double > ( on->strokes.count ( ) ) );

	return true;
}

bool actions::paint_clear ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !on )
		return false;

	base::json_put ( result, "removed", static_cast < double > ( on->strokes.count ( ) ) );
	on->strokes.clear ( );

	return true;
}

void actions::paint_actions_add ( ) {
	action& stroke = registry_add ( "paint_stroke", "Paint stroke", "Layer", "Paints a stroke on a layer with the brush, clones part of the layer over itself, or erases along a path.", paint_stroke, true );

	with_text ( stroke, "comp", false, "Composition name; the open one when left out" );
	with_text ( stroke, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( stroke, "tool", false, "brush, clone or eraser; brush when left out" );
	with_text ( stroke, "points", true, "x,y pairs in the layer's own pixels, separated by semicolons" );
	with_number ( stroke, "size", false, "Brush diameter in pixels; 20 when left out" );
	with_number ( stroke, "hardness", false, "Hardness of the edge, 0 to 100; 80 when left out" );
	with_number ( stroke, "opacity", false, "Strength, 0 to 100; 100 when left out" );
	with_text ( stroke, "color", false, "Brush color as #rrggbb; white when left out" );
	with_text ( stroke, "clone_offset", false, "For the clone tool: x,y from the stroke to where it copies from" );
	with_number ( stroke, "from", false, "When the stroke appears, in composition seconds; 0 when left out" );
	with_number ( stroke, "to", false, "When it goes away; it stays to the end when left out" );
	with_number ( stroke, "write_on", false, "Seconds the stroke takes to draw itself on; 0 shows it whole" );

	action& list = registry_add ( "paint_list", "List paint strokes", "Layer", "Lists the paint, clone and eraser strokes on a layer.", paint_list, false );

	with_text ( list, "comp", false, "Composition name; the open one when left out" );
	with_text ( list, "layer", false, "Layer name or its number from the top; the selected layer when left out" );

	action& remove = registry_add ( "paint_remove", "Remove paint stroke", "Layer", "Removes one stroke from a layer.", paint_remove, true );

	with_text ( remove, "comp", false, "Composition name; the open one when left out" );
	with_text ( remove, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_number ( remove, "stroke", false, "Stroke number from 1; the last one when left out" );

	action& clear = registry_add ( "paint_clear", "Clear paint", "Layer", "Removes every paint, clone and eraser stroke from a layer.", paint_clear, true );

	with_text ( clear, "comp", false, "Composition name; the open one when left out" );
	with_text ( clear, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
}