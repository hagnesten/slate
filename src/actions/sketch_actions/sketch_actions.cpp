#include "actions/sketch_actions/sketch_actions.h"
#include "actions/footage_actions/footage_actions.h"
#include "actions/paint_actions/paint_actions.h"
#include "actions/registry/registry.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void actions::sketch_point ( base::writer& out, float x, float y ) {
	if ( out.size ( ) )
		out.letter ( ' ' );

	out.fixed ( x, 2 ).letter ( ',' ).fixed ( y, 2 );
}

bool actions::draw_shape ( const base::json& args, base::json& result, base::writer& error ) {
	const char* shape = base::json_text ( args, "shape", "rectangle" );
	float x = static_cast < float > ( base::json_number ( args, "x", 0.0 ) );
	float y = static_cast < float > ( base::json_number ( args, "y", 0.0 ) );
	float wide = static_cast < float > ( base::json_number ( args, "width", 100.0 ) );
	float tall = static_cast < float > ( base::json_number ( args, "height", 100.0 ) );
	bool line = base::equal ( shape, "line" ) || base::equal ( shape, "arrow" );
	base::writer points;

	if ( !base::equal ( shape, "rectangle" ) && !base::equal ( shape, "ellipse" ) && !line ) {
		error.add ( "shape must be rectangle, ellipse, line or arrow" );

		return false;
	}

	if ( base::equal ( shape, "rectangle" ) ) {
		sketch_point ( points, x, y );
		sketch_point ( points, x + wide, y );
		sketch_point ( points, x + wide, y + tall );
		sketch_point ( points, x, y + tall );
	}
	else if ( base::equal ( shape, "ellipse" ) ) {
		for ( int32_t i = 0; i < 48; i++ ) {
			float turn = static_cast < float > ( i ) / 48.0f * 2.0f * base::pi;

			sketch_point ( points, x + wide * 0.5f + base::cosine ( turn ) * wide * 0.5f, y + tall * 0.5f + base::sine ( turn ) * tall * 0.5f );
		}
	}
	else {
		float tip_x = x + wide;
		float tip_y = y + tall;

		sketch_point ( points, x, y );
		sketch_point ( points, tip_x, tip_y );

		if ( base::equal ( shape, "arrow" ) ) {
			float length = base::most ( base::root ( wide * wide + tall * tall ), 1.0f );
			float back_x = -wide / length;
			float back_y = -tall / length;
			float barb = base::least ( length * 0.25f, 40.0f );

			sketch_point ( points, tip_x + ( back_x * 0.87f - back_y * 0.5f ) * barb, tip_y + ( back_y * 0.87f + back_x * 0.5f ) * barb );
			sketch_point ( points, tip_x, tip_y );
			sketch_point ( points, tip_x + ( back_x * 0.87f + back_y * 0.5f ) * barb, tip_y + ( back_y * 0.87f - back_x * 0.5f ) * barb );
		}
	}

	base::json forwarded;

	forwarded.kind = base::json_kind::OBJECT;

	if ( base::json_find ( args, "comp" ) )
		base::json_put ( forwarded, "comp", base::json_text ( args, "comp", "" ) );

	base::json_put ( forwarded, "name", base::json_text ( args, "name", shape ) );
	base::json_put ( forwarded, "points", points.get ( ) );
	base::json_put ( forwarded, "closed", !line );
	base::json_put ( forwarded, "stroke", base::json_text ( args, "color", "#ffffff" ) );
	base::json_put ( forwarded, "stroke_width", base::json_number ( args, "stroke_width", 6.0 ) );

	if ( base::json_flag ( args, "filled", false ) && !line )
		base::json_put ( forwarded, "color", base::json_text ( args, "color", "#ffffff" ) );

	return layer_add_path ( forwarded, result, error );
}

bool actions::draw_erase ( const base::json& args, base::json& result, base::writer& error ) {
	base::json forwarded = args;

	base::json_put ( forwarded, "tool", "eraser" );

	return paint_stroke ( forwarded, result, error );
}

bool actions::draw_clear ( const base::json& args, base::json& result, base::writer& error ) {
	return paint_clear ( args, result, error );
}

void actions::sketch_actions_add ( ) {
	action& shape = registry_add ( "draw_shape", "Draw shape", "Layer", "Draws a rectangle, ellipse, line or arrow as its own layer, outlined or filled, for sketching and annotating.", draw_shape, true );

	with_text ( shape, "comp", false, "Composition name; the open one when left out" );
	with_text ( shape, "shape", false, "rectangle, ellipse, line or arrow; rectangle when left out" );
	with_number ( shape, "x", false, "Left edge, or where a line starts, in composition pixels" );
	with_number ( shape, "y", false, "Top edge, or where a line starts" );
	with_number ( shape, "width", false, "Width, or how far a line goes across; 100 when left out" );
	with_number ( shape, "height", false, "Height, or how far a line goes down; 100 when left out" );
	with_text ( shape, "color", false, "Color, for example #e6c34a" );
	with_number ( shape, "stroke_width", false, "Outline width in pixels; 6 when left out" );
	with_flag ( shape, "filled", false, "true fills a rectangle or ellipse instead of outlining it" );
	with_text ( shape, "name", false, "Layer name" );

	action& erase = registry_add ( "draw_erase", "Erase drawing", "Layer", "Erases along the points you give on a layer's painting, like the eraser brush.", draw_erase, true );

	with_text ( erase, "comp", false, "Composition name; the open one when left out" );
	with_text ( erase, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( erase, "points", true, "x,y pairs in the layer's own pixels, separated by semicolons" );
	with_number ( erase, "size", false, "Eraser diameter in pixels; 20 when left out" );

	action& clear = registry_add ( "draw_clear", "Clear drawing", "Layer", "Removes every painted, cloned and erased stroke from a layer.", draw_clear, true );

	with_text ( clear, "comp", false, "Composition name; the open one when left out" );
	with_text ( clear, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
}