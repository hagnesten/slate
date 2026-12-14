#include "comp/handles/handles.h"
#include "comp/compose/compose.h"
#include "comp/layer/layer.h"
#include "comp/property/property.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const char* const comp::handle_names [ handle_count ] = { "none", "move", "anchor", "rotate", "top_left", "top", "top_right", "right", "bottom_right", "bottom", "bottom_left", "left" };

bool comp::handle_find ( const char* name, handle_kind& out ) {
	for ( int32_t i = 1; i < handle_count; i++ ) {
		if ( base::equal ( name, handle_names [ i ] ) ) {
			out = static_cast < handle_kind > ( i );

			return true;
		}
	}

	return false;
}

bool comp::handle_able ( const layer& which ) {
	return !which.deep && which.kind != layer_kind::CAMERA && which.kind != layer_kind::LIGHT && which.kind != layer_kind::AUDIO;
}

float comp::handle_width ( const layer& which ) {
	const property* size = which.kind == layer_kind::SHAPE ? layer_property ( which, "size" ) : nullptr;
	float wide = size ? size->value [ 0 ] : which.width;

	return wide > 0.0f ? wide : 100.0f;
}

float comp::handle_height ( const layer& which ) {
	const property* size = which.kind == layer_kind::SHAPE ? layer_property ( which, "size" ) : nullptr;
	float tall = size ? size->value [ 1 ] : which.height;

	return tall > 0.0f ? tall : 100.0f;
}

void comp::handle_spot ( const layer& which, handle_kind kind, float& x, float& y ) {
	const float across [ handle_count ] = { 0.5f, 0.5f, 0.5f, 0.5f, 0.0f, 0.5f, 1.0f, 1.0f, 1.0f, 0.5f, 0.0f, 0.0f };
	const float down [ handle_count ] = { 0.5f, 0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 0.0f, 0.5f, 1.0f, 1.0f, 1.0f, 0.5f };
	bool centered = which.kind == layer_kind::SHAPE || which.kind == layer_kind::TEXT;
	float wide = handle_width ( which );
	float tall = handle_height ( which );
	int32_t at = base::clamp ( static_cast < int32_t > ( kind ), 0, handle_count - 1 );

	x = ( across [ at ] - ( centered ? 0.5f : 0.0f ) ) * wide;
	y = ( down [ at ] - ( centered ? 0.5f : 0.0f ) ) * tall;
}

void comp::grip_read ( const composition& in, const layer& which, double time, grip& out ) {
	out = grip ( );
	layer_value ( in, which, "position", time, out.position );
	layer_value ( in, which, "anchor", time, out.anchor );
	layer_value ( in, which, "scale", time, out.scale );
	layer_value ( in, which, "rotation", time, out.rotation );
}

draw::affine comp::handle_parent ( const composition& in, const layer& which, double time ) {
	const layer* parent = which.parent ? compose_layer ( in, which.parent ) : nullptr;

	return parent ? layer_place ( in, *parent, time ) : draw::affine ( );
}

void comp::handle_to_parent ( const composition& in, const layer& which, double time, float comp_x, float comp_y, float& x, float& y ) {
	draw::affine inverse;

	x = comp_x;
	y = comp_y;

	if ( draw::affine_invert ( handle_parent ( in, which, time ), inverse ) )
		draw::affine_apply ( inverse, comp_x, comp_y, x, y );
}

void comp::handle_move ( const composition& in, const layer& which, double time, const grip& start, handle_kind kind, float from_x, float from_y, float to_x, float to_y, bool even, grip& out ) {
	float ax = 0.0f;
	float ay = 0.0f;
	float bx = 0.0f;
	float by = 0.0f;
	float turn = start.rotation [ 0 ] * base::pi / 180.0f;
	float cos_r = base::cosine ( turn );
	float sin_r = base::sine ( turn );

	handle_to_parent ( in, which, time, from_x, from_y, ax, ay );
	handle_to_parent ( in, which, time, to_x, to_y, bx, by );
	out = start;

	if ( kind == handle_kind::MOVE ) {
		float dx = bx - ax;
		float dy = by - ay;

		if ( even && base::absolute ( dx ) >= base::absolute ( dy ) )
			dy = 0.0f;
		else if ( even )
			dx = 0.0f;

		out.position [ 0 ] = start.position [ 0 ] + dx;
		out.position [ 1 ] = start.position [ 1 ] + dy;

		return;
	}

	float sx = base::absolute ( start.scale [ 0 ] ) > 0.0001f ? start.scale [ 0 ] / 100.0f : 0.0001f;
	float sy = base::absolute ( start.scale [ 1 ] ) > 0.0001f ? start.scale [ 1 ] / 100.0f : 0.0001f;

	if ( kind == handle_kind::ANCHOR ) {
		float dx = bx - ax;
		float dy = by - ay;
		float lx = ( cos_r * dx + sin_r * dy ) / sx;
		float ly = ( -sin_r * dx + cos_r * dy ) / sy;

		out.anchor [ 0 ] = start.anchor [ 0 ] + lx;
		out.anchor [ 1 ] = start.anchor [ 1 ] + ly;
		out.position [ 0 ] = start.position [ 0 ] + dx;
		out.position [ 1 ] = start.position [ 1 ] + dy;

		return;
	}

	if ( kind == handle_kind::ROTATE ) {
		float before = base::angle_of ( ay - start.position [ 1 ], ax - start.position [ 0 ] );
		float after = base::angle_of ( by - start.position [ 1 ], bx - start.position [ 0 ] );
		float degrees = ( after - before ) * 180.0f / base::pi;
		float total = start.rotation [ 0 ] + degrees;

		if ( even )
			total = base::round ( total / 45.0f ) * 45.0f;

		out.rotation [ 0 ] = total;

		return;
	}

	if ( kind < handle_kind::TOP_LEFT )
		return;

	float hx = 0.0f;
	float hy = 0.0f;
	float dx = bx - start.position [ 0 ];
	float dy = by - start.position [ 1 ];
	float lx = cos_r * dx + sin_r * dy;
	float ly = -sin_r * dx + cos_r * dy;

	handle_spot ( which, kind, hx, hy );

	float reach_x = hx - start.anchor [ 0 ];
	float reach_y = hy - start.anchor [ 1 ];
	bool across = kind != handle_kind::TOP && kind != handle_kind::BOTTOM && base::absolute ( reach_x ) > 0.5f;
	bool down = kind != handle_kind::LEFT && kind != handle_kind::RIGHT && base::absolute ( reach_y ) > 0.5f;
	float new_x = across ? lx / reach_x * 100.0f : start.scale [ 0 ];
	float new_y = down ? ly / reach_y * 100.0f : start.scale [ 1 ];

	if ( even && across && down ) {
		float ratio_x = new_x / ( start.scale [ 0 ] != 0.0f ? start.scale [ 0 ] : 1.0f );
		float ratio_y = new_y / ( start.scale [ 1 ] != 0.0f ? start.scale [ 1 ] : 1.0f );
		float ratio = base::absolute ( ratio_x ) >= base::absolute ( ratio_y ) ? ratio_x : ratio_y;

		new_x = start.scale [ 0 ] * ratio;
		new_y = start.scale [ 1 ] * ratio;
	}

	out.scale [ 0 ] = new_x;
	out.scale [ 1 ] = new_y;
}

void comp::grip_write ( composition& in, layer& which, const grip& values ) {
	const char* names [ 4 ] = { "position", "anchor", "scale", "rotation" };
	const float* parts [ 4 ] = { values.position, values.anchor, values.scale, values.rotation };

	for ( int32_t i = 0; i < 4; i++ ) {
		property* on = layer_property ( which, names [ i ] );
		float now [ 4 ] = { };

		if ( !on || !on->expression.empty ( ) )
			continue;

		property_at ( *on, in.time, now );

		bool same = true;

		for ( int32_t c = 0; c < on->size && c < 4; c++ )
			same = same && now [ c ] == parts [ i ] [ c ];

		if ( same )
			continue;

		float value [ 4 ] = { };

		for ( int32_t c = 0; c < on->size && c < 4; c++ )
			value [ c ] = parts [ i ] [ c ];

		if ( on->keys.empty ( ) )
			property_set ( *on, value );
		else
			property_set_key ( *on, in.time, value );
	}
}

comp::handle_kind comp::handle_hit ( const composition& in, const layer& which, double time, float comp_x, float comp_y, float reach, float turn_reach ) {
	draw::affine place = layer_place ( in, which, time );
	draw::affine inverse;

	for ( int32_t i = static_cast < int32_t > ( handle_kind::TOP_LEFT ); i < handle_count; i++ ) {
		float lx = 0.0f;
		float ly = 0.0f;
		float sx = 0.0f;
		float sy = 0.0f;

		handle_spot ( which, static_cast < handle_kind > ( i ), lx, ly );
		draw::affine_apply ( place, lx, ly, sx, sy );

		if ( base::absolute ( comp_x - sx ) <= reach && base::absolute ( comp_y - sy ) <= reach )
			return static_cast < handle_kind > ( i );
	}

	if ( !draw::affine_invert ( place, inverse ) )
		return handle_kind::NONE;

	float lx = 0.0f;
	float ly = 0.0f;
	float left = 0.0f;
	float top = 0.0f;
	float right = 0.0f;
	float bottom = 0.0f;

	draw::affine_apply ( inverse, comp_x, comp_y, lx, ly );
	handle_spot ( which, handle_kind::TOP_LEFT, left, top );
	handle_spot ( which, handle_kind::BOTTOM_RIGHT, right, bottom );

	if ( lx >= left && lx <= right && ly >= top && ly <= bottom )
		return handle_kind::MOVE;

	for ( int32_t i = 0; i < 4; i++ ) {
		const handle_kind corners [ 4 ] = { handle_kind::TOP_LEFT, handle_kind::TOP_RIGHT, handle_kind::BOTTOM_RIGHT, handle_kind::BOTTOM_LEFT };
		float cx = 0.0f;
		float cy = 0.0f;
		float sx = 0.0f;
		float sy = 0.0f;

		handle_spot ( which, corners [ i ], cx, cy );
		draw::affine_apply ( place, cx, cy, sx, sy );

		if ( ( comp_x - sx ) * ( comp_x - sx ) + ( comp_y - sy ) * ( comp_y - sy ) <= turn_reach * turn_reach )
			return handle_kind::ROTATE;
	}

	return handle_kind::NONE;
}

comp::layer* comp::handle_pick ( composition& in, double time, float comp_x, float comp_y ) {
	for ( layer& each : in.layers ) {
		if ( !handle_able ( each ) || each.locked || !each.shown || !layer_drawn ( in, each, time ) )
			continue;

		draw::affine inverse;
		float lx = 0.0f;
		float ly = 0.0f;
		float left = 0.0f;
		float top = 0.0f;
		float right = 0.0f;
		float bottom = 0.0f;

		if ( !draw::affine_invert ( layer_place ( in, each, time ), inverse ) )
			continue;

		draw::affine_apply ( inverse, comp_x, comp_y, lx, ly );
		handle_spot ( each, handle_kind::TOP_LEFT, left, top );
		handle_spot ( each, handle_kind::BOTTOM_RIGHT, right, bottom );

		if ( lx >= left && lx <= right && ly >= top && ly <= bottom )
			return &each;
	}

	return nullptr;
}