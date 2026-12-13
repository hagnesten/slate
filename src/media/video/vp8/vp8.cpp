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
	if ( size < 3 || ( !( data [ 0 ] & 1 ) && size < 10 ) )
		return false;

	uint32_t tag = static_cast < uint32_t > ( data [ 0 ] ) | static_cast < uint32_t > ( data [ 1 ] ) << 8 | static_cast < uint32_t > ( data [ 2 ] ) << 16;
	bool key = ( tag & 1u ) == 0;
	int64_t first_size = static_cast < int64_t > ( tag >> 5 );
	int64_t head = key ? 10 : 3;
	int32_t width = into.last.width;
	int32_t height = into.last.height;

	into.key = key;
	into.version = static_cast < int32_t > ( ( tag >> 1 ) & 7u );
	into.show = ( ( tag >> 4 ) & 1u ) != 0;

	if ( key ) {
		if ( data [ 3 ] != 0x9D || data [ 4 ] != 0x01 || data [ 5 ] != 0x2A )
			return false;

		width = ( data [ 6 ] | data [ 7 ] << 8 ) & 0x3FFF;
		height = ( data [ 8 ] | data [ 9 ] << 8 ) & 0x3FFF;
		into.started = true;

		for ( int32_t i = 0; i < 4; i++ ) {
			into.segment_quant [ i ] = 0;
			into.segment_filter [ i ] = 0;
			into.ref_deltas [ i ] = 0;
			into.mode_deltas [ i ] = 0;
		}

		into.segment_absolute = false;
	} else if ( !into.started ) {
		return false;
	}

	if ( width < 1 || height < 1 || head + first_size > size )
		return false;

	vp8_picture_make ( into.picture, width, height );

	vp8_bools& d = into.first;

	vp8_bools_start ( d, data + head, first_size );

	if ( key )
		vp8_literal ( d, 2 );

	into.segments = vp8_bool ( d, 128 ) != 0;
	into.segment_map = false;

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
		for ( int32_t i = 0; i < 8; i++ ) {
			int32_t& kept = i < 4 ? into.ref_deltas [ i ] : into.mode_deltas [ i - 4 ];

			if ( vp8_bool ( d, 128 ) ) {
				int32_t value = static_cast < int32_t > ( vp8_literal ( d, 6 ) );

				kept = vp8_bool ( d, 128 ) ? -value : value;
			}
		}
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

	info.ref = 0;
	info.mv = vp8_mv { };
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

int32_t media::vp8_mv_part ( vp8_bools& from, const uint8_t* probs ) {
	int32_t value = 0;

	if ( vp8_bool ( from, probs [ 0 ] ) ) {
		for ( int32_t i = 0; i < 3; i++ )
			value += vp8_bool ( from, probs [ 9 + i ] ) << i;

		for ( int32_t i = 9; i > 3; i-- )
			value += vp8_bool ( from, probs [ 9 + i ] ) << i;

		if ( !( value & 0xFFF0 ) || vp8_bool ( from, probs [ 12 ] ) )
			value += 8;
	} else {
		value = vp8_tree ( from, vp8_small_mv_tree, probs + 2 );
	}

	if ( value && vp8_bool ( from, probs [ 1 ] ) )
		value = -value;

	return value * 2;
}

media::vp8_mv media::vp8_mv_read ( vp8_bools& from, const vp8_decoder& with ) {
	vp8_mv made;

	made.y = vp8_mv_part ( from, with.mv_probs [ 0 ] );
	made.x = vp8_mv_part ( from, with.mv_probs [ 1 ] );

	return made;
}

media::vp8_mv media::vp8_mv_clamp ( vp8_mv raw, int32_t mx, int32_t my, const vp8_picture& picture ) {
	vp8_mv made;

	made.x = base::clamp ( raw.x, -( ( mx + 1 ) << 7 ), ( picture.mb_w - mx ) << 7 );
	made.y = base::clamp ( raw.y, -( ( my + 1 ) << 7 ), ( picture.mb_h - my ) << 7 );

	return made;
}

const media::vp8_block& media::vp8_neighbor ( const vp8_decoder& with, int32_t mx, int32_t my ) {
	if ( mx < 0 || my < 0 )
		return with.outside;

	return with.blocks [ my * with.picture.mb_w + mx ];
}

void media::vp8_near_mvs ( const vp8_decoder& with, int32_t mx, int32_t my, const vp8_block& info, vp8_mv* near, int32_t* counts ) {
	const vp8_block* sides [ 3 ] = { &vp8_neighbor ( with, mx, my - 1 ), &vp8_neighbor ( with, mx - 1, my ), &vp8_neighbor ( with, mx - 1, my - 1 ) };
	const int32_t weights [ 3 ] = { 2, 2, 1 };
	int32_t at = 0;

	for ( int32_t i = 0; i < 4; i++ ) {
		near [ i ] = vp8_mv { };
		counts [ i ] = 0;
	}

	for ( int32_t s = 0; s < 3; s++ ) {
		const vp8_block& side = *sides [ s ];

		if ( !side.ref )
			continue;

		if ( !side.mv.x && !side.mv.y ) {
			counts [ 0 ] += weights [ s ];

			continue;
		}

		vp8_mv biased = side.mv;

		if ( with.sign_bias [ side.ref ] != with.sign_bias [ info.ref ] ) {
			biased.x = -biased.x;
			biased.y = -biased.y;
		}

		if ( s == 0 || biased.x != near [ at ].x || biased.y != near [ at ].y )
			near [ ++at ] = biased;

		counts [ at ] += weights [ s ];
	}

	if ( counts [ 3 ] && near [ at ].x == near [ 1 ].x && near [ at ].y == near [ 1 ].y )
		counts [ 1 ] += 1;

	counts [ 3 ] = ( ( sides [ 0 ]->ymode == vp8_split ) + ( sides [ 1 ]->ymode == vp8_split ) ) * 2 + ( sides [ 2 ]->ymode == vp8_split );

	if ( counts [ 2 ] > counts [ 1 ] ) {
		int32_t held = counts [ 1 ];
		vp8_mv kept = near [ 1 ];

		counts [ 1 ] = counts [ 2 ];
		counts [ 2 ] = held;
		near [ 1 ] = near [ 2 ];
		near [ 2 ] = kept;
	}

	if ( counts [ 1 ] >= counts [ 0 ] )
		near [ 0 ] = near [ 1 ];
}

media::vp8_mv media::vp8_edge_mv ( const vp8_block& neighbor, int32_t sub ) {
	return neighbor.ymode == vp8_split ? neighbor.mvs [ sub ] : neighbor.mv;
}

void media::vp8_split_read ( vp8_decoder& into, int32_t mx, int32_t my, vp8_block& info, vp8_mv best ) {
	vp8_bools& d = into.first;
	const uint8_t* part = vp8_partitions [ vp8_tree ( d, vp8_split_tree, vp8_split_probs ) ];
	const vp8_block& above = vp8_neighbor ( into, mx, my - 1 );
	const vp8_block& left = vp8_neighbor ( into, mx - 1, my );
	int32_t mask = 0;

	for ( int32_t j = 0; mask < 65535 && j < 16; j++ ) {
		int32_t k = 0;

		while ( k < 16 && part [ k ] != j )
			k++;

		if ( k == 16 )
			break;

		vp8_mv from_left = ( k & 3 ) ? info.mvs [ k - 1 ] : vp8_edge_mv ( left, k + 3 );
		vp8_mv from_above = k >= 4 ? info.mvs [ k - 4 ] : vp8_edge_mv ( above, k + 12 );
		bool left_zero = !from_left.x && !from_left.y;
		bool above_zero = !from_above.x && !from_above.y;
		bool same = from_left.x == from_above.x && from_left.y == from_above.y;
		int32_t context = same && left_zero ? 4 : same ? 3 : above_zero ? 2 : left_zero ? 1 : 0;
		int32_t kind = vp8_tree ( d, vp8_sub_mv_tree, vp8_sub_mv_probs [ context ] );
		vp8_mv chosen;

		if ( kind == 0 ) {
			chosen = from_left;
		} else if ( kind == 1 ) {
			chosen = from_above;
		} else if ( kind == 3 ) {
			chosen = vp8_mv_read ( d, into );
			chosen.x += best.x;
			chosen.y += best.y;
		}

		for ( int32_t b = k; b < 16; b++ ) {
			if ( part [ b ] == j ) {
				info.mvs [ b ] = chosen;
				mask |= 1 << b;
			}
		}
	}
}

void media::vp8_inter_header ( vp8_decoder& into, int32_t mx, int32_t my, vp8_block& info ) {
	vp8_bools& d = into.first;

	info.mv = vp8_mv { };

	for ( int32_t b = 0; b < 16; b++ )
		info.mvs [ b ] = vp8_mv { };

	if ( !vp8_bool ( d, into.prob_intra ) ) {
		info.ref = 0;
		info.ymode = static_cast < uint8_t > ( vp8_tree ( d, vp8_inter_ymode_tree, into.ymode_probs ) );

		const uint8_t implied [ 4 ] = { 0, 2, 3, 1 };

		for ( int32_t b = 0; b < 16; b++ )
			info.bmodes [ b ] = info.ymode == vp8_b_pred ? static_cast < uint8_t > ( vp8_tree ( d, vp8_bmode_tree, vp8_inter_bmode_probs ) ) : implied [ info.ymode ];

		info.uvmode = static_cast < uint8_t > ( vp8_tree ( d, vp8_uvmode_tree, into.uvmode_probs ) );

		return;
	}

	info.ref = static_cast < uint8_t > ( vp8_bool ( d, into.prob_last ) ? 2 + vp8_bool ( d, into.prob_golden ) : 1 );

	vp8_mv near [ 4 ];
	int32_t counts [ 4 ];
	uint8_t probs [ 4 ];

	vp8_near_mvs ( into, mx, my, info, near, counts );

	for ( int32_t i = 0; i < 4; i++ )
		probs [ i ] = vp8_mode_contexts [ counts [ i ] ] [ i ];

	info.ymode = static_cast < uint8_t > ( vp8_tree ( d, vp8_mv_ref_tree, probs ) );
	info.uvmode = info.ymode;

	if ( info.ymode == vp8_nearest ) {
		info.mv = vp8_mv_clamp ( near [ 1 ], mx, my, into.picture );
	} else if ( info.ymode == vp8_near ) {
		info.mv = vp8_mv_clamp ( near [ 2 ], mx, my, into.picture );
	} else if ( info.ymode == vp8_new ) {
		vp8_mv best = vp8_mv_clamp ( near [ 0 ], mx, my, into.picture );

		info.mv = vp8_mv_read ( d, into );
		info.mv.x += best.x;
		info.mv.y += best.y;
	} else if ( info.ymode == vp8_split ) {
		vp8_split_read ( into, mx, my, info, vp8_mv_clamp ( near [ 0 ], mx, my, into.picture ) );
		info.mv = info.mvs [ 15 ];

		return;
	}

	for ( int32_t b = 0; b < 16; b++ )
		info.mvs [ b ] = info.mv;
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

	if ( info.ymode != vp8_b_pred && info.ymode != vp8_split ) {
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

void media::vp8_predict_block ( const vp8_picture& reference, int32_t plane, int32_t x, int32_t y, int32_t size, vp8_mv mv, const int32_t ( *filters ) [ 6 ], uint8_t* out, int32_t stride ) {
	const uint8_t* source = plane == 0 ? reference.y.data ( ) : plane == 1 ? reference.u.data ( ) : reference.v.data ( );
	int32_t pitch = plane == 0 ? reference.stride_y : reference.stride_c;
	int32_t wide = plane == 0 ? reference.mb_w * 16 : reference.mb_w * 8;
	int32_t tall = plane == 0 ? reference.mb_h * 16 : reference.mb_h * 8;
	int32_t fx = mv.x & 7;
	int32_t fy = mv.y & 7;
	int32_t left = x + ( mv.x >> 3 ) - 2;
	int32_t top = y + ( mv.y >> 3 ) - 2;
	uint8_t window [ 21 * 21 ];
	uint8_t across [ 21 * 16 ];

	for ( int32_t r = 0; r < size + 5; r++ ) {
		int32_t py = base::clamp ( top + r, 0, tall - 1 );
		const uint8_t* line = source + ( py + 1 ) * pitch + 1;

		for ( int32_t c = 0; c < size + 5; c++ )
			window [ r * 21 + c ] = line [ base::clamp ( left + c, 0, wide - 1 ) ];
	}

	if ( !fx && !fy ) {
		for ( int32_t r = 0; r < size; r++ )
			for ( int32_t c = 0; c < size; c++ )
				out [ r * stride + c ] = window [ ( r + 2 ) * 21 + c + 2 ];

		return;
	}

	for ( int32_t r = 0; r < size + 5; r++ ) {
		for ( int32_t c = 0; c < size; c++ ) {
			int32_t sum = 64;

			for ( int32_t k = 0; k < 6; k++ )
				sum += window [ r * 21 + c + k ] * filters [ fx ] [ k ];

			across [ r * 16 + c ] = static_cast < uint8_t > ( base::clamp ( sum >> 7, 0, 255 ) );
		}
	}

	for ( int32_t r = 0; r < size; r++ ) {
		for ( int32_t c = 0; c < size; c++ ) {
			int32_t sum = 64;

			for ( int32_t k = 0; k < 6; k++ )
				sum += across [ ( r + k ) * 16 + c ] * filters [ fy ] [ k ];

			out [ r * stride + c ] = static_cast < uint8_t > ( base::clamp ( sum >> 7, 0, 255 ) );
		}
	}
}

void media::vp8_predict_inter ( vp8_decoder& into, int32_t mx, int32_t my, const vp8_block& info ) {
	vp8_picture& picture = into.picture;
	const vp8_picture& reference = info.ref == vp8_last_frame ? into.last : info.ref == vp8_golden_frame ? into.golden : into.altref;
	const int32_t ( *filters ) [ 6 ] = into.version == 0 ? vp8_sixtap : vp8_bilinear;
	int32_t sy = picture.stride_y;
	int32_t sc = picture.stride_c;
	uint8_t* y = picture.y.data ( ) + ( my * 16 + 1 ) * sy + mx * 16 + 1;
	uint8_t* u = picture.u.data ( ) + ( my * 8 + 1 ) * sc + mx * 8 + 1;
	uint8_t* v = picture.v.data ( ) + ( my * 8 + 1 ) * sc + mx * 8 + 1;
	int32_t whole = into.version == 3 ? ~7 : ~0;

	if ( info.ymode != vp8_split ) {
		vp8_mv chroma = info.mv;

		vp8_predict_block ( reference, 0, mx * 16, my * 16, 16, info.mv, filters, y, sy );
		chroma.x = ( ( chroma.x + 1 + ( chroma.x < 0 ? -2 : 0 ) ) / 2 ) & whole;
		chroma.y = ( ( chroma.y + 1 + ( chroma.y < 0 ? -2 : 0 ) ) / 2 ) & whole;
		vp8_predict_block ( reference, 1, mx * 8, my * 8, 8, chroma, filters, u, sc );
		vp8_predict_block ( reference, 2, mx * 8, my * 8, 8, chroma, filters, v, sc );

		return;
	}

	for ( int32_t b = 0; b < 16; b++ )
		vp8_predict_block ( reference, 0, mx * 16 + ( b & 3 ) * 4, my * 16 + ( b >> 2 ) * 4, 4, info.mvs [ b ], filters, y + ( b >> 2 ) * 4 * sy + ( b & 3 ) * 4, sy );

	const int32_t corners [ 4 ] = { 0, 2, 8, 10 };

	for ( int32_t c = 0; c < 4; c++ ) {
		int32_t b = corners [ c ];
		int32_t sum_x = info.mvs [ b ].x + info.mvs [ b + 1 ].x + info.mvs [ b + 4 ].x + info.mvs [ b + 5 ].x;
		int32_t sum_y = info.mvs [ b ].y + info.mvs [ b + 1 ].y + info.mvs [ b + 4 ].y + info.mvs [ b + 5 ].y;
		vp8_mv chroma;

		chroma.x = ( ( sum_x + ( sum_x < 0 ? -4 : 4 ) ) / 8 ) & whole;
		chroma.y = ( ( sum_y + ( sum_y < 0 ? -4 : 4 ) ) / 8 ) & whole;

		int32_t cx = mx * 8 + ( c & 1 ) * 4;
		int32_t cy = my * 8 + ( c >> 1 ) * 4;
		int32_t offset = ( c >> 1 ) * 4 * sc + ( c & 1 ) * 4;

		vp8_predict_block ( reference, 1, cx, cy, 4, chroma, filters, u + offset, sc );
		vp8_predict_block ( reference, 2, cx, cy, 4, chroma, filters, v + offset, sc );
	}
}

void media::vp8_reconstruct ( vp8_decoder& into, int32_t mx, int32_t my, const vp8_block& info, int16_t* coefficients ) {
	vp8_picture& picture = into.picture;
	int32_t sy = picture.stride_y;
	int32_t sc = picture.stride_c;
	uint8_t* y = picture.y.data ( ) + ( my * 16 + 1 ) * sy + mx * 16 + 1;
	uint8_t* u = picture.u.data ( ) + ( my * 8 + 1 ) * sc + mx * 8 + 1;
	uint8_t* v = picture.v.data ( ) + ( my * 8 + 1 ) * sc + mx * 8 + 1;

	if ( info.ref ) {
		vp8_predict_inter ( into, mx, my, info );

		for ( int32_t b = 0; b < 16; b++ )
			vp8_idct_add ( coefficients + b * 16, y + ( b >> 2 ) * 4 * sy + ( b & 3 ) * 4, sy );

		for ( int32_t b = 0; b < 4; b++ ) {
			vp8_idct_add ( coefficients + ( 16 + b ) * 16, u + ( b >> 1 ) * 4 * sc + ( b & 1 ) * 4, sc );
			vp8_idct_add ( coefficients + ( 20 + b ) * 16, v + ( b >> 1 ) * 4 * sc + ( b & 1 ) * 4, sc );
		}

		return;
	}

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

bool media::vp8_frame ( vp8_decoder& into, const uint8_t* data, int64_t size ) {
	bool fine = vp8_frame_header ( into, data, size );

	if ( fine ) {
		vp8_bools& d = into.first;
		uint32_t tag = static_cast < uint32_t > ( data [ 0 ] ) | static_cast < uint32_t > ( data [ 1 ] ) << 8 | static_cast < uint32_t > ( data [ 2 ] ) << 16;
		int64_t first_size = static_cast < int64_t > ( tag >> 5 );
		int64_t head = into.key ? 10 : 3;

		into.part_count = 1 << vp8_literal ( d, 2 );
		into.base_q = static_cast < int32_t > ( vp8_literal ( d, 7 ) );

		for ( int32_t i = 0; i < 5; i++ )
			into.q_deltas [ i ] = vp8_delta ( d, 4 );

		if ( into.key ) {
			into.refresh_golden = true;
			into.refresh_alt = true;
			into.copy_golden = 0;
			into.copy_alt = 0;
			into.sign_bias [ vp8_golden_frame ] = false;
			into.sign_bias [ vp8_altref_frame ] = false;
		} else {
			into.refresh_golden = vp8_bool ( d, 128 ) != 0;
			into.refresh_alt = vp8_bool ( d, 128 ) != 0;
			into.copy_golden = into.refresh_golden ? 0 : static_cast < int32_t > ( vp8_literal ( d, 2 ) );
			into.copy_alt = into.refresh_alt ? 0 : static_cast < int32_t > ( vp8_literal ( d, 2 ) );
			into.sign_bias [ vp8_golden_frame ] = vp8_bool ( d, 128 ) != 0;
			into.sign_bias [ vp8_altref_frame ] = vp8_bool ( d, 128 ) != 0;
		}

		into.refresh_probs = vp8_bool ( d, 128 ) != 0;
		into.refresh_last = into.key ? true : vp8_bool ( d, 128 ) != 0;

		if ( into.key ) {
			base::copy ( into.probs, vp8_default_probs, sizeof ( into.probs ) );
			base::copy ( into.mv_probs, vp8_mv_default_probs, sizeof ( into.mv_probs ) );
			base::copy ( into.ymode_probs, vp8_inter_ymode_probs, sizeof ( into.ymode_probs ) );
			base::copy ( into.uvmode_probs, vp8_inter_uvmode_probs, sizeof ( into.uvmode_probs ) );
		}

		if ( !into.refresh_probs ) {
			base::copy ( into.saved_probs, into.probs, sizeof ( into.probs ) );
			base::copy ( into.saved_mv, into.mv_probs, sizeof ( into.mv_probs ) );
			base::copy ( into.saved_ymode, into.ymode_probs, sizeof ( into.ymode_probs ) );
			base::copy ( into.saved_uvmode, into.uvmode_probs, sizeof ( into.uvmode_probs ) );
		}

		for ( int32_t i = 0; i < 4; i++ )
			for ( int32_t j = 0; j < 8; j++ )
				for ( int32_t k = 0; k < 3; k++ )
					for ( int32_t l = 0; l < 11; l++ )
						if ( vp8_bool ( d, vp8_update_probs [ i ] [ j ] [ k ] [ l ] ) )
							into.probs [ i ] [ j ] [ k ] [ l ] = static_cast < uint8_t > ( vp8_literal ( d, 8 ) );

		into.skip_enabled = vp8_bool ( d, 128 ) != 0;
		into.skip_prob = into.skip_enabled ? static_cast < int32_t > ( vp8_literal ( d, 8 ) ) : 0;

		if ( !into.key ) {
			into.prob_intra = static_cast < int32_t > ( vp8_literal ( d, 8 ) );
			into.prob_last = static_cast < int32_t > ( vp8_literal ( d, 8 ) );
			into.prob_golden = static_cast < int32_t > ( vp8_literal ( d, 8 ) );

			if ( vp8_bool ( d, 128 ) )
				for ( int32_t i = 0; i < 4; i++ )
					into.ymode_probs [ i ] = static_cast < uint8_t > ( vp8_literal ( d, 8 ) );

			if ( vp8_bool ( d, 128 ) )
				for ( int32_t i = 0; i < 3; i++ )
					into.uvmode_probs [ i ] = static_cast < uint8_t > ( vp8_literal ( d, 8 ) );

			for ( int32_t i = 0; i < 2; i++ ) {
				for ( int32_t j = 0; j < 19; j++ ) {
					if ( vp8_bool ( d, vp8_mv_update_probs [ i ] [ j ] ) ) {
						uint32_t value = vp8_literal ( d, 7 );

						into.mv_probs [ i ] [ j ] = static_cast < uint8_t > ( value ? value << 1 : 1u );
					}
				}
			}
		}

		vp8_quant_setup ( into );

		const uint8_t* parts = data + head + first_size;
		int64_t left = size - head - first_size - 3 * ( into.part_count - 1 );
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

		for ( int32_t i = 0; i < into.above_modes.count ( ); i++ )
			into.above_modes [ i ] = 0;

		for ( int32_t i = 0; i < into.above_nz.count ( ); i++ )
			into.above_nz [ i ] = 0;

		if ( into.key || into.blocks.count ( ) != picture.mb_w * picture.mb_h ) {
			into.blocks.clear ( );
			into.blocks.resize ( picture.mb_w * picture.mb_h );
		}

		for ( int32_t my = 0; my < picture.mb_h; my++ ) {
			vp8_bools& part = into.parts [ my & ( into.part_count - 1 ) ];

			base::fill ( into.left_modes, 0, sizeof ( into.left_modes ) );
			base::fill ( into.left_nz, 0, sizeof ( into.left_nz ) );

			for ( int32_t mx = 0; mx < picture.mb_w; mx++ ) {
				vp8_block& info = into.blocks [ my * picture.mb_w + mx ];

				if ( into.segment_map )
					info.segment = static_cast < uint8_t > ( vp8_tree ( into.first, vp8_segment_tree, into.segment_probs ) );
				else if ( into.key )
					info.segment = 0;

				info.skip = into.skip_enabled ? vp8_bool ( into.first, into.skip_prob ) != 0 : false;

				if ( into.key )
					vp8_macro_header ( into, mx, info );
				else
					vp8_inter_header ( into, mx, my, info );

				bool any = false;

				if ( !info.skip ) {
					any = vp8_residual ( into, part, mx, info, coefficients );
				} else {
					uint8_t* above = into.above_nz.data ( ) + mx * 9;

					base::fill ( coefficients, 0, 25 * 16 * sizeof ( int16_t ) );

					for ( int32_t i = 0; i < 8; i++ )
						above [ i ] = into.left_nz [ i ] = 0;

					if ( info.ymode != vp8_b_pred && info.ymode != vp8_split )
						above [ 8 ] = into.left_nz [ 8 ] = 0;
				}

				info.inner = info.ymode == vp8_b_pred || info.ymode == vp8_split || any;
				vp8_reconstruct ( into, mx, my, info, coefficients );
			}

			int32_t last = ( my * 16 + 16 ) * picture.stride_y + picture.mb_w * 16;

			for ( int32_t i = 1; i <= 4; i++ )
				picture.y [ last + i ] = picture.y [ last ];
		}

		base::release ( coefficients );
		vp8_filter_frame ( into );

		if ( !into.refresh_probs ) {
			base::copy ( into.probs, into.saved_probs, sizeof ( into.probs ) );
			base::copy ( into.mv_probs, into.saved_mv, sizeof ( into.mv_probs ) );
			base::copy ( into.ymode_probs, into.saved_ymode, sizeof ( into.ymode_probs ) );
			base::copy ( into.uvmode_probs, into.saved_uvmode, sizeof ( into.uvmode_probs ) );
		}

		if ( into.keep_references )
			vp8_references ( into );
	}

	return fine;
}

void media::vp8_references ( vp8_decoder& into ) {
	if ( into.copy_alt == 1 )
		into.altref = into.last;
	else if ( into.copy_alt == 2 )
		into.altref = into.golden;

	if ( into.copy_golden == 1 )
		into.golden = into.last;
	else if ( into.copy_golden == 2 )
		into.golden = into.altref;

	if ( into.refresh_golden )
		into.golden = into.picture;

	if ( into.refresh_alt )
		into.altref = into.picture;

	if ( into.refresh_last )
		into.last = into.picture;
}

bool media::vp8_decode ( const uint8_t* data, int64_t size, vp8_picture& out ) {
	vp8_decoder* made = new ( base::allocate ( sizeof ( vp8_decoder ) ) ) vp8_decoder ( );

	made->keep_references = false;

	bool fine = ( data && size >= 1 && !( data [ 0 ] & 1 ) ) && vp8_frame ( *made, data, size );

	if ( fine )
		out = static_cast < vp8_picture&& > ( made->picture );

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