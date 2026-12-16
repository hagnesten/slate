#include "media/video/avc_encode/avc_search/avc_search.h"
#include "media/video/avc_encode/avc_quant/avc_quant.h"
#include "media/video/avc/avc_build/avc_build.h"
#include "base/math/math.h"

int32_t media::avc_vector_bits ( int32_t value ) {
	uint32_t code = value <= 0 ? static_cast < uint32_t > ( -2 * value ) : static_cast < uint32_t > ( 2 * value - 1 );
	int32_t length = 1;

	for ( code++; code > 1; code >>= 1 )
		length += 2;

	return length;
}

int32_t media::avc_whole_sad ( const avc_frame& frame, const int32_t* source, int32_t px, int32_t py, int32_t dx, int32_t dy, int32_t limit ) {
	avc_area area;

	area.w = 16;
	area.h = 16;

	return avc_area_sad ( frame, source, area, px, py, dx, dy, limit );
}

int32_t media::avc_area_sad ( const avc_frame& frame, const int32_t* source, const avc_area& area, int32_t px, int32_t py, int32_t dx, int32_t dy, int32_t limit ) {
	const uint16_t* plane = frame.planes [ 0 ].data ( );
	int32_t total = 0;

	if ( px + area.x + dx >= 0 && py + area.y + dy >= 0 && px + area.x + area.w + dx <= frame.width && py + area.y + area.h + dy <= frame.height ) {
		for ( int32_t y = area.y; y < area.y + area.h && total < limit; y++ ) {
			const uint16_t* row = plane + static_cast < int64_t > ( py + y + dy ) * frame.width + px + area.x + dx;
			const int32_t* wanted = source + y * 16 + area.x;
			int32_t line = 0;

			for ( int32_t x = 0; x < area.w; x++ ) {
				int32_t difference = wanted [ x ] - row [ x ];

				line += difference < 0 ? -difference : difference;
			}

			total += line;
		}

		return total;
	}

	for ( int32_t y = area.y; y < area.y + area.h && total < limit; y++ ) {
		int32_t row = base::clamp ( py + y + dy, 0, frame.height - 1 ) * frame.width;

		for ( int32_t x = area.x; x < area.x + area.w; x++ ) {
			int32_t difference = source [ y * 16 + x ] - plane [ row + base::clamp ( px + x + dx, 0, frame.width - 1 ) ];

			total += difference < 0 ? -difference : difference;
		}
	}

	return total;
}

void media::avc_predict16 ( const avc_frame& frame, int32_t px, int32_t py, int32_t mx, int32_t my, int32_t* out ) {
	avc_luma_area ( frame, px + ( mx >> 2 ), py + ( my >> 2 ), 16, 16, mx & 3, my & 3, 8, out );
}

int32_t media::avc_area_cost ( const avc_frame& frame, const int32_t* source, const avc_area& area, int32_t px, int32_t py, int32_t mx, int32_t my, int32_t pmx, int32_t pmy, int32_t lambda ) {
	int32_t prediction [ 256 ];
	int32_t wanted [ 256 ];

	avc_luma_area ( frame, px + area.x + ( mx >> 2 ), py + area.y + ( my >> 2 ), area.w, area.h, mx & 3, my & 3, 8, prediction );

	for ( int32_t y = 0; y < area.h; y++ )
		for ( int32_t x = 0; x < area.w; x++ )
			wanted [ y * area.w + x ] = source [ ( area.y + y ) * 16 + area.x + x ];

	return avc_satd ( wanted, prediction, area.w, area.h ) + lambda * ( avc_vector_bits ( mx - pmx ) + avc_vector_bits ( my - pmy ) );
}

int32_t media::avc_quarter_cost ( const avc_frame& frame, const int32_t* source, int32_t px, int32_t py, int32_t mx, int32_t my, int32_t pmx, int32_t pmy, int32_t lambda ) {
	avc_area area;

	area.w = 16;
	area.h = 16;

	return avc_area_cost ( frame, source, area, px, py, mx, my, pmx, pmy, lambda );
}

void media::avc_search_area ( const avc_frame& frame, const int32_t* source, const avc_area& area, int32_t px, int32_t py, int32_t pmx, int32_t pmy, int32_t lambda, int32_t range, avc_motion_result& best ) {
	const int32_t steps [ 4 ] [ 2 ] = { { 0, -1 }, { -1, 0 }, { 1, 0 }, { 0, 1 } };
	int32_t starts [ 2 ] [ 2 ] = { { ( pmx + 2 ) >> 2, ( pmy + 2 ) >> 2 }, { 0, 0 } };
	int32_t best_x = 0;
	int32_t best_y = 0;
	int32_t best_cost = 0x7FFFFFFF;

	for ( int32_t s = 0; s < 2; s++ ) {
		int32_t x = base::clamp ( starts [ s ] [ 0 ], -range, range );
		int32_t y = base::clamp ( starts [ s ] [ 1 ], -range, range );
		int32_t cost = avc_area_sad ( frame, source, area, px, py, x, y, best_cost ) + lambda * ( avc_vector_bits ( x * 4 - pmx ) + avc_vector_bits ( y * 4 - pmy ) );

		if ( cost < best_cost ) {
			best_cost = cost;
			best_x = x;
			best_y = y;
		}
	}

	for ( int32_t size = 8; size >= 1; size >>= 1 ) {
		for ( int32_t guard = 0; guard < 64; guard++ ) {
			int32_t center_x = best_x;
			int32_t center_y = best_y;

			for ( int32_t k = 0; k < 4; k++ ) {
				int32_t x = center_x + steps [ k ] [ 0 ] * size;
				int32_t y = center_y + steps [ k ] [ 1 ] * size;

				if ( x < -range || x > range || y < -range || y > range )
					continue;

				int32_t cost = avc_area_sad ( frame, source, area, px, py, x, y, best_cost ) + lambda * ( avc_vector_bits ( x * 4 - pmx ) + avc_vector_bits ( y * 4 - pmy ) );

				if ( cost < best_cost ) {
					best_cost = cost;
					best_x = x;
					best_y = y;
				}
			}

			if ( best_x == center_x && best_y == center_y )
				break;
		}
	}

	int32_t qx = best_x * 4;
	int32_t qy = best_y * 4;
	int32_t quarter_best = avc_area_cost ( frame, source, area, px, py, qx, qy, pmx, pmy, lambda );

	for ( int32_t size = 2; size >= 1; size-- ) {
		int32_t center_x = qx;
		int32_t center_y = qy;

		for ( int32_t k = 0; k < 4; k++ ) {
			int32_t x = center_x + steps [ k ] [ 0 ] * size;
			int32_t y = center_y + steps [ k ] [ 1 ] * size;
			int32_t cost = avc_area_cost ( frame, source, area, px, py, x, y, pmx, pmy, lambda );

			if ( cost < quarter_best ) {
				quarter_best = cost;
				qx = x;
				qy = y;
			}
		}
	}

	best.mx = qx;
	best.my = qy;
	best.cost = quarter_best;
}

void media::avc_search16 ( const avc_frame& frame, const int32_t* source, int32_t px, int32_t py, int32_t pmx, int32_t pmy, int32_t lambda, int32_t range, avc_motion_result& best ) {
	avc_area area;

	area.w = 16;
	area.h = 16;
	avc_search_area ( frame, source, area, px, py, pmx, pmy, lambda, range, best );
}