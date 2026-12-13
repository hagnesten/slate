#include "media/video/vp8/vp8.h"
#include "media/video/vp8_tables/vp8_tables.h"
#include "media/video/vp8_predict/vp8_predict.h"
#include "media/video/vp8_filter/vp8_filter.h"
#include "base/memory/memory.h"
#include "base/math/math.h"

void media::vp8_bools_start ( vp8_bools& into, const uint8_t* data, int64_t size ) {
	into.data = data;
	into.end = data + ( size > 0 ? size : 0 );
	into.value = 0;
	into.range = 255;
	into.count = 0;

	for ( int32_t i = 0; i < 2; i++ )
		into.value = ( into.value << 8 ) | ( into.data < into.end ? *into.data++ : 0u );
}

int32_t media::vp8_bool ( vp8_bools& from, int32_t prob ) {
	uint32_t split = 1u + ( ( static_cast < uint32_t > ( from.range - 1 ) * static_cast < uint32_t > ( prob ) ) >> 8 );
	uint32_t big = split << 8;
	int32_t bit = 0;

	if ( from.value >= big ) {
		bit = 1;
		from.range -= static_cast < int32_t > ( split );
		from.value -= big;
	} else {
		from.range = static_cast < int32_t > ( split );
	}

	while ( from.range < 128 ) {
		from.value <<= 1;
		from.range <<= 1;

		if ( ++from.count == 8 ) {
			from.count = 0;
			from.value |= from.data < from.end ? *from.data++ : 0u;
		}
	}

	return bit;
}

uint32_t media::vp8_literal ( vp8_bools& from, int32_t bits ) {
	uint32_t value = 0;

	for ( int32_t i = 0; i < bits; i++ )
		value = ( value << 1 ) | static_cast < uint32_t > ( vp8_bool ( from, 128 ) );

	return value;
}

int32_t media::vp8_delta ( vp8_bools& from, int32_t bits ) {
	if ( !vp8_bool ( from, 128 ) )
		return 0;

	int32_t value = static_cast < int32_t > ( vp8_literal ( from, bits ) );

	return vp8_bool ( from, 128 ) ? -value : value;
}

int32_t media::vp8_tree ( vp8_bools& from, const int8_t* tree, const uint8_t* probs ) {
	int32_t at = 0;

	do
		at = tree [ at + vp8_bool ( from, probs [ at >> 1 ] ) ];
	while ( at > 0 );

	return -at;
}

void media::vp8_picture_make ( vp8_picture& into, int32_t width, int32_t height ) {
	into.width = width;
	into.height = height;
	into.mb_w = ( width + 15 ) / 16;
	into.mb_h = ( height + 15 ) / 16;
	into.stride_y = into.mb_w * 16 + 1 + 20;
	into.stride_c = into.mb_w * 8 + 1 + 8;
	into.y.clear ( );
	into.u.clear ( );
	into.v.clear ( );
	into.y.resize ( into.stride_y * ( into.mb_h * 16 + 1 ) );
	into.u.resize ( into.stride_c * ( into.mb_h * 8 + 1 ) );
	into.v.resize ( into.stride_c * ( into.mb_h * 8 + 1 ) );

	base::fill ( into.y.data ( ), 127, static_cast < size_t > ( into.stride_y ) );
	base::fill ( into.u.data ( ), 127, static_cast < size_t > ( into.stride_c ) );
	base::fill ( into.v.data ( ), 127, static_cast < size_t > ( into.stride_c ) );

	for ( int32_t row = 1; row <= into.mb_h * 16; row++ )
		into.y [ row * into.stride_y ] = 129;

	for ( int32_t row = 1; row <= into.mb_h * 8; row++ ) {
		into.u [ row * into.stride_c ] = 129;
		into.v [ row * into.stride_c ] = 129;
	}
}

bool media::vp8_frame_header ( vp8_decoder& into, const uint8_t* data, int64_t size ) {
	if ( size < 10 )
		return false;

	uint32_t tag = static_cast < uint32_t > ( data [ 0 ] ) | static_cast < uint32_t > ( data [ 1 ] ) << 8 | static_cast < uint32_t > ( data [ 2 ] ) << 16;
	bool key = ( tag & 1u ) == 0;
	int64_t first_size = static_cast < int64_t > ( tag >> 5 );

	if ( !key || data [ 3 ] != 0x9D || data [ 4 ] != 0x01 || data [ 5 ] != 0x2A )
		return false;

	int32_t width = ( data [ 6 ] | data [ 7 ] << 8 ) & 0x3FFF;
	int32_t height = ( data [ 8 ] | data [ 9 ] << 8 ) & 0x3FFF;

	if ( width < 1 || height < 1 || 10 + first_size > size )
		return false;

	vp8_picture_make ( into.picture, width, height );

	vp8_bools& d = into.first;

	vp8_bools_start ( d, data + 10, first_size );
	vp8_literal ( d, 2 );
	into.segments = vp8_bool ( d, 128 ) != 0;

	if ( into.segments ) {
		into.segment_map = vp8_bool ( d, 128 ) != 0;

		if ( vp8_bool ( d, 128 ) ) {
			into.segment_absolute = vp8_bool ( d, 128 ) != 0;

			for ( int32_t i = 0; i < 4; i++ )
				into.segment_quant [ i ] = vp8_delta ( d, 7 );

			for ( int32_t i = 0; i < 4; i++ )
				into.segment_filter [ i ] = vp8_delta ( d, 6 );
		}

		if ( into.segment_map )
			for ( int32_t i = 0; i < 3; i++ )
				into.segment_probs [ i ] = static_cast < uint8_t > ( vp8_bool ( d, 128 ) ? vp8_literal ( d, 8 ) : 255u );
	}

	into.simple = vp8_bool ( d, 128 ) != 0;
	into.filter_level = static_cast < int32_t > ( vp8_literal ( d, 6 ) );
	into.sharpness = static_cast < int32_t > ( vp8_literal ( d, 3 ) );
	into.deltas = vp8_bool ( d, 128 ) != 0;

	if ( into.deltas && vp8_bool ( d, 128 ) ) {
		for ( int32_t i = 0; i < 4; i++ )
			into.ref_deltas [ i ] = vp8_delta ( d, 6 );

		for ( int32_t i = 0; i < 4; i++ )
			into.mode_deltas [ i ] = vp8_delta ( d, 6 );
	}

	return true;
}

void media::vp8_quant_setup ( vp8_decoder& into ) {
	for ( int32_t s = 0; s < 4; s++ ) {
		int32_t q = into.base_q;

		if ( into.segments )
			q = into.segment_absolute ? into.segment_quant [ s ] : q + into.segment_quant [ s ];

		vp8_quant& made = into.quants [ s ];

		made.y_dc = vp8_dc_quant [ base::clamp ( q + into.q_deltas [ 0 ], 0, 127 ) ];
		made.y_ac = vp8_ac_quant [ base::clamp ( q, 0, 127 ) ];
		made.y2_dc = vp8_dc_quant [ base::clamp ( q + into.q_deltas [ 1 ], 0, 127 ) ] * 2;
		made.y2_ac = base::most ( vp8_ac_quant [ base::clamp ( q + into.q_deltas [ 2 ], 0, 127 ) ] * 155 / 100, 8 );
		made.uv_dc = base::least ( static_cast < int32_t > ( vp8_dc_quant [ base::clamp ( q + into.q_deltas [ 3 ], 0, 127 ) ] ), 132 );
		made.uv_ac = vp8_ac_quant [ base::clamp ( q + into.q_deltas [ 4 ], 0, 127 ) ];
	}
}

void media::vp8_macro_header ( vp8_decoder& into, int32_t mx, vp8_block& info ) {
	vp8_bools& d = into.first;
	uint8_t* above = into.above_modes.data ( ) + mx * 4;

	info.segment = static_cast < uint8_t > ( into.segment_map ? vp8_tree ( d, vp8_segment_tree, into.segment_probs ) : 0 );
	info.skip = into.skip_enabled ? vp8_bool ( d, into.skip_prob ) != 0 : false;
	info.ymode = static_cast < uint8_t > ( vp8_tree ( d, vp8_ymode_tree, vp8_ymode_probs ) );

	if ( info.ymode == 4 ) {
		for ( int32_t b = 0; b < 16; b++ ) {
			int32_t a = above [ b & 3 ];
			int32_t l = into.left_modes [ b >> 2 ];
			int32_t mode = vp8_tree ( d, vp8_bmode_tree, vp8_bmode_probs [ a ] [ l ] );

			info.bmodes [ b ] = static_cast < uint8_t > ( mode );
			above [ b & 3 ] = static_cast < uint8_t > ( mode );
			into.left_modes [ b >> 2 ] = static_cast < uint8_t > ( mode );
		}
	} else {
		const uint8_t implied [ 4 ] = { 0, 2, 3, 1 };

		for ( int32_t i = 0; i < 4; i++ ) {
			above [ i ] = implied [ info.ymode ];
			into.left_modes [ i ] = implied [ info.ymode ];
		}

		for ( int32_t b = 0; b < 16; b++ )
			info.bmodes [ b ] = implied [ info.ymode ];
	}

	info.uvmode = static_cast < uint8_t > ( vp8_tree ( d, vp8_uvmode_tree, vp8_uvmode_probs ) );
}

int32_t media::vp8_coefficients ( vp8_bools& from, const vp8_decoder& with, int32_t type, int32_t context, int32_t first, int32_t dc, int32_t ac, int16_t* out ) {
	int32_t i = first;
	bool after_zero = false;

	while ( i < 16 ) {
		const uint8_t* p = with.probs [ type ] [ vp8_bands [ i ] ] [ context ];

		if ( !after_zero && !vp8_bool ( from, p [ 0 ] ) )
			break;

		if ( !vp8_bool ( from, p [ 1 ] ) ) {
			context = 0;
			after_zero = true;
			i++;

			continue;
		}

		int32_t value = 0;

		if ( !vp8_bool ( from, p [ 2 ] ) ) {
			value = 1;
		} else if ( !vp8_bool ( from, p [ 3 ] ) ) {
			value = !vp8_bool ( from, p [ 4 ] ) ? 2 : 3 + vp8_bool ( from, p [ 5 ] );
		} else if ( !vp8_bool ( from, p [ 6 ] ) ) {
			value = !vp8_bool ( from, p [ 7 ] ) ? 5 + vp8_bool ( from, 159 ) : 7 + 2 * vp8_bool ( from, 165 ) + vp8_bool ( from, 145 );
		} else {
			int32_t high = vp8_bool ( from, p [ 8 ] );
			int32_t low = vp8_bool ( from, p [ 9 + high ] );
			int32_t category = 2 * high + low;
			const uint8_t* extra = category == 0 ? vp8_cat3 : category == 1 ? vp8_cat4 : category == 2 ? vp8_cat5 : vp8_cat6;
			int32_t count = category == 0 ? 3 : category == 1 ? 4 : category == 2 ? 5 : 11;
			const int32_t bases [ 4 ] = { 11, 19, 35, 67 };
			int32_t bits = 0;

			for ( int32_t k = 0; k < count; k++ )
				bits = bits * 2 + vp8_bool ( from, extra [ k ] );

			value = bases [ category ] + bits;
		}

		context = value > 1 ? 2 : 1;

		if ( vp8_bool ( from, 128 ) )
			value = -value;

		out [ vp8_zigzag [ i ] ] = static_cast < int16_t > ( value * ( i > 0 ? ac : dc ) );
		after_zero = false;
		i++;
	}

	return i;
}

bool media::vp8_residual ( vp8_decoder& into, vp8_bools& part, int32_t mx, vp8_block& info, int16_t* coefficients ) {
	uint8_t* above = into.above_nz.data ( ) + mx * 9;
	uint8_t* left = into.left_nz;
	const vp8_quant& q = into.quants [ info.segment ];
	bool any = false;
	int32_t first = 0;
	int32_t y_type = 3;

	base::fill ( coefficients, 0, 25 * 16 * sizeof ( int16_t ) );

	if ( info.ymode != 4 ) {
		int16_t dcs [ 16 ] = { };
		int32_t end = vp8_coefficients ( part, into, 1, above [ 8 ] + left [ 8 ], 0, q.y2_dc, q.y2_ac, dcs );

		above [ 8 ] = left [ 8 ] = end > 0 ? 1 : 0;
		any = any || end > 0;

		int16_t spread [ 16 ];

		vp8_walsh ( dcs, spread );

		for ( int32_t b = 0; b < 16; b++ )
			coefficients [ b * 16 ] = spread [ b ];

		first = 1;
		y_type = 0;
	}

	for ( int32_t b = 0; b < 16; b++ ) {
		int32_t col = b & 3;
		int32_t row = b >> 2;
		int32_t end = vp8_coefficients ( part, into, y_type, above [ col ] + left [ row ], first, q.y_dc, q.y_ac, coefficients + b * 16 );

		above [ col ] = left [ row ] = end > first ? 1 : 0;
		any = any || end > first;
	}

	for ( int32_t plane = 0; plane < 2; plane++ ) {
		for ( int32_t b = 0; b < 4; b++ ) {
			int32_t col = 4 + plane * 2 + ( b & 1 );
			int32_t row = 4 + plane * 2 + ( b >> 1 );
			int32_t end = vp8_coefficients ( part, into, 2, above [ col ] + left [ row ], 0, q.uv_dc, q.uv_ac, coefficients + ( 16 + plane * 4 + b ) * 16 );

			above [ col ] = left [ row ] = end > 0 ? 1 : 0;
			any = any || end > 0;
		}
	}

	return any;
}

void media::vp8_reconstruct ( vp8_decoder& into, int32_t mx, int32_t my, const vp8_block& info, int16_t* coefficients ) {
	vp8_picture& picture = into.picture;
	int32_t sy = picture.stride_y;
	int32_t sc = picture.stride_c;
	uint8_t* y = picture.y.data ( ) + ( my * 16 + 1 ) * sy + mx * 16 + 1;
	uint8_t* u = picture.u.data ( ) + ( my * 8 + 1 ) * sc + mx * 8 + 1;
	uint8_t* v = picture.v.data ( ) + ( my * 8 + 1 ) * sc + mx * 8 + 1;

	if ( info.ymode == 4 ) {
		uint8_t right [ 4 ];

		for ( int32_t i = 0; i < 4; i++ )
			right [ i ] = mx + 1 < picture.mb_w ? y [ -sy + 16 + i ] : y [ -sy + 15 ];

		if ( my == 0 )
			for ( int32_t i = 0; i < 4; i++ )
				right [ i ] = 127;

		for ( int32_t b = 0; b < 16; b++ ) {
			int32_t col = b & 3;
			int32_t row = b >> 2;
			uint8_t* at = y + row * 4 * sy + col * 4;
			uint8_t above [ 8 ];
			uint8_t side [ 4 ];

			for ( int32_t i = 0; i < 4; i++ ) {
				above [ i ] = at [ -sy + i ];
				above [ 4 + i ] = col == 3 ? right [ i ] : at [ -sy + 4 + i ];
				side [ i ] = at [ i * sy - 1 ];
			}

			vp8_predict_sub ( at, sy, info.bmodes [ b ], above, side, at [ -sy - 1 ] );
			vp8_idct_add ( coefficients + b * 16, at, sy );
		}
	} else {
		vp8_predict_square ( y, sy, 16, info.ymode, my > 0, mx > 0 );

		for ( int32_t b = 0; b < 16; b++ )
			vp8_idct_add ( coefficients + b * 16, y + ( b >> 2 ) * 4 * sy + ( b & 3 ) * 4, sy );
	}

	vp8_predict_square ( u, sc, 8, info.uvmode, my > 0, mx > 0 );
	vp8_predict_square ( v, sc, 8, info.uvmode, my > 0, mx > 0 );

	for ( int32_t b = 0; b < 4; b++ ) {
		vp8_idct_add ( coefficients + ( 16 + b ) * 16, u + ( b >> 1 ) * 4 * sc + ( b & 1 ) * 4, sc );
		vp8_idct_add ( coefficients + ( 20 + b ) * 16, v + ( b >> 1 ) * 4 * sc + ( b & 1 ) * 4, sc );
	}
}

bool media::vp8_decode ( const uint8_t* data, int64_t size, vp8_picture& out ) {
	vp8_decoder* made = new ( base::allocate ( sizeof ( vp8_decoder ) ) ) vp8_decoder ( );
	vp8_decoder& into = *made;
	bool fine = vp8_frame_header ( into, data, size );

	if ( fine ) {
		vp8_bools& d = into.first;
		uint32_t tag = static_cast < uint32_t > ( data [ 0 ] ) | static_cast < uint32_t > ( data [ 1 ] ) << 8 | static_cast < uint32_t > ( data [ 2 ] ) << 16;
		int64_t first_size = static_cast < int64_t > ( tag >> 5 );

		into.part_count = 1 << vp8_literal ( d, 2 );
		into.base_q = static_cast < int32_t > ( vp8_literal ( d, 7 ) );

		for ( int32_t i = 0; i < 5; i++ )
			into.q_deltas [ i ] = vp8_delta ( d, 4 );

		vp8_literal ( d, 1 );
		base::copy ( into.probs, vp8_default_probs, sizeof ( into.probs ) );

		for ( int32_t i = 0; i < 4; i++ )
			for ( int32_t j = 0; j < 8; j++ )
				for ( int32_t k = 0; k < 3; k++ )
					for ( int32_t l = 0; l < 11; l++ )
						if ( vp8_bool ( d, vp8_update_probs [ i ] [ j ] [ k ] [ l ] ) )
							into.probs [ i ] [ j ] [ k ] [ l ] = static_cast < uint8_t > ( vp8_literal ( d, 8 ) );

		into.skip_enabled = vp8_bool ( d, 128 ) != 0;
		into.skip_prob = into.skip_enabled ? static_cast < int32_t > ( vp8_literal ( d, 8 ) ) : 0;
		vp8_quant_setup ( into );

		const uint8_t* parts = data + 10 + first_size;
		int64_t left = size - 10 - first_size - 3 * ( into.part_count - 1 );
		const uint8_t* body = parts + 3 * ( into.part_count - 1 );

		fine = left >= 0;

		for ( int32_t p = 0; p < into.part_count && fine; p++ ) {
			int64_t length = p + 1 < into.part_count ? static_cast < int64_t > ( parts [ p * 3 ] | parts [ p * 3 + 1 ] << 8 | parts [ p * 3 + 2 ] << 16 ) : left;

			if ( length > left ) {
				fine = false;

				break;
			}

			vp8_bools_start ( into.parts [ p ], body, length );
			body += length;
			left -= length;
		}
	}

	if ( fine ) {
		vp8_picture& picture = into.picture;
		int16_t* coefficients = static_cast < int16_t* > ( base::allocate ( 25 * 16 * sizeof ( int16_t ) ) );

		into.above_modes.resize ( picture.mb_w * 4 );
		into.above_nz.resize ( picture.mb_w * 9 );
		into.blocks.resize ( picture.mb_w * picture.mb_h );

		for ( int32_t my = 0; my < picture.mb_h; my++ ) {
			vp8_bools& part = into.parts [ my & ( into.part_count - 1 ) ];

			base::fill ( into.left_modes, 0, sizeof ( into.left_modes ) );
			base::fill ( into.left_nz, 0, sizeof ( into.left_nz ) );

			for ( int32_t mx = 0; mx < picture.mb_w; mx++ ) {
				vp8_block& info = into.blocks [ my * picture.mb_w + mx ];

				vp8_macro_header ( into, mx, info );

				bool any = false;

				if ( !info.skip ) {
					any = vp8_residual ( into, part, mx, info, coefficients );
				} else {
					uint8_t* above = into.above_nz.data ( ) + mx * 9;

					base::fill ( coefficients, 0, 25 * 16 * sizeof ( int16_t ) );

					for ( int32_t i = 0; i < 8; i++ )
						above [ i ] = into.left_nz [ i ] = 0;

					if ( info.ymode != 4 )
						above [ 8 ] = into.left_nz [ 8 ] = 0;
				}

				info.inner = info.ymode == 4 || any;
				vp8_reconstruct ( into, mx, my, info, coefficients );
			}

			int32_t last = ( my * 16 + 16 ) * picture.stride_y + picture.mb_w * 16;

			for ( int32_t i = 1; i <= 4; i++ )
				picture.y [ last + i ] = picture.y [ last ];
		}

		base::release ( coefficients );
		vp8_filter_frame ( into );
		out.width = picture.width;
		out.height = picture.height;
		out.mb_w = picture.mb_w;
		out.mb_h = picture.mb_h;
		out.stride_y = picture.stride_y;
		out.stride_c = picture.stride_c;
		out.y = static_cast < base::list < uint8_t >&& > ( picture.y );
		out.u = static_cast < base::list < uint8_t >&& > ( picture.u );
		out.v = static_cast < base::list < uint8_t >&& > ( picture.v );
	}

	made->~vp8_decoder ( );
	base::release ( made );

	return fine;
}

void media::vp8_to_rgba ( const vp8_picture& from, uint8_t* rgba ) {
	for ( int32_t y = 0; y < from.height; y++ ) {
		const uint8_t* luma = from.y.data ( ) + ( y + 1 ) * from.stride_y + 1;

		for ( int32_t x = 0; x < from.width; x++ ) {
			int32_t cx = x >> 1;
			int32_t cy = y >> 1;
			int32_t nx = base::clamp ( ( x & 1 ) ? cx + 1 : cx - 1, 0, ( from.width - 1 ) >> 1 );
			int32_t ny = base::clamp ( ( y & 1 ) ? cy + 1 : cy - 1, 0, ( from.height - 1 ) >> 1 );
			int32_t u = 0;
			int32_t v = 0;
			const uint8_t* planes [ 2 ] = { from.u.data ( ), from.v.data ( ) };
			int32_t* outs [ 2 ] = { &u, &v };

			for ( int32_t k = 0; k < 2; k++ ) {
				const uint8_t* c = planes [ k ];
				int32_t near = c [ ( cy + 1 ) * from.stride_c + cx + 1 ];
				int32_t across = c [ ( cy + 1 ) * from.stride_c + nx + 1 ];
				int32_t down = c [ ( ny + 1 ) * from.stride_c + cx + 1 ];
				int32_t diagonal = c [ ( ny + 1 ) * from.stride_c + nx + 1 ];

				*outs [ k ] = ( 9 * near + 3 * across + 3 * down + diagonal + 8 ) >> 4;
			}

			int32_t l = ( luma [ x ] * 19077 ) >> 8;
			int32_t r = l + ( ( v * 26149 ) >> 8 ) - 14234;
			int32_t g = l - ( ( u * 6419 ) >> 8 ) - ( ( v * 13320 ) >> 8 ) + 8708;
			int32_t b = l + ( ( u * 33050 ) >> 8 ) - 17685;
			uint8_t* pixel = rgba + ( y * from.width + x ) * 4;

			pixel [ 0 ] = static_cast < uint8_t > ( base::clamp ( r >> 6, 0, 255 ) );
			pixel [ 1 ] = static_cast < uint8_t > ( base::clamp ( g >> 6, 0, 255 ) );
			pixel [ 2 ] = static_cast < uint8_t > ( base::clamp ( b >> 6, 0, 255 ) );
			pixel [ 3 ] = 255;
		}
	}
}