#include "media/video/vp8_filter/vp8_filter.h"
#include "media/video/vp8_predict/vp8_predict.h"
#include "base/math/math.h"

int32_t media::vp8_sclip1 ( int32_t value ) {
	return value < -128 ? -128 : value > 127 ? 127 : value;
}

int32_t media::vp8_sclip2 ( int32_t value ) {
	return value < -16 ? -16 : value > 15 ? 15 : value;
}

void media::vp8_filter2 ( uint8_t* p, int32_t step ) {
	int32_t p1 = p [ -2 * step ];
	int32_t p0 = p [ -step ];
	int32_t q0 = p [ 0 ];
	int32_t q1 = p [ step ];
	int32_t a = 3 * ( q0 - p0 ) + vp8_sclip1 ( p1 - q1 );
	int32_t a1 = vp8_sclip2 ( ( a + 4 ) >> 3 );
	int32_t a2 = vp8_sclip2 ( ( a + 3 ) >> 3 );

	p [ -step ] = vp8_clip ( p0 + a2 );
	p [ 0 ] = vp8_clip ( q0 - a1 );
}

void media::vp8_filter4 ( uint8_t* p, int32_t step ) {
	int32_t p1 = p [ -2 * step ];
	int32_t p0 = p [ -step ];
	int32_t q0 = p [ 0 ];
	int32_t q1 = p [ step ];
	int32_t a = 3 * ( q0 - p0 );
	int32_t a1 = vp8_sclip2 ( ( a + 4 ) >> 3 );
	int32_t a2 = vp8_sclip2 ( ( a + 3 ) >> 3 );
	int32_t a3 = ( a1 + 1 ) >> 1;

	p [ -2 * step ] = vp8_clip ( p1 + a3 );
	p [ -step ] = vp8_clip ( p0 + a2 );
	p [ 0 ] = vp8_clip ( q0 - a1 );
	p [ step ] = vp8_clip ( q1 - a3 );
}

void media::vp8_filter6 ( uint8_t* p, int32_t step ) {
	int32_t p2 = p [ -3 * step ];
	int32_t p1 = p [ -2 * step ];
	int32_t p0 = p [ -step ];
	int32_t q0 = p [ 0 ];
	int32_t q1 = p [ step ];
	int32_t q2 = p [ 2 * step ];
	int32_t a = vp8_sclip1 ( 3 * ( q0 - p0 ) + vp8_sclip1 ( p1 - q1 ) );
	int32_t a1 = ( 27 * a + 63 ) >> 7;
	int32_t a2 = ( 18 * a + 63 ) >> 7;
	int32_t a3 = ( 9 * a + 63 ) >> 7;

	p [ -3 * step ] = vp8_clip ( p2 + a3 );
	p [ -2 * step ] = vp8_clip ( p1 + a2 );
	p [ -step ] = vp8_clip ( p0 + a1 );
	p [ 0 ] = vp8_clip ( q0 - a1 );
	p [ step ] = vp8_clip ( q1 - a2 );
	p [ 2 * step ] = vp8_clip ( q2 - a3 );
}

bool media::vp8_hev ( const uint8_t* p, int32_t step, int32_t threshold ) {
	int32_t p1 = p [ -2 * step ];
	int32_t p0 = p [ -step ];
	int32_t q0 = p [ 0 ];
	int32_t q1 = p [ step ];

	return ( p1 > p0 ? p1 - p0 : p0 - p1 ) > threshold || ( q1 > q0 ? q1 - q0 : q0 - q1 ) > threshold;
}

bool media::vp8_needs ( const uint8_t* p, int32_t step, int32_t threshold ) {
	int32_t p1 = p [ -2 * step ];
	int32_t p0 = p [ -step ];
	int32_t q0 = p [ 0 ];
	int32_t q1 = p [ step ];

	return 4 * ( p0 > q0 ? p0 - q0 : q0 - p0 ) + ( p1 > q1 ? p1 - q1 : q1 - p1 ) <= threshold;
}

bool media::vp8_needs2 ( const uint8_t* p, int32_t step, int32_t threshold, int32_t inner ) {
	int32_t values [ 8 ];

	for ( int32_t i = 0; i < 8; i++ )
		values [ i ] = p [ ( i - 4 ) * step ];

	if ( !vp8_needs ( p, step, threshold ) )
		return false;

	for ( int32_t i = 0; i < 3; i++ ) {
		int32_t left = values [ i ] - values [ i + 1 ];
		int32_t right = values [ 7 - i ] - values [ 6 - i ];

		if ( ( left < 0 ? -left : left ) > inner || ( right < 0 ? -right : right ) > inner )
			return false;
	}

	return true;
}

void media::vp8_simple_edge ( uint8_t* p, int32_t step, int32_t along, int32_t count, int32_t threshold ) {
	int32_t doubled = 2 * threshold + 1;

	for ( int32_t i = 0; i < count; i++ )
		if ( vp8_needs ( p + i * along, step, doubled ) )
			vp8_filter2 ( p + i * along, step );
}

void media::vp8_edge ( uint8_t* p, int32_t step, int32_t along, int32_t count, const vp8_strength& strength, bool macro ) {
	int32_t doubled = 2 * ( macro ? strength.limit + 4 : strength.limit ) + 1;

	for ( int32_t i = 0; i < count; i++ ) {
		uint8_t* at = p + i * along;

		if ( !vp8_needs2 ( at, step, doubled, strength.inner ) )
			continue;

		if ( vp8_hev ( at, step, strength.hev ) )
			vp8_filter2 ( at, step );
		else if ( macro )
			vp8_filter6 ( at, step );
		else
			vp8_filter4 ( at, step );
	}
}

media::vp8_strength media::vp8_strength_of ( const vp8_decoder& from, const vp8_block& block ) {
	vp8_strength made;
	int32_t level = from.filter_level;

	if ( from.segments ) {
		level = from.segment_absolute ? from.segment_filter [ block.segment ] : level + from.segment_filter [ block.segment ];
		level = base::clamp ( level, 0, 63 );
	}

	if ( from.deltas ) {
		level += from.ref_deltas [ block.ref ];

		if ( block.ref == 0 ) {
			if ( block.ymode == vp8_b_pred )
				level += from.mode_deltas [ 0 ];
		} else if ( block.ymode == vp8_zero ) {
			level += from.mode_deltas [ 1 ];
		} else if ( block.ymode == vp8_split ) {
			level += from.mode_deltas [ 3 ];
		} else {
			level += from.mode_deltas [ 2 ];
		}
	}

	level = base::clamp ( level, 0, 63 );

	if ( level == 0 )
		return made;

	int32_t inner = level;

	if ( from.sharpness > 0 ) {
		inner >>= from.sharpness > 4 ? 2 : 1;
		inner = base::least ( inner, 9 - from.sharpness );
	}

	made.inner = base::most ( inner, 1 );
	made.limit = 2 * level + made.inner;
	if ( from.key )
		made.hev = level >= 40 ? 2 : level >= 15 ? 1 : 0;
	else
		made.hev = level >= 40 ? 3 : level >= 20 ? 2 : level >= 15 ? 1 : 0;

	return made;
}

void media::vp8_filter_frame ( vp8_decoder& into ) {
	vp8_picture& picture = into.picture;

	if ( into.filter_level == 0 )
		return;

	for ( int32_t my = 0; my < picture.mb_h; my++ ) {
		for ( int32_t mx = 0; mx < picture.mb_w; mx++ ) {
			const vp8_block& block = into.blocks [ my * picture.mb_w + mx ];
			vp8_strength strength = vp8_strength_of ( into, block );

			if ( strength.limit == 0 )
				continue;

			uint8_t* y = picture.y.data ( ) + ( my * 16 + 1 ) * picture.stride_y + mx * 16 + 1;
			uint8_t* u = picture.u.data ( ) + ( my * 8 + 1 ) * picture.stride_c + mx * 8 + 1;
			uint8_t* v = picture.v.data ( ) + ( my * 8 + 1 ) * picture.stride_c + mx * 8 + 1;
			int32_t sy = picture.stride_y;
			int32_t sc = picture.stride_c;

			if ( into.simple ) {
				if ( mx > 0 )
					vp8_simple_edge ( y, 1, sy, 16, strength.limit + 4 );

				if ( block.inner )
					for ( int32_t k = 4; k < 16; k += 4 )
						vp8_simple_edge ( y + k, 1, sy, 16, strength.limit );

				if ( my > 0 )
					vp8_simple_edge ( y, sy, 1, 16, strength.limit + 4 );

				if ( block.inner )
					for ( int32_t k = 4; k < 16; k += 4 )
						vp8_simple_edge ( y + k * sy, sy, 1, 16, strength.limit );

				continue;
			}

			if ( mx > 0 ) {
				vp8_edge ( y, 1, sy, 16, strength, true );
				vp8_edge ( u, 1, sc, 8, strength, true );
				vp8_edge ( v, 1, sc, 8, strength, true );
			}

			if ( block.inner ) {
				for ( int32_t k = 4; k < 16; k += 4 )
					vp8_edge ( y + k, 1, sy, 16, strength, false );

				vp8_edge ( u + 4, 1, sc, 8, strength, false );
				vp8_edge ( v + 4, 1, sc, 8, strength, false );
			}

			if ( my > 0 ) {
				vp8_edge ( y, sy, 1, 16, strength, true );
				vp8_edge ( u, sc, 1, 8, strength, true );
				vp8_edge ( v, sc, 1, 8, strength, true );
			}

			if ( block.inner ) {
				for ( int32_t k = 4; k < 16; k += 4 )
					vp8_edge ( y + k * sy, sy, 1, 16, strength, false );

				vp8_edge ( u + 4 * sc, sc, 1, 8, strength, false );
				vp8_edge ( v + 4 * sc, sc, 1, 8, strength, false );
			}
		}
	}
}