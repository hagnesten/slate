#include "media/video/av1/av1_deblock/av1_deblock.h"
#include "media/video/av1/av1_modes/av1_modes.h"
#include "media/video/av1/av1_lookup/av1_lookup.h"
#include "base/math/math.h"
#include "host/threads/threads.h"

int32_t media::av1_filter_level ( const av1_decoder& decoder, const av1_mi& mi, int32_t plane, int32_t pass ) {
	const av1_header& header = decoder.header;
	const av1_loop_params& loop = header.loop;
	int32_t index = plane == 0 ? pass : plane + 1;
	int32_t level = loop.level [ index ];

	if ( header.delta_lf_present ) {
		int32_t delta = header.delta_lf_multi ? mi.delta_lf [ index ] : mi.delta_lf [ 0 ];

		level = base::clamp ( delta + level, 0, 63 );
	}

	int32_t feature = plane == 0 ? 1 + pass : plane + 2;

	if ( header.segments.enabled && header.segments.enabled_features [ mi.segment ] [ feature ] )
		level = base::clamp ( level + header.segments.data [ mi.segment ] [ feature ], 0, 63 );

	if ( loop.delta_enabled ) {
		int32_t scale = 1 << ( level >> 5 );
		int32_t ref = mi.ref [ 0 ] < 0 ? 0 : mi.ref [ 0 ];

		level += loop.ref_deltas [ ref ] * scale;

		if ( ref > 0 )
			level += loop.mode_deltas [ av1_mode_deltas [ mi.y_mode < 25 ? mi.y_mode : 0 ] ] * scale;

		level = base::clamp ( level, 0, 63 );
	}

	return level;
}

void media::av1_filter_samples ( uint16_t* s, int32_t step, int32_t size, int32_t limit, int32_t blimit, int32_t thresh, int32_t depth ) {
	int32_t shift = depth - 8;
	int32_t one = 1 << shift;
	int32_t limit16 = limit << shift;
	int32_t blimit16 = blimit << shift;
	int32_t thresh16 = thresh << shift;
	int32_t p [ 7 ] = { };
	int32_t q [ 7 ] = { };
	int32_t taps = size == 16 ? 7 : size == 8 ? 4 : size == 6 ? 3 : 2;

	for ( int32_t k = 0; k < taps; k++ ) {
		p [ k ] = s [ -( k + 1 ) * step ];
		q [ k ] = s [ k * step ];
	}

	bool mask = base::magnitude ( p [ 0 ] - q [ 0 ] ) * 2 + base::magnitude ( p [ 1 ] - q [ 1 ] ) / 2 <= blimit16;

	mask = mask && base::magnitude ( p [ 1 ] - p [ 0 ] ) <= limit16 && base::magnitude ( q [ 1 ] - q [ 0 ] ) <= limit16;

	if ( size >= 6 )
		mask = mask && base::magnitude ( p [ 2 ] - p [ 1 ] ) <= limit16 && base::magnitude ( q [ 2 ] - q [ 1 ] ) <= limit16;

	if ( size >= 8 )
		mask = mask && base::magnitude ( p [ 3 ] - p [ 2 ] ) <= limit16 && base::magnitude ( q [ 3 ] - q [ 2 ] ) <= limit16;

	if ( !mask )
		return;

	bool flat = false;
	bool flat2 = false;

	if ( size >= 6 ) {
		flat = base::magnitude ( p [ 1 ] - p [ 0 ] ) <= one && base::magnitude ( q [ 1 ] - q [ 0 ] ) <= one && base::magnitude ( p [ 2 ] - p [ 0 ] ) <= one && base::magnitude ( q [ 2 ] - q [ 0 ] ) <= one;

		if ( size >= 8 )
			flat = flat && base::magnitude ( p [ 3 ] - p [ 0 ] ) <= one && base::magnitude ( q [ 3 ] - q [ 0 ] ) <= one;
	}

	if ( size == 16 )
		flat2 = base::magnitude ( p [ 6 ] - p [ 0 ] ) <= one && base::magnitude ( q [ 6 ] - q [ 0 ] ) <= one && base::magnitude ( p [ 5 ] - p [ 0 ] ) <= one && base::magnitude ( q [ 5 ] - q [ 0 ] ) <= one && base::magnitude ( p [ 4 ] - p [ 0 ] ) <= one && base::magnitude ( q [ 4 ] - q [ 0 ] ) <= one;

	if ( size == 16 && flat && flat2 ) {
		int32_t p6 = p [ 6 ], p5 = p [ 5 ], p4 = p [ 4 ], p3 = p [ 3 ], p2 = p [ 2 ], p1 = p [ 1 ], p0 = p [ 0 ];
		int32_t q0 = q [ 0 ], q1 = q [ 1 ], q2 = q [ 2 ], q3 = q [ 3 ], q4 = q [ 4 ], q5 = q [ 5 ], q6 = q [ 6 ];

		s [ -6 * step ] = static_cast < uint16_t > ( ( p6 * 7 + p5 * 2 + p4 * 2 + p3 + p2 + p1 + p0 + q0 + 8 ) >> 4 );
		s [ -5 * step ] = static_cast < uint16_t > ( ( p6 * 5 + p5 * 2 + p4 * 2 + p3 * 2 + p2 + p1 + p0 + q0 + q1 + 8 ) >> 4 );
		s [ -4 * step ] = static_cast < uint16_t > ( ( p6 * 4 + p5 + p4 * 2 + p3 * 2 + p2 * 2 + p1 + p0 + q0 + q1 + q2 + 8 ) >> 4 );
		s [ -3 * step ] = static_cast < uint16_t > ( ( p6 * 3 + p5 + p4 + p3 * 2 + p2 * 2 + p1 * 2 + p0 + q0 + q1 + q2 + q3 + 8 ) >> 4 );
		s [ -2 * step ] = static_cast < uint16_t > ( ( p6 * 2 + p5 + p4 + p3 + p2 * 2 + p1 * 2 + p0 * 2 + q0 + q1 + q2 + q3 + q4 + 8 ) >> 4 );
		s [ -1 * step ] = static_cast < uint16_t > ( ( p6 + p5 + p4 + p3 + p2 + p1 * 2 + p0 * 2 + q0 * 2 + q1 + q2 + q3 + q4 + q5 + 8 ) >> 4 );
		s [ 0 ] = static_cast < uint16_t > ( ( p5 + p4 + p3 + p2 + p1 + p0 * 2 + q0 * 2 + q1 * 2 + q2 + q3 + q4 + q5 + q6 + 8 ) >> 4 );
		s [ 1 * step ] = static_cast < uint16_t > ( ( p4 + p3 + p2 + p1 + p0 + q0 * 2 + q1 * 2 + q2 * 2 + q3 + q4 + q5 + q6 * 2 + 8 ) >> 4 );
		s [ 2 * step ] = static_cast < uint16_t > ( ( p3 + p2 + p1 + p0 + q0 + q1 * 2 + q2 * 2 + q3 * 2 + q4 + q5 + q6 * 3 + 8 ) >> 4 );
		s [ 3 * step ] = static_cast < uint16_t > ( ( p2 + p1 + p0 + q0 + q1 + q2 * 2 + q3 * 2 + q4 * 2 + q5 + q6 * 4 + 8 ) >> 4 );
		s [ 4 * step ] = static_cast < uint16_t > ( ( p1 + p0 + q0 + q1 + q2 + q3 * 2 + q4 * 2 + q5 * 2 + q6 * 5 + 8 ) >> 4 );
		s [ 5 * step ] = static_cast < uint16_t > ( ( p0 + q0 + q1 + q2 + q3 + q4 * 2 + q5 * 2 + q6 * 7 + 8 ) >> 4 );

		return;
	}

	if ( size >= 8 && flat ) {
		int32_t p3 = p [ 3 ], p2 = p [ 2 ], p1 = p [ 1 ], p0 = p [ 0 ];
		int32_t q0 = q [ 0 ], q1 = q [ 1 ], q2 = q [ 2 ], q3 = q [ 3 ];

		s [ -3 * step ] = static_cast < uint16_t > ( ( p3 * 3 + 2 * p2 + p1 + p0 + q0 + 4 ) >> 3 );
		s [ -2 * step ] = static_cast < uint16_t > ( ( p3 * 2 + p2 + 2 * p1 + p0 + q0 + q1 + 4 ) >> 3 );
		s [ -1 * step ] = static_cast < uint16_t > ( ( p3 + p2 + p1 + 2 * p0 + q0 + q1 + q2 + 4 ) >> 3 );
		s [ 0 ] = static_cast < uint16_t > ( ( p2 + p1 + p0 + 2 * q0 + q1 + q2 + q3 + 4 ) >> 3 );
		s [ 1 * step ] = static_cast < uint16_t > ( ( p1 + p0 + q0 + 2 * q1 + q2 + q3 * 2 + 4 ) >> 3 );
		s [ 2 * step ] = static_cast < uint16_t > ( ( p0 + q0 + q1 + 2 * q2 + q3 * 3 + 4 ) >> 3 );

		return;
	}

	if ( size == 6 && flat ) {
		int32_t p2 = p [ 2 ], p1 = p [ 1 ], p0 = p [ 0 ];
		int32_t q0 = q [ 0 ], q1 = q [ 1 ], q2 = q [ 2 ];

		s [ -2 * step ] = static_cast < uint16_t > ( ( p2 * 3 + p1 * 2 + p0 * 2 + q0 + 4 ) >> 3 );
		s [ -1 * step ] = static_cast < uint16_t > ( ( p2 + p1 * 2 + p0 * 2 + q0 * 2 + q1 + 4 ) >> 3 );
		s [ 0 ] = static_cast < uint16_t > ( ( p1 + p0 * 2 + q0 * 2 + q1 * 2 + q2 + 4 ) >> 3 );
		s [ 1 * step ] = static_cast < uint16_t > ( ( p0 + q0 * 2 + q1 * 2 + q2 * 3 + 4 ) >> 3 );

		return;
	}

	int32_t low = -( 128 << shift );
	int32_t high = ( 128 << shift ) - 1;
	int32_t offset = 0x80 << shift;
	int32_t ps1 = p [ 1 ] - offset;
	int32_t ps0 = p [ 0 ] - offset;
	int32_t qs0 = q [ 0 ] - offset;
	int32_t qs1 = q [ 1 ] - offset;
	bool hev = base::magnitude ( p [ 1 ] - p [ 0 ] ) > thresh16 || base::magnitude ( q [ 1 ] - q [ 0 ] ) > thresh16;
	int32_t filter = hev ? base::clamp ( ps1 - qs1, low, high ) : 0;

	filter = base::clamp ( filter + 3 * ( qs0 - ps0 ), low, high );

	int32_t filter1 = base::clamp ( filter + 4, low, high ) >> 3;
	int32_t filter2 = base::clamp ( filter + 3, low, high ) >> 3;

	s [ 0 ] = static_cast < uint16_t > ( base::clamp ( qs0 - filter1, low, high ) + offset );
	s [ -step ] = static_cast < uint16_t > ( base::clamp ( ps0 + filter2, low, high ) + offset );

	if ( !hev ) {
		filter = ( filter1 + 1 ) >> 1;
		s [ step ] = static_cast < uint16_t > ( base::clamp ( qs1 - filter, low, high ) + offset );
		s [ -2 * step ] = static_cast < uint16_t > ( base::clamp ( ps1 + filter, low, high ) + offset );
	}
}

void media::av1_edge_filter ( av1_decoder& decoder, int32_t plane, int32_t pass, int32_t row, int32_t col ) {
	const av1_header& header = decoder.header;
	const av1_sequence& sequence = decoder.sequence;
	int32_t sx = plane ? sequence.sub_x : 0;
	int32_t sy = plane ? sequence.sub_y : 0;
	int32_t x = col * 4;
	int32_t y = row * 4;

	if ( x >= header.width || y >= header.height )
		return;

	if ( ( pass == 0 && x == 0 ) || ( pass == 1 && y == 0 ) )
		return;

	int32_t mi_row = row | sy;
	int32_t mi_col = col | sx;
	int32_t xp = x >> sx;
	int32_t yp = y >> sy;
	int32_t prev_row = mi_row - ( pass == 1 ? 1 << sy : 0 );
	int32_t prev_col = mi_col - ( pass == 0 ? 1 << sx : 0 );
	const av1_mi& mi = av1_mi_at ( decoder, mi_row, mi_col );
	const av1_mi& prev = av1_mi_at ( decoder, prev_row, prev_col );
	int32_t stride = decoder.lf_stride [ plane ];
	int32_t tx = decoder.lf_tx_sizes [ plane ] [ ( yp >> 2 ) * stride + ( xp >> 2 ) ];
	int32_t prev_tx = pass == 0 ? decoder.lf_tx_sizes [ plane ] [ ( yp >> 2 ) * stride + ( xp >> 2 ) - 1 ] : decoder.lf_tx_sizes [ plane ] [ ( ( yp >> 2 ) - 1 ) * stride + ( xp >> 2 ) ];
	int32_t plane_size = av1_subsampled [ mi.size ] [ sx ] [ sy ];
	bool block_edge = pass == 0 ? xp % av1_block_wide [ plane_size ] == 0 : yp % av1_block_high [ plane_size ] == 0;
	bool tx_edge = pass == 0 ? xp % av1_tx_wide [ tx ] == 0 : yp % av1_tx_high [ tx ] == 0;

	if ( !tx_edge )
		return;

	int32_t level = av1_filter_level ( decoder, mi, plane, pass );
	int32_t prev_level = av1_filter_level ( decoder, prev, plane, pass );
	bool skip = mi.skip && mi.is_inter;
	bool prev_skip = prev.skip && prev.is_inter;

	if ( !level && !prev_level )
		return;

	if ( skip && prev_skip && !block_edge )
		return;

	if ( !level )
		level = prev_level;

	int32_t base_size = pass == 0 ? base::least ( av1_tx_wide [ prev_tx ], av1_tx_wide [ tx ] ) : base::least ( av1_tx_high [ prev_tx ], av1_tx_high [ tx ] );
	int32_t size = plane == 0 ? base::least ( 16, base_size ) : base::least ( 8, base_size );

	if ( plane && size == 8 )
		size = 6;

	int32_t sharpness = header.loop.sharpness;
	int32_t shift = sharpness > 4 ? 2 : sharpness > 0 ? 1 : 0;
	int32_t limit = level >> shift;

	if ( sharpness > 0 )
		limit = base::least ( limit, 9 - sharpness );

	limit = base::most ( limit, 1 );

	int32_t blimit = 2 * ( level + 2 ) + limit;
	int32_t thresh = level >> 4;
	av1_frame& frame = decoder.pool [ decoder.current ];
	int32_t pitch = frame.stride [ plane ];
	uint16_t* pixels = frame.planes [ plane ].data ( );

	for ( int32_t i = 0; i < 4; i++ ) {
		uint16_t* s = pass == 0 ? pixels + ( yp + i ) * pitch + xp : pixels + yp * pitch + xp + i;

		av1_filter_samples ( s, pass == 0 ? 1 : pitch, size, limit, blimit, thresh, sequence.depth );
	}
}

void media::av1_deblock_frame ( av1_decoder& decoder ) {
	const av1_header& header = decoder.header;
	const av1_sequence& sequence = decoder.sequence;
	int32_t planes = sequence.mono ? 1 : 3;

	for ( int32_t plane = 0; plane < planes; plane++ ) {
		if ( plane == 0 && !header.loop.level [ 0 ] && !header.loop.level [ 1 ] )
			continue;

		if ( plane > 0 && !header.loop.level [ plane + 1 ] )
			continue;

		av1_deblock_job job;

		job.decoder = &decoder;
		job.plane = plane;
		job.row_step = plane == 0 ? 1 : 1 << sequence.sub_y;
		job.col_step = plane == 0 ? 1 : 1 << sequence.sub_x;
		job.pass = 0;
		host::share_rows ( av1_deblock_rows, &job, ( header.mi_rows + job.row_step - 1 ) / job.row_step, 4 );
		job.pass = 1;
		host::share_rows ( av1_deblock_columns, &job, ( header.mi_cols + job.col_step - 1 ) / job.col_step, 4 );
	}
}

void media::av1_deblock_rows ( void* context, int32_t first, int32_t last ) {
	const av1_deblock_job& job = *static_cast < const av1_deblock_job* > ( context );
	int32_t mi_cols = job.decoder->header.mi_cols;

	for ( int32_t i = first; i < last; i++ )
		for ( int32_t col = 0; col < mi_cols; col += job.col_step )
			av1_edge_filter ( *job.decoder, job.plane, job.pass, i * job.row_step, col );
}

void media::av1_deblock_columns ( void* context, int32_t first, int32_t last ) {
	const av1_deblock_job& job = *static_cast < const av1_deblock_job* > ( context );
	int32_t mi_rows = job.decoder->header.mi_rows;

	for ( int32_t row = 0; row < mi_rows; row += job.row_step )
		for ( int32_t i = first; i < last; i++ )
			av1_edge_filter ( *job.decoder, job.plane, job.pass, row, i * job.col_step );
}