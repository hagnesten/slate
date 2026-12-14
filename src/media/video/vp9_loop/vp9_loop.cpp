#include "media/video/vp9_loop/vp9_loop.h"
#include "media/video/vp9_lookup/vp9_lookup.h"
#include "host/threads/threads.h"

void media::vp9_filter_line ( uint16_t* s, int32_t step, int32_t size, int32_t level, const vp9_limits& limits, int32_t depth ) {
	int32_t shift = depth - 8;
	int32_t inside = limits.inside [ level ] << shift;
	int32_t edge = limits.edge [ level ] << shift;
	int32_t variance = limits.variance [ level ] << shift;
	int32_t flat_limit = 1 << shift;
	int32_t p [ 8 ];
	int32_t q [ 8 ];
	int32_t reach = size == 16 ? 8 : 4;

	for ( int32_t i = 0; i < reach; i++ ) {
		p [ i ] = s [ -( i + 1 ) * step ];
		q [ i ] = s [ i * step ];
	}

	int32_t d_p32 = p [ 3 ] > p [ 2 ] ? p [ 3 ] - p [ 2 ] : p [ 2 ] - p [ 3 ];
	int32_t d_p21 = p [ 2 ] > p [ 1 ] ? p [ 2 ] - p [ 1 ] : p [ 1 ] - p [ 2 ];
	int32_t d_p10 = p [ 1 ] > p [ 0 ] ? p [ 1 ] - p [ 0 ] : p [ 0 ] - p [ 1 ];
	int32_t d_q10 = q [ 1 ] > q [ 0 ] ? q [ 1 ] - q [ 0 ] : q [ 0 ] - q [ 1 ];
	int32_t d_q21 = q [ 2 ] > q [ 1 ] ? q [ 2 ] - q [ 1 ] : q [ 1 ] - q [ 2 ];
	int32_t d_q32 = q [ 3 ] > q [ 2 ] ? q [ 3 ] - q [ 2 ] : q [ 2 ] - q [ 3 ];
	int32_t d_pq0 = p [ 0 ] > q [ 0 ] ? p [ 0 ] - q [ 0 ] : q [ 0 ] - p [ 0 ];
	int32_t d_pq1 = p [ 1 ] > q [ 1 ] ? p [ 1 ] - q [ 1 ] : q [ 1 ] - p [ 1 ];

	if ( d_p32 > inside || d_p21 > inside || d_p10 > inside || d_q10 > inside || d_q21 > inside || d_q32 > inside || d_pq0 * 2 + d_pq1 / 2 > edge )
		return;

	bool flat = false;
	bool flat2 = false;

	if ( size >= 8 ) {
		flat = true;

		for ( int32_t i = 1; i < 4; i++ ) {
			int32_t a = p [ i ] > p [ 0 ] ? p [ i ] - p [ 0 ] : p [ 0 ] - p [ i ];
			int32_t b = q [ i ] > q [ 0 ] ? q [ i ] - q [ 0 ] : q [ 0 ] - q [ i ];

			flat = flat && a <= flat_limit && b <= flat_limit;
		}
	}

	if ( size == 16 && flat ) {
		flat2 = true;

		for ( int32_t i = 4; i < 8; i++ ) {
			int32_t a = p [ i ] > p [ 0 ] ? p [ i ] - p [ 0 ] : p [ 0 ] - p [ i ];
			int32_t b = q [ i ] > q [ 0 ] ? q [ i ] - q [ 0 ] : q [ 0 ] - q [ i ];

			flat2 = flat2 && a <= flat_limit && b <= flat_limit;
		}
	}

	if ( flat2 ) {
		int32_t line [ 16 ];

		for ( int32_t i = 0; i < 8; i++ ) {
			line [ 7 - i ] = p [ i ];
			line [ 8 + i ] = q [ i ];
		}

		for ( int32_t i = 1; i < 15; i++ ) {
			int32_t sum = 0;

			for ( int32_t k = i - 7; k <= i + 7; k++ )
				sum += line [ k < 0 ? 0 : k > 15 ? 15 : k ];

			sum += line [ i ];
			s [ ( i - 8 ) * step ] = static_cast < uint16_t > ( ( sum + 8 ) >> 4 );
		}

		return;
	}

	if ( flat ) {
		s [ -3 * step ] = static_cast < uint16_t > ( ( p [ 3 ] + p [ 3 ] + p [ 3 ] + 2 * p [ 2 ] + p [ 1 ] + p [ 0 ] + q [ 0 ] + 4 ) >> 3 );
		s [ -2 * step ] = static_cast < uint16_t > ( ( p [ 3 ] + p [ 3 ] + p [ 2 ] + 2 * p [ 1 ] + p [ 0 ] + q [ 0 ] + q [ 1 ] + 4 ) >> 3 );
		s [ -1 * step ] = static_cast < uint16_t > ( ( p [ 3 ] + p [ 2 ] + p [ 1 ] + 2 * p [ 0 ] + q [ 0 ] + q [ 1 ] + q [ 2 ] + 4 ) >> 3 );
		s [ 0 ] = static_cast < uint16_t > ( ( p [ 2 ] + p [ 1 ] + p [ 0 ] + 2 * q [ 0 ] + q [ 1 ] + q [ 2 ] + q [ 3 ] + 4 ) >> 3 );
		s [ step ] = static_cast < uint16_t > ( ( p [ 1 ] + p [ 0 ] + q [ 0 ] + 2 * q [ 1 ] + q [ 2 ] + q [ 3 ] + q [ 3 ] + 4 ) >> 3 );
		s [ 2 * step ] = static_cast < uint16_t > ( ( p [ 0 ] + q [ 0 ] + q [ 1 ] + 2 * q [ 2 ] + q [ 3 ] + q [ 3 ] + q [ 3 ] + 4 ) >> 3 );

		return;
	}

	int32_t offset = 0x80 << shift;
	int32_t low = -( 128 << shift );
	int32_t high = ( 128 << shift ) - 1;
	int32_t ps1 = p [ 1 ] - offset;
	int32_t ps0 = p [ 0 ] - offset;
	int32_t qs0 = q [ 0 ] - offset;
	int32_t qs1 = q [ 1 ] - offset;
	bool hev = d_p10 > variance || d_q10 > variance;
	int32_t filter = 0;

	if ( hev ) {
		filter = ps1 - qs1;
		filter = filter < low ? low : filter > high ? high : filter;
	}

	filter += 3 * ( qs0 - ps0 );
	filter = filter < low ? low : filter > high ? high : filter;

	int32_t filter1 = filter + 4;
	int32_t filter2 = filter + 3;

	filter1 = ( filter1 < low ? low : filter1 > high ? high : filter1 ) >> 3;
	filter2 = ( filter2 < low ? low : filter2 > high ? high : filter2 ) >> 3;

	int32_t new_q0 = qs0 - filter1;
	int32_t new_p0 = ps0 + filter2;

	s [ 0 ] = static_cast < uint16_t > ( ( new_q0 < low ? low : new_q0 > high ? high : new_q0 ) + offset );
	s [ -step ] = static_cast < uint16_t > ( ( new_p0 < low ? low : new_p0 > high ? high : new_p0 ) + offset );

	if ( !hev ) {
		int32_t outer = ( filter1 + 1 ) >> 1;
		int32_t new_q1 = qs1 - outer;
		int32_t new_p1 = ps1 + outer;

		s [ step ] = static_cast < uint16_t > ( ( new_q1 < low ? low : new_q1 > high ? high : new_q1 ) + offset );
		s [ -2 * step ] = static_cast < uint16_t > ( ( new_p1 < low ? low : new_p1 > high ? high : new_p1 ) + offset );
	}
}

void media::vp9_filter_edge ( uint16_t* s, int32_t step, int32_t pitch, int32_t size, int32_t level, const vp9_limits& limits, int32_t depth ) {
	for ( int32_t i = 0; i < 8; i++ )
		vp9_filter_line ( s + i * pitch, step, size, level, limits, depth );
}

int32_t media::vp9_uv_tx ( const vp9_block& info, int32_t ss_x, int32_t ss_y ) {
	if ( info.size < 3 )
		return 0;

	int32_t wide = vp9_wide_log2 [ info.size ] - ss_x;
	int32_t high = vp9_high_log2 [ info.size ] - ss_y;
	int32_t biggest = wide < high ? wide : high;

	biggest = biggest < 0 ? 0 : biggest > 3 ? 3 : biggest;

	return info.tx < biggest ? info.tx : biggest;
}

void media::vp9_limits_setup ( const vp9_decoder& with, vp9_limits& limits ) {
	for ( int32_t level = 0; level < 64; level++ ) {
		int32_t inside = level >> ( ( with.sharpness > 0 ) + ( with.sharpness > 4 ) );

		if ( with.sharpness > 0 && inside > 9 - with.sharpness )
			inside = 9 - with.sharpness;

		if ( inside < 1 )
			inside = 1;

		limits.inside [ level ] = inside;
		limits.edge [ level ] = 2 * ( level + 2 ) + inside;
		limits.variance [ level ] = level >> 4;
	}

	int32_t scale = 1 << ( with.filter_level >> 5 );

	for ( int32_t segment = 0; segment < 8; segment++ ) {
		int32_t level = with.filter_level;

		if ( with.segments.enabled && with.segments.feature [ segment ] [ 1 ] ) {
			int32_t data = with.segments.data [ segment ] [ 1 ];

			level = with.segments.absolute ? data : level + data;
			level = level < 0 ? 0 : level > 63 ? 63 : level;
		}

		for ( int32_t ref = 0; ref < 4; ref++ ) {
			for ( int32_t mode = 0; mode < 2; mode++ ) {
				int32_t value = level;

				if ( with.delta_enabled ) {
					value = ref == 0 ? level + with.ref_deltas [ 0 ] * scale : level + with.ref_deltas [ ref ] * scale + with.mode_deltas [ mode ] * scale;
					value = value < 0 ? 0 : value > 63 ? 63 : value;
				}

				limits.level [ segment ] [ ref ] [ mode ] = static_cast < uint8_t > ( value );
			}
		}
	}
}

void media::vp9_filter_plane ( vp9_decoder& with, const vp9_limits& limits, int32_t plane, int32_t mi_row, int32_t mi_col ) {
	vp9_frame& frame = with.pool [ with.current ];
	int32_t ss_x = plane ? with.ss_x : 0;
	int32_t ss_y = plane ? with.ss_y : 0;
	int32_t row_step = 1 << ss_y;
	int32_t col_step = 1 << ss_x;
	int32_t pitch = frame.stride [ plane ];
	uint16_t* origin = frame.planes [ plane ].data ( ) + ( ( mi_row * 8 ) >> ss_y ) * pitch + ( ( mi_col * 8 ) >> ss_x );
	uint32_t mask16 [ 8 ] = { };
	uint32_t mask8 [ 8 ] = { };
	uint32_t mask4 [ 8 ] = { };
	uint32_t mask4_inner [ 8 ] = { };
	uint8_t levels [ 64 ] = { };

	for ( int32_t r = 0; r < 8 && mi_row + r < with.mi_rows; r += row_step ) {
		uint32_t column16 = 0;
		uint32_t column8 = 0;
		uint32_t column4 = 0;

		for ( int32_t c = 0; c < 8 && mi_col + c < with.mi_cols; c += col_step ) {
			const vp9_block& info = with.blocks [ with.grid [ ( mi_row + r ) * with.mi_cols + mi_col + c ] ];
			bool skip_this = info.skip && info.ref [ 0 ] > 0;
			bool edge_left = ( 1 << vp9_wide_log2 [ info.size ] ) > 1 ? !( c & ( vp9_wide_8x8 [ info.size ] - 1 ) ) : true;
			bool edge_above = ( 1 << vp9_high_log2 [ info.size ] ) > 1 ? !( r & ( vp9_high_8x8 [ info.size ] - 1 ) ) : true;
			bool skip_c = skip_this && !edge_left;
			bool skip_r = skip_this && !edge_above;
			int32_t tx = plane ? vp9_uv_tx ( info, ss_x, ss_y ) : info.tx;
			bool border_c = ss_x && mi_col + c == with.mi_cols - 1;
			bool border_r = ss_y && mi_row + r == with.mi_rows - 1;
			int32_t mode_index = info.ref [ 0 ] > 0 && info.mode != vp9_zero ? 1 : 0;
			int32_t level = limits.level [ info.segment ] [ info.ref [ 0 ] > 0 ? info.ref [ 0 ] : 0 ] [ mode_index ];
			uint32_t bit = 1u << ( c >> ss_x );

			levels [ ( r << 3 ) + ( c >> ss_x ) ] = static_cast < uint8_t > ( level );

			if ( !level )
				continue;

			if ( tx == 3 || tx == 2 ) {
				int32_t spacing = tx == 3 ? 3 : 1;

				if ( !skip_c && ( ( c >> ss_x ) & spacing ) == 0 ) {
					if ( !border_c )
						column16 |= bit;
					else
						column8 |= bit;
				}

				if ( !skip_r && ( ( r >> ss_y ) & spacing ) == 0 ) {
					if ( !border_r )
						mask16 [ r ] |= bit;
					else
						mask8 [ r ] |= bit;
				}
			} else {
				if ( !skip_c ) {
					if ( tx == 1 || ( ( c >> ss_x ) & 3 ) == 0 )
						column8 |= bit;
					else
						column4 |= bit;
				}

				if ( !skip_r ) {
					if ( tx == 1 || ( ( r >> ss_y ) & 3 ) == 0 )
						mask8 [ r ] |= bit;
					else
						mask4 [ r ] |= bit;
				}

				if ( !skip_this && tx < 1 && !border_c )
					mask4_inner [ r ] |= bit;
			}
		}

		uint32_t border = mi_col == 0 ? ~1u : ~0u;

		column16 &= border;
		column8 &= border;
		column4 &= border;

		uint16_t* line = origin + ( r >> ss_y ) * 8 * pitch;

		for ( int32_t k = 0; k < 8; k++ ) {
			uint32_t bit = 1u << k;
			int32_t level = levels [ ( r << 3 ) + k ];

			if ( column16 & bit )
				vp9_filter_edge ( line + k * 8, 1, pitch, 16, level, limits, with.depth );
			else if ( column8 & bit )
				vp9_filter_edge ( line + k * 8, 1, pitch, 8, level, limits, with.depth );
			else if ( column4 & bit )
				vp9_filter_edge ( line + k * 8, 1, pitch, 4, level, limits, with.depth );

			if ( mask4_inner [ r ] & bit )
				vp9_filter_edge ( line + k * 8 + 4, 1, pitch, 4, level, limits, with.depth );
		}
	}

	for ( int32_t r = 0; r < 8 && mi_row + r < with.mi_rows; r += row_step ) {
		bool border_r = ss_y && mi_row + r == with.mi_rows - 1;
		uint32_t inner = border_r ? 0 : mask4_inner [ r ];
		uint32_t row16 = mi_row + r == 0 ? 0 : mask16 [ r ];
		uint32_t row8 = mi_row + r == 0 ? 0 : mask8 [ r ];
		uint32_t row4 = mi_row + r == 0 ? 0 : mask4 [ r ];
		uint16_t* line = origin + ( r >> ss_y ) * 8 * pitch;

		for ( int32_t k = 0; k < 8; k++ ) {
			uint32_t bit = 1u << k;
			int32_t level = levels [ ( r << 3 ) + k ];
			uint16_t* at = line + k * 8;

			if ( row16 & bit ) {
				vp9_filter_edge ( at, pitch, 1, 16, level, limits, with.depth );

				continue;
			}

			if ( row8 & bit )
				vp9_filter_edge ( at, pitch, 1, 8, level, limits, with.depth );
			else if ( row4 & bit )
				vp9_filter_edge ( at, pitch, 1, 4, level, limits, with.depth );

			if ( inner & bit )
				vp9_filter_edge ( at + 4 * pitch, pitch, 1, 4, level, limits, with.depth );
		}
	}
}

void media::vp9_loop_rows ( void* context, int32_t first, int32_t last ) {
	vp9_loop_job& job = *static_cast < vp9_loop_job* > ( context );

	for ( int32_t row = first; row < last; row++ ) {
		for ( int32_t col = 0; col < job.columns; col++ ) {
			int32_t needed = col + 2 < job.columns ? col + 2 : job.columns;

			for ( int32_t round = 0; row > 0 && __atomic_load_n ( &job.done [ row - 1 ], __ATOMIC_ACQUIRE ) < needed; round++ )
				host::share_pause ( round );

			for ( int32_t plane = 0; plane < 3; plane++ )
				vp9_filter_plane ( *job.with, *job.limits, plane, row * 8, col * 8 );

			__atomic_store_n ( &job.done [ row ], col + 1, __ATOMIC_RELEASE );
		}
	}
}

void media::vp9_loop_filter ( vp9_decoder& with ) {
	if ( !with.filter_level )
		return;

	vp9_limits limits;
	vp9_loop_job job;
	int32_t rows = ( with.mi_rows + 7 ) / 8;
	base::list < int32_t > done;

	vp9_limits_setup ( with, limits );
	done.resize ( rows );

	for ( int32_t& each : done )
		each = 0;

	job.with = &with;
	job.limits = &limits;
	job.done = done.data ( );
	job.columns = ( with.mi_cols + 7 ) / 8;
	host::share_each ( vp9_loop_rows, &job, rows );
}