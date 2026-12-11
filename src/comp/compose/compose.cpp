#include "comp/compose/compose.h"
#include "comp/letters/letters.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const comp::layer* comp::compose_layer ( const composition& in, uint64_t id ) {
	for ( const layer& each : in.layers )
		if ( each.id == id )
			return &each;

	return nullptr;
}

void comp::layer_value ( const layer& which, const char* name, double time, float* out ) {
	const property* found = layer_property ( which, name );

	if ( found )
		property_at ( *found, time, out );
}

draw::affine comp::layer_place ( const composition& in, const layer& which, double time, int32_t depth ) {
	float anchor [ 4 ] = { };
	float position [ 4 ] = { };
	float scale [ 4 ] = { 100.0f, 100.0f, 100.0f, 0.0f };
	float rotation [ 4 ] = { };

	layer_value ( which, "anchor", time, anchor );
	layer_value ( which, "position", time, position );
	layer_value ( which, "scale", time, scale );
	layer_value ( which, "rotation", time, rotation );

	draw::affine made = draw::affine_join ( draw::affine_move ( position [ 0 ], position [ 1 ] ), draw::affine_join ( draw::affine_turn ( rotation [ 0 ] ), draw::affine_join ( draw::affine_scale ( scale [ 0 ] / 100.0f, scale [ 1 ] / 100.0f ), draw::affine_move ( -anchor [ 0 ], -anchor [ 1 ] ) ) ) );
	const layer* parent = which.parent && depth < 64 ? compose_layer ( in, which.parent ) : nullptr;

	if ( parent )
		made = draw::affine_join ( layer_place ( in, *parent, time, depth + 1 ), made );

	return made;
}

bool comp::layer_drawn ( const composition& in, const layer& which, double time ) {
	bool any_solo = false;

	for ( const layer& each : in.layers )
		if ( each.solo )
			any_solo = true;

	return layer_live ( which, time ) && ( !any_solo || which.solo );
}

float comp::layer_opacity ( const layer& which, double time ) {
	float value [ 4 ] = { 100.0f, 0.0f, 0.0f, 0.0f };

	layer_value ( which, "opacity", time, value );

	return base::clamp ( value [ 0 ] / 100.0f, 0.0f, 1.0f );
}

bool comp::layer_outline ( const layer& which, double time, draw::outline& out ) {
	draw::outline_clear ( out );

	if ( which.kind == layer_kind::SOLID ) {
		draw::outline_rect ( out, 0.0f, 0.0f, which.width, which.height, 0.0f );

		return true;
	}

	if ( which.kind == layer_kind::SHAPE ) {
		float size [ 4 ] = { which.width, which.height, 0.0f, 0.0f };
		float roundness [ 4 ] = { };
		float points [ 4 ] = { 5.0f, 0.0f, 0.0f, 0.0f };
		float inner [ 4 ] = { 50.0f, 0.0f, 0.0f, 0.0f };

		layer_value ( which, "size", time, size );
		layer_value ( which, "roundness", time, roundness );
		layer_value ( which, "points", time, points );
		layer_value ( which, "inner", time, inner );

		if ( size [ 0 ] <= 0.0f || size [ 1 ] <= 0.0f )
			return false;

		if ( which.form.is ( "ellipse" ) )
			draw::outline_ellipse ( out, 0.0f, 0.0f, size [ 0 ] * 0.5f, size [ 1 ] * 0.5f );
		else if ( which.form.is ( "star" ) || which.form.is ( "polygon" ) )
			draw::outline_star ( out, 0.0f, 0.0f, static_cast < int32_t > ( points [ 0 ] + 0.5f ), size [ 0 ] * 0.5f, which.form.is ( "star" ) ? size [ 0 ] * 0.5f * base::clamp ( inner [ 0 ], 1.0f, 100.0f ) / 100.0f : 0.0f );
		else
			draw::outline_rect ( out, -size [ 0 ] * 0.5f, -size [ 1 ] * 0.5f, size [ 0 ], size [ 1 ], roundness [ 0 ] );

		return true;
	}

	if ( which.kind == layer_kind::TEXT ) {
		letters_style style;
		float size [ 4 ] = { 72.0f, 0.0f, 0.0f, 0.0f };
		float tracking [ 4 ] = { };
		float leading [ 4 ] = { 120.0f, 0.0f, 0.0f, 0.0f };

		layer_value ( which, "font_size", time, size );
		layer_value ( which, "tracking", time, tracking );
		layer_value ( which, "leading", time, leading );
		style.size = size [ 0 ];
		style.tracking = tracking [ 0 ];
		style.leading = leading [ 0 ];
		style.align = which.align.is ( "left" ) ? 0 : which.align.is ( "right" ) ? 2 : 1;
		style.bold = which.bold;
		letters_outline ( which.words.get ( ), style, out );

		return !out.ends.empty ( );
	}

	return false;
}

void comp::compose_layer_onto ( const composition& in, const layer& which, double time, draw::canvas& out, draw::canvas& spare ) {
	draw::outline shape;
	draw::outline edge;
	draw::cover covered;
	draw::affine place = layer_place ( in, which, time );
	draw::blend_mode mode = static_cast < draw::blend_mode > ( base::clamp ( which.blend, 0, draw::blend_count - 1 ) );
	float opacity = layer_opacity ( which, time );
	float fill [ 4 ] = { which.color [ 0 ], which.color [ 1 ], which.color [ 2 ], which.color [ 3 ] };
	float stroke [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
	float stroke_width [ 4 ] = { };
	uint32_t seed = static_cast < uint32_t > ( time * in.rate + 0.5 ) + static_cast < uint32_t > ( which.id ) * 977u;

	if ( opacity <= 0.0f || !layer_outline ( which, time, shape ) )
		return;

	layer_value ( which, "fill", time, fill );
	layer_value ( which, "stroke", time, stroke );
	layer_value ( which, "stroke_width", time, stroke_width );

	bool lined = stroke_width [ 0 ] > 0.0f && stroke [ 3 ] > 0.0f;

	if ( lined )
		draw::outline_stroke ( shape, stroke_width [ 0 ], edge );

	draw::outline_place ( shape, place );
	draw::outline_place ( edge, place );

	if ( !lined ) {
		draw::outline_cover ( shape, out.width, out.height, covered );
		draw::canvas_cover ( out, covered, fill, opacity, mode, seed );

		return;
	}

	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

	draw::canvas_size ( spare, out.width, out.height );
	draw::canvas_clear ( spare, clear );
	draw::outline_cover ( shape, out.width, out.height, covered );
	draw::canvas_cover ( spare, covered, fill, 1.0f, draw::blend_mode::NORMAL, seed );
	draw::outline_cover_union ( edge, out.width, out.height, covered );
	draw::canvas_cover ( spare, covered, stroke, 1.0f, draw::blend_mode::NORMAL, seed );
	draw::canvas_merge ( out, spare, opacity, mode, seed );
}

void comp::compose_frame ( const composition& in, double time, draw::canvas& out ) {
	draw::canvas spare;

	draw::canvas_size ( out, in.width, in.height );
	draw::canvas_clear ( out, in.background );

	for ( int32_t i = in.layers.count ( ) - 1; i >= 0; i-- )
		if ( layer_drawn ( in, in.layers [ i ], time ) )
			compose_layer_onto ( in, in.layers [ i ], time, out, spare );
}