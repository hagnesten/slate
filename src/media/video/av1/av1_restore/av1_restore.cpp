#include "media/video/av1/av1_restore/av1_restore.h"
#include "media/video/av1/av1_modes/av1_modes.h"
#include "media/video/av1/av1_obu/av1_obu.h"
#include "media/video/av1/av1_tables/av1_tables.h"
#include "media/video/av1/av1_decode/av1_decode.h"
#include "base/math/math.h"
#include "host/threads/threads.h"

int32_t media::av1_unit_count ( int32_t unit, int32_t size ) {
	return base::most ( ( size + ( unit >> 1 ) ) / unit, 1 );
}

int32_t media::av1_lr_sample ( const av1_stripe& stripe, int32_t x, int32_t y ) {
	x = base::clamp ( x, 0, stripe.end_x );
	y = base::clamp ( y, 0, stripe.last_y );

	if ( y < stripe.start_y ) {
		y = base::most ( stripe.start_y - 2, y );

		return stripe.before [ y * stripe.stride + x ];
	}

	if ( y > stripe.end_y ) {
		y = base::least ( stripe.end_y + 2, y );

		return stripe.before [ y * stripe.stride + x ];
	}

	return stripe.cdef [ y * stripe.stride + x ];
}

void media::av1_wiener_region ( const av1_decoder& decoder, const av1_stripe& stripe, int32_t plane, int32_t index, int32_t x0, int32_t y0, int32_t w, int32_t h, uint16_t* out ) {
	int32_t depth = decoder.sequence.depth;
	int32_t first = depth == 12 ? 5 : 3;
	int32_t second = depth == 12 ? 9 : 11;
	int32_t offset = 1 << ( depth + 6 - first );
	int32_t limit = ( 1 << ( depth + 8 - first ) ) - 1;
	int32_t high = ( 1 << depth ) - 1;
	int32_t filters [ 2 ] [ 7 ] = { };

	for ( int32_t pass = 0; pass < 2; pass++ ) {
		const int8_t* c = decoder.restore_wiener [ plane ].data ( ) + index * 6 + pass * 3;

		filters [ pass ] [ 0 ] = filters [ pass ] [ 6 ] = c [ 0 ];
		filters [ pass ] [ 1 ] = filters [ pass ] [ 5 ] = c [ 1 ];
		filters [ pass ] [ 2 ] = filters [ pass ] [ 4 ] = c [ 2 ];
		filters [ pass ] [ 3 ] = 128 - 2 * ( c [ 0 ] + c [ 1 ] + c [ 2 ] );
	}

	base::list < int32_t > middle;

	middle.resize ( ( h + 6 ) * w );

	for ( int32_t r = 0; r < h + 6; r++ ) {
		for ( int32_t c = 0; c < w; c++ ) {
			int32_t sum = 0;

			for ( int32_t t = 0; t < 7; t++ )
				sum += filters [ 1 ] [ t ] * av1_lr_sample ( stripe, x0 + c + t - 3, y0 + r - 3 );

			int32_t v = ( sum + ( 1 << ( first - 1 ) ) ) >> first;

			middle [ r * w + c ] = base::clamp ( v, -offset, limit - offset );
		}
	}

	for ( int32_t r = 0; r < h; r++ ) {
		for ( int32_t c = 0; c < w; c++ ) {
			int32_t sum = 0;

			for ( int32_t t = 0; t < 7; t++ )
				sum += filters [ 0 ] [ t ] * middle [ ( r + t ) * w + c ];

			int32_t v = ( sum + ( 1 << ( second - 1 ) ) ) >> second;

			out [ ( y0 + r ) * stripe.stride + x0 + c ] = static_cast < uint16_t > ( base::clamp ( v, 0, high ) );
		}
	}
}

void media::av1_box_region ( const av1_stripe& stripe, int32_t radius, int32_t strength, int32_t depth, int32_t x0, int32_t y0, int32_t w, int32_t h, int32_t* result ) {
	int32_t n = ( 2 * radius + 1 ) * ( 2 * radius + 1 );
	int32_t aw = w + 2;
	int32_t step = radius == 2 ? 2 : 1;
	uint32_t one_by = static_cast < uint32_t > ( av1_one_by_x [ n - 1 ] );
	base::list < int32_t > a_values;
	base::list < int32_t > b_values;

	a_values.resize ( aw * ( h + 2 ) );
	b_values.resize ( aw * ( h + 2 ) );

	for ( int32_t i = -1; i < h + 1; i += step ) {
		for ( int32_t j = -1; j < w + 1; j++ ) {
			uint32_t sum = 0;
			uint32_t squares = 0;

			for ( int32_t dy = -radius; dy <= radius; dy++ ) {
				for ( int32_t dx = -radius; dx <= radius; dx++ ) {
					uint32_t c = static_cast < uint32_t > ( av1_lr_sample ( stripe, x0 + j + dx, y0 + i + dy ) );

					sum += c;
					squares += c * c;
				}
			}

			int32_t bits_a = 2 * ( depth - 8 );
			int32_t bits_b = depth - 8;
			uint32_t a = bits_a ? ( squares + ( 1u << ( bits_a - 1 ) ) ) >> bits_a : squares;
			uint32_t b = bits_b ? ( sum + ( 1u << ( bits_b - 1 ) ) ) >> bits_b : sum;
			uint32_t p = a * n < b * b ? 0 : a * n - b * b;
			uint64_t z = ( static_cast < uint64_t > ( p ) * static_cast < uint32_t > ( strength ) + ( 1u << 19 ) ) >> 20;
			int32_t a_value = av1_x_by_xplus1 [ z > 255 ? 255 : z ];
			uint64_t b_value = ( static_cast < uint64_t > ( 256 - a_value ) * sum * one_by + ( 1u << 11 ) ) >> 12;
			int32_t k = ( i + 1 ) * aw + j + 1;

			a_values [ k ] = a_value;
			b_values [ k ] = static_cast < int32_t > ( b_value );
		}
	}

	const int32_t* av = a_values.data ( ) + aw + 1;
	const int32_t* bv = b_values.data ( ) + aw + 1;

	for ( int32_t i = 0; i < h; i++ ) {
		for ( int32_t j = 0; j < w; j++ ) {
			int32_t k = i * aw + j;
			int32_t source = stripe.cdef [ ( y0 + i ) * stripe.stride + x0 + j ];
			int32_t a = 0;
			int32_t b = 0;
			int32_t shift = 9;

			if ( radius == 2 ) {
				if ( !( i & 1 ) ) {
					a = ( av [ k - aw ] + av [ k + aw ] ) * 6 + ( av [ k - 1 - aw ] + av [ k - 1 + aw ] + av [ k + 1 - aw ] + av [ k + 1 + aw ] ) * 5;
					b = ( bv [ k - aw ] + bv [ k + aw ] ) * 6 + ( bv [ k - 1 - aw ] + bv [ k - 1 + aw ] + bv [ k + 1 - aw ] + bv [ k + 1 + aw ] ) * 5;
				} else {
					a = av [ k ] * 6 + ( av [ k - 1 ] + av [ k + 1 ] ) * 5;
					b = bv [ k ] * 6 + ( bv [ k - 1 ] + bv [ k + 1 ] ) * 5;
					shift = 8;
				}
			} else {
				a = ( av [ k ] + av [ k - 1 ] + av [ k + 1 ] + av [ k - aw ] + av [ k + aw ] ) * 4 + ( av [ k - 1 - aw ] + av [ k - 1 + aw ] + av [ k + 1 - aw ] + av [ k + 1 + aw ] ) * 3;
				b = ( bv [ k ] + bv [ k - 1 ] + bv [ k + 1 ] + bv [ k - aw ] + bv [ k + aw ] ) * 4 + ( bv [ k - 1 - aw ] + bv [ k - 1 + aw ] + bv [ k + 1 - aw ] + bv [ k + 1 + aw ] ) * 3;
			}

			result [ i * w + j ] = ( a * source + b + ( 1 << ( shift - 1 ) ) ) >> shift;
		}
	}
}

void media::av1_sgr_region ( const av1_decoder& decoder, const av1_stripe& stripe, int32_t plane, int32_t index, int32_t x0, int32_t y0, int32_t w, int32_t h, uint16_t* out ) {
	int32_t set = decoder.restore_sets [ plane ] [ index ];
	int32_t r0 = av1_sgr_params [ set ] [ 0 ] [ 0 ];
	int32_t r1 = av1_sgr_params [ set ] [ 0 ] [ 1 ];
	int32_t xqd0 = decoder.restore_sgr [ plane ] [ index * 2 ];
	int32_t xqd1 = decoder.restore_sgr [ plane ] [ index * 2 + 1 ];
	int32_t depth = decoder.sequence.depth;
	int32_t high = ( 1 << depth ) - 1;
	int32_t xq0 = 0;
	int32_t xq1 = 0;

	if ( r0 == 0 ) {
		xq1 = 128 - xqd1;
	} else if ( r1 == 0 ) {
		xq0 = xqd0;
	} else {
		xq0 = xqd0;
		xq1 = 128 - xqd0 - xqd1;
	}

	base::list < int32_t > first;
	base::list < int32_t > second;

	if ( r0 ) {
		first.resize ( w * h );
		av1_box_region ( stripe, r0, av1_sgr_params [ set ] [ 1 ] [ 0 ], depth, x0, y0, w, h, first.data ( ) );
	}

	if ( r1 ) {
		second.resize ( w * h );
		av1_box_region ( stripe, r1, av1_sgr_params [ set ] [ 1 ] [ 1 ], depth, x0, y0, w, h, second.data ( ) );
	}

	for ( int32_t i = 0; i < h; i++ ) {
		for ( int32_t j = 0; j < w; j++ ) {
			int32_t u = stripe.cdef [ ( y0 + i ) * stripe.stride + x0 + j ] << 4;
			int32_t v = u << 7;

			if ( r0 )
				v += xq0 * ( first [ i * w + j ] - u );

			if ( r1 )
				v += xq1 * ( second [ i * w + j ] - u );

			out [ ( y0 + i ) * stripe.stride + x0 + j ] = static_cast < uint16_t > ( base::clamp ( ( v + ( 1 << 10 ) ) >> 11, 0, high ) );
		}
	}
}

void media::av1_restore_frame ( av1_decoder& decoder, const av1_frame& before, av1_frame& frame ) {
	const av1_header& header = decoder.header;
	const av1_sequence& sequence = decoder.sequence;
	int32_t planes = sequence.mono ? 1 : 3;
	av1_frame& result = decoder.work [ 1 ];

	av1_copy_frame ( result, frame );

	for ( int32_t plane = 0; plane < planes; plane++ ) {
		if ( header.restore_type [ plane ] == 0 )
			continue;

		int32_t sx = plane ? sequence.sub_x : 0;
		int32_t sy = plane ? sequence.sub_y : 0;
		av1_restore_job job;

		job.decoder = &decoder;
		job.plane = plane;
		job.unit = header.restore_size [ plane ];
		job.rows = decoder.restore_rows [ plane ];
		job.cols = decoder.restore_cols [ plane ];
		job.stripe.cdef = frame.planes [ plane ].data ( );
		job.stripe.before = before.planes [ plane ].data ( );
		job.stripe.stride = frame.stride [ plane ];
		job.stripe.end_x = ( ( header.upscaled_width + sx ) >> sx ) - 1;
		job.stripe.last_y = ( ( header.height + sy ) >> sy ) - 1;
		job.stripe_h = 64 >> sy;
		job.offset = 8 >> sy;
		job.out = result.planes [ plane ].data ( );
		host::share_rows ( av1_restore_stripes, &job, ( job.stripe.last_y + job.offset ) / job.stripe_h + 1, 1 );
	}

	av1_copy_frame ( frame, result );
}

void media::av1_restore_stripes ( void* context, int32_t first, int32_t last ) {
	const av1_restore_job& job = *static_cast < const av1_restore_job* > ( context );
	const av1_decoder& decoder = *job.decoder;
	av1_stripe stripe = job.stripe;

	for ( int32_t n = first; n < last; n++ ) {
		int32_t start = n * job.stripe_h - job.offset;

		if ( start > stripe.last_y )
			break;

		stripe.start_y = start;
		stripe.end_y = start + job.stripe_h - 1;

		int32_t y0 = base::most ( 0, start );
		int32_t y1 = base::least ( stripe.last_y, stripe.end_y );
		int32_t unit_row = base::least ( job.rows - 1, ( y0 + job.offset ) / job.unit );

		for ( int32_t unit_col = 0; unit_col < job.cols; unit_col++ ) {
			int32_t x0 = unit_col * job.unit;
			int32_t x1 = unit_col == job.cols - 1 ? stripe.end_x : base::least ( stripe.end_x, ( unit_col + 1 ) * job.unit - 1 );

			if ( x0 > stripe.end_x )
				break;

			int32_t index = unit_row * job.cols + unit_col;
			int32_t type = decoder.restore_types [ job.plane ] [ index ];

			if ( type == 1 )
				av1_wiener_region ( decoder, stripe, job.plane, index, x0, y0, x1 - x0 + 1, y1 - y0 + 1, job.out );
			else if ( type == 2 )
				av1_sgr_region ( decoder, stripe, job.plane, index, x0, y0, x1 - x0 + 1, y1 - y0 + 1, job.out );
		}
	}
}

void media::av1_restore_setup ( av1_decoder& decoder ) {
	const av1_header& header = decoder.header;
	const av1_sequence& sequence = decoder.sequence;
	int32_t planes = sequence.mono ? 1 : 3;

	for ( int32_t plane = 0; plane < 3; plane++ ) {
		decoder.restore_cols [ plane ] = 0;
		decoder.restore_rows [ plane ] = 0;

		if ( plane >= planes || header.restore_type [ plane ] == 0 )
			continue;

		int32_t sx = plane ? sequence.sub_x : 0;
		int32_t sy = plane ? sequence.sub_y : 0;
		int32_t unit = header.restore_size [ plane ];
		int32_t rows = av1_unit_count ( unit, ( header.height + ( ( 1 << sy ) >> 1 ) ) >> sy );
		int32_t cols = av1_unit_count ( unit, ( header.upscaled_width + ( ( 1 << sx ) >> 1 ) ) >> sx );
		int32_t count = rows * cols;

		decoder.restore_cols [ plane ] = cols;
		decoder.restore_rows [ plane ] = rows;
		decoder.restore_types [ plane ].resize ( count );
		decoder.restore_wiener [ plane ].resize ( count * 6 );
		decoder.restore_sgr [ plane ].resize ( count * 2 );
		decoder.restore_sets [ plane ].resize ( count );

		for ( int32_t i = 0; i < count; i++ ) {
			decoder.restore_types [ plane ] [ i ] = 0;
			decoder.restore_sets [ plane ] [ i ] = 0;
		}
	}
}

void media::av1_restore_reset ( av1_decoder& decoder, av1_lane& lane ) {
	for ( int32_t plane = 0; plane < 3; plane++ ) {
		for ( int32_t pass = 0; pass < 2; pass++ ) {
			for ( int32_t j = 0; j < 3; j++ )
				lane.ref_wiener [ plane ] [ pass ] [ j ] = av1_wiener_mid [ j ];

			lane.ref_sgr [ plane ] [ pass ] = av1_sgr_mid [ pass ];
		}
	}
}

int32_t media::av1_subexp_bool ( av1_decoder& decoder, av1_lane& lane, int32_t count, int32_t k ) {
	int32_t i = 0;
	int32_t mk = 0;

	while ( true ) {
		int32_t b2 = i ? k + i - 1 : k;
		int32_t a = 1 << b2;

		if ( count <= mk + 3 * a )
			return av1_read_ns ( decoder, lane, count - mk ) + mk;

		if ( !av1_literal ( lane.symbols, 1 ) )
			return av1_literal ( lane.symbols, b2 ) + mk;

		i++;
		mk += a;

		if ( i > 24 ) {
			lane.corrupt = true;

			return mk;
		}
	}
}

int32_t media::av1_subexp_ref ( av1_decoder& decoder, av1_lane& lane, int32_t low, int32_t high, int32_t k, int32_t reference ) {
	int32_t mx = high - low;
	int32_t r = reference - low;
	int32_t v = av1_subexp_bool ( decoder, lane, mx, k );
	int32_t x = ( r << 1 ) <= mx ? av1_inverse_recenter ( r, v ) : mx - 1 - av1_inverse_recenter ( mx - 1 - r, v );

	return x + low;
}

void media::av1_read_lr_unit ( av1_decoder& decoder, av1_lane& lane, int32_t plane, int32_t row, int32_t col ) {
	const av1_header& header = decoder.header;
	int32_t index = row * decoder.restore_cols [ plane ] + col;
	int32_t frame_type = header.restore_type [ plane ];
	int32_t type = 0;

	if ( frame_type == 1 )
		type = av1_read ( decoder, lane, lane.cdfs.wiener, 2 ) ? 1 : 0;
	else if ( frame_type == 2 )
		type = av1_read ( decoder, lane, lane.cdfs.sgrproj, 2 ) ? 2 : 0;
	else
		type = av1_read ( decoder, lane, lane.cdfs.restore_type, 3 );

	decoder.restore_types [ plane ] [ index ] = static_cast < uint8_t > ( type );

	if ( type == 1 ) {
		for ( int32_t pass = 0; pass < 2; pass++ ) {
			int32_t first = 0;

			if ( plane ) {
				first = 1;
				decoder.restore_wiener [ plane ] [ index * 6 + pass * 3 ] = 0;
			}

			for ( int32_t j = first; j < 3; j++ ) {
				int32_t v = av1_subexp_ref ( decoder, lane, av1_wiener_min [ j ], av1_wiener_max [ j ] + 1, av1_wiener_k [ j ], lane.ref_wiener [ plane ] [ pass ] [ j ] );

				decoder.restore_wiener [ plane ] [ index * 6 + pass * 3 + j ] = static_cast < int8_t > ( v );
				lane.ref_wiener [ plane ] [ pass ] [ j ] = v;
			}
		}
	} else if ( type == 2 ) {
		int32_t set = av1_literal ( lane.symbols, 4 );

		decoder.restore_sets [ plane ] [ index ] = static_cast < uint8_t > ( set );

		for ( int32_t i = 0; i < 2; i++ ) {
			int32_t radius = av1_sgr_params [ set ] [ 0 ] [ i ];
			int32_t v = 0;

			if ( radius )
				v = av1_subexp_ref ( decoder, lane, av1_sgr_min [ i ], av1_sgr_max [ i ] + 1, 4, lane.ref_sgr [ plane ] [ i ] );
			else if ( i == 1 )
				v = base::clamp ( ( 1 << 7 ) - lane.ref_sgr [ plane ] [ 0 ], static_cast < int32_t > ( av1_sgr_min [ i ] ), static_cast < int32_t > ( av1_sgr_max [ i ] ) );

			decoder.restore_sgr [ plane ] [ index * 2 + i ] = static_cast < int8_t > ( v );
			lane.ref_sgr [ plane ] [ i ] = v;
		}
	}
}

void media::av1_read_lr ( av1_decoder& decoder, av1_lane& lane, int32_t row, int32_t col, int32_t size ) {
	const av1_header& header = decoder.header;
	const av1_sequence& sequence = decoder.sequence;

	if ( header.allow_intrabc )
		return;

	int32_t w = av1_block_wide [ size ] >> 2;
	int32_t h = av1_block_high [ size ] >> 2;
	int32_t planes = sequence.mono ? 1 : 3;

	for ( int32_t plane = 0; plane < planes; plane++ ) {
		if ( header.restore_type [ plane ] == 0 )
			continue;

		int32_t sx = plane ? sequence.sub_x : 0;
		int32_t sy = plane ? sequence.sub_y : 0;
		int32_t unit = header.restore_size [ plane ];
		int32_t rows = decoder.restore_rows [ plane ];
		int32_t cols = decoder.restore_cols [ plane ];
		int32_t row_start = ( row * ( 4 >> sy ) + unit - 1 ) / unit;
		int32_t row_end = base::least ( rows, ( ( row + h ) * ( 4 >> sy ) + unit - 1 ) / unit );
		int32_t numerator = header.superres ? ( 4 >> sx ) * header.superres_denom : 4 >> sx;
		int32_t denominator = header.superres ? unit * 8 : unit;
		int32_t col_start = ( col * numerator + denominator - 1 ) / denominator;
		int32_t col_end = base::least ( cols, ( ( col + w ) * numerator + denominator - 1 ) / denominator );

		for ( int32_t r = row_start; r < row_end; r++ )
			for ( int32_t c = col_start; c < col_end; c++ )
				av1_read_lr_unit ( decoder, lane, plane, r, c );
	}
}