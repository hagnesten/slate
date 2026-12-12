#include "media/video/avc/avc_filter/avc_filter.h"
#include "media/video/avc/avc_macroblock/avc_macroblock.h"
#include "media/video/avc/avc_constants/avc_constants.h"
#include "base/math/math.h"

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

int32_t media::avc_strength ( const avc_decoder& decoder, int32_t q_address, int32_t xq, int32_t yq, int32_t p_address, int32_t xp, int32_t yp, bool edge ) {
	const avc_block& p = decoder.blocks [ p_address ];
	const avc_block& q = decoder.blocks [ q_address ];

	if ( p.intra || q.intra )
		return edge ? 4 : 3;

	if ( avc_coefficients_at ( decoder, p_address, xp, yp ) || avc_coefficients_at ( decoder, q_address, xq, yq ) )
		return 2;

	const avc_frame& frame = decoder.store [ decoder.current ];
	int64_t pi = static_cast < int64_t > ( p_address ) * 16 + avc_luma_index ( xp / 4, yp / 4 );
	int64_t qi = static_cast < int64_t > ( q_address ) * 16 + avc_luma_index ( xq / 4, yq / 4 );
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

		return base::absolute ( static_cast < float > ( pv [ a ] [ 0 ] - qv [ b ] [ 0 ] ) ) >= 4.0f || base::absolute ( static_cast < float > ( pv [ a ] [ 1 ] - qv [ b ] [ 1 ] ) ) >= 4.0f ? 1 : 0;
	}

	if ( pn == 0 )
		return 0;

	if ( !( ( pt [ 0 ] == qt [ 0 ] && pt [ 1 ] == qt [ 1 ] ) || ( pt [ 0 ] == qt [ 1 ] && pt [ 1 ] == qt [ 0 ] ) ) )
		return 1;

	bool straight = ( pv [ 0 ] [ 0 ] - qv [ 0 ] [ 0 ] >= 4 || qv [ 0 ] [ 0 ] - pv [ 0 ] [ 0 ] >= 4 || pv [ 0 ] [ 1 ] - qv [ 0 ] [ 1 ] >= 4 || qv [ 0 ] [ 1 ] - pv [ 0 ] [ 1 ] >= 4 ) || ( pv [ 1 ] [ 0 ] - qv [ 1 ] [ 0 ] >= 4 || qv [ 1 ] [ 0 ] - pv [ 1 ] [ 0 ] >= 4 || pv [ 1 ] [ 1 ] - qv [ 1 ] [ 1 ] >= 4 || qv [ 1 ] [ 1 ] - pv [ 1 ] [ 1 ] >= 4 );
	bool crossed = ( pv [ 0 ] [ 0 ] - qv [ 1 ] [ 0 ] >= 4 || qv [ 1 ] [ 0 ] - pv [ 0 ] [ 0 ] >= 4 || pv [ 0 ] [ 1 ] - qv [ 1 ] [ 1 ] >= 4 || qv [ 1 ] [ 1 ] - pv [ 0 ] [ 1 ] >= 4 ) || ( pv [ 1 ] [ 0 ] - qv [ 0 ] [ 0 ] >= 4 || qv [ 0 ] [ 0 ] - pv [ 1 ] [ 0 ] >= 4 || pv [ 1 ] [ 1 ] - qv [ 0 ] [ 1 ] >= 4 || qv [ 0 ] [ 1 ] - pv [ 1 ] [ 1 ] >= 4 );

	if ( pt [ 0 ] != pt [ 1 ] )
		return pt [ 0 ] == qt [ 0 ] ? ( straight ? 1 : 0 ) : ( crossed ? 1 : 0 );

	return straight && crossed ? 1 : 0;
}

void media::avc_filter_samples ( uint16_t* samples, int32_t step, int32_t strength, int32_t alpha, int32_t beta, int32_t tc0, bool chroma_style, int32_t depth ) {
	int32_t p0 = samples [ -step ];
	int32_t p1 = samples [ -2 * step ];
	int32_t q0 = samples [ 0 ];
	int32_t q1 = samples [ step ];

	if ( strength == 0 || base::absolute ( static_cast < float > ( p0 - q0 ) ) >= static_cast < float > ( alpha ) || base::absolute ( static_cast < float > ( p1 - p0 ) ) >= static_cast < float > ( beta ) || base::absolute ( static_cast < float > ( q1 - q0 ) ) >= static_cast < float > ( beta ) )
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

void media::avc_filter_edge ( avc_decoder& decoder, int32_t address, int32_t plane, bool vertical, int32_t edge ) {
	const avc_sequence& sequence = *decoder.sequence;
	avc_frame& frame = decoder.store [ decoder.current ];
	int32_t format = sequence.separate ? 0 : sequence.chroma;
	bool luma_like = plane == 0 || format == 3;
	int32_t width = luma_like ? 16 : avc_chroma_width ( decoder );
	int32_t height = luma_like ? 16 : avc_chroma_height ( decoder );
	int32_t sub_w = 16 / width;
	int32_t sub_h = 16 / height;
	int32_t stride = plane == 0 ? frame.width : frame.chroma_width;
	int32_t mx = address % decoder.width_mbs;
	int32_t my = address / decoder.width_mbs;
	int32_t depth = plane == 0 ? sequence.depth : sequence.chroma_depth;
	int32_t neighbor = edge > 0 ? address : vertical ? address - 1 : address - decoder.width_mbs;
	const avc_block& q = decoder.blocks [ address ];
	const avc_block& p = decoder.blocks [ neighbor ];
	const avc_slice_record& slice = decoder.slices [ q.slice ];
	int32_t qp_q = plane == 0 ? q.qp : q.chroma_qp [ plane - 1 ];
	int32_t qp_p = plane == 0 ? p.qp : p.chroma_qp [ plane - 1 ];
	int32_t average = ( qp_p + qp_q + 1 ) >> 1;
	int32_t index_a = base::clamp ( average + slice.alpha, 0, 51 );
	int32_t index_b = base::clamp ( average + slice.beta, 0, 51 );
	int32_t scale = 1 << ( depth - 8 );
	int32_t alpha = avc_alpha [ index_a ] * scale;
	int32_t beta = avc_beta [ index_b ] * scale;
	uint16_t* samples = frame.planes [ plane ].data ( );
	int32_t length = vertical ? height : width;
	int32_t step = vertical ? 1 : stride;

	for ( int32_t k = 0; k < length; k++ ) {
		int32_t xq = vertical ? edge : k;
		int32_t yq = vertical ? k : edge;
		int32_t xp = vertical ? ( edge > 0 ? edge - 1 : width - 1 ) : k;
		int32_t yp = vertical ? k : ( edge > 0 ? edge - 1 : height - 1 );
		int32_t strength = avc_strength ( decoder, address, xq * sub_w, yq * sub_h, neighbor, xp * sub_w, yp * sub_h, edge == 0 );
		int32_t tc0 = strength > 0 && strength < 4 ? avc_tc0 [ index_a ] [ strength - 1 ] * scale : 0;
		uint16_t* at = samples + ( my * height + yq ) * stride + mx * width + xq;

		avc_filter_samples ( at, step, strength, alpha, beta, tc0, !luma_like, depth );
	}
}

void media::avc_filter_picture ( avc_decoder& decoder ) {
	const avc_sequence& sequence = *decoder.sequence;
	int32_t format = sequence.separate ? 0 : sequence.chroma;
	int32_t total = decoder.width_mbs * decoder.height_mbs;

	for ( int32_t address = 0; address < total; address++ ) {
		const avc_block& block = decoder.blocks [ address ];

		if ( block.slice < 0 )
			continue;

		const avc_slice_record& slice = decoder.slices [ block.slice ];

		if ( slice.filter == 1 )
			continue;

		int32_t mx = address % decoder.width_mbs;
		int32_t my = address / decoder.width_mbs;
		bool left = mx > 0 && decoder.blocks [ address - 1 ].slice >= 0 && ( slice.filter != 2 || decoder.blocks [ address - 1 ].slice == block.slice );
		bool top = my > 0 && decoder.blocks [ address - decoder.width_mbs ].slice >= 0 && ( slice.filter != 2 || decoder.blocks [ address - decoder.width_mbs ].slice == block.slice );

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

					if ( luma_like && block.wide && ( edge == 4 || edge == 12 ) )
						continue;

					avc_filter_edge ( decoder, address, plane, vertical, edge );
				}
			}
		}
	}
}