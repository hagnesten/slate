#include "media/video/av1/av1_ipred/av1_ipred.h"
#include "media/video/av1/av1_modes/av1_modes.h"
#include "media/video/av1/av1_lookup/av1_lookup.h"
#include "media/video/av1/av1_tables/av1_tables.h"
#include "base/math/math.h"

bool media::av1_smooth_mode ( int32_t mode ) {
	return mode == av1_smooth_pred || mode == av1_smooth_v_pred || mode == av1_smooth_h_pred;
}

bool media::av1_smooth_at ( av1_decoder& decoder, int32_t row, int32_t col, int32_t plane ) {
	const av1_mi& mi = av1_mi_at ( decoder, row, col );

	if ( plane == 0 )
		return av1_smooth_mode ( mi.y_mode );

	if ( mi.ref [ 0 ] > 0 )
		return false;

	return av1_smooth_mode ( mi.uv_mode );
}

int32_t media::av1_filter_type ( av1_decoder& decoder, av1_lane& lane, int32_t plane ) {
	const av1_block& b = lane.block;
	const av1_sequence& sequence = decoder.sequence;
	bool above = false;
	bool left = false;

	if ( plane == 0 ? b.avail_u : b.avail_u_chroma ) {
		int32_t r = b.row - 1;
		int32_t c = b.col;

		if ( plane > 0 ) {
			if ( sequence.sub_x && !( b.col & 1 ) )
				c++;

			if ( sequence.sub_y && ( b.row & 1 ) )
				r--;
		}

		above = av1_smooth_at ( decoder, r, c, plane );
	}

	if ( plane == 0 ? b.avail_l : b.avail_l_chroma ) {
		int32_t r = b.row;
		int32_t c = b.col - 1;

		if ( plane > 0 ) {
			if ( sequence.sub_x && ( b.col & 1 ) )
				c--;

			if ( sequence.sub_y && !( b.row & 1 ) )
				r++;
		}

		left = av1_smooth_at ( decoder, r, c, plane );
	}

	return above || left ? 1 : 0;
}

int32_t media::av1_edge_strength ( int32_t w, int32_t h, int32_t type, int32_t delta ) {
	int32_t d = delta < 0 ? -delta : delta;
	int32_t size = w + h;

	if ( d == 0 )
		return 0;

	if ( type == 0 ) {
		if ( size <= 8 )
			return d >= 56 ? 1 : 0;

		if ( size <= 16 )
			return d >= 40 ? 1 : 0;

		if ( size <= 24 )
			return ( d >= 8 ? 1 : 0 ) + ( d >= 16 ? 1 : 0 ) + ( d >= 32 ? 1 : 0 );

		if ( size <= 32 )
			return 1 + ( d >= 4 ? 1 : 0 ) + ( d >= 32 ? 1 : 0 );

		return 3;
	}

	if ( size <= 8 )
		return ( d >= 40 ? 1 : 0 ) + ( d >= 64 ? 1 : 0 );

	if ( size <= 16 )
		return ( d >= 20 ? 1 : 0 ) + ( d >= 48 ? 1 : 0 );

	if ( size <= 24 )
		return d >= 4 ? 3 : 0;

	return 3;
}

bool media::av1_edge_upsample ( int32_t w, int32_t h, int32_t type, int32_t delta ) {
	int32_t d = delta < 0 ? -delta : delta;
	int32_t size = w + h;

	if ( d <= 0 || d >= 40 )
		return false;

	return type ? size <= 8 : size <= 16;
}

void media::av1_filter_edge ( uint16_t* edge, int32_t count, int32_t strength ) {
	constexpr int32_t kernel [ 3 ] [ 5 ] = { { 0, 4, 8, 4, 0 }, { 0, 5, 6, 5, 0 }, { 2, 4, 4, 4, 2 } };
	uint16_t copy [ 300 ] = { };

	if ( strength == 0 )
		return;

	for ( int32_t i = 0; i < count; i++ )
		copy [ i ] = edge [ i ];

	for ( int32_t i = 1; i < count; i++ ) {
		int32_t sum = 0;

		for ( int32_t j = 0; j < 5; j++ ) {
			int32_t k = base::clamp ( i - 2 + j, 0, count - 1 );

			sum += kernel [ strength - 1 ] [ j ] * copy [ k ];
		}

		edge [ i ] = static_cast < uint16_t > ( ( sum + 8 ) >> 4 );
	}
}

void media::av1_upsample_edge ( uint16_t* edge, int32_t count, int32_t depth ) {
	int32_t dup [ 64 ] = { };
	int32_t high = ( 1 << depth ) - 1;

	dup [ 0 ] = edge [ -1 ];

	for ( int32_t i = -1; i < count; i++ )
		dup [ i + 2 ] = edge [ i ];

	dup [ count + 2 ] = edge [ count - 1 ];
	edge [ -2 ] = static_cast < uint16_t > ( dup [ 0 ] );

	for ( int32_t i = 0; i < count; i++ ) {
		int32_t sum = -dup [ i ] + 9 * dup [ i + 1 ] + 9 * dup [ i + 2 ] - dup [ i + 3 ];

		sum = base::clamp ( ( sum + 8 ) >> 4, 0, high );
		edge [ 2 * i - 1 ] = static_cast < uint16_t > ( sum );
		edge [ 2 * i ] = static_cast < uint16_t > ( dup [ i + 2 ] );
	}
}

void media::av1_predict_directional ( uint16_t* out, int32_t stride, int32_t w, int32_t h, const uint16_t* above, const uint16_t* left, int32_t angle, int32_t up_above, int32_t up_left ) {
	if ( angle == 90 ) {
		for ( int32_t i = 0; i < h; i++ )
			for ( int32_t j = 0; j < w; j++ )
				out [ i * stride + j ] = above [ j ];

		return;
	}

	if ( angle == 180 ) {
		for ( int32_t i = 0; i < h; i++ )
			for ( int32_t j = 0; j < w; j++ )
				out [ i * stride + j ] = left [ i ];

		return;
	}

	if ( angle < 90 ) {
		int32_t dx = av1_dr_intra_derivative [ angle ];
		int32_t max_base = ( w + h - 1 ) << up_above;

		for ( int32_t i = 0; i < h; i++ ) {
			int32_t idx = ( i + 1 ) * dx;
			int32_t shift = ( ( idx << up_above ) & 0x3f ) >> 1;

			for ( int32_t j = 0; j < w; j++ ) {
				int32_t position = ( idx >> ( 6 - up_above ) ) + ( j << up_above );

				if ( position < max_base )
					out [ i * stride + j ] = static_cast < uint16_t > ( ( above [ position ] * ( 32 - shift ) + above [ position + 1 ] * shift + 16 ) >> 5 );
				else
					out [ i * stride + j ] = above [ max_base ];
			}
		}

		return;
	}

	if ( angle > 180 ) {
		int32_t dy = av1_dr_intra_derivative [ 270 - angle ];
		int32_t max_base = ( w + h - 1 ) << up_left;

		for ( int32_t j = 0; j < w; j++ ) {
			int32_t idx = ( j + 1 ) * dy;
			int32_t shift = ( ( idx << up_left ) & 0x3f ) >> 1;

			for ( int32_t i = 0; i < h; i++ ) {
				int32_t position = ( idx >> ( 6 - up_left ) ) + ( i << up_left );

				if ( position < max_base )
					out [ i * stride + j ] = static_cast < uint16_t > ( ( left [ position ] * ( 32 - shift ) + left [ position + 1 ] * shift + 16 ) >> 5 );
				else
					out [ i * stride + j ] = left [ max_base ];
			}
		}

		return;
	}

	int32_t dx = av1_dr_intra_derivative [ 180 - angle ];
	int32_t dy = av1_dr_intra_derivative [ angle - 90 ];
	int32_t min_base = -( 1 << up_above );

	for ( int32_t i = 0; i < h; i++ ) {
		for ( int32_t j = 0; j < w; j++ ) {
			int32_t idx = ( j << 6 ) - ( i + 1 ) * dx;
			int32_t position = idx >> ( 6 - up_above );

			if ( position >= min_base ) {
				int32_t shift = ( ( idx * ( 1 << up_above ) ) & 0x3f ) >> 1;

				out [ i * stride + j ] = static_cast < uint16_t > ( ( above [ position ] * ( 32 - shift ) + above [ position + 1 ] * shift + 16 ) >> 5 );
			} else {
				idx = ( i << 6 ) - ( j + 1 ) * dy;
				position = idx >> ( 6 - up_left );

				int32_t shift = ( ( idx * ( 1 << up_left ) ) & 0x3f ) >> 1;

				out [ i * stride + j ] = static_cast < uint16_t > ( ( left [ position ] * ( 32 - shift ) + left [ position + 1 ] * shift + 16 ) >> 5 );
			}
		}
	}
}

void media::av1_predict_smooth ( uint16_t* out, int32_t stride, int32_t log2w, int32_t log2h, const uint16_t* above, const uint16_t* left, int32_t mode ) {
	int32_t w = 1 << log2w;
	int32_t h = 1 << log2h;
	const uint8_t* weights_x = av1_smooth_weights + w - 4;
	const uint8_t* weights_y = av1_smooth_weights + h - 4;

	for ( int32_t i = 0; i < h; i++ ) {
		for ( int32_t j = 0; j < w; j++ ) {
			int32_t value = 0;

			if ( mode == av1_smooth_pred )
				value = ( weights_y [ i ] * above [ j ] + ( 256 - weights_y [ i ] ) * left [ h - 1 ] + weights_x [ j ] * left [ i ] + ( 256 - weights_x [ j ] ) * above [ w - 1 ] + 256 ) >> 9;
			else if ( mode == av1_smooth_v_pred )
				value = ( weights_y [ i ] * above [ j ] + ( 256 - weights_y [ i ] ) * left [ h - 1 ] + 128 ) >> 8;
			else
				value = ( weights_x [ j ] * left [ i ] + ( 256 - weights_x [ j ] ) * above [ w - 1 ] + 128 ) >> 8;

			out [ i * stride + j ] = static_cast < uint16_t > ( value );
		}
	}
}

void media::av1_predict_paeth ( uint16_t* out, int32_t stride, int32_t w, int32_t h, const uint16_t* above, const uint16_t* left ) {
	int32_t corner = above [ -1 ];

	for ( int32_t i = 0; i < h; i++ ) {
		for ( int32_t j = 0; j < w; j++ ) {
			int32_t estimate = above [ j ] + left [ i ] - corner;
			int32_t to_left = base::magnitude ( estimate - left [ i ] );
			int32_t to_top = base::magnitude ( estimate - above [ j ] );
			int32_t to_corner = base::magnitude ( estimate - corner );

			if ( to_left <= to_top && to_left <= to_corner )
				out [ i * stride + j ] = left [ i ];
			else if ( to_top <= to_corner )
				out [ i * stride + j ] = above [ j ];
			else
				out [ i * stride + j ] = static_cast < uint16_t > ( corner );
		}
	}
}

void media::av1_predict_dc ( uint16_t* out, int32_t stride, int32_t log2w, int32_t log2h, const uint16_t* above, const uint16_t* left, bool have_above, bool have_left, int32_t depth ) {
	int32_t w = 1 << log2w;
	int32_t h = 1 << log2h;
	int32_t average = 1 << ( depth - 1 );

	if ( have_above && have_left ) {
		int32_t sum = 0;

		for ( int32_t k = 0; k < w; k++ )
			sum += above [ k ];

		for ( int32_t k = 0; k < h; k++ )
			sum += left [ k ];

		average = ( sum + ( ( w + h ) >> 1 ) ) / ( w + h );
	} else if ( have_left ) {
		int32_t sum = 0;

		for ( int32_t k = 0; k < h; k++ )
			sum += left [ k ];

		average = ( sum + ( h >> 1 ) ) >> log2h;
	} else if ( have_above ) {
		int32_t sum = 0;

		for ( int32_t k = 0; k < w; k++ )
			sum += above [ k ];

		average = ( sum + ( w >> 1 ) ) >> log2w;
	}

	for ( int32_t i = 0; i < h; i++ )
		for ( int32_t j = 0; j < w; j++ )
			out [ i * stride + j ] = static_cast < uint16_t > ( average );
}

void media::av1_predict_filter ( uint16_t* out, int32_t stride, int32_t w, int32_t h, const uint16_t* above, const uint16_t* left, int32_t mode, int32_t depth ) {
	int32_t buffer [ 33 ] [ 33 ] = { };
	int32_t high = ( 1 << depth ) - 1;

	for ( int32_t r = 0; r < h; r++ )
		buffer [ r + 1 ] [ 0 ] = left [ r ];

	for ( int32_t c = 0; c <= w; c++ )
		buffer [ 0 ] [ c ] = above [ c - 1 ];

	for ( int32_t r = 1; r < h + 1; r += 2 ) {
		for ( int32_t c = 1; c < w + 1; c += 4 ) {
			int32_t p [ 7 ] = { buffer [ r - 1 ] [ c - 1 ], buffer [ r - 1 ] [ c ], buffer [ r - 1 ] [ c + 1 ], buffer [ r - 1 ] [ c + 2 ], buffer [ r - 1 ] [ c + 3 ], buffer [ r ] [ c - 1 ], buffer [ r + 1 ] [ c - 1 ] };

			for ( int32_t k = 0; k < 8; k++ ) {
				int32_t sum = 0;

				for ( int32_t t = 0; t < 7; t++ )
					sum += av1_filter_intra_taps [ mode ] [ k ] [ t ] * p [ t ];

				buffer [ r + ( k >> 2 ) ] [ c + ( k & 3 ) ] = base::clamp ( ( sum + 8 ) >> 4, 0, high );
			}
		}
	}

	for ( int32_t r = 0; r < h; r++ )
		for ( int32_t c = 0; c < w; c++ )
			out [ r * stride + c ] = static_cast < uint16_t > ( buffer [ r + 1 ] [ c + 1 ] );
}

void media::av1_predict_intra ( av1_decoder& decoder, av1_lane& lane, int32_t plane, int32_t x, int32_t y, bool have_left, bool have_above, bool have_above_right, bool have_below_left, int32_t mode, int32_t log2w, int32_t log2h ) {
	const av1_block& b = lane.block;
	const av1_sequence& sequence = decoder.sequence;
	const av1_header& header = decoder.header;
	av1_frame& frame = decoder.pool [ decoder.current ];
	int32_t stride = frame.stride [ plane ];
	uint16_t* pixels = frame.planes [ plane ].data ( );
	uint16_t* out = pixels + y * stride + x;
	int32_t depth = sequence.depth;
	int32_t sx = plane ? sequence.sub_x : 0;
	int32_t sy = plane ? sequence.sub_y : 0;
	int32_t w = 1 << log2w;
	int32_t h = 1 << log2h;
	int32_t max_x = ( ( header.mi_cols * 4 ) >> sx ) - 1;
	int32_t max_y = ( ( header.mi_rows * 4 ) >> sy ) - 1;
	uint16_t above_data [ av1_edge_size ] = { };
	uint16_t left_data [ av1_edge_size ] = { };
	uint16_t* above = above_data + av1_edge_pad;
	uint16_t* left = left_data + av1_edge_pad;
	int32_t count = w + h;
	int32_t middle = 1 << ( depth - 1 );

	for ( int32_t i = 0; i < count; i++ ) {
		if ( !have_above && have_left ) {
			above [ i ] = out [ -1 ];
		} else if ( !have_above ) {
			above [ i ] = static_cast < uint16_t > ( middle - 1 );
		} else {
			int32_t limit = base::least ( max_x, x + ( have_above_right ? 2 * w : w ) - 1 );

			above [ i ] = pixels [ ( y - 1 ) * stride + base::least ( limit, x + i ) ];
		}
	}

	for ( int32_t i = 0; i < count; i++ ) {
		if ( !have_left && have_above ) {
			left [ i ] = out [ -stride ];
		} else if ( !have_left ) {
			left [ i ] = static_cast < uint16_t > ( middle + 1 );
		} else {
			int32_t limit = base::least ( max_y, y + ( have_below_left ? 2 * h : h ) - 1 );

			left [ i ] = pixels [ base::least ( limit, y + i ) * stride + x - 1 ];
		}
	}

	if ( have_above && have_left )
		above [ -1 ] = out [ -stride - 1 ];
	else if ( have_above )
		above [ -1 ] = out [ -stride ];
	else if ( have_left )
		above [ -1 ] = out [ -1 ];
	else
		above [ -1 ] = static_cast < uint16_t > ( middle );

	left [ -1 ] = above [ -1 ];

	if ( plane == 0 && b.filter_intra ) {
		av1_predict_filter ( out, stride, w, h, above, left, b.filter_intra_mode, depth );

		return;
	}

	bool directional = mode >= av1_v_pred && mode <= av1_d67_pred;

	if ( directional ) {
		int32_t angle = av1_mode_angle [ mode ] + ( plane == 0 ? b.angle_y : b.angle_uv ) * 3;
		int32_t up_above = 0;
		int32_t up_left = 0;

		if ( sequence.intra_edge && angle != 90 && angle != 180 ) {
			if ( angle > 90 && angle < 180 && w + h >= 24 ) {
				int32_t corner = ( left [ 0 ] * 5 + above [ -1 ] * 6 + above [ 0 ] * 5 + 8 ) >> 4;

				above [ -1 ] = static_cast < uint16_t > ( corner );
				left [ -1 ] = static_cast < uint16_t > ( corner );
			}

			int32_t type = av1_filter_type ( decoder, lane, plane );

			if ( have_above ) {
				int32_t strength = av1_edge_strength ( w, h, type, angle - 90 );
				int32_t pixels_needed = base::least ( w, max_x - x + 1 ) + ( angle < 90 ? h : 0 ) + 1;

				av1_filter_edge ( above - 1, pixels_needed, strength );
			}

			if ( have_left ) {
				int32_t strength = av1_edge_strength ( w, h, type, angle - 180 );
				int32_t pixels_needed = base::least ( h, max_y - y + 1 ) + ( angle > 180 ? w : 0 ) + 1;

				av1_filter_edge ( left - 1, pixels_needed, strength );
			}

			if ( av1_edge_upsample ( w, h, type, angle - 90 ) ) {
				up_above = 1;
				av1_upsample_edge ( above, w + ( angle < 90 ? h : 0 ), depth );
			}

			if ( av1_edge_upsample ( w, h, type, angle - 180 ) ) {
				up_left = 1;
				av1_upsample_edge ( left, h + ( angle > 180 ? w : 0 ), depth );
			}
		}

		av1_predict_directional ( out, stride, w, h, above, left, angle, up_above, up_left );

		return;
	}

	if ( av1_smooth_mode ( mode ) ) {
		av1_predict_smooth ( out, stride, log2w, log2h, above, left, mode );

		return;
	}

	if ( mode == av1_dc_pred ) {
		av1_predict_dc ( out, stride, log2w, log2h, above, left, have_above, have_left, depth );

		return;
	}

	av1_predict_paeth ( out, stride, w, h, above, left );
}

void media::av1_predict_palette ( av1_decoder& decoder, av1_lane& lane, int32_t plane, int32_t start_x, int32_t start_y, int32_t x, int32_t y, int32_t size ) {
	const av1_block& b = lane.block;
	av1_frame& frame = decoder.pool [ decoder.current ];
	int32_t stride = frame.stride [ plane ];
	uint16_t* out = frame.planes [ plane ].data ( ) + start_y * stride + start_x;
	int32_t w = av1_tx_wide [ size ];
	int32_t h = av1_tx_high [ size ];
	const uint8_t* map = lane.color_map [ plane ? 1 : 0 ];
	int32_t sx = plane ? decoder.sequence.sub_x : 0;
	int32_t map_stride = av1_block_wide [ b.size ] >> sx;

	if ( plane && map_stride < 4 )
		map_stride += 2;

	for ( int32_t i = 0; i < h; i++ )
		for ( int32_t j = 0; j < w; j++ )
			out [ i * stride + j ] = b.palette_colors [ plane ] [ map [ ( y * 4 + i ) * map_stride + x * 4 + j ] ];
}

void media::av1_predict_cfl ( av1_decoder& decoder, av1_lane& lane, int32_t plane, int32_t start_x, int32_t start_y, int32_t size ) {
	const av1_block& b = lane.block;
	const av1_sequence& sequence = decoder.sequence;
	av1_frame& frame = decoder.pool [ decoder.current ];
	int32_t w = av1_tx_wide [ size ];
	int32_t h = av1_tx_high [ size ];
	int32_t sx = sequence.sub_x;
	int32_t sy = sequence.sub_y;
	int32_t alpha = plane == 1 ? b.cfl_u : b.cfl_v;
	int32_t luma_stride = frame.stride [ 0 ];
	const uint16_t* luma = frame.planes [ 0 ].data ( );
	int32_t stride = frame.stride [ plane ];
	uint16_t* out = frame.planes [ plane ].data ( ) + start_y * stride + start_x;
	int32_t high = ( 1 << sequence.depth ) - 1;
	int32_t values [ 32 * 32 ] = { };
	int32_t sum = 0;

	for ( int32_t i = 0; i < h; i++ ) {
		int32_t luma_y = base::least ( ( start_y + i ) << sy, lane.max_luma_h - ( 1 << sy ) );

		for ( int32_t j = 0; j < w; j++ ) {
			int32_t luma_x = base::least ( ( start_x + j ) << sx, lane.max_luma_w - ( 1 << sx ) );
			int32_t total = 0;

			for ( int32_t dy = 0; dy <= sy; dy++ )
				for ( int32_t dx = 0; dx <= sx; dx++ )
					total += luma [ ( luma_y + dy ) * luma_stride + luma_x + dx ];

			int32_t value = total << ( 3 - sx - sy );

			values [ i * w + j ] = value;
			sum += value;
		}
	}

	int32_t bits = av1_tx_wide_log2 [ size ] + av1_tx_high_log2 [ size ];
	int32_t average = ( sum + ( 1 << ( bits - 1 ) ) ) >> bits;

	for ( int32_t i = 0; i < h; i++ ) {
		for ( int32_t j = 0; j < w; j++ ) {
			int32_t scaled = alpha * ( values [ i * w + j ] - average );

			scaled = scaled < 0 ? -( ( -scaled + 32 ) >> 6 ) : ( scaled + 32 ) >> 6;
			out [ i * stride + j ] = static_cast < uint16_t > ( base::clamp ( out [ i * stride + j ] + scaled, 0, high ) );
		}
	}
}