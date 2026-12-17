#include "media/video/avc/avc_filter/avc_filter.h"
#include "media/video/avc/avc_macroblock/avc_macroblock.h"
#include "media/video/avc/avc_constants/avc_constants.h"
#include "media/video/avc/avc_reference/avc_reference.h"
#include "media/video/avc/avc_planes/avc_planes.h"
#include "base/math/math.h"
#include "host/threads/threads.h"

bool media::avc_coefficients_at ( const avc_decoder& decoder, int32_t address, int32_t x, int32_t y ) {
	const avc_block& block = decoder.blocks [ address ];
	if ( block.wide ) {
		int32_t i8 = ( y / 8 ) * 2 + x / 8;

		for ( int32_t k = 0; k < 4; k++ )
			if ( block.counts [ 0 ] [ i8 * 4 + k ] != 0 )
				return true;

		return false;
	}

	return block.counts [ 0 ] [ avc_luma_index ( x / 4, y / 4 ) ] != 0;
}

int32_t media::avc_strength ( const avc_decoder& decoder, int32_t q_address, int32_t xq, int32_t yq, int32_t p_address, int32_t xp, int32_t yp, bool edge, bool vertical ) {
	const avc_block& p = decoder.blocks [ p_address ];
	const avc_block& q = decoder.blocks [ q_address ];
	bool p_field = p.field;
	bool q_field = q.field;
	bool mixed = decoder.mbaff && p_address / 2 != q_address / 2 && p_field != q_field;

	bool switched = decoder.slices [ p.slice ].switched || decoder.slices [ q.slice ].switched;

	if ( p.intra || q.intra || switched )
		return edge && ( vertical || ( !p_field && !q_field ) ) ? 4 : 3;

	if ( avc_coefficients_at ( decoder, p_address, xp, yp ) || avc_coefficients_at ( decoder, q_address, xq, yq ) )
		return 2;

	if ( mixed )
		return 1;

	int32_t limit = q_field ? 2 : 4;

	const avc_frame& frame = decoder.store [ decoder.current ];
	int64_t pi = static_cast < int64_t > ( avc_motion_address ( decoder, p_address ) ) * 16 + avc_luma_index ( xp / 4, yp / 4 );
	int64_t qi = static_cast < int64_t > ( avc_motion_address ( decoder, q_address ) ) * 16 + avc_luma_index ( xq / 4, yq / 4 );
	bool pu [ 2 ] = { frame.indexes [ pi * 2 ] >= 0, frame.indexes [ pi * 2 + 1 ] >= 0 };
	bool qu [ 2 ] = { frame.indexes [ qi * 2 ] >= 0, frame.indexes [ qi * 2 + 1 ] >= 0 };
	int32_t pt [ 2 ] = { frame.targets [ pi * 2 ], frame.targets [ pi * 2 + 1 ] };
	int32_t qt [ 2 ] = { frame.targets [ qi * 2 ], frame.targets [ qi * 2 + 1 ] };
	int32_t pv [ 2 ] [ 2 ] = { { frame.vectors [ pi * 4 ], frame.vectors [ pi * 4 + 1 ] }, { frame.vectors [ pi * 4 + 2 ], frame.vectors [ pi * 4 + 3 ] } };
	int32_t qv [ 2 ] [ 2 ] = { { frame.vectors [ qi * 4 ], frame.vectors [ qi * 4 + 1 ] }, { frame.vectors [ qi * 4 + 2 ], frame.vectors [ qi * 4 + 3 ] } };
	int32_t pn = ( pu [ 0 ] ? 1 : 0 ) + ( pu [ 1 ] ? 1 : 0 );
	int32_t qn = ( qu [ 0 ] ? 1 : 0 ) + ( qu [ 1 ] ? 1 : 0 );

	if ( pn != qn )
		return 1;

	if ( pn == 1 ) {
		int32_t a = pu [ 0 ] ? 0 : 1;
		int32_t b = qu [ 0 ] ? 0 : 1;

		if ( pt [ a ] != qt [ b ] )
			return 1;

		return avc_apart ( pv [ a ], qv [ b ], limit ) ? 1 : 0;
	}

	if ( pn == 0 )
		return 0;

	if ( !( ( pt [ 0 ] == qt [ 0 ] && pt [ 1 ] == qt [ 1 ] ) || ( pt [ 0 ] == qt [ 1 ] && pt [ 1 ] == qt [ 0 ] ) ) )
		return 1;

	bool straight = avc_apart ( pv [ 0 ], qv [ 0 ], limit ) || avc_apart ( pv [ 1 ], qv [ 1 ], limit );
	bool crossed = avc_apart ( pv [ 0 ], qv [ 1 ], limit ) || avc_apart ( pv [ 1 ], qv [ 0 ], limit );

	if ( pt [ 0 ] != pt [ 1 ] )
		return pt [ 0 ] == qt [ 0 ] ? ( straight ? 1 : 0 ) : ( crossed ? 1 : 0 );

	return straight && crossed ? 1 : 0;
}

void media::avc_filter_samples ( uint16_t* samples, int32_t step, int32_t strength, int32_t alpha, int32_t beta, int32_t tc0, bool chroma_style, int32_t depth ) {
	int32_t p0 = samples [ -step ];
	int32_t p1 = samples [ -2 * step ];
	int32_t q0 = samples [ 0 ];
	int32_t q1 = samples [ step ];

	int32_t across = p0 > q0 ? p0 - q0 : q0 - p0;
	int32_t before = p1 > p0 ? p1 - p0 : p0 - p1;
	int32_t after = q1 > q0 ? q1 - q0 : q0 - q1;

	if ( strength == 0 || across >= alpha || before >= beta || after >= beta )
		return;

	int32_t top = ( 1 << depth ) - 1;

	if ( chroma_style ) {
		if ( strength < 4 ) {
			int32_t tc = tc0 + 1;
			int32_t delta = base::clamp ( ( ( ( q0 - p0 ) << 2 ) + ( p1 - q1 ) + 4 ) >> 3, -tc, tc );

			samples [ -step ] = static_cast < uint16_t > ( base::clamp ( p0 + delta, 0, top ) );
			samples [ 0 ] = static_cast < uint16_t > ( base::clamp ( q0 - delta, 0, top ) );
		} else {
			samples [ -step ] = static_cast < uint16_t > ( ( 2 * p1 + p0 + q1 + 2 ) >> 2 );
			samples [ 0 ] = static_cast < uint16_t > ( ( 2 * q1 + q0 + p1 + 2 ) >> 2 );
		}

		return;
	}

	int32_t p2 = samples [ -3 * step ];
	int32_t q2 = samples [ 2 * step ];
	int32_t ap = p2 > p0 ? p2 - p0 : p0 - p2;
	int32_t aq = q2 > q0 ? q2 - q0 : q0 - q2;

	if ( strength < 4 ) {
		int32_t tc = tc0 + ( ap < beta ? 1 : 0 ) + ( aq < beta ? 1 : 0 );
		int32_t delta = base::clamp ( ( ( ( q0 - p0 ) << 2 ) + ( p1 - q1 ) + 4 ) >> 3, -tc, tc );

		samples [ -step ] = static_cast < uint16_t > ( base::clamp ( p0 + delta, 0, top ) );
		samples [ 0 ] = static_cast < uint16_t > ( base::clamp ( q0 - delta, 0, top ) );

		if ( ap < beta )
			samples [ -2 * step ] = static_cast < uint16_t > ( p1 + base::clamp ( ( p2 + ( ( p0 + q0 + 1 ) >> 1 ) - ( p1 << 1 ) ) >> 1, -tc0, tc0 ) );

		if ( aq < beta )
			samples [ step ] = static_cast < uint16_t > ( q1 + base::clamp ( ( q2 + ( ( p0 + q0 + 1 ) >> 1 ) - ( q1 << 1 ) ) >> 1, -tc0, tc0 ) );

		return;
	}

	int32_t p3 = samples [ -4 * step ];
	int32_t q3 = samples [ 3 * step ];
	int32_t gap = p0 > q0 ? p0 - q0 : q0 - p0;
	bool strong = gap < ( ( alpha >> 2 ) + 2 );

	if ( ap < beta && strong ) {
		samples [ -step ] = static_cast < uint16_t > ( ( p2 + 2 * p1 + 2 * p0 + 2 * q0 + q1 + 4 ) >> 3 );
		samples [ -2 * step ] = static_cast < uint16_t > ( ( p2 + p1 + p0 + q0 + 2 ) >> 2 );
		samples [ -3 * step ] = static_cast < uint16_t > ( ( 2 * p3 + 3 * p2 + p1 + p0 + q0 + 4 ) >> 3 );
	} else {
		samples [ -step ] = static_cast < uint16_t > ( ( 2 * p1 + p0 + q1 + 2 ) >> 2 );
	}

	if ( aq < beta && strong ) {
		samples [ 0 ] = static_cast < uint16_t > ( ( p1 + 2 * p0 + 2 * q0 + 2 * q1 + q2 + 4 ) >> 3 );
		samples [ step ] = static_cast < uint16_t > ( ( p0 + q0 + q1 + q2 + 2 ) >> 2 );
		samples [ 2 * step ] = static_cast < uint16_t > ( ( 2 * q3 + 3 * q2 + q1 + q0 + p0 + 4 ) >> 3 );
	} else {
		samples [ 0 ] = static_cast < uint16_t > ( ( 2 * q1 + q0 + p1 + 2 ) >> 2 );
	}
}

bool media::avc_apart ( const int32_t* a, const int32_t* b, int32_t limit ) {
	int32_t dx = a [ 0 ] - b [ 0 ];
	int32_t dy = a [ 1 ] - b [ 1 ];

	return dx >= 4 || dx <= -4 || dy >= limit || dy <= -limit;
}

void media::avc_filter_edge ( avc_decoder& decoder, int32_t address, int32_t plane, bool vertical, int32_t edge, bool field_mode ) {
	const avc_sequence& sequence = *decoder.sequence;
	avc_frame& frame = decoder.store [ decoder.current ];
	int32_t format = sequence.separate ? 0 : sequence.chroma;
	bool luma_like = plane == 0 || format == 3;
	int32_t width = luma_like ? 16 : avc_chroma_width ( decoder );
	int32_t height = luma_like ? 16 : avc_chroma_height ( decoder );
	int32_t sub_w = 16 / width;
	int32_t sub_h = 16 / height;
	int32_t stride = plane == 0 ? frame.width : frame.chroma_width;
	int32_t depth = plane == 0 ? sequence.depth : sequence.chroma_depth;
	int64_t origin = avc_sample_at ( decoder, address, plane, 0, 0 );
	int32_t ox = static_cast < int32_t > ( origin % stride );
	int32_t oy = static_cast < int32_t > ( origin / stride );
	int32_t dy = field_mode ? 2 : 1;
	int32_t scale = 1 << ( depth - 8 );
	uint16_t* samples = frame.planes [ avc_plane_index ( decoder, plane ) ].data ( );
	int32_t length = vertical ? height : width;
	const avc_slice_record& slice = decoder.slices [ decoder.blocks [ address ].slice ];
	int32_t known [ 6 ] = { -1, -1, -1, -1, -1, -1 };
	int32_t strength = 0;
	int32_t alpha = 0;
	int32_t beta = 0;
	int32_t tc0 = 0;

	for ( int32_t k = 0; k < length; k++ ) {
		int32_t qx = vertical ? ox + edge : ox + k;
		int32_t qy = vertical ? oy + dy * k : oy + dy * edge - ( edge % 2 );
		int32_t px = vertical ? qx - 1 : qx;
		int32_t py = vertical ? qy : oy + dy * ( edge - 1 ) - ( edge % 2 );
		int32_t xq = 0;
		int32_t yq = 0;
		int32_t xp = 0;
		int32_t yp = 0;
		int32_t q_address = avc_owner ( decoder, plane, qx, qy, xq, yq );
		int32_t p_address = avc_owner ( decoder, plane, px, py, xp, yp );
		int32_t key [ 6 ] = { q_address, p_address, ( xq * sub_w ) >> 2, ( yq * sub_h ) >> 2, ( xp * sub_w ) >> 2, ( yp * sub_h ) >> 2 };

		if ( key [ 0 ] != known [ 0 ] || key [ 1 ] != known [ 1 ] || key [ 2 ] != known [ 2 ] || key [ 3 ] != known [ 3 ] || key [ 4 ] != known [ 4 ] || key [ 5 ] != known [ 5 ] ) {
			const avc_block& q = decoder.blocks [ q_address ];
			const avc_block& p = decoder.blocks [ p_address ];
			int32_t qp_q = plane == 0 ? q.qp : q.chroma_qp [ plane - 1 ];
			int32_t qp_p = plane == 0 ? p.qp : p.chroma_qp [ plane - 1 ];
			int32_t average = ( qp_p + qp_q + 1 ) >> 1;
			int32_t index_a = base::clamp ( average + slice.alpha, 0, 51 );
			int32_t index_b = base::clamp ( average + slice.beta, 0, 51 );

			strength = avc_strength ( decoder, q_address, xq * sub_w, yq * sub_h, p_address, xp * sub_w, yp * sub_h, p_address != q_address, vertical );
			alpha = avc_alpha [ index_a ] * scale;
			beta = avc_beta [ index_b ] * scale;
			tc0 = strength > 0 && strength < 4 ? avc_tc0 [ index_a ] [ strength - 1 ] * scale : 0;

			for ( int32_t i = 0; i < 6; i++ )
				known [ i ] = key [ i ];
		}

		if ( strength > 0 )
			avc_filter_samples ( samples + static_cast < int64_t > ( qy ) * stride + qx, vertical ? 1 : dy * stride, strength, alpha, beta, tc0, !luma_like, depth );
	}
}

void media::avc_filter_picture ( avc_decoder& decoder ) {
	int32_t total = decoder.width_mbs * decoder.height_mbs;
	int32_t columns = decoder.width_mbs;

	if ( decoder.mbaff || decoder.height_mbs < 4 ) {
		for ( int32_t address = 0; address < total; address++ )
			avc_filter_block ( decoder, address );

		return;
	}

	avc_filter_job job;

	job.decoder = &decoder;
	job.columns = columns;
	job.done.resize ( decoder.height_mbs * avc_filter_gap );

	for ( int32_t& each : job.done )
		each = 0;

	host::share_each ( avc_filter_rows, &job, decoder.height_mbs );
}

void media::avc_filter_rows ( void* context, int32_t first, int32_t last ) {
	avc_filter_job& job = *static_cast < avc_filter_job* > ( context );
	int32_t columns = job.columns;

	for ( int32_t row = first; row < last; row++ ) {
		for ( int32_t x = 0; x < columns; x++ ) {
			int32_t needed = x + 2 < columns ? x + 2 : columns;

			for ( int32_t round = 0; row > 0 && __atomic_load_n ( &job.done [ ( row - 1 ) * avc_filter_gap ], __ATOMIC_ACQUIRE ) < needed; round++ )
				host::share_pause ( round );

			avc_filter_block ( *job.decoder, row * columns + x );
			__atomic_store_n ( &job.done [ row * avc_filter_gap ], x + 1, __ATOMIC_RELEASE );
		}
	}
}

bool media::avc_filter_calm ( const avc_decoder& decoder, int32_t address ) {
	const avc_block& block = decoder.blocks [ address ];

	if ( block.slice < 0 || block.intra || block.pcm || block.field || decoder.slices [ block.slice ].switched )
		return false;

	for ( int32_t i = 0; i < 16; i++ )
		if ( block.counts [ 0 ] [ i ] != 0 )
			return false;

	for ( int32_t list = 0; list < 2; list++ ) {
		for ( int32_t i = 1; i < 16; i++ )
			if ( block.vectors [ list ] [ i ] [ 0 ] != block.vectors [ list ] [ 0 ] [ 0 ] || block.vectors [ list ] [ i ] [ 1 ] != block.vectors [ list ] [ 0 ] [ 1 ] )
				return false;

		for ( int32_t i = 1; i < 4; i++ )
			if ( block.refs [ list ] [ i ] != block.refs [ list ] [ 0 ] )
				return false;
	}

	return true;
}

bool media::avc_filter_same ( const avc_decoder& decoder, int32_t address, int32_t other ) {
	const avc_frame& frame = decoder.store [ decoder.current ];
	int64_t a = static_cast < int64_t > ( avc_motion_address ( decoder, address ) ) * 16;
	int64_t b = static_cast < int64_t > ( avc_motion_address ( decoder, other ) ) * 16;

	for ( int32_t list = 0; list < 2; list++ ) {
		bool used = frame.indexes [ a * 2 + list ] >= 0;

		if ( used != ( frame.indexes [ b * 2 + list ] >= 0 ) )
			return false;

		if ( used && ( frame.targets [ a * 2 + list ] != frame.targets [ b * 2 + list ] || frame.vectors [ a * 4 + list * 2 ] != frame.vectors [ b * 4 + list * 2 ] || frame.vectors [ a * 4 + list * 2 + 1 ] != frame.vectors [ b * 4 + list * 2 + 1 ] ) )
			return false;
	}

	return true;
}

void media::avc_filter_block ( avc_decoder& decoder, int32_t address ) {
	const avc_sequence& sequence = *decoder.sequence;
	int32_t format = sequence.separate ? 0 : sequence.chroma;
	int32_t columns = decoder.width_mbs;
	const avc_block& block = decoder.blocks [ address ];

	if ( block.slice < 0 )
		return;

	const avc_slice_record& slice = decoder.slices [ block.slice ];

	if ( slice.filter == 1 )
		return;

	bool field = block.field;
	int32_t place = decoder.mbaff ? address / 2 : address;
	int32_t left_address = decoder.mbaff ? 2 * ( place - 1 ) : address - 1;
	int32_t top_address = !decoder.mbaff ? address - columns : !field && address % 2 == 1 ? address - 1 : 2 * ( place - columns ) + 1;
	bool left = place % columns != 0 && decoder.blocks [ left_address ].slice >= 0 && ( slice.filter != 2 || decoder.blocks [ left_address ].slice == block.slice );
	bool top_row = place < columns;
	bool top = ( decoder.mbaff ? !top_row || ( !field && address % 2 == 1 ) : !top_row ) && decoder.blocks [ top_address ].slice >= 0 && ( slice.filter != 2 || decoder.blocks [ top_address ].slice == block.slice );
	bool doubled = decoder.mbaff && address % 2 == 0 && !top_row && !field && decoder.blocks [ address - 2 * columns + 1 ].field;
	bool calm = !decoder.mbaff && !decoder.field_picture && !sequence.separate && avc_filter_calm ( decoder, address );
	bool calm_left = calm && left && avc_filter_calm ( decoder, left_address ) && avc_filter_same ( decoder, address, left_address );
	bool calm_top = calm && top && avc_filter_calm ( decoder, top_address ) && avc_filter_same ( decoder, address, top_address );

	if ( calm && ( !left || calm_left ) && ( !top || calm_top ) )
		return;

	for ( int32_t plane = 0; plane < ( format == 0 ? 1 : 3 ); plane++ ) {
		bool luma_like = plane == 0 || format == 3;
		int32_t width = luma_like ? 16 : avc_chroma_width ( decoder );
		int32_t height = luma_like ? 16 : avc_chroma_height ( decoder );

		for ( int32_t pass = 0; pass < 2; pass++ ) {
			bool vertical = pass == 0;
			int32_t size = vertical ? width : height;

			for ( int32_t edge = 0; edge < size; edge += 4 ) {
				if ( edge == 0 && !( vertical ? left : top ) )
					continue;

				if ( calm && ( edge != 0 || ( vertical ? calm_left : calm_top ) ) )
					continue;

				if ( luma_like && block.wide && ( edge == 4 || edge == 12 ) )
					continue;

				if ( edge == 0 && !vertical && doubled ) {
					avc_filter_edge ( decoder, address, plane, false, 0, true );
					avc_filter_edge ( decoder, address, plane, false, 1, true );

					continue;
				}

				avc_filter_edge ( decoder, address, plane, vertical, edge, field );
			}
		}
	}
}