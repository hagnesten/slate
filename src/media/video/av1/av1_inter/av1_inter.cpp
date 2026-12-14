#include "media/video/av1/av1_inter/av1_inter.h"
#include "media/video/av1/av1_ipred/av1_ipred.h"
#include "media/video/av1/av1_recon/av1_recon.h"
#include "media/video/av1/av1_itx/av1_itx.h"
#include "media/video/av1/av1_mvs/av1_mvs.h"
#include "media/video/av1/av1_obu/av1_obu.h"
#include "media/video/av1/av1_modes/av1_modes.h"
#include "media/video/av1/av1_lookup/av1_lookup.h"
#include "media/video/av1/av1_tables/av1_tables.h"
#include "base/math/math.h"

media::av1_rounding media::av1_round_bits ( int32_t depth, bool compound ) {
	av1_rounding rounding;

	rounding.first = 3;
	rounding.second = compound ? 7 : 11;

	if ( depth == 12 ) {
		rounding.first += 2;

		if ( !compound )
			rounding.second -= 2;
	}

	rounding.post = 14 - rounding.first - rounding.second;

	return rounding;
}

const media::av1_frame* media::av1_reference ( const av1_decoder& decoder, int32_t ref, bool intrabc ) {
	if ( intrabc )
		return &decoder.pool [ decoder.current ];

	if ( ref < 1 || ref > 7 )
		return nullptr;

	int32_t slot = decoder.ref_map [ decoder.header.ref_idx [ ref - 1 ] ];

	if ( slot < 0 || decoder.pool [ slot ].planes [ 0 ].empty ( ) )
		return nullptr;

	return &decoder.pool [ slot ];
}

media::av1_motion_start media::av1_scale_motion ( const av1_decoder& decoder, const av1_frame& reference, int32_t plane, int32_t x, int32_t y, const int16_t* mv ) {
	const av1_header& header = decoder.header;
	int32_t sx = plane ? decoder.sequence.sub_x : 0;
	int32_t sy = plane ? decoder.sequence.sub_y : 0;
	int64_t scale_x = ( ( static_cast < int64_t > ( reference.upscaled_width ) << 14 ) + header.width / 2 ) / header.width;
	int64_t scale_y = ( ( static_cast < int64_t > ( reference.height ) << 14 ) + header.height / 2 ) / header.height;
	int64_t origin_x = ( static_cast < int64_t > ( x ) << 4 ) + ( ( 2 * mv [ 1 ] ) >> sx ) + 8;
	int64_t origin_y = ( static_cast < int64_t > ( y ) << 4 ) + ( ( 2 * mv [ 0 ] ) >> sy ) + 8;
	int64_t base_x = origin_x * scale_x - ( static_cast < int64_t > ( 8 ) << 14 );
	int64_t base_y = origin_y * scale_y - ( static_cast < int64_t > ( 8 ) << 14 );
	av1_motion_start start;

	start.x = static_cast < int32_t > ( ( base_x < 0 ? -av1_round_shift ( -base_x, 8 ) : av1_round_shift ( base_x, 8 ) ) + 32 );
	start.y = static_cast < int32_t > ( ( base_y < 0 ? -av1_round_shift ( -base_y, 8 ) : av1_round_shift ( base_y, 8 ) ) + 32 );
	start.step_x = static_cast < int32_t > ( av1_round_shift ( scale_x, 4 ) );
	start.step_y = static_cast < int32_t > ( av1_round_shift ( scale_y, 4 ) );

	return start;
}

int32_t media::av1_filter_index ( int32_t filter, int32_t size ) {
	if ( size <= 4 ) {
		if ( filter == 0 || filter == 2 )
			return 4;

		if ( filter == 1 )
			return 5;
	}

	return filter;
}

void media::av1_block_inter ( av1_decoder& decoder, av1_lane& lane, const av1_frame& reference, int32_t plane, const av1_motion_start& start, int32_t w, int32_t h, const int32_t* filters, const av1_rounding& rounding, int32_t* out, int32_t stride ) {
	int32_t sx = plane ? decoder.sequence.sub_x : 0;
	int32_t sy = plane ? decoder.sequence.sub_y : 0;
	int32_t last_x = ( ( reference.upscaled_width + sx ) >> sx ) - 1;
	int32_t last_y = ( ( reference.height + sy ) >> sy ) - 1;
	int32_t ref_stride = reference.stride [ plane ];
	const uint16_t* pixels = reference.planes [ plane ].data ( );
	int32_t inter_h = ( ( ( h - 1 ) * start.step_y + 1023 ) >> 10 ) + 8;
	int32_t filter_x = av1_filter_index ( filters [ 1 ], w );
	int32_t filter_y = av1_filter_index ( filters [ 0 ], h );
	int32_t* middle = lane.intermediate;

	if ( inter_h > 272 )
		inter_h = 272;

	int32_t x0 = start.x >> 10;
	int32_t y0 = start.y >> 10;

	if ( start.step_x == 1024 && start.step_y == 1024 && x0 >= 3 && y0 >= 3 && x0 + w + 4 <= last_x && y0 + h + 4 <= last_y ) {
		av1_block_inter_inside ( pixels + ( y0 - 3 ) * ref_stride + x0 - 3, ref_stride, av1_subpel_filters [ filter_x ] [ ( start.x >> 6 ) & 15 ], av1_subpel_filters [ filter_y ] [ ( ( start.y & 1023 ) >> 6 ) & 15 ], w, h, rounding, middle, out, stride );

		return;
	}

	for ( int32_t r = 0; r < inter_h; r++ ) {
		const uint16_t* row = pixels + base::clamp ( ( start.y >> 10 ) + r - 3, 0, last_y ) * ref_stride;

		for ( int32_t c = 0; c < w; c++ ) {
			int32_t p = start.x + start.step_x * c;
			const int16_t* kernel = av1_subpel_filters [ filter_x ] [ ( p >> 6 ) & 15 ];
			int32_t sum = 0;

			for ( int32_t t = 0; t < 8; t++ )
				sum += kernel [ t ] * row [ base::clamp ( ( p >> 10 ) + t - 3, 0, last_x ) ];

			middle [ r * w + c ] = ( sum + ( 1 << ( rounding.first - 1 ) ) ) >> rounding.first;
		}
	}

	for ( int32_t r = 0; r < h; r++ ) {
		int32_t p = ( start.y & 1023 ) + start.step_y * r;
		const int16_t* kernel = av1_subpel_filters [ filter_y ] [ ( p >> 6 ) & 15 ];
		int32_t base_row = p >> 10;

		for ( int32_t c = 0; c < w; c++ ) {
			int32_t sum = 0;

			for ( int32_t t = 0; t < 8; t++ )
				sum += kernel [ t ] * middle [ ( base_row + t ) * w + c ];

			out [ r * stride + c ] = ( sum + ( 1 << ( rounding.second - 1 ) ) ) >> rounding.second;
		}
	}
}

void media::av1_block_inter_inside ( const uint16_t* pixels, int32_t ref_stride, const int16_t* kx, const int16_t* ky, int32_t w, int32_t h, const av1_rounding& rounding, int32_t* middle, int32_t* out, int32_t stride ) {
	int32_t first = rounding.first;
	int32_t second = rounding.second;
	int32_t round_first = 1 << ( first - 1 );
	int32_t round_second = 1 << ( second - 1 );
	int32_t k0 = kx [ 0 ];
	int32_t k1 = kx [ 1 ];
	int32_t k2 = kx [ 2 ];
	int32_t k3 = kx [ 3 ];
	int32_t k4 = kx [ 4 ];
	int32_t k5 = kx [ 5 ];
	int32_t k6 = kx [ 6 ];
	int32_t k7 = kx [ 7 ];
	bool whole_x = k3 == 128;
	bool whole_y = ky [ 3 ] == 128;
	int32_t row_begin = whole_y ? 3 : 0;
	int32_t row_end = whole_y ? h + 3 : h + 7;

	for ( int32_t r = row_begin; r < row_end; r++ ) {
		const uint16_t* row = pixels + r * ref_stride;
		int32_t* line = middle + r * w;

		if ( whole_x ) {
			for ( int32_t c = 0; c < w; c++ )
				line [ c ] = ( 128 * row [ c + 3 ] + round_first ) >> first;

			continue;
		}

		for ( int32_t c = 0; c < w; c++ ) {
			const uint16_t* p = row + c;
			int32_t sum = k0 * p [ 0 ] + k1 * p [ 1 ] + k2 * p [ 2 ] + k3 * p [ 3 ] + k4 * p [ 4 ] + k5 * p [ 5 ] + k6 * p [ 6 ] + k7 * p [ 7 ];

			line [ c ] = ( sum + round_first ) >> first;
		}
	}

	if ( whole_y ) {
		for ( int32_t r = 0; r < h; r++ ) {
			const int32_t* m = middle + ( r + 3 ) * w;
			int32_t* target = out + r * stride;

			for ( int32_t c = 0; c < w; c++ )
				target [ c ] = ( 128 * m [ c ] + round_second ) >> second;
		}

		return;
	}

	int32_t v0 = ky [ 0 ];
	int32_t v1 = ky [ 1 ];
	int32_t v2 = ky [ 2 ];
	int32_t v3 = ky [ 3 ];
	int32_t v4 = ky [ 4 ];
	int32_t v5 = ky [ 5 ];
	int32_t v6 = ky [ 6 ];
	int32_t v7 = ky [ 7 ];

	for ( int32_t r = 0; r < h; r++ ) {
		const int32_t* m = middle + r * w;
		int32_t* target = out + r * stride;

		for ( int32_t c = 0; c < w; c++ ) {
			int32_t sum = v0 * m [ c ] + v1 * m [ c + w ] + v2 * m [ c + 2 * w ] + v3 * m [ c + 3 * w ] + v4 * m [ c + 4 * w ] + v5 * m [ c + 5 * w ] + v6 * m [ c + 6 * w ] + v7 * m [ c + 7 * w ];

			target [ c ] = ( sum + round_second ) >> second;
		}
	}
}

int32_t media::av1_divisor ( uint64_t value, int32_t& shift ) {
	int32_t n = 0;

	while ( n < 63 && ( value >> ( n + 1 ) ) != 0 )
		n++;

	int64_t e = static_cast < int64_t > ( value - ( static_cast < uint64_t > ( 1 ) << n ) );
	int64_t f = n > 8 ? av1_round_shift ( e, n - 8 ) : e << ( 8 - n );

	shift = n + 14;

	return av1_div_lut [ f ];
}

bool media::av1_shear ( const int32_t* params, int32_t* shear ) {
	if ( params [ 2 ] <= 0 )
		return false;

	int32_t alpha = base::clamp ( params [ 2 ] - 65536, -32768, 32767 );
	int32_t beta = base::clamp ( params [ 3 ], -32768, 32767 );
	int32_t shift = 0;
	int64_t y = av1_divisor ( static_cast < uint64_t > ( params [ 2 ] ), shift );
	int64_t v = ( static_cast < int64_t > ( params [ 4 ] ) * 65536 ) * y;
	int64_t rounded = v < 0 ? -av1_round_shift ( -v, shift ) : av1_round_shift ( v, shift );
	int32_t gamma = static_cast < int32_t > ( base::clamp ( rounded, static_cast < int64_t > ( -32768 ), static_cast < int64_t > ( 32767 ) ) );

	v = static_cast < int64_t > ( params [ 3 ] ) * params [ 4 ] * y;
	rounded = v < 0 ? -av1_round_shift ( -v, shift ) : av1_round_shift ( v, shift );

	int32_t delta = static_cast < int32_t > ( base::clamp ( static_cast < int64_t > ( params [ 5 ] ) - rounded - 65536, static_cast < int64_t > ( -32768 ), static_cast < int64_t > ( 32767 ) ) );
	int32_t values [ 4 ] = { alpha, beta, gamma, delta };

	for ( int32_t i = 0; i < 4; i++ ) {
		int32_t value = values [ i ];
		int32_t reduced = value < 0 ? -( ( -value + 32 ) >> 6 ) : ( value + 32 ) >> 6;

		shear [ i ] = reduced * 64;
	}

	if ( 4 * base::magnitude ( shear [ 0 ] ) + 7 * base::magnitude ( shear [ 1 ] ) >= 65536 )
		return false;

	if ( 4 * base::magnitude ( shear [ 2 ] ) + 4 * base::magnitude ( shear [ 3 ] ) >= 65536 )
		return false;

	return true;
}

void media::av1_block_warp ( av1_decoder& decoder, const av1_frame& reference, int32_t plane, const int32_t* params, const int32_t* shear, int32_t x, int32_t y, int32_t i8, int32_t j8, int32_t w, int32_t h, const av1_rounding& rounding, int32_t* out, int32_t stride ) {
	int32_t sx = plane ? decoder.sequence.sub_x : 0;
	int32_t sy = plane ? decoder.sequence.sub_y : 0;
	int32_t last_x = ( ( reference.upscaled_width + sx ) >> sx ) - 1;
	int32_t last_y = ( ( reference.height + sy ) >> sy ) - 1;
	int32_t ref_stride = reference.stride [ plane ];
	const uint16_t* pixels = reference.planes [ plane ].data ( );
	int32_t src_x = ( x + j8 * 8 + 4 ) << sx;
	int32_t src_y = ( y + i8 * 8 + 4 ) << sy;
	int64_t dst_x = static_cast < int64_t > ( params [ 2 ] ) * src_x + static_cast < int64_t > ( params [ 3 ] ) * src_y + params [ 0 ];
	int64_t dst_y = static_cast < int64_t > ( params [ 4 ] ) * src_x + static_cast < int64_t > ( params [ 5 ] ) * src_y + params [ 1 ];
	int64_t x4 = dst_x >> sx;
	int64_t y4 = dst_y >> sy;
	int32_t ix4 = static_cast < int32_t > ( x4 >> 16 );
	int32_t iy4 = static_cast < int32_t > ( y4 >> 16 );
	int32_t sx4 = static_cast < int32_t > ( x4 & 0xffff );
	int32_t sy4 = static_cast < int32_t > ( y4 & 0xffff );
	int32_t alpha = shear [ 0 ];
	int32_t beta = shear [ 1 ];
	int32_t gamma = shear [ 2 ];
	int32_t delta = shear [ 3 ];
	int32_t middle [ 15 * 8 ] = { };

	sx4 += alpha * -4 + beta * -4;
	sy4 += gamma * -4 + delta * -4;
	sx4 &= ~63;
	sy4 &= ~63;

	for ( int32_t k = -7; k < 8; k++ ) {
		const uint16_t* row = pixels + base::clamp ( iy4 + k, 0, last_y ) * ref_stride;
		int32_t position = sx4 + beta * ( k + 4 );

		for ( int32_t l = -4; l < 4; l++ ) {
			int32_t offset = ( ( position + 512 ) >> 10 ) + 64;
			const int16_t* kernel = av1_warped_filter [ offset ];
			int32_t sum = 0;

			for ( int32_t m = 0; m < 8; m++ )
				sum += kernel [ m ] * row [ base::clamp ( ix4 + l - 3 + m, 0, last_x ) ];

			middle [ ( k + 7 ) * 8 + l + 4 ] = ( sum + ( 1 << ( rounding.first - 1 ) ) ) >> rounding.first;
			position += alpha;
		}
	}

	int32_t limit_k = base::least ( 4, h - i8 * 8 - 4 );
	int32_t limit_l = base::least ( 4, w - j8 * 8 - 4 );

	for ( int32_t k = -4; k < limit_k; k++ ) {
		int32_t position = sy4 + delta * ( k + 4 );

		for ( int32_t l = -4; l < limit_l; l++ ) {
			int32_t offset = ( ( position + 512 ) >> 10 ) + 64;
			const int16_t* kernel = av1_warped_filter [ offset ];
			int32_t sum = 0;

			for ( int32_t m = 0; m < 8; m++ )
				sum += kernel [ m ] * middle [ ( k + m + 4 ) * 8 + l + 4 ];

			out [ ( i8 * 8 + k + 4 ) * stride + j8 * 8 + l + 4 ] = ( sum + ( 1 << ( rounding.second - 1 ) ) ) >> rounding.second;
			position += gamma;
		}
	}
}

void media::av1_warp_estimate ( av1_decoder& decoder, av1_lane& lane ) {
	av1_block& b = lane.block;
	int32_t bw = av1_block_wide [ b.size ];
	int32_t bh = av1_block_high [ b.size ];
	int32_t threshold = base::clamp ( base::most ( bw, bh ), 16, 112 );
	int32_t points [ 8 ] [ 4 ] = { };
	int32_t count = 0;

	for ( int32_t i = 0; i < b.num_samples; i++ ) {
		const int32_t* sample = b.candidates [ i ];
		int32_t diff = base::magnitude ( sample [ 3 ] - sample [ 1 ] - b.mv [ 0 ] [ 1 ] ) + base::magnitude ( sample [ 2 ] - sample [ 0 ] - b.mv [ 0 ] [ 0 ] );

		if ( diff > threshold )
			continue;

		for ( int32_t k = 0; k < 4; k++ )
			points [ count ] [ k ] = sample [ k ];

		count++;
	}

	if ( count == 0 && b.num_samples > 0 ) {
		for ( int32_t k = 0; k < 4; k++ )
			points [ 0 ] [ k ] = b.candidates [ 0 ] [ k ];

		count = 1;
	}

	b.warp_valid = false;

	int32_t a [ 2 ] [ 2 ] = { };
	int32_t bx [ 2 ] = { };
	int32_t by [ 2 ] = { };
	int32_t rsuy = bh / 2 - 1;
	int32_t rsux = bw / 2 - 1;
	int32_t suy = rsuy * 8;
	int32_t sux = rsux * 8;
	int32_t mvy = b.mv [ 0 ] [ 0 ];
	int32_t mvx = b.mv [ 0 ] [ 1 ];
	int32_t duy = suy + mvy;
	int32_t dux = sux + mvx;

	for ( int32_t i = 0; i < count; i++ ) {
		int32_t dx = points [ i ] [ 3 ] - dux;
		int32_t dy = points [ i ] [ 2 ] - duy;
		int32_t sx = points [ i ] [ 1 ] - sux;
		int32_t sy = points [ i ] [ 0 ] - suy;

		if ( base::magnitude ( sx - dx ) < 256 && base::magnitude ( sy - dy ) < 256 ) {
			a [ 0 ] [ 0 ] += ( sx * sx * 4 + sx * 4 * 8 + 8 * 8 * 2 ) >> 4;
			a [ 0 ] [ 1 ] += ( sx * sy * 4 + ( sx + sy ) * 2 * 8 + 8 * 8 ) >> 4;
			a [ 1 ] [ 1 ] += ( sy * sy * 4 + sy * 4 * 8 + 8 * 8 * 2 ) >> 4;
			bx [ 0 ] += ( sx * dx * 4 + ( sx + dx ) * 2 * 8 + 8 * 8 * 2 ) >> 4;
			bx [ 1 ] += ( sy * dx * 4 + ( sy + dx ) * 2 * 8 + 8 * 8 ) >> 4;
			by [ 0 ] += ( sx * dy * 4 + ( sx + dy ) * 2 * 8 + 8 * 8 ) >> 4;
			by [ 1 ] += ( sy * dy * 4 + ( sy + dy ) * 2 * 8 + 8 * 8 * 2 ) >> 4;
		}
	}

	int64_t det = static_cast < int64_t > ( a [ 0 ] [ 0 ] ) * a [ 1 ] [ 1 ] - static_cast < int64_t > ( a [ 0 ] [ 1 ] ) * a [ 0 ] [ 1 ];

	if ( det == 0 )
		return;

	int32_t shift = 0;
	int64_t inverse = av1_divisor ( static_cast < uint64_t > ( det < 0 ? -det : det ), shift ) * ( det < 0 ? -1 : 1 );

	shift -= 16;

	if ( shift < 0 ) {
		inverse <<= -shift;
		shift = 0;
	}

	int64_t px [ 2 ] = { static_cast < int64_t > ( a [ 1 ] [ 1 ] ) * bx [ 0 ] - static_cast < int64_t > ( a [ 0 ] [ 1 ] ) * bx [ 1 ], -static_cast < int64_t > ( a [ 0 ] [ 1 ] ) * bx [ 0 ] + static_cast < int64_t > ( a [ 0 ] [ 0 ] ) * bx [ 1 ] };
	int64_t py [ 2 ] = { static_cast < int64_t > ( a [ 1 ] [ 1 ] ) * by [ 0 ] - static_cast < int64_t > ( a [ 0 ] [ 1 ] ) * by [ 1 ], -static_cast < int64_t > ( a [ 0 ] [ 1 ] ) * by [ 0 ] + static_cast < int64_t > ( a [ 0 ] [ 0 ] ) * by [ 1 ] };
	int64_t inputs [ 4 ] = { px [ 0 ], px [ 1 ], py [ 0 ], py [ 1 ] };
	int32_t* params = b.warp;

	for ( int32_t i = 0; i < 4; i++ ) {
		int64_t v = inputs [ i ] * inverse;
		int64_t rounded = v < 0 ? -av1_round_shift ( -v, shift ) : av1_round_shift ( v, shift );
		bool diagonal = i == 0 || i == 3;
		int64_t low = diagonal ? 65536 - 8192 + 1 : -8192 + 1;
		int64_t high = diagonal ? 65536 + 8192 - 1 : 8192 - 1;

		params [ 2 + i ] = static_cast < int32_t > ( base::clamp ( rounded, low, high ) );
	}

	int64_t isuy = b.row * 4 + rsuy;
	int64_t isux = b.col * 4 + rsux;
	int64_t vx = static_cast < int64_t > ( mvx ) * 8192 - ( isux * ( params [ 2 ] - 65536 ) + isuy * params [ 3 ] );
	int64_t vy = static_cast < int64_t > ( mvy ) * 8192 - ( isux * params [ 4 ] + isuy * ( params [ 5 ] - 65536 ) );

	params [ 0 ] = static_cast < int32_t > ( base::clamp ( vx, static_cast < int64_t > ( -( 1 << 23 ) ), static_cast < int64_t > ( ( 1 << 23 ) - 1 ) ) );
	params [ 1 ] = static_cast < int32_t > ( base::clamp ( vy, static_cast < int64_t > ( -( 1 << 23 ) ), static_cast < int64_t > ( ( 1 << 23 ) - 1 ) ) );

	int32_t shear [ 4 ] = { };

	b.warp_valid = av1_shear ( params, shear );
}

int32_t media::av1_wedge_master ( int32_t direction, int32_t row, int32_t col ) {
	const uint8_t* line = av1_wedge_vertical;
	int32_t center = 32;
	int32_t position = col;
	bool invert = false;

	switch ( direction ) {
		case 0:
			position = row;
			break;
		case 1:
			break;
		default: {
			int32_t r = row;
			int32_t c = col;

			if ( direction == 2 ) {
				r = col;
				c = row;
			} else if ( direction == 4 ) {
				c = 63 - col;
				invert = true;
			} else if ( direction == 5 ) {
				r = col;
				c = 63 - row;
				invert = true;
			}

			line = r & 1 ? av1_wedge_odd : av1_wedge_even;
			center = r & 1 ? 47 - ( r >> 1 ) : 48 - ( r >> 1 );
			position = c;
			break;
		}
	}

	int32_t k = position - ( center - 4 );
	int32_t value = k < 0 ? 0 : k >= 8 ? 64 : line [ k ];

	return invert ? 64 - value : value;
}

int32_t media::av1_wedge_mask ( int32_t size, int32_t sign, int32_t index, int32_t row, int32_t col ) {
	int32_t w = av1_block_wide [ size ];
	int32_t h = av1_block_high [ size ];
	const int8_t* code = h > w ? av1_wedge_tall [ index ] : h < w ? av1_wedge_wide [ index ] : av1_wedge_square [ index ];
	int32_t x_offset = 32 - ( ( code [ 1 ] * w ) >> 3 );
	int32_t y_offset = 32 - ( ( code [ 2 ] * h ) >> 3 );
	int32_t value = av1_wedge_master ( code [ 0 ], y_offset + row, x_offset + col );
	int32_t flip = ( av1_wedge_flips [ size ] >> index ) & 1;

	return ( sign ^ flip ) ? 64 - value : value;
}

void media::av1_distance_weights ( const av1_decoder& decoder, const av1_lane& lane, int32_t& forward, int32_t& backward ) {
	const av1_header& header = decoder.header;
	const av1_block& b = lane.block;
	int32_t current = header.order_hint;
	int32_t d0 = base::clamp ( base::magnitude ( av1_relative_distance ( decoder, header.order_hints [ b.ref [ 1 ] ], current ) ), 0, 31 );
	int32_t d1 = base::clamp ( base::magnitude ( av1_relative_distance ( decoder, current, header.order_hints [ b.ref [ 0 ] ] ) ), 0, 31 );
	int32_t order = d0 <= d1 ? 1 : 0;

	if ( d0 == 0 || d1 == 0 ) {
		forward = av1_dist_lookup [ 3 ] [ order ];
		backward = av1_dist_lookup [ 3 ] [ 1 - order ];

		return;
	}

	int32_t i = 0;

	for ( ; i < 3; i++ ) {
		int32_t c0 = av1_dist_weights [ i ] [ order ];
		int32_t c1 = av1_dist_weights [ i ] [ 1 - order ];

		if ( ( d0 > d1 && d0 * c0 < d1 * c1 ) || ( d0 <= d1 && d0 * c0 > d1 * c1 ) )
			break;
	}

	forward = av1_dist_lookup [ i ] [ order ];
	backward = av1_dist_lookup [ i ] [ 1 - order ];
}

void media::av1_build_mask ( av1_decoder& decoder, av1_lane& lane, int32_t plane, int32_t w, int32_t h ) {
	const av1_block& b = lane.block;
	av1_rounding rounding = av1_round_bits ( decoder.sequence.depth, true );
	int32_t bits = decoder.sequence.depth - 8 + rounding.post;

	if ( plane != 0 )
		return;

	for ( int32_t i = 0; i < h; i++ ) {
		for ( int32_t j = 0; j < w; j++ ) {
			int32_t diff = base::magnitude ( lane.predictions [ 0 ] [ i * w + j ] - lane.predictions [ 1 ] [ i * w + j ] );

			diff = bits > 0 ? ( diff + ( 1 << ( bits - 1 ) ) ) >> bits : diff;

			int32_t m = base::clamp ( 38 + diff / 16, 0, 64 );

			lane.mask [ i * w + j ] = static_cast < uint8_t > ( b.mask_type ? 64 - m : m );
		}
	}
}

void media::av1_predict_inter ( av1_decoder& decoder, av1_lane& lane, int32_t plane, int32_t x, int32_t y, int32_t w, int32_t h, int32_t cand_row, int32_t cand_col ) {
	const av1_header& header = decoder.header;
	const av1_sequence& sequence = decoder.sequence;
	av1_block& b = lane.block;
	const av1_mi& cand = av1_mi_at ( decoder, cand_row, cand_col );
	bool compound = cand.ref [ 1 ] > 0;
	bool interintra = b.ref [ 1 ] == 0;
	bool intrabc = cand.intrabc != 0;
	av1_rounding rounding = av1_round_bits ( sequence.depth, compound );
	int32_t sx = plane ? sequence.sub_x : 0;
	int32_t sy = plane ? sequence.sub_y : 0;
	int32_t high = ( 1 << sequence.depth ) - 1;

	for ( int32_t list = 0; list < ( compound ? 2 : 1 ); list++ ) {
		int32_t ref = cand.ref [ list ];
		const av1_frame* reference = av1_reference ( decoder, ref, intrabc );

		if ( !reference ) {
			lane.corrupt = true;

			return;
		}

		int32_t filters [ 2 ] = { intrabc ? 3 : cand.interp [ 0 ], intrabc ? 3 : cand.interp [ 1 ] };
		int32_t use_warp = 0;
		int32_t global_shear [ 4 ] = { };

		if ( w >= 8 && h >= 8 && !header.integer_mv && !intrabc && !av1_scaled ( decoder, ref ) ) {
			bool global = ( b.y_mode == av1_global_mv || b.y_mode == av1_global_global ) && header.gm_type [ ref ] > av1_translation && base::least ( av1_block_wide [ b.size ], av1_block_high [ b.size ] ) >= 8;

			if ( b.motion_mode == av1_local_warp && b.warp_valid )
				use_warp = 2;
			else if ( global && av1_shear ( header.gm_params [ ref ], global_shear ) )
				use_warp = 1;
		}

		int32_t* out = lane.predictions [ list ];

		if ( use_warp ) {
			const int32_t* params = use_warp == 1 ? header.gm_params [ ref ] : b.warp;
			int32_t shear [ 4 ] = { };

			av1_shear ( params, shear );

			for ( int32_t i8 = 0; i8 <= ( h - 1 ) >> 3; i8++ )
				for ( int32_t j8 = 0; j8 <= ( w - 1 ) >> 3; j8++ )
					av1_block_warp ( decoder, *reference, plane, params, shear, x, y, i8, j8, w, h, rounding, out, w );
		} else {
			av1_motion_start start = av1_scale_motion ( decoder, *reference, plane, x, y, cand.mv [ list ] );

			av1_block_inter ( decoder, lane, *reference, plane, start, w, h, filters, rounding, out, w );
		}
	}

	av1_frame& frame = decoder.pool [ decoder.current ];
	int32_t stride = frame.stride [ plane ];
	uint16_t* target = frame.planes [ plane ].data ( ) + y * stride + x;
	const int32_t* p0 = lane.predictions [ 0 ];
	const int32_t* p1 = lane.predictions [ 1 ];
	int32_t post = rounding.post;

	if ( !compound && !interintra ) {
		for ( int32_t i = 0; i < h; i++ )
			for ( int32_t j = 0; j < w; j++ )
				target [ i * stride + j ] = static_cast < uint16_t > ( base::clamp ( static_cast < int32_t > ( av1_round_shift ( p0 [ i * w + j ], post ) ), 0, high ) );
	} else if ( interintra ) {
		int32_t plane_size = av1_subsampled [ b.size ] [ sx ] [ sy ];
		int32_t scale = av1_interintra_scales [ plane_size ];

		for ( int32_t i = 0; i < h; i++ ) {
			for ( int32_t j = 0; j < w; j++ ) {
				int32_t m = 32;

				if ( b.wedge_interintra ) {
					if ( !sx && !sy )
						m = av1_wedge_mask ( b.size, 0, b.wedge_index, i, j );
					else if ( sx && !sy )
						m = ( av1_wedge_mask ( b.size, 0, b.wedge_index, i, 2 * j ) + av1_wedge_mask ( b.size, 0, b.wedge_index, i, 2 * j + 1 ) + 1 ) >> 1;
					else
						m = ( av1_wedge_mask ( b.size, 0, b.wedge_index, 2 * i, 2 * j ) + av1_wedge_mask ( b.size, 0, b.wedge_index, 2 * i, 2 * j + 1 ) + av1_wedge_mask ( b.size, 0, b.wedge_index, 2 * i + 1, 2 * j ) + av1_wedge_mask ( b.size, 0, b.wedge_index, 2 * i + 1, 2 * j + 1 ) + 2 ) >> 2;
				} else if ( b.interintra_mode == 1 ) {
					m = av1_interintra_weights [ i * scale ];
				} else if ( b.interintra_mode == 2 ) {
					m = av1_interintra_weights [ j * scale ];
				} else if ( b.interintra_mode == 3 ) {
					m = av1_interintra_weights [ base::least ( i, j ) * scale ];
				}

				int32_t inter = base::clamp ( static_cast < int32_t > ( av1_round_shift ( p0 [ i * w + j ], post ) ), 0, high );
				int32_t intra = target [ i * stride + j ];

				target [ i * stride + j ] = static_cast < uint16_t > ( ( m * intra + ( 64 - m ) * inter + 32 ) >> 6 );
			}
		}
	} else if ( b.compound_type == av1_compound_wedge || b.compound_type == av1_compound_diffwtd ) {
		int32_t luma_w = av1_block_wide [ b.size ];

		if ( b.compound_type == av1_compound_diffwtd )
			av1_build_mask ( decoder, lane, plane, w, h );

		for ( int32_t i = 0; i < h; i++ ) {
			for ( int32_t j = 0; j < w; j++ ) {
				int32_t m = 0;

				if ( b.compound_type == av1_compound_wedge ) {
					if ( !sx && !sy )
						m = av1_wedge_mask ( b.size, b.wedge_sign, b.wedge_index, i, j );
					else if ( sx && !sy )
						m = ( av1_wedge_mask ( b.size, b.wedge_sign, b.wedge_index, i, 2 * j ) + av1_wedge_mask ( b.size, b.wedge_sign, b.wedge_index, i, 2 * j + 1 ) + 1 ) >> 1;
					else
						m = ( av1_wedge_mask ( b.size, b.wedge_sign, b.wedge_index, 2 * i, 2 * j ) + av1_wedge_mask ( b.size, b.wedge_sign, b.wedge_index, 2 * i, 2 * j + 1 ) + av1_wedge_mask ( b.size, b.wedge_sign, b.wedge_index, 2 * i + 1, 2 * j ) + av1_wedge_mask ( b.size, b.wedge_sign, b.wedge_index, 2 * i + 1, 2 * j + 1 ) + 2 ) >> 2;
				} else {
					const uint8_t* mask = lane.mask;

					if ( !sx && !sy )
						m = mask [ i * luma_w + j ];
					else if ( sx && !sy )
						m = ( mask [ i * luma_w + 2 * j ] + mask [ i * luma_w + 2 * j + 1 ] + 1 ) >> 1;
					else
						m = ( mask [ 2 * i * luma_w + 2 * j ] + mask [ 2 * i * luma_w + 2 * j + 1 ] + mask [ ( 2 * i + 1 ) * luma_w + 2 * j ] + mask [ ( 2 * i + 1 ) * luma_w + 2 * j + 1 ] + 2 ) >> 2;
				}

				int64_t sum = static_cast < int64_t > ( m ) * p0 [ i * w + j ] + static_cast < int64_t > ( 64 - m ) * p1 [ i * w + j ];

				target [ i * stride + j ] = static_cast < uint16_t > ( base::clamp ( static_cast < int32_t > ( av1_round_shift ( sum, 6 + post ) ), 0, high ) );
			}
		}
	} else if ( b.compound_type == av1_compound_distance ) {
		int32_t forward = 8;
		int32_t backward = 8;

		av1_distance_weights ( decoder, lane, forward, backward );

		for ( int32_t i = 0; i < h; i++ ) {
			for ( int32_t j = 0; j < w; j++ ) {
				int64_t sum = static_cast < int64_t > ( forward ) * p0 [ i * w + j ] + static_cast < int64_t > ( backward ) * p1 [ i * w + j ];

				target [ i * stride + j ] = static_cast < uint16_t > ( base::clamp ( static_cast < int32_t > ( av1_round_shift ( sum, 4 + post ) ), 0, high ) );
			}
		}
	} else {
		for ( int32_t i = 0; i < h; i++ )
			for ( int32_t j = 0; j < w; j++ )
				target [ i * stride + j ] = static_cast < uint16_t > ( base::clamp ( static_cast < int32_t > ( av1_round_shift ( static_cast < int64_t > ( p0 [ i * w + j ] ) + p1 [ i * w + j ], 1 + post ) ), 0, high ) );
	}

	if ( b.motion_mode == av1_obmc )
		av1_overlapped ( decoder, lane, plane );
}

void media::av1_predict_overlap ( av1_decoder& decoder, av1_lane& lane, int32_t plane, int32_t cand_row, int32_t cand_col, int32_t x4, int32_t y4, int32_t w, int32_t h, const uint8_t* mask, bool above ) {
	const av1_sequence& sequence = decoder.sequence;
	const av1_mi& cand = av1_mi_at ( decoder, cand_row, cand_col );
	const av1_frame* reference = av1_reference ( decoder, cand.ref [ 0 ], false );

	if ( !reference ) {
		lane.corrupt = true;

		return;
	}

	int32_t sx = plane ? sequence.sub_x : 0;
	int32_t sy = plane ? sequence.sub_y : 0;
	int32_t x = ( x4 * 4 ) >> sx;
	int32_t y = ( y4 * 4 ) >> sy;
	av1_motion_start start = av1_scale_motion ( decoder, *reference, plane, x, y, cand.mv [ 0 ] );
	av1_rounding rounding = av1_round_bits ( sequence.depth, false );
	int32_t filters [ 2 ] = { cand.interp [ 0 ], cand.interp [ 1 ] };
	int32_t high = ( 1 << sequence.depth ) - 1;

	av1_block_inter ( decoder, lane, *reference, plane, start, w, h, filters, rounding, lane.overlap, w );

	av1_frame& frame = decoder.pool [ decoder.current ];
	int32_t stride = frame.stride [ plane ];
	uint16_t* target = frame.planes [ plane ].data ( ) + y * stride + x;

	for ( int32_t i = 0; i < h; i++ ) {
		for ( int32_t j = 0; j < w; j++ ) {
			int32_t value = base::clamp ( static_cast < int32_t > ( av1_round_shift ( lane.overlap [ i * w + j ], rounding.post ) ), 0, high );
			int32_t m = above ? mask [ i ] : mask [ j ];

			target [ i * stride + j ] = static_cast < uint16_t > ( ( m * target [ i * stride + j ] + ( 64 - m ) * value + 32 ) >> 6 );
		}
	}
}

void media::av1_overlapped ( av1_decoder& decoder, av1_lane& lane, int32_t plane ) {
	const av1_header& header = decoder.header;
	const av1_sequence& sequence = decoder.sequence;
	const av1_block& b = lane.block;
	int32_t sx = plane ? sequence.sub_x : 0;
	int32_t sy = plane ? sequence.sub_y : 0;
	int32_t plane_size = av1_subsampled [ b.size ] [ sx ] [ sy ];

	const uint8_t* masks [ 6 ] = { av1_obmc_mask_2, av1_obmc_mask_4, av1_obmc_mask_8, av1_obmc_mask_16, av1_obmc_mask_32, av1_obmc_mask_64 };

	if ( b.avail_u && plane_size >= av1_block_8x8 ) {
		int32_t w4 = b.w4;
		int32_t limit = base::least ( 4, static_cast < int32_t > ( av1_wide_log2 [ b.size ] ) );
		int32_t count = 0;
		int32_t end = base::least ( header.mi_cols, b.col + w4 );

		for ( int32_t x4 = b.col; count < limit && x4 < end; ) {
			int32_t cand_row = b.row - 1;
			int32_t cand_col = x4 | 1;
			const av1_mi& cand = av1_mi_at ( decoder, cand_row, cand_col );
			int32_t step = base::clamp ( av1_block_wide [ cand.size ] >> 2, 2, 16 );

			if ( cand.ref [ 0 ] > 0 ) {
				count++;

				int32_t pred_w = base::least ( w4, step ) * ( 4 >> sx );
				int32_t pred_h = base::least ( av1_block_high [ b.size ] >> 1, 32 ) >> sy;
				int32_t which = pred_h == 2 ? 0 : pred_h == 4 ? 1 : pred_h == 8 ? 2 : pred_h == 16 ? 3 : 4;

				av1_predict_overlap ( decoder, lane, plane, cand_row, cand_col, x4, b.row, pred_w, pred_h, masks [ which ], true );

				if ( lane.corrupt )
					return;
			}

			x4 += step;
		}
	}

	if ( b.avail_l ) {
		int32_t h4 = b.h4;
		int32_t limit = base::least ( 4, static_cast < int32_t > ( av1_high_log2 [ b.size ] ) );
		int32_t count = 0;
		int32_t end = base::least ( header.mi_rows, b.row + h4 );

		for ( int32_t y4 = b.row; count < limit && y4 < end; ) {
			int32_t cand_col = b.col - 1;
			int32_t cand_row = y4 | 1;
			const av1_mi& cand = av1_mi_at ( decoder, cand_row, cand_col );
			int32_t step = base::clamp ( av1_block_high [ cand.size ] >> 2, 2, 16 );

			if ( cand.ref [ 0 ] > 0 ) {
				count++;

				int32_t pred_w = base::least ( av1_block_wide [ b.size ] >> 1, 32 ) >> sx;
				int32_t pred_h = base::least ( h4, step ) * ( 4 >> sy );
				int32_t which = pred_w == 2 ? 0 : pred_w == 4 ? 1 : pred_w == 8 ? 2 : pred_w == 16 ? 3 : 4;

				av1_predict_overlap ( decoder, lane, plane, cand_row, cand_col, b.col, y4, pred_w, pred_h, masks [ which ], false );

				if ( lane.corrupt )
					return;
			}

			y4 += step;
		}
	}
}

void media::av1_inter_prediction ( av1_decoder& decoder, av1_lane& lane ) {
	const av1_sequence& sequence = decoder.sequence;
	av1_block& b = lane.block;
	int32_t sb_mask = sequence.use_128 ? 31 : 15;
	int32_t sub_row = b.row & sb_mask;
	int32_t sub_col = b.col & sb_mask;
	int32_t planes = b.has_chroma ? 3 : 1;

	if ( b.motion_mode == av1_local_warp )
		av1_warp_estimate ( decoder, lane );

	for ( int32_t plane = 0; plane < planes; plane++ ) {
		int32_t sx = plane ? sequence.sub_x : 0;
		int32_t sy = plane ? sequence.sub_y : 0;
		int32_t plane_size = av1_subsampled [ b.size ] [ sx ] [ sy ];
		int32_t num_w = av1_block_wide [ plane_size ] >> 2;
		int32_t num_h = av1_block_high [ plane_size ] >> 2;
		int32_t base_x = ( b.col >> sx ) * 4;
		int32_t base_y = ( b.row >> sy ) * 4;
		int32_t cand_row = ( b.row >> sy ) << sy;
		int32_t cand_col = ( b.col >> sx ) << sx;

		if ( b.ref [ 1 ] == 0 ) {
			constexpr int32_t modes [ 4 ] = { av1_dc_pred, av1_v_pred, av1_h_pred, av1_smooth_pred };
			bool above_right = av1_decoded_at ( decoder, lane, plane, ( sub_row >> sy ) - 1, ( sub_col >> sx ) + num_w ) != 0;
			bool below_left = av1_decoded_at ( decoder, lane, plane, ( sub_row >> sy ) + num_h, ( sub_col >> sx ) - 1 ) != 0;

			av1_predict_intra ( decoder, lane, plane, base_x, base_y, plane == 0 ? b.avail_l : b.avail_l_chroma, plane == 0 ? b.avail_u : b.avail_u_chroma, above_right, below_left, modes [ b.interintra_mode & 3 ], 2 + av1_wide_log2 [ plane_size ], 2 + av1_high_log2 [ plane_size ] );
		}

		int32_t pred_w = av1_block_wide [ b.size ] >> sx;
		int32_t pred_h = av1_block_high [ b.size ] >> sy;
		bool some_intra = false;

		if ( ( sx && b.w4 == 1 ) || ( sy && b.h4 == 1 ) )
			for ( int32_t r = 0; r < ( num_h << sy ) && cand_row + r < decoder.header.mi_rows; r++ )
				for ( int32_t c = 0; c < ( num_w << sx ) && cand_col + c < decoder.header.mi_cols; c++ )
					if ( av1_mi_at ( decoder, cand_row + r, cand_col + c ).ref [ 0 ] == 0 )
						some_intra = true;

		if ( some_intra ) {
			pred_w = num_w * 4;
			pred_h = num_h * 4;
			cand_row = b.row;
			cand_col = b.col;
		}

		int32_t r = 0;

		for ( int32_t y = 0; y < num_h * 4; y += pred_h ) {
			int32_t c = 0;

			for ( int32_t x = 0; x < num_w * 4; x += pred_w ) {
				av1_predict_inter ( decoder, lane, plane, base_x + x, base_y + y, pred_w, pred_h, cand_row + r, cand_col + c );

				if ( lane.corrupt )
					return;

				c++;
			}

			r++;
		}
	}
}