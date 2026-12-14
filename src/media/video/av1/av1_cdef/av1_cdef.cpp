#include "media/video/av1/av1_cdef/av1_cdef.h"
#include "media/video/av1/av1_modes/av1_modes.h"
#include "base/math/math.h"
#include "host/threads/threads.h"

int32_t media::av1_cdef_direction ( const uint16_t* pixels, int32_t stride, int32_t shift, int32_t& variance ) {
	constexpr int32_t divide [ 9 ] = { 0, 840, 420, 280, 210, 168, 140, 120, 105 };
	int32_t cost [ 8 ] = { };
	int32_t partial [ 8 ] [ 15 ] = { };

	for ( int32_t i = 0; i < 8; i++ ) {
		for ( int32_t j = 0; j < 8; j++ ) {
			int32_t x = ( pixels [ i * stride + j ] >> shift ) - 128;

			partial [ 0 ] [ i + j ] += x;
			partial [ 1 ] [ i + j / 2 ] += x;
			partial [ 2 ] [ i ] += x;
			partial [ 3 ] [ 3 + i - j / 2 ] += x;
			partial [ 4 ] [ 7 + i - j ] += x;
			partial [ 5 ] [ 3 - i / 2 + j ] += x;
			partial [ 6 ] [ j ] += x;
			partial [ 7 ] [ i / 2 + j ] += x;
		}
	}

	for ( int32_t i = 0; i < 8; i++ ) {
		cost [ 2 ] += partial [ 2 ] [ i ] * partial [ 2 ] [ i ];
		cost [ 6 ] += partial [ 6 ] [ i ] * partial [ 6 ] [ i ];
	}

	cost [ 2 ] *= divide [ 8 ];
	cost [ 6 ] *= divide [ 8 ];

	for ( int32_t i = 0; i < 7; i++ ) {
		cost [ 0 ] += ( partial [ 0 ] [ i ] * partial [ 0 ] [ i ] + partial [ 0 ] [ 14 - i ] * partial [ 0 ] [ 14 - i ] ) * divide [ i + 1 ];
		cost [ 4 ] += ( partial [ 4 ] [ i ] * partial [ 4 ] [ i ] + partial [ 4 ] [ 14 - i ] * partial [ 4 ] [ 14 - i ] ) * divide [ i + 1 ];
	}

	cost [ 0 ] += partial [ 0 ] [ 7 ] * partial [ 0 ] [ 7 ] * divide [ 8 ];
	cost [ 4 ] += partial [ 4 ] [ 7 ] * partial [ 4 ] [ 7 ] * divide [ 8 ];

	for ( int32_t i = 1; i < 8; i += 2 ) {
		for ( int32_t j = 0; j < 5; j++ )
			cost [ i ] += partial [ i ] [ 3 + j ] * partial [ i ] [ 3 + j ];

		cost [ i ] *= divide [ 8 ];

		for ( int32_t j = 0; j < 3; j++ )
			cost [ i ] += ( partial [ i ] [ j ] * partial [ i ] [ j ] + partial [ i ] [ 10 - j ] * partial [ i ] [ 10 - j ] ) * divide [ 2 * j + 2 ];
	}

	int32_t best_cost = 0;
	int32_t best = 0;

	for ( int32_t i = 0; i < 8; i++ ) {
		if ( cost [ i ] > best_cost ) {
			best_cost = cost [ i ];
			best = i;
		}
	}

	variance = ( best_cost - cost [ ( best + 4 ) & 7 ] ) >> 10;

	return best;
}

int32_t media::av1_constrain ( int32_t diff, int32_t threshold, int32_t damping ) {
	if ( !threshold )
		return 0;

	int32_t msb = 0;

	while ( ( threshold >> ( msb + 1 ) ) != 0 )
		msb++;

	int32_t shift = base::most ( 0, damping - msb );
	int32_t size = base::magnitude ( diff );
	int32_t value = base::least ( size, base::most ( 0, threshold - ( size >> shift ) ) );

	return diff < 0 ? -value : value;
}

bool media::av1_cdef_skip ( av1_decoder& decoder, int32_t row, int32_t col ) {
	for ( int32_t r = 0; r < 2; r++ )
		for ( int32_t c = 0; c < 2; c++ )
			if ( !av1_mi_at ( decoder, row + r, col + c ).skip )
				return false;

	return true;
}

void media::av1_cdef_block ( av1_decoder& decoder, const av1_frame& source, av1_frame& target, int32_t plane, int32_t row, int32_t col, int32_t direction, int32_t variance, int32_t index ) {
	constexpr int32_t primary_taps [ 2 ] [ 2 ] = { { 4, 2 }, { 3, 3 } };
	constexpr int32_t secondary_taps [ 2 ] = { 2, 1 };
	constexpr int32_t convert_422 [ 8 ] = { 7, 0, 2, 4, 5, 6, 6, 6 };
	constexpr int32_t convert_440 [ 8 ] = { 1, 2, 2, 2, 3, 4, 6, 0 };
	const av1_header& header = decoder.header;
	const av1_sequence& sequence = decoder.sequence;
	int32_t sx = plane ? sequence.sub_x : 0;
	int32_t sy = plane ? sequence.sub_y : 0;
	int32_t shift = sequence.depth - 8;
	int32_t level = plane ? header.cdef_uv [ index ] [ 0 ] : header.cdef_y [ index ] [ 0 ];
	int32_t secondary = ( plane ? header.cdef_uv [ index ] [ 1 ] : header.cdef_y [ index ] [ 1 ] ) << shift;
	int32_t primary = level << shift;
	int32_t damping = header.cdef_damping + shift - ( plane ? 1 : 0 );

	if ( plane && sx != sy )
		direction = sx ? convert_422 [ direction ] : convert_440 [ direction ];

	int32_t strength = primary;

	if ( plane == 0 ) {
		int32_t i = 0;

		if ( variance >> 6 ) {
			int32_t v = variance >> 6;

			while ( ( v >> ( i + 1 ) ) != 0 )
				i++;

			i = base::least ( i, 12 );
		}

		strength = variance ? ( primary * ( 4 + i ) + 8 ) >> 4 : 0;
	}

	if ( strength == 0 && secondary == 0 )
		return;

	int32_t dir = primary ? direction : 0;
	int32_t x0 = ( col * 4 ) >> sx;
	int32_t y0 = ( row * 4 ) >> sy;
	int32_t w = 8 >> sx;
	int32_t h = 8 >> sy;
	int32_t width = ( header.mi_cols * 4 ) >> sx;
	int32_t height = ( header.mi_rows * 4 ) >> sy;
	int32_t stride = source.stride [ plane ];
	const uint16_t* in = source.planes [ plane ].data ( );
	uint16_t* out = target.planes [ plane ].data ( );
	const int32_t* taps = primary_taps [ ( strength >> shift ) & 1 ];
	bool clip = strength && secondary;

	for ( int32_t i = 0; i < h; i++ ) {
		for ( int32_t j = 0; j < w; j++ ) {
			int32_t y = y0 + i;
			int32_t x = x0 + j;
			int32_t value = in [ y * stride + x ];
			int32_t sum = 0;
			int32_t high = value;
			int32_t low = value;

			for ( int32_t k = 0; k < 2; k++ ) {
				for ( int32_t sign = -1; sign <= 1; sign += 2 ) {
					if ( strength ) {
						int32_t py = y + sign * av1_cdef_directions [ dir ] [ k ] [ 0 ];
						int32_t px = x + sign * av1_cdef_directions [ dir ] [ k ] [ 1 ];

						if ( py >= 0 && py < height && px >= 0 && px < width ) {
							int32_t p = in [ py * stride + px ];

							sum += taps [ k ] * av1_constrain ( p - value, strength, damping );

							if ( clip ) {
								high = base::most ( high, p );
								low = base::least ( low, p );
							}
						}
					}

					if ( secondary ) {
						for ( int32_t turn = -2; turn <= 2; turn += 4 ) {
							int32_t d = ( dir + turn ) & 7;
							int32_t sy2 = y + sign * av1_cdef_directions [ d ] [ k ] [ 0 ];
							int32_t sx2 = x + sign * av1_cdef_directions [ d ] [ k ] [ 1 ];

							if ( sy2 >= 0 && sy2 < height && sx2 >= 0 && sx2 < width ) {
								int32_t s = in [ sy2 * stride + sx2 ];

								sum += secondary_taps [ k ] * av1_constrain ( s - value, secondary, damping );

								if ( clip ) {
									high = base::most ( high, s );
									low = base::least ( low, s );
								}
							}
						}
					}
				}
			}

			int32_t result = value + ( ( 8 + sum - ( sum < 0 ? 1 : 0 ) ) >> 4 );

			if ( clip )
				result = base::clamp ( result, low, high );

			out [ y * stride + x ] = static_cast < uint16_t > ( result );
		}
	}
}

void media::av1_cdef_frame ( av1_decoder& decoder, const av1_frame& source, av1_frame& target ) {
	av1_cdef_job job;

	job.decoder = &decoder;
	job.source = &source;
	job.target = &target;
	host::share_rows ( av1_cdef_rows, &job, ( decoder.header.mi_rows + 15 ) >> 4, 1 );
}

void media::av1_cdef_rows ( void* context, int32_t first, int32_t last ) {
	av1_cdef_job& job = *static_cast < av1_cdef_job* > ( context );
	av1_decoder& decoder = *job.decoder;
	const av1_frame& source = *job.source;
	av1_frame& target = *job.target;
	const av1_header& header = decoder.header;
	const av1_sequence& sequence = decoder.sequence;
	int32_t planes = sequence.mono ? 1 : 3;
	int32_t shift = sequence.depth - 8;

	for ( int32_t fb_row = first * 16; fb_row < last * 16 && fb_row < header.mi_rows; fb_row += 16 ) {
		for ( int32_t fb_col = 0; fb_col < header.mi_cols; fb_col += 16 ) {
			int32_t index = decoder.cdef_idx [ ( fb_row >> 4 ) * decoder.cdef_cols + ( fb_col >> 4 ) ];

			if ( index < 0 )
				continue;

			bool luma_zero = header.cdef_y [ index ] [ 0 ] == 0 && header.cdef_y [ index ] [ 1 ] == 0;
			bool chroma_zero = header.cdef_uv [ index ] [ 0 ] == 0 && header.cdef_uv [ index ] [ 1 ] == 0;

			if ( luma_zero && ( chroma_zero || planes == 1 ) )
				continue;

			for ( int32_t row = fb_row; row < fb_row + 16 && row < header.mi_rows; row += 2 ) {
				for ( int32_t col = fb_col; col < fb_col + 16 && col < header.mi_cols; col += 2 ) {
					if ( av1_cdef_skip ( decoder, row, col ) )
						continue;

					int32_t variance = 0;
					int32_t stride = source.stride [ 0 ];
					int32_t direction = av1_cdef_direction ( source.planes [ 0 ].data ( ) + row * 4 * stride + col * 4, stride, shift, variance );

					for ( int32_t plane = 0; plane < planes; plane++ ) {
						if ( plane && chroma_zero )
							continue;

						av1_cdef_block ( decoder, source, target, plane, row, col, direction, variance, index );
					}
				}
			}
		}
	}
}