#include "comp/snap/snap.h"
#include "comp/handles/handles.h"
#include "comp/compose/compose.h"
#include "base/math/math.h"

void comp::layer_bounds ( const composition& in, const layer& which, double time, float* box ) {
	const handle_kind corners [ 4 ] = { handle_kind::TOP_LEFT, handle_kind::TOP_RIGHT, handle_kind::BOTTOM_RIGHT, handle_kind::BOTTOM_LEFT };
	draw::affine place = layer_place ( in, which, time );

	box [ 0 ] = 1.0e30f;
	box [ 1 ] = 1.0e30f;
	box [ 2 ] = -1.0e30f;
	box [ 3 ] = -1.0e30f;

	for ( handle_kind corner : corners ) {
		float lx = 0.0f;
		float ly = 0.0f;
		float x = 0.0f;
		float y = 0.0f;

		handle_spot ( in, which, time, corner, lx, ly );
		draw::affine_apply ( place, lx, ly, x, y );
		box [ 0 ] = base::least ( box [ 0 ], x );
		box [ 1 ] = base::least ( box [ 1 ], y );
		box [ 2 ] = base::most ( box [ 2 ], x );
		box [ 3 ] = base::most ( box [ 3 ], y );
	}
}

void comp::snap_targets ( const composition& in, uint64_t skip, double time, const base::list < float >& guides_x, const base::list < float >& guides_y, base::list < float >& xs, base::list < float >& ys ) {
	float wide = static_cast < float > ( in.width );
	float tall = static_cast < float > ( in.height );

	xs.clear ( );
	ys.clear ( );
	xs.push ( 0.0f );
	xs.push ( wide * 0.5f );
	xs.push ( wide );
	ys.push ( 0.0f );
	ys.push ( tall * 0.5f );
	ys.push ( tall );

	for ( float x : guides_x )
		xs.push ( x );

	for ( float y : guides_y )
		ys.push ( y );

	for ( const layer& each : in.layers ) {
		if ( each.id == skip || !handle_able ( each ) || !each.shown || !layer_drawn ( in, each, time ) )
			continue;

		float box [ 4 ];

		layer_bounds ( in, each, time, box );
		xs.push ( box [ 0 ] );
		xs.push ( ( box [ 0 ] + box [ 2 ] ) * 0.5f );
		xs.push ( box [ 2 ] );
		ys.push ( box [ 1 ] );
		ys.push ( ( box [ 1 ] + box [ 3 ] ) * 0.5f );
		ys.push ( box [ 3 ] );
	}
}

void comp::snap_axis ( float low, float high, const base::list < float >& targets, float reach, bool& hit, float& shift, float& line ) {
	const float edges [ 3 ] = { low, ( low + high ) * 0.5f, high };
	float best = reach;

	hit = false;
	shift = 0.0f;

	for ( float edge : edges ) {
		for ( float target : targets ) {
			float gap = target - edge;

			if ( base::absolute ( gap ) <= best ) {
				best = base::absolute ( gap );
				shift = gap;
				line = target;
				hit = true;
			}
		}
	}
}

comp::snap_result comp::snap_box ( const float* box, const base::list < float >& xs, const base::list < float >& ys, float reach ) {
	snap_result made;

	snap_axis ( box [ 0 ], box [ 2 ], xs, reach, made.hit_x, made.dx, made.line_x );
	snap_axis ( box [ 1 ], box [ 3 ], ys, reach, made.hit_y, made.dy, made.line_y );

	return made;
}