#include "comp/operators/operators.h"
#include "base/math/math.h"

float comp::ring_area ( const draw::outline& from, int32_t first, int32_t last ) {
	float area = 0.0f;

	for ( int32_t i = first; i < last; i++ ) {
		int32_t next = i + 1 < last ? i + 1 : first;

		area += from.xs [ i ] * from.ys [ next ] - from.xs [ next ] * from.ys [ i ];
	}

	return area * 0.5f;
}

void comp::path_offset ( draw::outline& path, float amount ) {
	draw::outline kept = path;

	for ( int32_t ring = 0; ring < kept.ends.count ( ); ring++ ) {
		int32_t first = ring > 0 ? kept.ends [ ring - 1 ] : 0;
		int32_t last = kept.ends [ ring ];
		int32_t count = last - first;
		float side = ring_area ( kept, first, last ) >= 0.0f ? 1.0f : -1.0f;

		if ( count < 3 || kept.open [ ring ] )
			continue;

		for ( int32_t i = 0; i < count; i++ ) {
			int32_t at = first + i;
			int32_t before = first + ( i + count - 1 ) % count;
			int32_t after = first + ( i + 1 ) % count;
			float ax = kept.xs [ at ] - kept.xs [ before ];
			float ay = kept.ys [ at ] - kept.ys [ before ];
			float bx = kept.xs [ after ] - kept.xs [ at ];
			float by = kept.ys [ after ] - kept.ys [ at ];
			float la = base::most ( base::root ( ax * ax + ay * ay ), 0.0001f );
			float lb = base::most ( base::root ( bx * bx + by * by ), 0.0001f );
			float edge_x = ay / la * side;
			float edge_y = -ax / la * side;
			float nx = edge_x + by / lb * side;
			float ny = edge_y - bx / lb * side;
			float ln = base::root ( nx * nx + ny * ny );

			if ( ln < 0.0001f )
				continue;

			nx /= ln;
			ny /= ln;

			float miter = amount / base::most ( nx * edge_x + ny * edge_y, 0.25f );

			path.xs [ at ] = kept.xs [ at ] + nx * miter;
			path.ys [ at ] = kept.ys [ at ] + ny * miter;
		}
	}
}

void comp::path_zigzag ( draw::outline& path, float size, int32_t ridges ) {
	draw::outline made;

	if ( ridges < 1 || size == 0.0f )
		return;

	for ( int32_t ring = 0; ring < path.ends.count ( ); ring++ ) {
		int32_t first = ring > 0 ? path.ends [ ring - 1 ] : 0;
		int32_t last = path.ends [ ring ];
		int32_t count = last - first;
		bool open = path.open [ ring ];
		int32_t sides = open ? count - 1 : count;
		int32_t turn = 0;

		for ( int32_t i = 0; i < sides; i++ ) {
			int32_t at = first + i;
			int32_t next = first + ( i + 1 ) % count;
			float dx = path.xs [ next ] - path.xs [ at ];
			float dy = path.ys [ next ] - path.ys [ at ];
			float length = base::root ( dx * dx + dy * dy );
			int32_t steps = base::clamp ( static_cast < int32_t > ( length / 4.0f ), 1, ridges * 2 );
			float nx = length > 0.0001f ? -dy / length : 0.0f;
			float ny = length > 0.0001f ? dx / length : 0.0f;

			for ( int32_t s = 0; s < steps; s++ ) {
				float t = static_cast < float > ( s ) / static_cast < float > ( steps );
				float push = ( turn++ & 1 ) ? size : -size;

				draw::outline_point ( made, path.xs [ at ] + dx * t + nx * push, path.ys [ at ] + dy * t + ny * push );
			}
		}

		if ( open && count > 0 )
			draw::outline_point ( made, path.xs [ last - 1 ], path.ys [ last - 1 ] );

		draw::outline_end ( made, open );
	}

	path = static_cast < draw::outline&& > ( made );
}

void comp::path_twist ( draw::outline& path, float angle ) {
	float reach = 0.0f;

	for ( int32_t i = 0; i < path.xs.count ( ); i++ )
		reach = base::most ( reach, base::root ( path.xs [ i ] * path.xs [ i ] + path.ys [ i ] * path.ys [ i ] ) );

	if ( reach <= 0.0f || angle == 0.0f )
		return;

	for ( int32_t i = 0; i < path.xs.count ( ); i++ ) {
		float x = path.xs [ i ];
		float y = path.ys [ i ];
		float turn = angle * base::pi / 180.0f * base::root ( x * x + y * y ) / reach;
		float c = base::cosine ( turn );
		float s = base::sine ( turn );

		path.xs [ i ] = x * c - y * s;
		path.ys [ i ] = x * s + y * c;
	}
}

void comp::path_wiggle ( draw::outline& path, float size, float detail, double time, uint32_t seed ) {
	if ( size == 0.0f )
		return;

	for ( int32_t i = 0; i < path.xs.count ( ); i++ ) {
		float phase = static_cast < float > ( time ) * base::most ( detail, 0.0f );
		float key = static_cast < float > ( ( static_cast < uint32_t > ( i ) * 2654435761u + seed ) % 1000u ) * 0.01f;

		path.xs [ i ] += base::sine ( phase * 2.0f + key ) * size * 0.6f + base::sine ( phase * 3.1f + key * 1.7f ) * size * 0.4f;
		path.ys [ i ] += base::sine ( phase * 2.3f + key * 2.1f ) * size * 0.6f + base::sine ( phase * 2.7f + key * 0.6f ) * size * 0.4f;
	}
}