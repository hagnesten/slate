#include "media/video/avc/avc_build/avc_build.h"
#include "media/video/avc/avc_macroblock/avc_macroblock.h"
#include "media/video/avc/avc_constants/avc_constants.h"
#include "media/video/avc/avc_reference/avc_reference.h"
#include "media/video/avc/avc_switching/avc_switching.h"
#include "media/video/avc/avc_planes/avc_planes.h"
#include "base/math/math.h"

int32_t media::avc_edge ( const avc_edges& edges, int32_t x, int32_t y ) {
	if ( y < 0 )
		return x < 0 ? edges.corner : edges.top [ x ];

	return edges.left [ y ];
}

int32_t media::avc_clip ( int32_t value, int32_t depth ) {
	int32_t top = ( 1 << depth ) - 1;

	return value < 0 ? 0 : value > top ? top : value;
}

bool media::avc_intra_neighbor ( const avc_decoder& decoder, int32_t address, int32_t x, int32_t y, int32_t width, int32_t height ) {
	int32_t nx = 0;
	int32_t ny = 0;
	int32_t neighbor = avc_locate ( decoder, address, x, y, width, height, nx, ny );

	if ( neighbor < 0 )
		return false;

	if ( neighbor == address || !decoder.set->constrained )
		return true;

	return decoder.blocks [ neighbor ].intra && !( decoder.blocks [ neighbor ].si && !decoder.blocks [ address ].si );
}

int32_t media::avc_edge_sample ( const avc_decoder& decoder, int32_t address, int32_t plane, int32_t x, int32_t y, int32_t width, int32_t height ) {
	int32_t nx = 0;
	int32_t ny = 0;
	int32_t neighbor = avc_locate ( decoder, address, x, y, width, height, nx, ny );

	return decoder.store [ decoder.current ].planes [ avc_plane_index ( decoder, plane ) ] [ avc_sample_at ( decoder, neighbor < 0 ? address : neighbor, plane, nx, ny ) ];
}

void media::avc_gather ( const avc_decoder& decoder, int32_t address, int32_t plane, int32_t bx, int32_t by, int32_t size_w, int32_t size_h, bool right_open, avc_edges& into ) {
	bool chroma = plane > 0 && decoder.sequence->chroma != 3;
	int32_t mb_w = chroma ? avc_chroma_width ( decoder ) : 16;
	int32_t mb_h = chroma ? avc_chroma_height ( decoder ) : 16;

	into = avc_edges { };
	into.has_top = avc_intra_neighbor ( decoder, address, bx, by - 1, mb_w, mb_h );
	into.has_left = true;

	for ( int32_t y = 0; y < size_h; y++ ) {
		into.left_open [ y ] = avc_intra_neighbor ( decoder, address, bx - 1, by + y, mb_w, mb_h );
		into.has_left = into.has_left && into.left_open [ y ];
	}
	into.has_corner = avc_intra_neighbor ( decoder, address, bx - 1, by - 1, mb_w, mb_h );
	into.has_right = right_open && avc_intra_neighbor ( decoder, address, bx + size_w, by - 1, mb_w, mb_h );

	for ( int32_t x = 0; into.has_top && x < size_w; x++ )
		into.top [ x ] = avc_edge_sample ( decoder, address, plane, bx + x, by - 1, mb_w, mb_h );

	for ( int32_t x = size_w; into.has_top && x < size_w * 2 && size_w <= 8; x++ )
		into.top [ x ] = into.has_right ? avc_edge_sample ( decoder, address, plane, bx + x, by - 1, mb_w, mb_h ) : into.top [ size_w - 1 ];

	for ( int32_t y = 0; y < size_h; y++ )
		if ( into.left_open [ y ] )
			into.left [ y ] = avc_edge_sample ( decoder, address, plane, bx - 1, by + y, mb_w, mb_h );

	if ( into.has_corner )
		into.corner = avc_edge_sample ( decoder, address, plane, bx - 1, by - 1, mb_w, mb_h );
}

void media::avc_filter_edges ( avc_edges& edges ) {
	int32_t top [ 16 ];
	int32_t left [ 8 ];
	int32_t corner = edges.corner;

	if ( edges.has_top ) {
		top [ 0 ] = edges.has_corner ? ( edges.corner + 2 * edges.top [ 0 ] + edges.top [ 1 ] + 2 ) >> 2 : ( 3 * edges.top [ 0 ] + edges.top [ 1 ] + 2 ) >> 2;

		for ( int32_t x = 1; x < 15; x++ )
			top [ x ] = ( edges.top [ x - 1 ] + 2 * edges.top [ x ] + edges.top [ x + 1 ] + 2 ) >> 2;

		top [ 15 ] = ( edges.top [ 14 ] + 3 * edges.top [ 15 ] + 2 ) >> 2;
	}

	if ( edges.has_corner ) {
		if ( edges.has_top && edges.has_left )
			corner = ( edges.top [ 0 ] + 2 * edges.corner + edges.left [ 0 ] + 2 ) >> 2;
		else if ( edges.has_top )
			corner = ( 3 * edges.corner + edges.top [ 0 ] + 2 ) >> 2;
		else if ( edges.has_left )
			corner = ( 3 * edges.corner + edges.left [ 0 ] + 2 ) >> 2;
	}

	if ( edges.has_left ) {
		left [ 0 ] = edges.has_corner ? ( edges.corner + 2 * edges.left [ 0 ] + edges.left [ 1 ] + 2 ) >> 2 : ( 3 * edges.left [ 0 ] + edges.left [ 1 ] + 2 ) >> 2;

		for ( int32_t y = 1; y < 7; y++ )
			left [ y ] = ( edges.left [ y - 1 ] + 2 * edges.left [ y ] + edges.left [ y + 1 ] + 2 ) >> 2;

		left [ 7 ] = ( edges.left [ 6 ] + 3 * edges.left [ 7 ] + 2 ) >> 2;
	}

	for ( int32_t x = 0; edges.has_top && x < 16; x++ )
		edges.top [ x ] = top [ x ];

	for ( int32_t y = 0; edges.has_left && y < 8; y++ )
		edges.left [ y ] = left [ y ];

	edges.corner = corner;
}

void media::avc_predict_square ( const avc_edges& edges, int32_t size, int32_t mode, int32_t depth, int32_t* out ) {
	int32_t last = 2 * size - 3;

	for ( int32_t y = 0; y < size; y++ ) {
		for ( int32_t x = 0; x < size; x++ ) {
			int32_t value = 0;

			if ( mode == 0 ) {
				value = edges.top [ x ];
			} else if ( mode == 1 ) {
				value = edges.left [ y ];
			} else if ( mode == 2 ) {
				int32_t sum = 0;
				int32_t shift = size == 4 ? 2 : 3;

				for ( int32_t k = 0; k < size; k++ )
					sum += ( edges.has_top ? edges.top [ k ] : 0 ) + ( edges.has_left ? edges.left [ k ] : 0 );

				if ( edges.has_top && edges.has_left )
					value = ( sum + size ) >> ( shift + 1 );
				else if ( edges.has_top || edges.has_left )
					value = ( sum + size / 2 ) >> shift;
				else
					value = 1 << ( depth - 1 );
			} else if ( mode == 3 ) {
				if ( x == size - 1 && y == size - 1 )
					value = ( edges.top [ 2 * size - 2 ] + 3 * edges.top [ 2 * size - 1 ] + 2 ) >> 2;
				else
					value = ( edges.top [ x + y ] + 2 * edges.top [ x + y + 1 ] + edges.top [ x + y + 2 ] + 2 ) >> 2;
			} else if ( mode == 4 ) {
				if ( x > y )
					value = ( avc_edge ( edges, x - y - 2, -1 ) + 2 * avc_edge ( edges, x - y - 1, -1 ) + avc_edge ( edges, x - y, -1 ) + 2 ) >> 2;
				else if ( x < y )
					value = ( avc_edge ( edges, -1, y - x - 2 ) + 2 * avc_edge ( edges, -1, y - x - 1 ) + avc_edge ( edges, -1, y - x ) + 2 ) >> 2;
				else
					value = ( edges.top [ 0 ] + 2 * edges.corner + edges.left [ 0 ] + 2 ) >> 2;
			} else if ( mode == 5 ) {
				int32_t z = 2 * x - y;

				if ( z >= 0 && z % 2 == 0 )
					value = ( avc_edge ( edges, x - ( y >> 1 ) - 1, -1 ) + avc_edge ( edges, x - ( y >> 1 ), -1 ) + 1 ) >> 1;
				else if ( z >= 0 )
					value = ( avc_edge ( edges, x - ( y >> 1 ) - 2, -1 ) + 2 * avc_edge ( edges, x - ( y >> 1 ) - 1, -1 ) + avc_edge ( edges, x - ( y >> 1 ), -1 ) + 2 ) >> 2;
				else if ( z == -1 )
					value = ( edges.left [ 0 ] + 2 * edges.corner + edges.top [ 0 ] + 2 ) >> 2;
				else
					value = ( avc_edge ( edges, -1, y - 2 * x - 1 ) + 2 * avc_edge ( edges, -1, y - 2 * x - 2 ) + avc_edge ( edges, -1, y - 2 * x - 3 ) + 2 ) >> 2;
			} else if ( mode == 6 ) {
				int32_t z = 2 * y - x;

				if ( z >= 0 && z % 2 == 0 )
					value = ( avc_edge ( edges, -1, y - ( x >> 1 ) - 1 ) + avc_edge ( edges, -1, y - ( x >> 1 ) ) + 1 ) >> 1;
				else if ( z >= 0 )
					value = ( avc_edge ( edges, -1, y - ( x >> 1 ) - 2 ) + 2 * avc_edge ( edges, -1, y - ( x >> 1 ) - 1 ) + avc_edge ( edges, -1, y - ( x >> 1 ) ) + 2 ) >> 2;
				else if ( z == -1 )
					value = ( edges.left [ 0 ] + 2 * edges.corner + edges.top [ 0 ] + 2 ) >> 2;
				else
					value = ( avc_edge ( edges, x - 2 * y - 1, -1 ) + 2 * avc_edge ( edges, x - 2 * y - 2, -1 ) + avc_edge ( edges, x - 2 * y - 3, -1 ) + 2 ) >> 2;
			} else if ( mode == 7 ) {
				if ( y % 2 == 0 )
					value = ( edges.top [ x + ( y >> 1 ) ] + edges.top [ x + ( y >> 1 ) + 1 ] + 1 ) >> 1;
				else
					value = ( edges.top [ x + ( y >> 1 ) ] + 2 * edges.top [ x + ( y >> 1 ) + 1 ] + edges.top [ x + ( y >> 1 ) + 2 ] + 2 ) >> 2;
			} else {
				int32_t z = x + 2 * y;

				if ( z < last && z % 2 == 0 )
					value = ( edges.left [ y + ( x >> 1 ) ] + edges.left [ y + ( x >> 1 ) + 1 ] + 1 ) >> 1;
				else if ( z < last )
					value = ( edges.left [ y + ( x >> 1 ) ] + 2 * edges.left [ y + ( x >> 1 ) + 1 ] + edges.left [ y + ( x >> 1 ) + 2 ] + 2 ) >> 2;
				else if ( z == last )
					value = ( edges.left [ size - 2 ] + 3 * edges.left [ size - 1 ] + 2 ) >> 2;
				else
					value = edges.left [ size - 1 ];
			}

			out [ y * size + x ] = value;
		}
	}
}

void media::avc_predict_large ( const avc_edges& edges, int32_t mode, int32_t depth, int32_t* out ) {
	int32_t plane_h = 0;
	int32_t plane_v = 0;
	int32_t dc = 1 << ( depth - 1 );

	if ( mode == 2 ) {
		int32_t sum = 0;

		for ( int32_t k = 0; k < 16; k++ )
			sum += ( edges.has_top ? edges.top [ k ] : 0 ) + ( edges.has_left ? edges.left [ k ] : 0 );

		if ( edges.has_top && edges.has_left )
			dc = ( sum + 16 ) >> 5;
		else if ( edges.has_top || edges.has_left )
			dc = ( sum + 8 ) >> 4;
	}

	if ( mode == 3 ) {
		for ( int32_t k = 0; k < 8; k++ ) {
			plane_h += ( k + 1 ) * ( edges.top [ 8 + k ] - avc_edge ( edges, 6 - k, -1 ) );
			plane_v += ( k + 1 ) * ( edges.left [ 8 + k ] - avc_edge ( edges, -1, 6 - k ) );
		}
	}

	int32_t a = 16 * ( edges.left [ 15 ] + edges.top [ 15 ] );
	int32_t b = ( 5 * plane_h + 32 ) >> 6;
	int32_t c = ( 5 * plane_v + 32 ) >> 6;

	for ( int32_t y = 0; y < 16; y++ )
		for ( int32_t x = 0; x < 16; x++ )
			out [ y * 16 + x ] = mode == 0 ? edges.top [ x ] : mode == 1 ? edges.left [ y ] : mode == 2 ? dc : avc_clip ( ( a + b * ( x - 7 ) + c * ( y - 7 ) + 16 ) >> 5, depth );
}

void media::avc_predict_chroma ( const avc_edges& edges, int32_t width, int32_t height, int32_t mode, int32_t depth, int32_t format, int32_t* out ) {
	if ( mode == 0 ) {
		for ( int32_t by = 0; by < height; by += 4 ) {
			for ( int32_t bx = 0; bx < width; bx += 4 ) {
				int32_t top = 0;
				int32_t left = 0;
				int32_t value = 1 << ( depth - 1 );
				bool has_left = true;

				for ( int32_t k = 0; k < 4; k++ ) {
					top += edges.has_top ? edges.top [ bx + k ] : 0;
					left += edges.left_open [ by + k ] ? edges.left [ by + k ] : 0;
					has_left = has_left && edges.left_open [ by + k ];
				}

				bool prefer_top = bx > 0 && by == 0;
				bool prefer_left = bx == 0 && by > 0;

				if ( !prefer_top && !prefer_left && edges.has_top && has_left )
					value = ( top + left + 4 ) >> 3;
				else if ( prefer_top && edges.has_top )
					value = ( top + 2 ) >> 2;
				else if ( prefer_left && has_left )
					value = ( left + 2 ) >> 2;
				else if ( has_left )
					value = ( left + 2 ) >> 2;
				else if ( edges.has_top )
					value = ( top + 2 ) >> 2;

				for ( int32_t y = 0; y < 4; y++ )
					for ( int32_t x = 0; x < 4; x++ )
						out [ ( by + y ) * width + bx + x ] = value;
			}
		}

		return;
	}

	int32_t x_shift = format == 3 ? 4 : 0;
	int32_t y_shift = format != 1 ? 4 : 0;
	int32_t plane_h = 0;
	int32_t plane_v = 0;

	if ( mode == 3 ) {
		for ( int32_t k = 0; k <= 3 + x_shift; k++ )
			plane_h += ( k + 1 ) * ( edges.top [ 4 + x_shift + k ] - avc_edge ( edges, 2 + x_shift - k, -1 ) );

		for ( int32_t k = 0; k <= 3 + y_shift; k++ )
			plane_v += ( k + 1 ) * ( edges.left [ 4 + y_shift + k ] - avc_edge ( edges, -1, 2 + y_shift - k ) );
	}

	int32_t a = 16 * ( edges.left [ height - 1 ] + edges.top [ width - 1 ] );
	int32_t b = ( ( 34 - 29 * ( format == 3 ? 1 : 0 ) ) * plane_h + 32 ) >> 6;
	int32_t c = ( ( 34 - 29 * ( format != 1 ? 1 : 0 ) ) * plane_v + 32 ) >> 6;

	for ( int32_t y = 0; y < height; y++ )
		for ( int32_t x = 0; x < width; x++ )
			out [ y * width + x ] = mode == 1 ? edges.left [ y ] : mode == 2 ? edges.top [ x ] : avc_clip ( ( a + b * ( x - 3 - x_shift ) + c * ( y - 3 - y_shift ) + 16 ) >> 5, depth );
}

bool media::avc_bypass ( const avc_decoder& decoder, const avc_block& block ) {
	return decoder.sequence->bypass && block.qp + 6 * ( decoder.sequence->depth - 8 ) == 0;
}

void media::avc_accumulate ( int32_t* residual, int32_t width, int32_t height, bool across ) {
	for ( int32_t i = 0; i < height; i++ )
		for ( int32_t j = 0; j < width; j++ )
			if ( across ? j > 0 : i > 0 )
				residual [ i * width + j ] += across ? residual [ i * width + j - 1 ] : residual [ ( i - 1 ) * width + j ];
}

void media::avc_transform4 ( int32_t* block ) {
	int32_t temp [ 16 ];

	for ( int32_t i = 0; i < 4; i++ ) {
		const int32_t* d = block + i * 4;
		int32_t e0 = d [ 0 ] + d [ 2 ];
		int32_t e1 = d [ 0 ] - d [ 2 ];
		int32_t e2 = ( d [ 1 ] >> 1 ) - d [ 3 ];
		int32_t e3 = d [ 1 ] + ( d [ 3 ] >> 1 );

		temp [ i * 4 + 0 ] = e0 + e3;
		temp [ i * 4 + 1 ] = e1 + e2;
		temp [ i * 4 + 2 ] = e1 - e2;
		temp [ i * 4 + 3 ] = e0 - e3;
	}

	for ( int32_t j = 0; j < 4; j++ ) {
		int32_t e0 = temp [ 0 * 4 + j ] + temp [ 2 * 4 + j ];
		int32_t e1 = temp [ 0 * 4 + j ] - temp [ 2 * 4 + j ];
		int32_t e2 = ( temp [ 1 * 4 + j ] >> 1 ) - temp [ 3 * 4 + j ];
		int32_t e3 = temp [ 1 * 4 + j ] + ( temp [ 3 * 4 + j ] >> 1 );

		block [ 0 * 4 + j ] = ( e0 + e3 + 32 ) >> 6;
		block [ 1 * 4 + j ] = ( e1 + e2 + 32 ) >> 6;
		block [ 2 * 4 + j ] = ( e1 - e2 + 32 ) >> 6;
		block [ 3 * 4 + j ] = ( e0 - e3 + 32 ) >> 6;
	}
}

void media::avc_transform8 ( int32_t* block ) {
	int32_t temp [ 64 ];

	for ( int32_t pass = 0; pass < 2; pass++ ) {
		for ( int32_t i = 0; i < 8; i++ ) {
			int32_t d [ 8 ];

			for ( int32_t k = 0; k < 8; k++ )
				d [ k ] = pass == 0 ? block [ i * 8 + k ] : temp [ k * 8 + i ];

			int32_t a0 = d [ 0 ] + d [ 4 ];
			int32_t a4 = d [ 0 ] - d [ 4 ];
			int32_t a2 = ( d [ 2 ] >> 1 ) - d [ 6 ];
			int32_t a6 = d [ 2 ] + ( d [ 6 ] >> 1 );
			int32_t b0 = a0 + a6;
			int32_t b2 = a4 + a2;
			int32_t b4 = a4 - a2;
			int32_t b6 = a0 - a6;
			int32_t a1 = -d [ 3 ] + d [ 5 ] - d [ 7 ] - ( d [ 7 ] >> 1 );
			int32_t a3 = d [ 1 ] + d [ 7 ] - d [ 3 ] - ( d [ 3 ] >> 1 );
			int32_t a5 = -d [ 1 ] + d [ 7 ] + d [ 5 ] + ( d [ 5 ] >> 1 );
			int32_t a7 = d [ 3 ] + d [ 5 ] + d [ 1 ] + ( d [ 1 ] >> 1 );
			int32_t b1 = a1 + ( a7 >> 2 );
			int32_t b7 = a7 - ( a1 >> 2 );
			int32_t b3 = a3 + ( a5 >> 2 );
			int32_t b5 = ( a3 >> 2 ) - a5;
			int32_t out [ 8 ] = { b0 + b7, b2 + b5, b4 + b3, b6 + b1, b6 - b1, b4 - b3, b2 - b5, b0 - b7 };

			for ( int32_t k = 0; k < 8; k++ ) {
				if ( pass == 0 )
					temp [ i * 8 + k ] = out [ k ];
				else
					block [ k * 8 + i ] = ( out [ k ] + 32 ) >> 6;
			}
		}
	}
}

void media::avc_scale4 ( const avc_decoder& decoder, int32_t scan, const int32_t* levels, int32_t list, int32_t qp, bool skip_dc, int32_t* out ) {
	for ( int32_t i = 0; i < 16; i++ )
		out [ i ] = 0;

	for ( int32_t k = skip_dc ? 1 : 0; k < 16; k++ ) {
		int32_t level = levels [ skip_dc ? k - 1 : k ];

		if ( level == 0 )
			continue;

		int32_t position = avc_scan4 [ scan ] [ k ];
		int32_t scale = decoder.scale4 [ list ] [ qp % 6 ] [ position ];

		out [ position ] = qp >= 24 ? ( level * scale ) << ( qp / 6 - 4 ) : ( level * scale + ( 1 << ( 3 - qp / 6 ) ) ) >> ( 4 - qp / 6 );
	}
}

void media::avc_scale8 ( const avc_decoder& decoder, int32_t scan, const int32_t* levels, int32_t list, int32_t qp, int32_t* out ) {
	for ( int32_t i = 0; i < 64; i++ )
		out [ i ] = 0;

	for ( int32_t k = 0; k < 64; k++ ) {
		int32_t level = levels [ k ];

		if ( level == 0 )
			continue;

		int32_t position = avc_scan8 [ scan ] [ k ];
		int32_t scale = decoder.scale8 [ list ] [ qp % 6 ] [ position ];

		out [ position ] = qp >= 36 ? ( level * scale ) << ( qp / 6 - 6 ) : ( level * scale + ( 1 << ( 5 - qp / 6 ) ) ) >> ( 6 - qp / 6 );
	}
}

void media::avc_luma_dc ( const avc_decoder& decoder, int32_t scan, const int32_t* levels, int32_t list, int32_t qp, int32_t* out ) {
	int32_t c [ 16 ] = { };
	int32_t temp [ 16 ];

	for ( int32_t k = 0; k < 16; k++ )
		c [ avc_scan4 [ scan ] [ k ] ] = levels [ k ];

	for ( int32_t i = 0; i < 4; i++ ) {
		int32_t a = c [ i * 4 + 0 ] + c [ i * 4 + 1 ];
		int32_t b = c [ i * 4 + 0 ] - c [ i * 4 + 1 ];
		int32_t d = c [ i * 4 + 2 ] + c [ i * 4 + 3 ];
		int32_t e = c [ i * 4 + 2 ] - c [ i * 4 + 3 ];

		temp [ i * 4 + 0 ] = a + d;
		temp [ i * 4 + 1 ] = a - d;
		temp [ i * 4 + 2 ] = b - e;
		temp [ i * 4 + 3 ] = b + e;
	}

	int32_t scale = decoder.scale4 [ list ] [ qp % 6 ] [ 0 ];

	for ( int32_t j = 0; j < 4; j++ ) {
		int32_t a = temp [ 0 * 4 + j ] + temp [ 1 * 4 + j ];
		int32_t b = temp [ 0 * 4 + j ] - temp [ 1 * 4 + j ];
		int32_t d = temp [ 2 * 4 + j ] + temp [ 3 * 4 + j ];
		int32_t e = temp [ 2 * 4 + j ] - temp [ 3 * 4 + j ];
		int32_t f [ 4 ] = { a + d, a - d, b - e, b + e };

		for ( int32_t i = 0; i < 4; i++ )
			out [ i * 4 + j ] = qp >= 36 ? ( f [ i ] * scale ) << ( qp / 6 - 6 ) : ( f [ i ] * scale + ( 1 << ( 5 - qp / 6 ) ) ) >> ( 6 - qp / 6 );
	}
}

void media::avc_chroma_dc ( const avc_decoder& decoder, const int32_t* levels, int32_t list, int32_t qp, int32_t format, int32_t* out ) {
	if ( format == 1 ) {
		int32_t f0 = levels [ 0 ] + levels [ 1 ] + levels [ 2 ] + levels [ 3 ];
		int32_t f1 = levels [ 0 ] - levels [ 1 ] + levels [ 2 ] - levels [ 3 ];
		int32_t f2 = levels [ 0 ] + levels [ 1 ] - levels [ 2 ] - levels [ 3 ];
		int32_t f3 = levels [ 0 ] - levels [ 1 ] - levels [ 2 ] + levels [ 3 ];
		int32_t f [ 4 ] = { f0, f1, f2, f3 };
		int32_t scale = decoder.scale4 [ list ] [ qp % 6 ] [ 0 ];

		for ( int32_t i = 0; i < 4; i++ )
			out [ i ] = ( ( f [ i ] * scale ) << ( qp / 6 ) ) >> 5;

		return;
	}

	int32_t c [ 4 ] [ 2 ] = { { levels [ 0 ], levels [ 2 ] }, { levels [ 1 ], levels [ 5 ] }, { levels [ 3 ], levels [ 6 ] }, { levels [ 4 ], levels [ 7 ] } };
	const int32_t a [ 4 ] [ 4 ] = { { 1, 1, 1, 1 }, { 1, 1, -1, -1 }, { 1, -1, -1, 1 }, { 1, -1, 1, -1 } };
	int32_t q = qp + 3;
	int32_t scale = decoder.scale4 [ list ] [ q % 6 ] [ 0 ];

	for ( int32_t i = 0; i < 4; i++ ) {
		int32_t row [ 2 ] = { };

		for ( int32_t k = 0; k < 4; k++ ) {
			row [ 0 ] += a [ i ] [ k ] * c [ k ] [ 0 ];
			row [ 1 ] += a [ i ] [ k ] * c [ k ] [ 1 ];
		}

		int32_t f [ 2 ] = { row [ 0 ] + row [ 1 ], row [ 0 ] - row [ 1 ] };

		for ( int32_t j = 0; j < 2; j++ )
			out [ i * 2 + j ] = q >= 36 ? ( f [ j ] * scale ) << ( q / 6 - 6 ) : ( f [ j ] * scale + ( 1 << ( 5 - q / 6 ) ) ) >> ( 6 - q / 6 );
	}
}

void media::avc_store_block ( avc_decoder& decoder, int32_t address, int32_t plane, int32_t x, int32_t y, int32_t width, int32_t height, const int32_t* prediction, const int32_t* residual, int32_t depth ) {
	uint16_t* samples = decoder.store [ decoder.current ].planes [ avc_plane_index ( decoder, plane ) ].data ( );

	for ( int32_t j = 0; j < height; j++ ) {
		int64_t row = avc_sample_at ( decoder, address, plane, x, y + j );

		for ( int32_t i = 0; i < width; i++ )
			samples [ row + i ] = static_cast < uint16_t > ( avc_clip ( prediction [ j * width + i ] + ( residual ? residual [ j * width + i ] : 0 ), depth ) );
	}
}

int32_t media::avc_full ( const avc_frame& frame, int32_t plane, int32_t width, int32_t height, int32_t parity, int32_t x, int32_t y ) {
	int32_t rows = parity < 0 ? height : height / 2;

	x = x < 0 ? 0 : x >= width ? width - 1 : x;
	y = y < 0 ? 0 : y >= rows ? rows - 1 : y;

	return frame.planes [ plane ] [ ( parity < 0 ? y : y * 2 + parity ) * width + x ];
}

int32_t media::avc_tap ( int32_t a, int32_t b, int32_t c, int32_t d, int32_t e, int32_t f ) {
	return a - 5 * b + 20 * c + 20 * d - 5 * e + f;
}

int32_t media::avc_luma_sample ( const avc_frame& frame, int32_t plane, int32_t width, int32_t height, int32_t parity, int32_t x, int32_t y, int32_t fx, int32_t fy, int32_t depth ) {
	int32_t g = avc_full ( frame, plane, width, height, parity, x, y );

	if ( fx == 0 && fy == 0 )
		return g;

	int32_t row [ 6 ];
	int32_t column [ 6 ];
	int32_t b1 = 0;
	int32_t h1 = 0;

	for ( int32_t k = 0; k < 6; k++ ) {
		row [ k ] = avc_full ( frame, plane, width, height, parity, x - 2 + k, y );
		column [ k ] = avc_full ( frame, plane, width, height, parity, x, y - 2 + k );
	}

	b1 = avc_tap ( row [ 0 ], row [ 1 ], row [ 2 ], row [ 3 ], row [ 4 ], row [ 5 ] );
	h1 = avc_tap ( column [ 0 ], column [ 1 ], column [ 2 ], column [ 3 ], column [ 4 ], column [ 5 ] );

	int32_t b = avc_clip ( ( b1 + 16 ) >> 5, depth );
	int32_t h = avc_clip ( ( h1 + 16 ) >> 5, depth );
	int32_t j = 0;
	bool need_j = ( fx == 2 && fy != 0 ) || ( fy == 2 && fx != 0 );

	if ( need_j ) {
		int32_t mid [ 6 ];

		for ( int32_t k = 0; k < 6; k++ ) {
			int32_t line [ 6 ];

			for ( int32_t m = 0; m < 6; m++ )
				line [ m ] = avc_full ( frame, plane, width, height, parity, x - 2 + m, y - 2 + k );

			mid [ k ] = avc_tap ( line [ 0 ], line [ 1 ], line [ 2 ], line [ 3 ], line [ 4 ], line [ 5 ] );
		}

		j = avc_clip ( ( avc_tap ( mid [ 0 ], mid [ 1 ], mid [ 2 ], mid [ 3 ], mid [ 4 ], mid [ 5 ] ) + 512 ) >> 10, depth );
	}

	if ( fy == 0 )
		return fx == 2 ? b : ( ( fx == 1 ? g : avc_full ( frame, plane, width, height, parity, x + 1, y ) ) + b + 1 ) >> 1;

	if ( fx == 0 )
		return fy == 2 ? h : ( ( fy == 1 ? g : avc_full ( frame, plane, width, height, parity, x, y + 1 ) ) + h + 1 ) >> 1;

	if ( fx == 2 && fy == 2 )
		return j;

	if ( fx == 2 ) {
		int32_t s = 0;

		if ( fy == 3 ) {
			int32_t line [ 6 ];

			for ( int32_t m = 0; m < 6; m++ )
				line [ m ] = avc_full ( frame, plane, width, height, parity, x - 2 + m, y + 1 );

			s = avc_clip ( ( avc_tap ( line [ 0 ], line [ 1 ], line [ 2 ], line [ 3 ], line [ 4 ], line [ 5 ] ) + 16 ) >> 5, depth );
		}

		return ( ( fy == 1 ? b : s ) + j + 1 ) >> 1;
	}

	if ( fy == 2 ) {
		int32_t m = 0;

		if ( fx == 3 ) {
			int32_t line [ 6 ];

			for ( int32_t k = 0; k < 6; k++ )
				line [ k ] = avc_full ( frame, plane, width, height, parity, x + 1, y - 2 + k );

			m = avc_clip ( ( avc_tap ( line [ 0 ], line [ 1 ], line [ 2 ], line [ 3 ], line [ 4 ], line [ 5 ] ) + 16 ) >> 5, depth );
		}

		return ( ( fx == 1 ? h : m ) + j + 1 ) >> 1;
	}

	int32_t horizontal = b;
	int32_t vertical = h;

	if ( fy == 3 ) {
		int32_t line [ 6 ];

		for ( int32_t m = 0; m < 6; m++ )
			line [ m ] = avc_full ( frame, plane, width, height, parity, x - 2 + m, y + 1 );

		horizontal = avc_clip ( ( avc_tap ( line [ 0 ], line [ 1 ], line [ 2 ], line [ 3 ], line [ 4 ], line [ 5 ] ) + 16 ) >> 5, depth );
	}

	if ( fx == 3 ) {
		int32_t line [ 6 ];

		for ( int32_t k = 0; k < 6; k++ )
			line [ k ] = avc_full ( frame, plane, width, height, parity, x + 1, y - 2 + k );

		vertical = avc_clip ( ( avc_tap ( line [ 0 ], line [ 1 ], line [ 2 ], line [ 3 ], line [ 4 ], line [ 5 ] ) + 16 ) >> 5, depth );
	}

	return ( horizontal + vertical + 1 ) >> 1;
}

int32_t media::avc_window_at ( const int32_t* window, int32_t x, int32_t y ) {
	return window [ ( y + 2 ) * 9 + x + 2 ];
}

int32_t media::avc_window_row ( const int32_t* window, int32_t x, int32_t y ) {
	return avc_tap ( avc_window_at ( window, x - 2, y ), avc_window_at ( window, x - 1, y ), avc_window_at ( window, x, y ), avc_window_at ( window, x + 1, y ), avc_window_at ( window, x + 2, y ), avc_window_at ( window, x + 3, y ) );
}

int32_t media::avc_window_column ( const int32_t* window, int32_t x, int32_t y ) {
	return avc_tap ( avc_window_at ( window, x, y - 2 ), avc_window_at ( window, x, y - 1 ), avc_window_at ( window, x, y ), avc_window_at ( window, x, y + 1 ), avc_window_at ( window, x, y + 2 ), avc_window_at ( window, x, y + 3 ) );
}

int32_t media::avc_window_sample ( const int32_t* window, int32_t x, int32_t y, int32_t fx, int32_t fy, int32_t depth ) {
	int32_t g = avc_window_at ( window, x, y );

	if ( fx == 0 && fy == 0 )
		return g;

	int32_t b = avc_clip ( ( avc_window_row ( window, x, y ) + 16 ) >> 5, depth );
	int32_t h = avc_clip ( ( avc_window_column ( window, x, y ) + 16 ) >> 5, depth );
	int32_t j = 0;

	if ( ( fx == 2 && fy != 0 ) || ( fy == 2 && fx != 0 ) ) {
		int32_t mid [ 6 ];

		for ( int32_t k = 0; k < 6; k++ )
			mid [ k ] = avc_window_row ( window, x, y - 2 + k );

		j = avc_clip ( ( avc_tap ( mid [ 0 ], mid [ 1 ], mid [ 2 ], mid [ 3 ], mid [ 4 ], mid [ 5 ] ) + 512 ) >> 10, depth );
	}

	if ( fy == 0 )
		return fx == 2 ? b : ( ( fx == 1 ? g : avc_window_at ( window, x + 1, y ) ) + b + 1 ) >> 1;

	if ( fx == 0 )
		return fy == 2 ? h : ( ( fy == 1 ? g : avc_window_at ( window, x, y + 1 ) ) + h + 1 ) >> 1;

	if ( fx == 2 && fy == 2 )
		return j;

	if ( fx == 2 )
		return ( ( fy == 1 ? b : avc_clip ( ( avc_window_row ( window, x, y + 1 ) + 16 ) >> 5, depth ) ) + j + 1 ) >> 1;

	if ( fy == 2 )
		return ( ( fx == 1 ? h : avc_clip ( ( avc_window_column ( window, x + 1, y ) + 16 ) >> 5, depth ) ) + j + 1 ) >> 1;

	int32_t horizontal = fy == 3 ? avc_clip ( ( avc_window_row ( window, x, y + 1 ) + 16 ) >> 5, depth ) : b;
	int32_t vertical = fx == 3 ? avc_clip ( ( avc_window_column ( window, x + 1, y ) + 16 ) >> 5, depth ) : h;

	return ( horizontal + vertical + 1 ) >> 1;
}

void media::avc_luma_block ( const avc_frame& frame, int32_t plane, int32_t width, int32_t height, int32_t parity, int32_t x, int32_t y, int32_t fx, int32_t fy, int32_t depth, int32_t* out ) {
	if ( parity < 0 && plane == 0 && width == frame.width && height == frame.height ) {
		avc_luma_area ( frame, x, y, 4, 4, fx, fy, depth, out );

		return;
	}

	int32_t window [ 81 ];
	int32_t rows = parity < 0 ? height : height / 2;
	const uint16_t* samples = frame.planes [ plane ].data ( );

	for ( int32_t wy = 0; wy < 9; wy++ ) {
		int32_t sy = y - 2 + wy;

		sy = sy < 0 ? 0 : sy >= rows ? rows - 1 : sy;

		const uint16_t* line = samples + static_cast < int64_t > ( parity < 0 ? sy : sy * 2 + parity ) * width;

		for ( int32_t wx = 0; wx < 9; wx++ ) {
			int32_t sx = x - 2 + wx;

			sx = sx < 0 ? 0 : sx >= width ? width - 1 : sx;
			window [ wy * 9 + wx ] = line [ sx ];
		}
	}

	for ( int32_t ly = 0; ly < 4; ly++ )
		for ( int32_t lx = 0; lx < 4; lx++ )
			out [ ly * 4 + lx ] = avc_window_sample ( window, lx, ly, fx, fy, depth );
}

void media::avc_luma_area ( const avc_frame& frame, int32_t x, int32_t y, int32_t wide, int32_t tall, int32_t fx, int32_t fy, int32_t depth, int32_t* out ) {
	int32_t window [ 22 * 22 ];
	int32_t across [ 22 * 16 ];
	int32_t down [ 16 * 17 ];
	const uint16_t* samples = frame.planes [ 0 ].data ( );
	int32_t span = wide + 6;
	int32_t edge = wide + 1;
	bool inside = x >= 2 && y >= 2 && x + wide + 4 <= frame.width && y + tall + 4 <= frame.height;

	if ( fx == 0 && fy == 0 && inside ) {
		for ( int32_t ly = 0; ly < tall; ly++ ) {
			const uint16_t* line = samples + static_cast < int64_t > ( y + ly ) * frame.width + x;

			for ( int32_t lx = 0; lx < wide; lx++ )
				out [ ly * wide + lx ] = line [ lx ];
		}

		return;
	}

	for ( int32_t wy = fy == 0 ? 2 : 0; wy < ( fy == 0 ? tall + 3 : tall + 6 ); wy++ ) {
		int32_t sy = y - 2 + wy;

		sy = sy < 0 ? 0 : sy >= frame.height ? frame.height - 1 : sy;

		const uint16_t* line = samples + static_cast < int64_t > ( sy ) * frame.width;
		int32_t* row = window + wy * span;

		if ( inside ) {
			for ( int32_t wx = 0; wx < span; wx++ )
				row [ wx ] = line [ x - 2 + wx ];

			continue;
		}

		for ( int32_t wx = 0; wx < span; wx++ ) {
			int32_t sx = x - 2 + wx;

			row [ wx ] = line [ sx < 0 ? 0 : sx >= frame.width ? frame.width - 1 : sx ];
		}
	}

	if ( fx == 0 && fy == 0 ) {
		for ( int32_t ly = 0; ly < tall; ly++ )
			for ( int32_t lx = 0; lx < wide; lx++ )
				out [ ly * wide + lx ] = window [ ( ly + 2 ) * span + lx + 2 ];

		return;
	}

	bool middle = ( fx == 2 && fy != 0 ) || ( fy == 2 && fx != 0 );

	for ( int32_t wy = middle ? 0 : 2; fx != 0 && wy < ( middle ? tall + 6 : tall + 3 ); wy++ ) {
		const int32_t* row = window + wy * span;
		int32_t* made = across + wy * wide;

		for ( int32_t lx = 0; lx < wide; lx++ )
			made [ lx ] = row [ lx ] - 5 * row [ lx + 1 ] + 20 * row [ lx + 2 ] + 20 * row [ lx + 3 ] - 5 * row [ lx + 4 ] + row [ lx + 5 ];
	}

	for ( int32_t ly = 0; fy != 0 && fx != 2 && ly < tall; ly++ ) {
		const int32_t* row = window + ly * span + 2;
		int32_t* made = down + ly * edge;

		for ( int32_t lx = 0; lx < edge; lx++ )
			made [ lx ] = avc_clip ( ( row [ lx ] - 5 * row [ lx + span ] + 20 * row [ lx + span * 2 ] + 20 * row [ lx + span * 3 ] - 5 * row [ lx + span * 4 ] + row [ lx + span * 5 ] + 16 ) >> 5, depth );
	}

	int32_t side = fx == 3 ? 1 : 0;
	int32_t below = fy == 3 ? wide : 0;
	int32_t under = fy == 3 ? span : 0;

	for ( int32_t ly = 0; ly < tall; ly++ ) {
		const int32_t* full = window + ( ly + 2 ) * span + 2;
		const int32_t* taps = across + ( ly + 2 ) * wide;
		const int32_t* column = down + ly * edge;
		int32_t* made = out + ly * wide;

		if ( fy == 0 && fx == 2 ) {
			for ( int32_t lx = 0; lx < wide; lx++ )
				made [ lx ] = avc_clip ( ( taps [ lx ] + 16 ) >> 5, depth );
		} else if ( fy == 0 ) {
			for ( int32_t lx = 0; lx < wide; lx++ )
				made [ lx ] = ( full [ lx + side ] + avc_clip ( ( taps [ lx ] + 16 ) >> 5, depth ) + 1 ) >> 1;
		} else if ( fx == 0 && fy == 2 ) {
			for ( int32_t lx = 0; lx < wide; lx++ )
				made [ lx ] = column [ lx ];
		} else if ( fx == 0 ) {
			for ( int32_t lx = 0; lx < wide; lx++ )
				made [ lx ] = ( full [ lx + under ] + column [ lx ] + 1 ) >> 1;
		} else if ( !middle ) {
			for ( int32_t lx = 0; lx < wide; lx++ )
				made [ lx ] = ( avc_clip ( ( taps [ lx + below ] + 16 ) >> 5, depth ) + column [ lx + side ] + 1 ) >> 1;
		} else if ( fx == 2 && fy == 2 ) {
			for ( int32_t lx = 0; lx < wide; lx++ )
				made [ lx ] = avc_clip ( ( avc_tap ( taps [ lx - wide * 2 ], taps [ lx - wide ], taps [ lx ], taps [ lx + wide ], taps [ lx + wide * 2 ], taps [ lx + wide * 3 ] ) + 512 ) >> 10, depth );
		} else if ( fx == 2 ) {
			for ( int32_t lx = 0; lx < wide; lx++ )
				made [ lx ] = ( avc_clip ( ( taps [ lx + below ] + 16 ) >> 5, depth ) + avc_clip ( ( avc_tap ( taps [ lx - wide * 2 ], taps [ lx - wide ], taps [ lx ], taps [ lx + wide ], taps [ lx + wide * 2 ], taps [ lx + wide * 3 ] ) + 512 ) >> 10, depth ) + 1 ) >> 1;
		} else {
			for ( int32_t lx = 0; lx < wide; lx++ )
				made [ lx ] = ( column [ lx + side ] + avc_clip ( ( avc_tap ( taps [ lx - wide * 2 ], taps [ lx - wide ], taps [ lx ], taps [ lx + wide ], taps [ lx + wide * 2 ], taps [ lx + wide * 3 ] ) + 512 ) >> 10, depth ) + 1 ) >> 1;
		}
	}
}

int32_t media::avc_chroma_sample ( const avc_frame& frame, int32_t plane, int32_t width, int32_t height, int32_t parity, int32_t x, int32_t y, int32_t fx, int32_t fy ) {
	int32_t a = avc_full ( frame, plane, width, height, parity, x, y );
	int32_t b = avc_full ( frame, plane, width, height, parity, x + 1, y );
	int32_t c = avc_full ( frame, plane, width, height, parity, x, y + 1 );
	int32_t d = avc_full ( frame, plane, width, height, parity, x + 1, y + 1 );

	return ( ( 8 - fx ) * ( 8 - fy ) * a + fx * ( 8 - fy ) * b + ( 8 - fx ) * fy * c + fx * fy * d + 32 ) >> 6;
}

void media::avc_implicit_weights ( avc_decoder& decoder ) {
	const avc_frame& now = decoder.store [ decoder.current ];
	int32_t now_order = avc_field_order ( now, decoder.field_picture ? decoder.parity : -1 );

	for ( int32_t i = 0; i < decoder.list_count [ 0 ]; i++ ) {
		for ( int32_t k = 0; k < decoder.list_count [ 1 ]; k++ ) {
			if ( decoder.lists [ 0 ] [ i ] < 0 || decoder.lists [ 1 ] [ k ] < 0 )
				continue;

			const avc_frame& first = decoder.store [ decoder.lists [ 0 ] [ i ] ];
			const avc_frame& second = decoder.store [ decoder.lists [ 1 ] [ k ] ];
			int32_t first_parity = decoder.list_parity [ 0 ] [ i ];
			int32_t second_parity = decoder.list_parity [ 1 ] [ k ];
			int32_t tb = base::clamp ( now_order - avc_field_order ( first, first_parity ), -128, 127 );
			int32_t td = base::clamp ( avc_field_order ( second, second_parity ) - avc_field_order ( first, first_parity ), -128, 127 );
			int32_t w0 = 32;
			int32_t w1 = 32;

			if ( td != 0 && !avc_long_term ( first, first_parity ) && !avc_long_term ( second, second_parity ) ) {
				int32_t tx = ( 16384 + ( td < 0 ? -td : td ) / 2 ) / td;
				int32_t scale = base::clamp ( ( tb * tx + 32 ) >> 6, -1024, 1023 );

				if ( ( scale >> 2 ) >= -64 && ( scale >> 2 ) <= 128 ) {
					w0 = 64 - ( scale >> 2 );
					w1 = scale >> 2;
				}
			}

			decoder.implicit [ i ] [ k ] [ 0 ] = w0;
			decoder.implicit [ i ] [ k ] [ 1 ] = w1;
		}
	}
}

void media::avc_field_weights ( const avc_decoder& decoder, int32_t address, int32_t ref0, int32_t ref1, int32_t& w0, int32_t& w1 ) {
	const avc_frame& now = decoder.store [ decoder.current ];
	int32_t parity = address % 2;
	const avc_frame& first = decoder.store [ decoder.lists [ 0 ] [ ref0 >> 1 ] ];
	const avc_frame& second = decoder.store [ decoder.lists [ 1 ] [ ref1 >> 1 ] ];
	int32_t first_parity = ( ref0 & 1 ) != 0 ? 1 - parity : parity;
	int32_t second_parity = ( ref1 & 1 ) != 0 ? 1 - parity : parity;
	int32_t now_order = parity ? now.bottom : now.top;
	int32_t first_order = first_parity ? first.bottom : first.top;
	int32_t second_order = second_parity ? second.bottom : second.top;
	int32_t tb = base::clamp ( now_order - first_order, -128, 127 );
	int32_t td = base::clamp ( second_order - first_order, -128, 127 );

	w0 = 32;
	w1 = 32;

	if ( td == 0 || avc_long_term ( first, first_parity ) || avc_long_term ( second, second_parity ) )
		return;

	int32_t tx = ( 16384 + ( td < 0 ? -td : td ) / 2 ) / td;
	int32_t scale = base::clamp ( ( tb * tx + 32 ) >> 6, -1024, 1023 );

	if ( ( scale >> 2 ) >= -64 && ( scale >> 2 ) <= 128 ) {
		w0 = 64 - ( scale >> 2 );
		w1 = scale >> 2;
	}
}

void media::avc_inter_block ( avc_decoder& decoder, int32_t address, int32_t x4, int32_t y4, int32_t* luma, int32_t* blue, int32_t* red ) {
	const avc_block& block = decoder.blocks [ address ];
	const avc_sequence& sequence = *decoder.sequence;
	int32_t format = sequence.separate ? 0 : sequence.chroma;
	int32_t index = avc_luma_index ( x4, y4 );
	int32_t part = ( y4 >> 1 ) * 2 + ( x4 >> 1 );
	int32_t sub_w = format == 3 ? 1 : 2;
	int32_t sub_h = format == 1 ? 2 : 1;
	int32_t cw = 4 / sub_w;
	int32_t ch = 4 / sub_h;
	int32_t now_parity = avc_now_parity ( decoder, address );
	bool field = now_parity >= 0;
	bool pair_field = decoder.mbaff && block.field;
	int32_t pair = address / 2;
	int32_t px = decoder.mbaff ? ( pair % decoder.width_mbs ) * 16 + x4 * 4 : ( address % decoder.width_mbs ) * 16 + x4 * 4;
	int32_t py = !decoder.mbaff ? ( address / decoder.width_mbs ) * 16 + y4 * 4 : pair_field ? ( pair / decoder.width_mbs ) * 16 + y4 * 4 : ( pair / decoder.width_mbs ) * 32 + ( address % 2 ) * 16 + y4 * 4;
	int32_t predictions [ 2 ] [ 3 ] [ 16 ] = { };
	bool used [ 2 ] = { };
	int32_t refs [ 2 ] = { -1, -1 };

	for ( int32_t list = 0; list < 2; list++ ) {
		refs [ list ] = block.refs [ list ] [ part ];

		int32_t slot = -1;
		int32_t parity = -1;

		if ( !avc_reference_of ( decoder, address, list, refs [ list ], slot, parity ) )
			continue;

		used [ list ] = true;

		const avc_frame& frame = decoder.store [ slot ];
		int32_t mx = block.vectors [ list ] [ index ] [ 0 ];
		int32_t my = block.vectors [ list ] [ index ] [ 1 ];
		int32_t chroma_my = my + ( field && format == 1 ? ( parity == 1 && now_parity == 0 ? -2 : parity == 0 && now_parity == 1 ? 2 : 0 ) : 0 );

		avc_luma_block ( frame, avc_plane_index ( decoder, 0 ), frame.width, frame.height, parity, px + ( mx >> 2 ), py + ( my >> 2 ), mx & 3, my & 3, sequence.depth, predictions [ list ] [ 0 ] );

		for ( int32_t c = 1; c < 3 && format == 1 && parity < 0; c++ ) {
			const uint16_t* samples = frame.planes [ c ].data ( );
			int32_t wide = frame.chroma_width;
			int32_t tall = frame.chroma_height;
			int32_t ix = px / 2 + ( mx >> 3 );
			int32_t iy = py / 2 + ( chroma_my >> 3 );
			int32_t fx = mx & 7;
			int32_t fy = chroma_my & 7;
			int32_t around [ 9 ];

			for ( int32_t k = 0; k < 9; k++ ) {
				int32_t sx = ix + k % 3;
				int32_t sy = iy + k / 3;

				sx = sx < 0 ? 0 : sx >= wide ? wide - 1 : sx;
				sy = sy < 0 ? 0 : sy >= tall ? tall - 1 : sy;
				around [ k ] = samples [ static_cast < int64_t > ( sy ) * wide + sx ];
			}

			for ( int32_t k = 0; k < 4; k++ ) {
				const int32_t* corner = around + ( k >> 1 ) * 3 + ( k & 1 );

				predictions [ list ] [ c ] [ k ] = ( ( 8 - fx ) * ( 8 - fy ) * corner [ 0 ] + fx * ( 8 - fy ) * corner [ 1 ] + ( 8 - fx ) * fy * corner [ 3 ] + fx * fy * corner [ 4 ] + 32 ) >> 6;
			}
		}

		for ( int32_t c = 1; c < 3 && format != 0 && !( format == 1 && parity < 0 ); c++ ) {
			for ( int32_t y = 0; y < ch; y++ ) {
				for ( int32_t x = 0; x < cw; x++ ) {
					if ( format == 3 ) {
						predictions [ list ] [ c ] [ y * cw + x ] = avc_luma_sample ( frame, c, frame.chroma_width, frame.chroma_height, parity, px + x + ( mx >> 2 ), py + y + ( my >> 2 ), mx & 3, my & 3, sequence.chroma_depth );

						continue;
					}

					int32_t cx = px / 2 + x;
					int32_t cy = py / sub_h + y;
					int32_t ix = cx + ( mx >> 3 );
					int32_t fx = mx & 7;
					int32_t iy = format == 1 ? cy + ( chroma_my >> 3 ) : cy + ( chroma_my >> 2 );
					int32_t fy = format == 1 ? chroma_my & 7 : ( chroma_my & 3 ) << 1;

					predictions [ list ] [ c ] [ y * cw + x ] = avc_chroma_sample ( frame, c, frame.chroma_width, frame.chroma_height, parity, ix, iy, fx, fy );
				}
			}
		}
	}

	int32_t weight_refs [ 2 ] = { pair_field ? refs [ 0 ] >> 1 : refs [ 0 ], pair_field ? refs [ 1 ] >> 1 : refs [ 1 ] };

	bool explicit_weights = ( decoder.head.kind == 0 && decoder.set->weighted ) || ( decoder.head.kind == 1 && decoder.set->bipred == 1 );
	bool implicit_weights = decoder.head.kind == 1 && decoder.set->bipred == 2 && used [ 0 ] && used [ 1 ];
	int32_t* outputs [ 3 ] = { luma, blue, red };

	for ( int32_t c = 0; c < ( format == 0 ? 1 : 3 ); c++ ) {
		int32_t count = c == 0 ? 16 : cw * ch;
		int32_t depth = c == 0 ? sequence.depth : sequence.chroma_depth;
		int32_t denom = c == 0 ? decoder.head.luma_denom : decoder.head.chroma_denom;

		if ( !explicit_weights && !implicit_weights ) {
			const int32_t* first = predictions [ 0 ] [ c ];
			const int32_t* second = predictions [ 1 ] [ c ];

			for ( int32_t i = 0; i < count; i++ )
				outputs [ c ] [ i ] = avc_clip ( used [ 0 ] && used [ 1 ] ? ( first [ i ] + second [ i ] + 1 ) >> 1 : used [ 0 ] ? first [ i ] : second [ i ], depth );

			continue;
		}

		for ( int32_t i = 0; i < count; i++ ) {
			int32_t a = predictions [ 0 ] [ c ] [ i ];
			int32_t b = predictions [ 1 ] [ c ] [ i ];
			int32_t value = 0;

			if ( explicit_weights ) {
				int32_t w0 = used [ 0 ] ? decoder.head.weights [ 0 ] [ weight_refs [ 0 ] ] [ c ] : 0;
				int32_t w1 = used [ 1 ] ? decoder.head.weights [ 1 ] [ weight_refs [ 1 ] ] [ c ] : 0;
				int32_t o0 = used [ 0 ] ? decoder.head.offsets [ 0 ] [ weight_refs [ 0 ] ] [ c ] * ( 1 << ( depth - 8 ) ) : 0;
				int32_t o1 = used [ 1 ] ? decoder.head.offsets [ 1 ] [ weight_refs [ 1 ] ] [ c ] * ( 1 << ( depth - 8 ) ) : 0;

				if ( used [ 0 ] && used [ 1 ] )
					value = ( ( a * w0 + b * w1 + ( 1 << denom ) ) >> ( denom + 1 ) ) + ( ( o0 + o1 + 1 ) >> 1 );
				else if ( denom >= 1 )
					value = ( ( ( used [ 0 ] ? a * w0 : b * w1 ) + ( 1 << ( denom - 1 ) ) ) >> denom ) + ( used [ 0 ] ? o0 : o1 );
				else
					value = ( used [ 0 ] ? a * w0 : b * w1 ) + ( used [ 0 ] ? o0 : o1 );
			} else if ( implicit_weights ) {
				int32_t w0 = 32;
				int32_t w1 = 32;

				if ( pair_field ) {
					avc_field_weights ( decoder, address, refs [ 0 ], refs [ 1 ], w0, w1 );
				} else {
					w0 = decoder.implicit [ refs [ 0 ] ] [ refs [ 1 ] ] [ 0 ];
					w1 = decoder.implicit [ refs [ 0 ] ] [ refs [ 1 ] ] [ 1 ];
				}

				value = ( a * w0 + b * w1 + 32 ) >> 6;
			} else if ( used [ 0 ] && used [ 1 ] ) {
				value = ( a + b + 1 ) >> 1;
			} else {
				value = used [ 0 ] ? a : b;
			}

			outputs [ c ] [ i ] = avc_clip ( value, depth );
		}
	}
}

void media::avc_build_intra_plane ( avc_decoder& decoder, int32_t address, int32_t plane, const avc_lane& lane ) {
	const avc_block& block = decoder.blocks [ address ];
	const avc_residual& work = *lane.work;
	const avc_sequence& sequence = *decoder.sequence;
	int32_t depth = plane == 0 ? sequence.depth : sequence.chroma_depth;
	int32_t qp = plane == 0 ? block.qp + 6 * ( sequence.depth - 8 ) : block.chroma_qp [ plane - 1 ] + 6 * ( sequence.chroma_depth - 8 );
	bool bypass = avc_bypass ( decoder, block );
	avc_edges edges;
	int32_t prediction [ 256 ];
	int32_t residual [ 64 ];

	if ( block.kind == 2 ) {
		int32_t dc [ 16 ] = { };
		int32_t whole [ 256 ];

		avc_gather ( decoder, address, plane, 0, 0, 16, 16, false, edges );
		avc_predict_large ( edges, work.i16_mode, depth, prediction );

		if ( work.has_dc [ plane ] && !bypass )
			avc_luma_dc ( decoder, lane.scan, work.dc [ plane ], avc_plane_index ( decoder, plane ), qp, dc );

		for ( int32_t k = 0; work.has_dc [ plane ] && bypass && k < 16; k++ )
			dc [ avc_scan4 [ lane.scan ] [ k ] ] = work.dc [ plane ] [ k ];

		for ( int32_t blk = 0; blk < 16; blk++ ) {
			int32_t bx = avc_block_x [ blk ];
			int32_t by = avc_block_y [ blk ];

			if ( bypass ) {
				for ( int32_t k = 0; k < 16; k++ )
					residual [ avc_scan4 [ lane.scan ] [ k ] ] = k == 0 ? dc [ by * 4 + bx ] : work.ac [ plane ] [ blk ] [ k - 1 ];
			} else {
				avc_scale4 ( decoder, lane.scan, work.ac [ plane ] [ blk ], avc_plane_index ( decoder, plane ), qp, true, residual );
				residual [ 0 ] = dc [ by * 4 + bx ];
				avc_transform4 ( residual );
			}

			for ( int32_t y = 0; y < 4; y++ )
				for ( int32_t x = 0; x < 4; x++ )
					whole [ ( by * 4 + y ) * 16 + bx * 4 + x ] = residual [ y * 4 + x ];
		}

		if ( bypass && work.i16_mode < 2 )
			avc_accumulate ( whole, 16, 16, work.i16_mode == 1 );

		avc_store_block ( decoder, address, plane, 0, 0, 16, 16, prediction, whole, depth );

		return;
	}

	if ( block.kind == 1 ) {
		for ( int32_t i8 = 0; i8 < 4; i8++ ) {
			int32_t bx = ( i8 & 1 ) * 8;
			int32_t by = ( i8 >> 1 ) * 8;
			int32_t large [ 64 ];

			avc_gather ( decoder, address, plane, bx, by, 8, 8, i8 != 3, edges );
			avc_filter_edges ( edges );
			avc_predict_square ( edges, 8, block.modes [ i8 * 4 ], depth, prediction );

			if ( bypass ) {
				for ( int32_t k = 0; k < 64; k++ )
					large [ avc_scan8 [ lane.scan ] [ k ] ] = work.wide [ plane ] [ i8 ] [ k ];

				if ( block.modes [ i8 * 4 ] < 2 )
					avc_accumulate ( large, 8, 8, block.modes [ i8 * 4 ] == 1 );
			} else {
				avc_scale8 ( decoder, lane.scan, work.wide [ plane ] [ i8 ], avc_plane_index ( decoder, plane ) * 2, qp, large );
				avc_transform8 ( large );
			}

			avc_store_block ( decoder, address, plane, bx, by, 8, 8, prediction, large, depth );
		}

		return;
	}

	for ( int32_t blk = 0; blk < 16; blk++ ) {
		int32_t bx = avc_block_x [ blk ] * 4;
		int32_t by = avc_block_y [ blk ] * 4;
		int32_t tx = bx + 4;
		int32_t ty = by - 1;
		bool open = ty < 0 || ( tx < 16 && avc_luma_index ( tx / 4, ty / 4 ) < blk );

		avc_gather ( decoder, address, plane, bx, by, 4, 4, open, edges );
		avc_predict_square ( edges, 4, block.modes [ blk ], depth, prediction );

		if ( block.si ) {
			int32_t samples [ 16 ];

			avc_switch_luma ( decoder, prediction, work.ac [ plane ] [ blk ], block.qp, decoder.head.qs, true, samples );
			avc_store_block ( decoder, address, plane, bx, by, 4, 4, samples, nullptr, depth );

			continue;
		}

		if ( bypass ) {
			for ( int32_t k = 0; k < 16; k++ )
				residual [ avc_scan4 [ lane.scan ] [ k ] ] = work.ac [ plane ] [ blk ] [ k ];

			if ( block.modes [ blk ] < 2 )
				avc_accumulate ( residual, 4, 4, block.modes [ blk ] == 1 );
		} else {
			avc_scale4 ( decoder, lane.scan, work.ac [ plane ] [ blk ], avc_plane_index ( decoder, plane ), qp, false, residual );
			avc_transform4 ( residual );
		}

		avc_store_block ( decoder, address, plane, bx, by, 4, 4, prediction, residual, depth );
	}
}

void media::avc_build_chroma ( avc_decoder& decoder, int32_t address, const int32_t* blue_prediction, const int32_t* red_prediction, const avc_lane& lane ) {
	const avc_block& block = decoder.blocks [ address ];
	const avc_residual& work = *lane.work;
	const avc_sequence& sequence = *decoder.sequence;
	int32_t width = avc_chroma_width ( decoder );
	int32_t height = avc_chroma_height ( decoder );
	const int32_t* predictions [ 2 ] = { blue_prediction, red_prediction };

	bool bypass = avc_bypass ( decoder, block );

	for ( int32_t c = 1; c < 3; c++ ) {
		int32_t qp = block.chroma_qp [ c - 1 ] + 6 * ( sequence.chroma_depth - 8 );
		int32_t list = block.intra ? c : 3 + c;
		int32_t dc [ 8 ] = { };
		int32_t whole [ 256 ] = { };

		if ( work.has_dc [ c ] && !bypass )
			avc_chroma_dc ( decoder, work.dc [ c ], list, qp, sequence.chroma, dc );

		if ( work.has_dc [ c ] && bypass ) {
			const int32_t order [ 8 ] = { 0, 2, 1, 5, 3, 6, 4, 7 };

			for ( int32_t i = 0; i < ( sequence.chroma == 1 ? 4 : 8 ); i++ )
				dc [ i ] = work.dc [ c ] [ sequence.chroma == 1 ? i : order [ i ] ];
		}

		for ( int32_t blk = 0; blk < width * height / 16; blk++ ) {
			int32_t bx = ( blk & 1 ) * 4;
			int32_t by = ( blk >> 1 ) * 4;
			int32_t residual [ 16 ];

			if ( bypass ) {
				for ( int32_t k = 0; k < 16; k++ )
					residual [ avc_scan4 [ lane.scan ] [ k ] ] = k == 0 ? dc [ blk ] : work.ac [ c ] [ blk ] [ k - 1 ];
			} else {
				avc_scale4 ( decoder, lane.scan, work.ac [ c ] [ blk ], list, qp, true, residual );
				residual [ 0 ] = dc [ blk ];

				bool any = false;

				for ( int32_t k = 0; k < 16; k++ )
					any = any || residual [ k ] != 0;

				if ( any )
					avc_transform4 ( residual );
			}

			for ( int32_t y = 0; y < 4; y++ )
				for ( int32_t x = 0; x < 4; x++ )
					whole [ ( by + y ) * width + bx + x ] = residual [ y * 4 + x ];
		}

		if ( bypass && block.intra && ( block.chroma_mode == 1 || block.chroma_mode == 2 ) )
			avc_accumulate ( whole, width, height, block.chroma_mode == 1 );

		avc_store_block ( decoder, address, c, 0, 0, width, height, predictions [ c - 1 ], whole, sequence.chroma_depth );
	}
}

void media::avc_residual_plane ( avc_decoder& decoder, int32_t address, int32_t plane, int32_t* residual, const avc_lane& lane ) {
	const avc_block& block = decoder.blocks [ address ];
	const avc_residual& work = *lane.work;
	const avc_sequence& sequence = *decoder.sequence;
	int32_t qp = plane == 0 ? block.qp + 6 * ( sequence.depth - 8 ) : block.chroma_qp [ plane - 1 ] + 6 * ( sequence.chroma_depth - 8 );

	for ( int32_t i = 0; i < 256; i++ )
		residual [ i ] = 0;

	for ( int32_t i8 = 0; i8 < 4; i8++ ) {
		if ( ( block.cbp >> i8 & 1 ) == 0 )
			continue;

		int32_t bx = ( i8 & 1 ) * 8;
		int32_t by = ( i8 >> 1 ) * 8;

		if ( block.wide ) {
			int32_t large [ 64 ];

			if ( avc_bypass ( decoder, block ) ) {
				for ( int32_t k = 0; k < 64; k++ )
					large [ avc_scan8 [ lane.scan ] [ k ] ] = work.wide [ plane ] [ i8 ] [ k ];
			} else {
				avc_scale8 ( decoder, lane.scan, work.wide [ plane ] [ i8 ], avc_plane_index ( decoder, plane ) * 2 + 1, qp, large );
				avc_transform8 ( large );
			}

			for ( int32_t y = 0; y < 8; y++ )
				for ( int32_t x = 0; x < 8; x++ )
					residual [ ( by + y ) * 16 + bx + x ] = large [ y * 8 + x ];

			continue;
		}

		for ( int32_t i4 = 0; i4 < 4; i4++ ) {
			int32_t blk = i8 * 4 + i4;
			int32_t piece [ 16 ];
			int32_t x0 = avc_block_x [ blk ] * 4;
			int32_t y0 = avc_block_y [ blk ] * 4;

			if ( avc_bypass ( decoder, block ) ) {
				for ( int32_t k = 0; k < 16; k++ )
					piece [ avc_scan4 [ lane.scan ] [ k ] ] = work.ac [ plane ] [ blk ] [ k ];
			} else {
				avc_scale4 ( decoder, lane.scan, work.ac [ plane ] [ blk ], 3 + avc_plane_index ( decoder, plane ), qp, false, piece );
				avc_transform4 ( piece );
			}

			for ( int32_t y = 0; y < 4; y++ )
				for ( int32_t x = 0; x < 4; x++ )
					residual [ ( y0 + y ) * 16 + x0 + x ] = piece [ y * 4 + x ];
		}
	}
}

void media::avc_build_macroblock ( avc_decoder& decoder, int32_t address ) {
	avc_lane lane;

	decoder.scan = decoder.blocks [ address ].field ? 1 : 0;
	lane.work = &decoder.work;
	lane.scan = decoder.scan;
	avc_build_lane ( decoder, address, lane );
}

void media::avc_build_lane ( avc_decoder& decoder, int32_t address, const avc_lane& lane ) {
	avc_block& block = decoder.blocks [ address ];
	const avc_sequence& sequence = *decoder.sequence;
	int32_t format = sequence.separate ? 0 : sequence.chroma;
	int32_t width = format == 0 ? 0 : avc_chroma_width ( decoder );
	int32_t height = format == 0 ? 0 : avc_chroma_height ( decoder );

	if ( block.pcm ) {
		int32_t samples [ 256 ];

		for ( int32_t i = 0; i < 256; i++ )
			samples [ i ] = lane.work->pcm [ 0 ] [ i ];

		avc_store_block ( decoder, address, 0, 0, 0, 16, 16, samples, nullptr, sequence.depth );

		for ( int32_t c = 1; c < 3 && format != 0; c++ ) {
			for ( int32_t i = 0; i < width * height; i++ )
				samples [ i ] = lane.work->pcm [ c ] [ i ];

			avc_store_block ( decoder, address, c, 0, 0, width, height, samples, nullptr, sequence.chroma_depth );
		}
	} else if ( block.intra ) {
		avc_build_intra_plane ( decoder, address, 0, lane );

		if ( format == 3 ) {
			avc_build_intra_plane ( decoder, address, 1, lane );
			avc_build_intra_plane ( decoder, address, 2, lane );
		} else if ( format != 0 ) {
			int32_t predictions [ 2 ] [ 256 ];

			for ( int32_t c = 1; c < 3; c++ ) {
				avc_edges edges;

				avc_gather ( decoder, address, c, 0, 0, width, height, false, edges );
				avc_predict_chroma ( edges, width, height, block.chroma_mode, sequence.chroma_depth, format, predictions [ c - 1 ] );
			}

			if ( block.si )
				avc_switched_chroma ( decoder, address, predictions [ 0 ], predictions [ 1 ], true );
			else
				avc_build_chroma ( decoder, address, predictions [ 0 ], predictions [ 1 ], lane );
		}
	} else {
		int32_t luma [ 256 ];
		int32_t chroma [ 2 ] [ 256 ];
		int32_t residual [ 256 ];
		int32_t cw = format == 3 ? 4 : 2;
		int32_t ch = format == 1 ? 2 : 4;

		for ( int32_t blk = 0; blk < 16; blk++ ) {
			int32_t x4 = avc_block_x [ blk ];
			int32_t y4 = avc_block_y [ blk ];
			int32_t piece [ 3 ] [ 16 ];

			avc_inter_block ( decoder, address, x4, y4, piece [ 0 ], piece [ 1 ], piece [ 2 ] );

			for ( int32_t y = 0; y < 4; y++ )
				for ( int32_t x = 0; x < 4; x++ )
					luma [ ( y4 * 4 + y ) * 16 + x4 * 4 + x ] = piece [ 0 ] [ y * 4 + x ];

			for ( int32_t c = 0; c < 2 && format != 0; c++ )
				for ( int32_t y = 0; y < ch; y++ )
					for ( int32_t x = 0; x < cw; x++ )
						chroma [ c ] [ ( y4 * ch + y ) * ( format == 3 ? 16 : 8 ) + x4 * cw + x ] = piece [ 1 + c ] [ y * cw + x ];
		}

		if ( decoder.head.sp && format == 1 ) {
			for ( int32_t blk = 0; blk < 16; blk++ ) {
				int32_t bx = avc_block_x [ blk ] * 4;
				int32_t by = avc_block_y [ blk ] * 4;
				int32_t prediction [ 16 ];
				int32_t samples [ 16 ];

				for ( int32_t y = 0; y < 4; y++ )
					for ( int32_t x = 0; x < 4; x++ )
						prediction [ y * 4 + x ] = luma [ ( by + y ) * 16 + bx + x ];

				avc_switch_luma ( decoder, prediction, lane.work->ac [ 0 ] [ blk ], block.qp, decoder.head.qs, decoder.head.switching, samples );
				avc_store_block ( decoder, address, 0, bx, by, 4, 4, samples, nullptr, sequence.depth );
			}

			avc_switched_chroma ( decoder, address, chroma [ 0 ], chroma [ 1 ], decoder.head.switching );
		} else {
			avc_residual_plane ( decoder, address, 0, residual, lane );
			avc_store_block ( decoder, address, 0, 0, 0, 16, 16, luma, residual, sequence.depth );

			if ( format == 3 ) {
				for ( int32_t c = 1; c < 3; c++ ) {
					avc_residual_plane ( decoder, address, c, residual, lane );
					avc_store_block ( decoder, address, c, 0, 0, 16, 16, chroma [ c - 1 ], residual, sequence.chroma_depth );
				}
			} else if ( format != 0 ) {
				avc_build_chroma ( decoder, address, chroma [ 0 ], chroma [ 1 ], lane );
			}
		}
	}

	avc_keep_motion ( decoder, address );
}

void media::avc_keep_motion ( avc_decoder& decoder, int32_t address ) {
	const avc_block& block = decoder.blocks [ address ];
	avc_frame& frame = decoder.store [ decoder.current ];
	int32_t place = avc_motion_address ( decoder, address );
	int64_t base = static_cast < int64_t > ( place ) * 16;

	frame.intra [ place ] = block.intra ? 1 : 0;
	frame.fields [ place ] = block.field ? 1 : 0;

	for ( int32_t blk = 0; blk < 16; blk++ ) {
		int32_t part = ( avc_block_y [ blk ] >> 1 ) * 2 + ( avc_block_x [ blk ] >> 1 );

		for ( int32_t list = 0; list < 2; list++ ) {
			int32_t reference = block.intra ? -1 : block.refs [ list ] [ part ];
			int32_t slot = -1;
			int32_t parity = -1;
			bool found = avc_reference_of ( decoder, address, list, reference, slot, parity );

			frame.indexes [ ( base + blk ) * 2 + list ] = static_cast < int8_t > ( reference );
			frame.targets [ ( base + blk ) * 2 + list ] = found ? avc_target ( decoder, slot, parity ) : -1;
			frame.vectors [ ( base + blk ) * 4 + list * 2 ] = block.intra ? 0 : block.vectors [ list ] [ blk ] [ 0 ];
			frame.vectors [ ( base + blk ) * 4 + list * 2 + 1 ] = block.intra ? 0 : block.vectors [ list ] [ blk ] [ 1 ];
		}
	}
}