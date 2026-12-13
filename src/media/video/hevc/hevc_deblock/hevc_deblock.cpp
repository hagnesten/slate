#include "media/video/hevc/hevc_deblock/hevc_deblock.h"
#include "media/video/hevc/hevc_intra/hevc_intra.h"
#include "media/video/hevc/hevc_motion/hevc_motion.h"
#include "media/video/hevc/hevc_tables/hevc_tables.h"
#include "base/math/math.h"

int32_t media::hevc_motion_strength ( const hevc_motion& p, const hevc_motion& q ) {
	int32_t p_count = ( p.ref [ 0 ] >= 0 ? 1 : 0 ) + ( p.ref [ 1 ] >= 0 ? 1 : 0 );
	int32_t q_count = ( q.ref [ 0 ] >= 0 ? 1 : 0 ) + ( q.ref [ 1 ] >= 0 ? 1 : 0 );

	if ( p_count != q_count )
		return 1;

	if ( p_count == 1 ) {
		int32_t pl = p.ref [ 0 ] >= 0 ? 0 : 1;
		int32_t ql = q.ref [ 0 ] >= 0 ? 0 : 1;

		if ( p.poc [ pl ] != q.poc [ ql ] || p.long_term [ pl ] != q.long_term [ ql ] )
			return 1;

		int32_t dx = p.mv [ pl ] [ 0 ] - q.mv [ ql ] [ 0 ];
		int32_t dy = p.mv [ pl ] [ 1 ] - q.mv [ ql ] [ 1 ];

		return dx >= 4 || dx <= -4 || dy >= 4 || dy <= -4 ? 1 : 0;
	}

	int32_t pa = p.poc [ 0 ];
	int32_t pb = p.poc [ 1 ];
	int32_t qa = q.poc [ 0 ];
	int32_t qb = q.poc [ 1 ];

	if ( !( ( pa == qa && pb == qb ) || ( pa == qb && pb == qa ) ) )
		return 1;

	int32_t d00 = 0;
	int32_t d11 = 0;
	int32_t d01 = 0;
	int32_t d10 = 0;

	for ( int32_t i = 0; i < 2; i++ ) {
		int32_t a = p.mv [ 0 ] [ i ] - q.mv [ 0 ] [ i ];
		int32_t b = p.mv [ 1 ] [ i ] - q.mv [ 1 ] [ i ];
		int32_t c = p.mv [ 0 ] [ i ] - q.mv [ 1 ] [ i ];
		int32_t d = p.mv [ 1 ] [ i ] - q.mv [ 0 ] [ i ];

		d00 |= a >= 4 || a <= -4;
		d11 |= b >= 4 || b <= -4;
		d01 |= c >= 4 || c <= -4;
		d10 |= d >= 4 || d <= -4;
	}

	if ( pa != pb ) {
		if ( pa == qa )
			return d00 || d11 ? 1 : 0;

		return d01 || d10 ? 1 : 0;
	}

	return ( d00 || d11 ) && ( d01 || d10 ) ? 1 : 0;
}

void media::hevc_strengths ( hevc_decoder& decoder ) {
	const hevc_sps& sps = *decoder.sps;
	const hevc_picture& picture = decoder.pool [ decoder.current ];

	for ( int32_t direction = 0; direction < 2; direction++ ) {
		base::list < uint8_t >& edges = decoder.edges [ direction ];

		for ( int32_t cy = 0; cy < decoder.cell_rows; cy++ ) {
			for ( int32_t cx = 0; cx < decoder.cell_cols; cx++ ) {
				uint8_t& slot = edges [ cy * decoder.cell_cols + cx ];

				if ( slot == 0 )
					continue;

				int32_t x = cx << 2;
				int32_t y = cy << 2;
				int32_t px = direction == 0 ? x - 1 : x;
				int32_t py = direction == 0 ? y : y - 1;

				if ( px < 0 || py < 0 || x >= sps.width || y >= sps.height ) {
					slot = 0;

					continue;
				}

				const hevc_cell& p = hevc_cell_at ( decoder, px, py );
				const hevc_cell& q = hevc_cell_at ( decoder, x, y );

				if ( ( p.flags & hevc_cell_intra ) || ( q.flags & hevc_cell_intra ) )
					slot = 2;
				else if ( slot == 2 && ( ( p.flags & hevc_cell_nonzero ) || ( q.flags & hevc_cell_nonzero ) ) )
					slot = 1;
				else
					slot = static_cast < uint8_t > ( hevc_motion_strength ( hevc_motion_at ( picture, px, py ), hevc_motion_at ( picture, x, y ) ) );
			}
		}
	}
}

const media::hevc_filter_slice& media::hevc_filter_of ( const hevc_decoder& decoder, int32_t x, int32_t y ) {
	const hevc_sps& sps = *decoder.sps;
	int32_t rs = ( y >> sps.log2_ctb ) * sps.ctb_cols + ( x >> sps.log2_ctb );

	return decoder.filters [ base::clamp ( decoder.ctb_slice [ rs ], 0, decoder.filters.count ( ) - 1 ) ];
}

void media::hevc_luma_edge ( hevc_decoder& decoder, bool vertical, int32_t x, int32_t y, int32_t strength ) {
	const hevc_sps& sps = *decoder.sps;
	hevc_picture& picture = decoder.pool [ decoder.current ];
	int32_t stride = picture.stride [ 0 ];
	uint16_t* base_sample = picture.planes [ 0 ].data ( ) + y * stride + x;
	int32_t step = vertical ? 1 : stride;
	int32_t line = vertical ? stride : 1;
	const hevc_cell& p_cell = hevc_cell_at ( decoder, vertical ? x - 1 : x, vertical ? y : y - 1 );
	const hevc_cell& q_cell = hevc_cell_at ( decoder, x, y );
	const hevc_filter_slice& filter = hevc_filter_of ( decoder, x, y );
	int32_t qp = ( p_cell.qp + q_cell.qp + 1 ) >> 1;
	int32_t scale = 1 << ( sps.depth - 8 );
	int32_t beta = hevc_beta_table [ base::clamp ( qp + filter.beta_offset, 0, 51 ) ] * scale;
	int32_t tc = hevc_tc_table [ base::clamp ( qp + 2 * ( strength - 1 ) + filter.tc_offset, 0, 53 ) ] * scale;
	int32_t high = ( 1 << sps.depth ) - 1;
	bool keep_p = ( p_cell.flags & hevc_cell_unfiltered ) != 0;
	bool keep_q = ( q_cell.flags & hevc_cell_unfiltered ) != 0;
	uint16_t* s0 = base_sample;
	uint16_t* s3 = base_sample + 3 * line;
	int32_t dp0 = s0 [ -3 * step ] - 2 * s0 [ -2 * step ] + s0 [ -step ];
	int32_t dp3 = s3 [ -3 * step ] - 2 * s3 [ -2 * step ] + s3 [ -step ];
	int32_t dq0 = s0 [ 2 * step ] - 2 * s0 [ step ] + s0 [ 0 ];
	int32_t dq3 = s3 [ 2 * step ] - 2 * s3 [ step ] + s3 [ 0 ];

	dp0 = dp0 < 0 ? -dp0 : dp0;
	dp3 = dp3 < 0 ? -dp3 : dp3;
	dq0 = dq0 < 0 ? -dq0 : dq0;
	dq3 = dq3 < 0 ? -dq3 : dq3;

	int32_t dpq0 = dp0 + dq0;
	int32_t dpq3 = dp3 + dq3;
	int32_t dp = dp0 + dp3;
	int32_t dq = dq0 + dq3;
	int32_t d = dpq0 + dpq3;

	if ( d >= beta )
		return;

	bool strong = true;

	for ( int32_t k = 0; k < 2; k++ ) {
		uint16_t* s = k == 0 ? s0 : s3;
		int32_t dpq = k == 0 ? dpq0 : dpq3;
		int32_t outer = s [ -4 * step ] - s [ -step ];
		int32_t inner = s [ 0 ] - s [ 3 * step ];
		int32_t across = s [ -step ] - s [ 0 ];

		outer = outer < 0 ? -outer : outer;
		inner = inner < 0 ? -inner : inner;
		across = across < 0 ? -across : across;

		if ( !( 2 * dpq < ( beta >> 2 ) && outer + inner < ( beta >> 3 ) && across < ( ( 5 * tc + 1 ) >> 1 ) ) )
			strong = false;
	}

	bool extra_p = dp < ( ( beta + ( beta >> 1 ) ) >> 3 );
	bool extra_q = dq < ( ( beta + ( beta >> 1 ) ) >> 3 );

	for ( int32_t k = 0; k < 4; k++ ) {
		uint16_t* s = base_sample + k * line;
		int32_t p0 = s [ -step ];
		int32_t p1 = s [ -2 * step ];
		int32_t p2 = s [ -3 * step ];
		int32_t p3 = s [ -4 * step ];
		int32_t q0 = s [ 0 ];
		int32_t q1 = s [ step ];
		int32_t q2 = s [ 2 * step ];
		int32_t q3 = s [ 3 * step ];

		if ( strong ) {
			if ( !keep_p ) {
				s [ -step ] = static_cast < uint16_t > ( base::clamp ( ( p2 + 2 * p1 + 2 * p0 + 2 * q0 + q1 + 4 ) >> 3, p0 - 2 * tc, p0 + 2 * tc ) );
				s [ -2 * step ] = static_cast < uint16_t > ( base::clamp ( ( p2 + p1 + p0 + q0 + 2 ) >> 2, p1 - 2 * tc, p1 + 2 * tc ) );
				s [ -3 * step ] = static_cast < uint16_t > ( base::clamp ( ( 2 * p3 + 3 * p2 + p1 + p0 + q0 + 4 ) >> 3, p2 - 2 * tc, p2 + 2 * tc ) );
			}

			if ( !keep_q ) {
				s [ 0 ] = static_cast < uint16_t > ( base::clamp ( ( p1 + 2 * p0 + 2 * q0 + 2 * q1 + q2 + 4 ) >> 3, q0 - 2 * tc, q0 + 2 * tc ) );
				s [ step ] = static_cast < uint16_t > ( base::clamp ( ( p0 + q0 + q1 + q2 + 2 ) >> 2, q1 - 2 * tc, q1 + 2 * tc ) );
				s [ 2 * step ] = static_cast < uint16_t > ( base::clamp ( ( p0 + q0 + q1 + 3 * q2 + 2 * q3 + 4 ) >> 3, q2 - 2 * tc, q2 + 2 * tc ) );
			}

			continue;
		}

		int32_t delta = ( 9 * ( q0 - p0 ) - 3 * ( q1 - p1 ) + 8 ) >> 4;

		if ( ( delta < 0 ? -delta : delta ) >= tc * 10 )
			continue;

		delta = base::clamp ( delta, -tc, tc );

		if ( !keep_p ) {
			s [ -step ] = static_cast < uint16_t > ( base::clamp ( p0 + delta, 0, high ) );

			if ( extra_p ) {
				int32_t side = base::clamp ( ( ( ( p2 + p0 + 1 ) >> 1 ) - p1 + delta ) >> 1, -( tc >> 1 ), tc >> 1 );

				s [ -2 * step ] = static_cast < uint16_t > ( base::clamp ( p1 + side, 0, high ) );
			}
		}

		if ( !keep_q ) {
			s [ 0 ] = static_cast < uint16_t > ( base::clamp ( q0 - delta, 0, high ) );

			if ( extra_q ) {
				int32_t side = base::clamp ( ( ( ( q2 + q0 + 1 ) >> 1 ) - q1 - delta ) >> 1, -( tc >> 1 ), tc >> 1 );

				s [ step ] = static_cast < uint16_t > ( base::clamp ( q1 + side, 0, high ) );
			}
		}
	}
}

void media::hevc_chroma_edge ( hevc_decoder& decoder, int32_t c, bool vertical, int32_t x, int32_t y, int32_t length, int32_t strength ) {
	const hevc_sps& sps = *decoder.sps;
	const hevc_pps& pps = *decoder.pps;
	hevc_picture& picture = decoder.pool [ decoder.current ];
	int32_t stride = picture.stride [ c ];
	int32_t cx = x >> sps.sub_x;
	int32_t cy = y >> sps.sub_y;
	uint16_t* base_sample = picture.planes [ c ].data ( ) + cy * stride + cx;
	int32_t step = vertical ? 1 : stride;
	int32_t line = vertical ? stride : 1;
	const hevc_cell& p_cell = hevc_cell_at ( decoder, vertical ? x - 1 : x, vertical ? y : y - 1 );
	const hevc_cell& q_cell = hevc_cell_at ( decoder, x, y );
	const hevc_filter_slice& filter = hevc_filter_of ( decoder, x, y );
	int32_t qpi = ( ( p_cell.qp + q_cell.qp + 1 ) >> 1 ) + ( c == 1 ? pps.cb_offset : pps.cr_offset );
	int32_t qpc = 0;

	if ( sps.chroma_array == 1 )
		qpc = qpi < 30 ? qpi : qpi > 43 ? qpi - 6 : hevc_chroma_qp [ qpi - 30 ];
	else
		qpc = base::least ( qpi, 51 );

	int32_t tc = hevc_tc_table [ base::clamp ( qpc + 2 * ( strength - 1 ) + filter.tc_offset, 0, 53 ) ] * ( 1 << ( sps.chroma_depth - 8 ) );
	int32_t high = ( 1 << sps.chroma_depth ) - 1;
	bool keep_p = ( p_cell.flags & hevc_cell_unfiltered ) != 0;
	bool keep_q = ( q_cell.flags & hevc_cell_unfiltered ) != 0;

	if ( tc == 0 )
		return;

	for ( int32_t k = 0; k < length; k++ ) {
		uint16_t* s = base_sample + k * line;
		int32_t p0 = s [ -step ];
		int32_t p1 = s [ -2 * step ];
		int32_t q0 = s [ 0 ];
		int32_t q1 = s [ step ];
		int32_t delta = base::clamp ( ( ( ( q0 - p0 ) * 4 ) + p1 - q1 + 4 ) >> 3, -tc, tc );

		if ( !keep_p )
			s [ -step ] = static_cast < uint16_t > ( base::clamp ( p0 + delta, 0, high ) );

		if ( !keep_q )
			s [ 0 ] = static_cast < uint16_t > ( base::clamp ( q0 - delta, 0, high ) );
	}
}

void media::hevc_deblock ( hevc_decoder& decoder ) {
	const hevc_sps& sps = *decoder.sps;

	hevc_strengths ( decoder );

	for ( int32_t direction = 0; direction < 2; direction++ ) {
		bool vertical = direction == 0;
		const base::list < uint8_t >& edges = decoder.edges [ direction ];

		for ( int32_t cy = 0; cy < decoder.cell_rows; cy++ ) {
			for ( int32_t cx = 0; cx < decoder.cell_cols; cx++ ) {
				int32_t strength = edges [ cy * decoder.cell_cols + cx ];
				int32_t x = cx << 2;
				int32_t y = cy << 2;

				if ( strength == 0 || ( vertical ? ( x & 7 ) : ( y & 7 ) ) != 0 )
					continue;

				hevc_luma_edge ( decoder, vertical, x, y, strength );
			}
		}

		if ( sps.chroma_array == 0 )
			continue;

		int32_t grid_x = 8 << sps.sub_x;
		int32_t grid_y = 8 << sps.sub_y;
		int32_t along = vertical ? 1 << sps.sub_y : 1 << sps.sub_x;
		int32_t segment = 4 << ( vertical ? sps.sub_y : sps.sub_x );

		for ( int32_t c = 1; c < 3; c++ ) {
			for ( int32_t y = 0; y < sps.height; y += vertical ? segment : grid_y ) {
				for ( int32_t x = 0; x < sps.width; x += vertical ? grid_x : segment ) {
					int32_t strength = edges [ ( y >> 2 ) * decoder.cell_cols + ( x >> 2 ) ];

					if ( strength != 2 )
						continue;

					hevc_chroma_edge ( decoder, c, vertical, x, y, segment / along, strength );
				}
			}
		}
	}
}