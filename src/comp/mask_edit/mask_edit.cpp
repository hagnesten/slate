#include "comp/mask_edit/mask_edit.h"
#include "comp/property/property.h"
#include "base/math/math.h"

void comp::mask_points ( const mask& from, double time, bezier& out ) {
	float x = mask_value ( from, "position", time, 0 );
	float y = mask_value ( from, "position", time, 1 );

	out = bezier ( );

	if ( from.form.is ( "path" ) ) {
		mask_path_at ( from, time, out );

		for ( int32_t i = 0; i < bezier_count ( out ); i++ ) {
			out.values [ i * 6 ] += x;
			out.values [ i * 6 + 1 ] += y;
		}

		return;
	}

	float half_w = mask_value ( from, "size", time, 0 ) * 0.5f;
	float half_h = mask_value ( from, "size", time, 1 ) * 0.5f;

	if ( from.form.is ( "ellipse" ) ) {
		float kx = half_w * mask_circle_kappa;
		float ky = half_h * mask_circle_kappa;
		const float points [ 24 ] = { x, y - half_h, -kx, 0.0f, kx, 0.0f, x + half_w, y, 0.0f, -ky, 0.0f, ky, x, y + half_h, kx, 0.0f, -kx, 0.0f, x - half_w, y, 0.0f, ky, 0.0f, -ky };

		for ( float value : points )
			out.values.push ( value );

		return;
	}

	const float corners [ 8 ] = { x - half_w, y - half_h, x + half_w, y - half_h, x + half_w, y + half_h, x - half_w, y + half_h };

	for ( int32_t i = 0; i < 4; i++ ) {
		out.values.push ( corners [ i * 2 ] );
		out.values.push ( corners [ i * 2 + 1 ] );

		for ( int32_t k = 0; k < 4; k++ )
			out.values.push ( 0.0f );
	}
}

void comp::mask_store ( mask& into, double time, const bezier& absolute ) {
	property* place = mask_property ( into, "position" );

	if ( !into.form.is ( "path" ) ) {
		float zero [ 4 ] = { };

		into.form = base::text ( "path" );
		into.shapes.clear ( );

		if ( place ) {
			place->keys.clear ( );
			place->expression = base::text ( );
			property_set ( *place, zero );
		}

		into.path = absolute;

		return;
	}

	float x = mask_value ( into, "position", time, 0 );
	float y = mask_value ( into, "position", time, 1 );
	bezier local = absolute;

	for ( int32_t i = 0; i < bezier_count ( local ); i++ ) {
		local.values [ i * 6 ] -= x;
		local.values [ i * 6 + 1 ] -= y;
	}

	if ( into.shapes.empty ( ) ) {
		into.path = local;

		return;
	}

	mask_set_shape ( into, time, local );
	into.path.closed = local.closed;

	for ( mask_shape& each : into.shapes )
		each.path.closed = local.closed;
}

void comp::bezier_point ( const bezier& path, int32_t segment, float t, float& x, float& y ) {
	int32_t count = bezier_count ( path );
	const float* a = path.values.data ( ) + segment * 6;
	const float* b = path.values.data ( ) + ( ( segment + 1 ) % count ) * 6;
	float u = 1.0f - t;
	float p1x = a [ 0 ] + a [ 4 ];
	float p1y = a [ 1 ] + a [ 5 ];
	float p2x = b [ 0 ] + b [ 2 ];
	float p2y = b [ 1 ] + b [ 3 ];

	x = u * u * u * a [ 0 ] + 3.0f * u * u * t * p1x + 3.0f * u * t * t * p2x + t * t * t * b [ 0 ];
	y = u * u * u * a [ 1 ] + 3.0f * u * u * t * p1y + 3.0f * u * t * t * p2y + t * t * t * b [ 1 ];
}

void comp::bezier_split ( bezier& path, int32_t segment, float t ) {
	int32_t count = bezier_count ( path );

	if ( count < 2 || segment < 0 || segment >= count || ( !path.closed && segment >= count - 1 ) )
		return;

	int32_t next = ( segment + 1 ) % count;
	float* a = path.values.data ( ) + segment * 6;
	float* b = path.values.data ( ) + next * 6;
	float p0 [ 2 ] = { a [ 0 ], a [ 1 ] };
	float p1 [ 2 ] = { a [ 0 ] + a [ 4 ], a [ 1 ] + a [ 5 ] };
	float p2 [ 2 ] = { b [ 0 ] + b [ 2 ], b [ 1 ] + b [ 3 ] };
	float p3 [ 2 ] = { b [ 0 ], b [ 1 ] };
	float q0 [ 2 ];
	float q1 [ 2 ];
	float q2 [ 2 ];
	float r0 [ 2 ];
	float r1 [ 2 ];
	float s [ 2 ];

	for ( int32_t c = 0; c < 2; c++ ) {
		q0 [ c ] = base::mix ( p0 [ c ], p1 [ c ], t );
		q1 [ c ] = base::mix ( p1 [ c ], p2 [ c ], t );
		q2 [ c ] = base::mix ( p2 [ c ], p3 [ c ], t );
		r0 [ c ] = base::mix ( q0 [ c ], q1 [ c ], t );
		r1 [ c ] = base::mix ( q1 [ c ], q2 [ c ], t );
		s [ c ] = base::mix ( r0 [ c ], r1 [ c ], t );
	}

	bool straight = a [ 4 ] == 0.0f && a [ 5 ] == 0.0f && b [ 2 ] == 0.0f && b [ 3 ] == 0.0f;
	float made [ 6 ] = { s [ 0 ], s [ 1 ], straight ? 0.0f : r0 [ 0 ] - s [ 0 ], straight ? 0.0f : r0 [ 1 ] - s [ 1 ], straight ? 0.0f : r1 [ 0 ] - s [ 0 ], straight ? 0.0f : r1 [ 1 ] - s [ 1 ] };

	if ( !straight ) {
		a [ 4 ] = q0 [ 0 ] - p0 [ 0 ];
		a [ 5 ] = q0 [ 1 ] - p0 [ 1 ];
		b [ 2 ] = q2 [ 0 ] - p3 [ 0 ];
		b [ 3 ] = q2 [ 1 ] - p3 [ 1 ];
	}

	int32_t at = ( segment + 1 ) * 6;

	for ( int32_t k = 0; k < 6; k++ )
		path.values.insert ( at + k, made [ k ] );
}

bool comp::bezier_nearest ( const bezier& path, float x, float y, float reach, int32_t& segment, float& t ) {
	int32_t count = bezier_count ( path );
	int32_t segments = path.closed ? count : count - 1;
	float best = reach * reach;
	bool found = false;

	for ( int32_t i = 0; i < segments && count >= 2; i++ ) {
		for ( int32_t k = 1; k < mask_segment_steps; k++ ) {
			float at = static_cast < float > ( k ) / static_cast < float > ( mask_segment_steps );
			float px = 0.0f;
			float py = 0.0f;

			bezier_point ( path, i, at, px, py );

			float gap = ( px - x ) * ( px - x ) + ( py - y ) * ( py - y );

			if ( gap <= best ) {
				best = gap;
				segment = i;
				t = at;
				found = true;
			}
		}
	}

	return found;
}

int32_t comp::bezier_vertex_near ( const bezier& path, float x, float y, float reach ) {
	int32_t count = bezier_count ( path );
	int32_t best = -1;
	float closest = reach * reach;

	for ( int32_t i = 0; i < count; i++ ) {
		float dx = path.values [ i * 6 ] - x;
		float dy = path.values [ i * 6 + 1 ] - y;

		if ( dx * dx + dy * dy <= closest ) {
			closest = dx * dx + dy * dy;
			best = i;
		}
	}

	return best;
}

void comp::bezier_set_part ( bezier& path, int32_t index, point_part part, float x, float y, bool linked ) {
	if ( index < 0 || index >= bezier_count ( path ) )
		return;

	float* p = path.values.data ( ) + index * 6;

	if ( part == point_part::VERTEX ) {
		p [ 0 ] = x;
		p [ 1 ] = y;

		return;
	}

	int32_t own = part == point_part::IN ? 2 : 4;
	int32_t other = part == point_part::IN ? 4 : 2;

	p [ own ] = x - p [ 0 ];
	p [ own + 1 ] = y - p [ 1 ];

	if ( linked ) {
		float length = base::root ( p [ other ] * p [ other ] + p [ other + 1 ] * p [ other + 1 ] );
		float mine = base::root ( p [ own ] * p [ own ] + p [ own + 1 ] * p [ own + 1 ] );

		if ( length <= 0.0f )
			length = mine;

		if ( mine > 0.0f ) {
			p [ other ] = -p [ own ] / mine * length;
			p [ other + 1 ] = -p [ own + 1 ] / mine * length;
		}
	}
}

void comp::bezier_remove ( bezier& path, int32_t index ) {
	if ( index < 0 || index >= bezier_count ( path ) )
		return;

	for ( int32_t k = 0; k < 6; k++ )
		path.values.remove_at ( index * 6 );
}