#include "comp/compose/compose.h"
#include "base/math/math.h"

const comp::layer* comp::compose_layer ( const composition& in, uint64_t id ) {
	for ( const layer& each : in.layers )
		if ( each.id == id )
			return &each;

	return nullptr;
}

draw::affine comp::layer_place ( const composition& in, const layer& which, double time, int32_t depth ) {
	float anchor [ 4 ] = { };
	float position [ 4 ] = { };
	float scale [ 4 ] = { 100.0f, 100.0f, 100.0f, 0.0f };
	float rotation [ 4 ] = { };
	const property* found = layer_property ( which, "anchor" );

	if ( found )
		property_at ( *found, time, anchor );

	found = layer_property ( which, "position" );

	if ( found )
		property_at ( *found, time, position );

	found = layer_property ( which, "scale" );

	if ( found )
		property_at ( *found, time, scale );

	found = layer_property ( which, "rotation" );

	if ( found )
		property_at ( *found, time, rotation );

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
	const property* found = layer_property ( which, "opacity" );
	float value [ 4 ] = { 100.0f, 0.0f, 0.0f, 0.0f };

	if ( found )
		property_at ( *found, time, value );

	return base::clamp ( value [ 0 ] / 100.0f, 0.0f, 1.0f );
}

void comp::compose_frame ( const composition& in, double time, draw::canvas& out ) {
	draw::canvas_size ( out, in.width, in.height );
	draw::canvas_clear ( out, in.background );

	for ( int32_t i = in.layers.count ( ) - 1; i >= 0; i-- ) {
		const layer& each = in.layers [ i ];

		if ( each.kind != layer_kind::SOLID || !layer_drawn ( in, each, time ) )
			continue;

		draw::canvas_quad ( out, layer_place ( in, each, time ), each.width, each.height, each.color, layer_opacity ( each, time ) );
	}
}