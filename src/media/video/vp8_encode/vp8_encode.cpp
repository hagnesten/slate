#include "media/video/vp8_encode/vp8_encode.h"
#include "media/video/vp8_tables/vp8_tables.h"
#include "media/video/vp8_predict/vp8_predict.h"
#include "base/memory/memory.h"
#include "base/math/math.h"

void media::vp8_write_bool ( vp8_bool_writer& into, int32_t bit, int32_t prob ) {
	uint32_t split = 1u + ( ( ( into.range - 1u ) * static_cast < uint32_t > ( prob ) ) >> 8 );
	int32_t shift = 0;

	if ( bit ) {
		into.low += split;
		into.range -= split;
	} else {
		into.range = split;
	}

	while ( ( into.range << shift ) < 128u )
		shift++;

	into.range <<= shift;
	into.count += shift;

	if ( into.count >= 0 ) {
		int32_t offset = shift - into.count;

		if ( ( into.low << ( offset - 1 ) ) & 0x80000000u ) {
			int32_t at = into.out.count ( ) - 1;

			while ( at >= 0 && into.out [ at ] == 0xFF ) {
				into.out [ at ] = 0;
				at--;
			}

			if ( at >= 0 )
				into.out [ at ]++;
		}

		into.out.push ( static_cast < uint8_t > ( ( into.low >> ( 24 - offset ) ) & 0xFFu ) );
		into.low <<= offset;
		shift = into.count;
		into.low &= 0xFFFFFFu;
		into.count -= 8;
	}

	into.low <<= shift;
}

void media::vp8_write_literal ( vp8_bool_writer& into, uint32_t value, int32_t bits ) {
	for ( int32_t i = bits - 1; i >= 0; i-- )
		vp8_write_bool ( into, static_cast < int32_t > ( ( value >> i ) & 1u ), 128 );
}

bool media::vp8_tree_path ( const int8_t* tree, int32_t at, int32_t value, int32_t* bits, int32_t* nodes, int32_t& depth ) {
	for ( int32_t b = 0; b < 2; b++ ) {
		int32_t next = tree [ at + b ];

		bits [ depth ] = b;
		nodes [ depth ] = at;

		if ( next <= 0 ) {
			if ( -next == value ) {
				depth++;

				return true;
			}

			continue;
		}

		depth++;

		if ( vp8_tree_path ( tree, next, value, bits, nodes, depth ) )
			return true;

		depth--;
	}

	return false;
}

void media::vp8_write_tree ( vp8_bool_writer& into, const int8_t* tree, const uint8_t* probs, int32_t value ) {
	int32_t bits [ 16 ];
	int32_t nodes [ 16 ];
	int32_t depth = 0;

	if ( !vp8_tree_path ( tree, 0, value, bits, nodes, depth ) )
		return;

	for ( int32_t i = 0; i < depth; i++ )
		vp8_write_bool ( into, bits [ i ], probs [ nodes [ i ] >> 1 ] );
}

void media::vp8_write_flush ( vp8_bool_writer& into ) {
	for ( int32_t i = 0; i < 32; i++ )
		vp8_write_bool ( into, 0, 128 );
}

void media::vp8_fdct ( const int16_t* in, int16_t* out ) {
	int32_t temp [ 16 ];

	for ( int32_t i = 0; i < 4; i++ ) {
		const int16_t* ip = in + i * 4;
		int32_t a1 = ( ip [ 0 ] + ip [ 3 ] ) * 8;
		int32_t b1 = ( ip [ 1 ] + ip [ 2 ] ) * 8;
		int32_t c1 = ( ip [ 1 ] - ip [ 2 ] ) * 8;
		int32_t d1 = ( ip [ 0 ] - ip [ 3 ] ) * 8;

		temp [ i * 4 ] = a1 + b1;
		temp [ i * 4 + 2 ] = a1 - b1;
		temp [ i * 4 + 1 ] = ( c1 * 2217 + d1 * 5352 + 14500 ) >> 12;
		temp [ i * 4 + 3 ] = ( d1 * 2217 - c1 * 5352 + 7500 ) >> 12;
	}

	for ( int32_t i = 0; i < 4; i++ ) {
		int32_t a1 = temp [ i ] + temp [ 12 + i ];
		int32_t b1 = temp [ 4 + i ] + temp [ 8 + i ];
		int32_t c1 = temp [ 4 + i ] - temp [ 8 + i ];
		int32_t d1 = temp [ i ] - temp [ 12 + i ];

		out [ i ] = static_cast < int16_t > ( ( a1 + b1 + 7 ) >> 4 );
		out [ 8 + i ] = static_cast < int16_t > ( ( a1 - b1 + 7 ) >> 4 );
		out [ 4 + i ] = static_cast < int16_t > ( ( ( c1 * 2217 + d1 * 5352 + 12000 ) >> 16 ) + ( d1 != 0 ? 1 : 0 ) );
		out [ 12 + i ] = static_cast < int16_t > ( ( d1 * 2217 - c1 * 5352 + 51000 ) >> 16 );
	}
}

void media::vp8_fwalsh ( const int16_t* in, int16_t* out ) {
	int32_t temp [ 16 ];

	for ( int32_t i = 0; i < 4; i++ ) {
		const int16_t* ip = in + i * 4;
		int32_t a1 = ( ip [ 0 ] + ip [ 2 ] ) * 4;
		int32_t d1 = ( ip [ 1 ] + ip [ 3 ] ) * 4;
		int32_t c1 = ( ip [ 1 ] - ip [ 3 ] ) * 4;
		int32_t b1 = ( ip [ 0 ] - ip [ 2 ] ) * 4;

		temp [ i * 4 ] = a1 + d1 + ( a1 != 0 ? 1 : 0 );
		temp [ i * 4 + 1 ] = b1 + c1;
		temp [ i * 4 + 2 ] = b1 - c1;
		temp [ i * 4 + 3 ] = a1 - d1;
	}

	for ( int32_t i = 0; i < 4; i++ ) {
		int32_t a1 = temp [ i ] + temp [ 8 + i ];
		int32_t d1 = temp [ 4 + i ] + temp [ 12 + i ];
		int32_t c1 = temp [ 4 + i ] - temp [ 12 + i ];
		int32_t b1 = temp [ i ] - temp [ 8 + i ];
		int32_t a2 = a1 + d1;
		int32_t b2 = b1 + c1;
		int32_t c2 = b1 - c1;
		int32_t d2 = a1 - d1;

		a2 += a2 < 0 ? 1 : 0;
		b2 += b2 < 0 ? 1 : 0;
		c2 += c2 < 0 ? 1 : 0;
		d2 += d2 < 0 ? 1 : 0;
		out [ i ] = static_cast < int16_t > ( ( a2 + 3 ) >> 3 );
		out [ 4 + i ] = static_cast < int16_t > ( ( b2 + 3 ) >> 3 );
		out [ 8 + i ] = static_cast < int16_t > ( ( c2 + 3 ) >> 3 );
		out [ 12 + i ] = static_cast < int16_t > ( ( d2 + 3 ) >> 3 );
	}
}

int32_t media::vp8_quantize ( int32_t value, int32_t step ) {
	int32_t size = base::absolute ( value );
	int32_t level = base::least ( ( size + step / 2 ) / base::most ( step, 1 ), 2048 );

	return value < 0 ? -level : level;
}

bool media::vp8_write_tokens ( vp8_bool_writer& into, int32_t type, int32_t context, int32_t first, const int16_t* levels ) {
	const int32_t bases [ 4 ] = { 11, 19, 35, 67 };
	const int32_t counts [ 4 ] = { 3, 4, 5, 11 };
	const uint8_t* const extras [ 4 ] = { vp8_cat3, vp8_cat4, vp8_cat5, vp8_cat6 };
	int32_t end = first;
	bool after_zero = false;

	for ( int32_t i = first; i < 16; i++ )
		if ( levels [ i ] != 0 )
			end = i + 1;

	for ( int32_t i = first; i < 16; i++ ) {
		const uint8_t* p = vp8_default_probs [ type ] [ vp8_bands [ i ] ] [ context ];

		if ( i >= end ) {
			vp8_write_bool ( into, 0, p [ 0 ] );

			break;
		}

		if ( !after_zero )
			vp8_write_bool ( into, 1, p [ 0 ] );

		int32_t value = base::absolute ( static_cast < int32_t > ( levels [ i ] ) );

		if ( value == 0 ) {
			vp8_write_bool ( into, 0, p [ 1 ] );
			context = 0;
			after_zero = true;

			continue;
		}

		vp8_write_bool ( into, 1, p [ 1 ] );

		if ( value == 1 ) {
			vp8_write_bool ( into, 0, p [ 2 ] );
		} else {
			vp8_write_bool ( into, 1, p [ 2 ] );

			if ( value <= 4 ) {
				vp8_write_bool ( into, 0, p [ 3 ] );

				if ( value == 2 ) {
					vp8_write_bool ( into, 0, p [ 4 ] );
				} else {
					vp8_write_bool ( into, 1, p [ 4 ] );
					vp8_write_bool ( into, value == 4 ? 1 : 0, p [ 5 ] );
				}
			} else if ( value <= 10 ) {
				vp8_write_bool ( into, 1, p [ 3 ] );
				vp8_write_bool ( into, 0, p [ 6 ] );

				if ( value <= 6 ) {
					vp8_write_bool ( into, 0, p [ 7 ] );
					vp8_write_bool ( into, value == 6 ? 1 : 0, 159 );
				} else {
					int32_t extra = value - 7;

					vp8_write_bool ( into, 1, p [ 7 ] );
					vp8_write_bool ( into, ( extra >> 1 ) & 1, 165 );
					vp8_write_bool ( into, extra & 1, 145 );
				}
			} else {
				int32_t category = value <= 18 ? 0 : value <= 34 ? 1 : value <= 66 ? 2 : 3;
				int32_t high = category >> 1;
				int32_t low = category & 1;
				int32_t bits = value - bases [ category ];

				vp8_write_bool ( into, 1, p [ 3 ] );
				vp8_write_bool ( into, 1, p [ 6 ] );
				vp8_write_bool ( into, high, p [ 8 ] );
				vp8_write_bool ( into, low, p [ 9 + high ] );

				for ( int32_t k = 0; k < counts [ category ]; k++ )
					vp8_write_bool ( into, ( bits >> ( counts [ category ] - 1 - k ) ) & 1, extras [ category ] [ k ] );
			}
		}

		context = value > 1 ? 2 : 1;
		vp8_write_bool ( into, levels [ i ] < 0 ? 1 : 0, 128 );
		after_zero = false;
	}

	return end > first;
}

void media::vp8_source_fill ( const picture& from, vp8_source& out ) {
	int32_t wide = out.mb_w * 16;
	int32_t tall = out.mb_h * 16;
	int32_t half = out.mb_w * 8;

	out.y.resize ( wide * tall );
	out.u.resize ( half * out.mb_h * 8 );
	out.v.resize ( half * out.mb_h * 8 );

	for ( int32_t y = 0; y < tall; y++ ) {
		const uint8_t* row = from.rgba.data ( ) + static_cast < int64_t > ( base::least ( y, from.height - 1 ) ) * from.width * 4;

		for ( int32_t x = 0; x < wide; x++ ) {
			const uint8_t* pixel = row + base::least ( x, from.width - 1 ) * 4;

			out.y [ y * wide + x ] = static_cast < uint8_t > ( ( ( 66 * pixel [ 0 ] + 129 * pixel [ 1 ] + 25 * pixel [ 2 ] + 128 ) >> 8 ) + 16 );
		}
	}

	for ( int32_t y = 0; y < out.mb_h * 8; y++ ) {
		for ( int32_t x = 0; x < half; x++ ) {
			int32_t sum [ 3 ] = { };

			for ( int32_t k = 0; k < 4; k++ ) {
				int32_t px = base::least ( x * 2 + ( k & 1 ), from.width - 1 );
				int32_t py = base::least ( y * 2 + ( k >> 1 ), from.height - 1 );
				const uint8_t* pixel = from.rgba.data ( ) + ( static_cast < int64_t > ( py ) * from.width + px ) * 4;

				for ( int32_t c = 0; c < 3; c++ )
					sum [ c ] += pixel [ c ];
			}

			int32_t r = ( sum [ 0 ] + 2 ) >> 2;
			int32_t g = ( sum [ 1 ] + 2 ) >> 2;
			int32_t b = ( sum [ 2 ] + 2 ) >> 2;

			out.u [ y * half + x ] = static_cast < uint8_t > ( base::clamp ( ( ( -38 * r - 74 * g + 112 * b + 128 ) >> 8 ) + 128, 0, 255 ) );
			out.v [ y * half + x ] = static_cast < uint8_t > ( base::clamp ( ( ( 112 * r - 94 * g - 18 * b + 128 ) >> 8 ) + 128, 0, 255 ) );
		}
	}
}

int32_t media::vp8_square_cost ( const uint8_t* at, int32_t stride, const uint8_t* source, int32_t pitch, int32_t size ) {
	int32_t cost = 0;

	for ( int32_t r = 0; r < size; r++ )
		for ( int32_t c = 0; c < size; c++ )
			cost += base::absolute ( static_cast < int32_t > ( at [ r * stride + c ] ) - static_cast < int32_t > ( source [ r * pitch + c ] ) );

	return cost;
}

int32_t media::vp8_quality_index ( int32_t quality ) {
	return base::clamp ( ( ( 100 - base::clamp ( quality, 1, 100 ) ) * 127 + 50 ) / 100, 0, 127 );
}

bool media::vp8_encode ( const picture& from, int32_t quality, base::list < uint8_t >& out ) {
	if ( from.width < 1 || from.height < 1 || from.width > vp8_side_limit || from.height > vp8_side_limit || from.rgba.count ( ) < from.width * from.height * 4 )
		return false;

	vp8_decoder* coder = new vp8_decoder ( );
	vp8_source source;
	vp8_bool_writer head;
	vp8_bool_writer body;
	int16_t* coefficients = static_cast < int16_t* > ( base::allocate ( 25 * 16 * sizeof ( int16_t ) ) );
	int32_t q_index = vp8_quality_index ( quality );
	int32_t filter = base::clamp ( q_index / 3, 0, 63 );

	vp8_picture_make ( coder->picture, from.width, from.height );
	coder->base_q = q_index;
	vp8_quant_setup ( *coder );
	source.mb_w = coder->picture.mb_w;
	source.mb_h = coder->picture.mb_h;
	vp8_source_fill ( from, source );
	coder->above_nz.resize ( source.mb_w * 9 );

	for ( int32_t i = 0; i < coder->above_nz.count ( ); i++ )
		coder->above_nz [ i ] = 0;

	const vp8_quant& q = coder->quants [ 0 ];
	vp8_picture& picture = coder->picture;
	int32_t sy = picture.stride_y;
	int32_t sc = picture.stride_c;
	int32_t pitch = source.mb_w * 16;
	int32_t half = source.mb_w * 8;

	vp8_write_literal ( head, 0, 2 );
	vp8_write_bool ( head, 0, 128 );
	vp8_write_bool ( head, 0, 128 );
	vp8_write_literal ( head, static_cast < uint32_t > ( filter ), 6 );
	vp8_write_literal ( head, 0, 3 );
	vp8_write_bool ( head, 0, 128 );
	vp8_write_literal ( head, 0, 2 );
	vp8_write_literal ( head, static_cast < uint32_t > ( q_index ), 7 );

	for ( int32_t i = 0; i < 5; i++ )
		vp8_write_bool ( head, 0, 128 );

	vp8_write_bool ( head, 0, 128 );

	for ( int32_t i = 0; i < 4; i++ )
		for ( int32_t j = 0; j < 8; j++ )
			for ( int32_t k = 0; k < 3; k++ )
				for ( int32_t l = 0; l < 11; l++ )
					vp8_write_bool ( head, 0, vp8_update_probs [ i ] [ j ] [ k ] [ l ] );

	vp8_write_bool ( head, 0, 128 );

	for ( int32_t my = 0; my < source.mb_h; my++ ) {
		uint8_t* left = coder->left_nz;

		base::fill ( left, 0, sizeof ( coder->left_nz ) );

		for ( int32_t mx = 0; mx < source.mb_w; mx++ ) {
			uint8_t* above = coder->above_nz.data ( ) + mx * 9;
			uint8_t* y = picture.y.data ( ) + ( my * 16 + 1 ) * sy + mx * 16 + 1;
			uint8_t* u = picture.u.data ( ) + ( my * 8 + 1 ) * sc + mx * 8 + 1;
			uint8_t* v = picture.v.data ( ) + ( my * 8 + 1 ) * sc + mx * 8 + 1;
			const uint8_t* want_y = source.y.data ( ) + ( my * 16 ) * pitch + mx * 16;
			const uint8_t* want_u = source.u.data ( ) + ( my * 8 ) * half + mx * 8;
			const uint8_t* want_v = source.v.data ( ) + ( my * 8 ) * half + mx * 8;
			int32_t ymode = 0;
			int32_t uvmode = 0;
			int32_t best = -1;

			for ( int32_t mode = 0; mode < 4; mode++ ) {
				vp8_predict_square ( y, sy, 16, mode, my > 0, mx > 0 );

				int32_t cost = vp8_square_cost ( y, sy, want_y, pitch, 16 );

				if ( best < 0 || cost < best ) {
					best = cost;
					ymode = mode;
				}
			}

			best = -1;

			for ( int32_t mode = 0; mode < 4; mode++ ) {
				vp8_predict_square ( u, sc, 8, mode, my > 0, mx > 0 );
				vp8_predict_square ( v, sc, 8, mode, my > 0, mx > 0 );

				int32_t cost = vp8_square_cost ( u, sc, want_u, half, 8 ) + vp8_square_cost ( v, sc, want_v, half, 8 );

				if ( best < 0 || cost < best ) {
					best = cost;
					uvmode = mode;
				}
			}

			vp8_predict_square ( y, sy, 16, ymode, my > 0, mx > 0 );
			vp8_predict_square ( u, sc, 8, uvmode, my > 0, mx > 0 );
			vp8_predict_square ( v, sc, 8, uvmode, my > 0, mx > 0 );
			vp8_write_tree ( head, vp8_ymode_tree, vp8_ymode_probs, ymode );
			vp8_write_tree ( head, vp8_uvmode_tree, vp8_uvmode_probs, uvmode );
			base::fill ( coefficients, 0, 25 * 16 * sizeof ( int16_t ) );

			int16_t transformed [ 16 ] [ 16 ];
			int16_t diff [ 16 ];
			int16_t dcs [ 16 ];
			int16_t second [ 16 ];
			int16_t levels [ 16 ];
			int16_t dequantized [ 16 ] = { };
			int16_t spread [ 16 ];

			for ( int32_t b = 0; b < 16; b++ ) {
				const uint8_t* at = y + ( b >> 2 ) * 4 * sy + ( b & 3 ) * 4;
				const uint8_t* want = want_y + ( b >> 2 ) * 4 * pitch + ( b & 3 ) * 4;

				for ( int32_t r = 0; r < 4; r++ )
					for ( int32_t c = 0; c < 4; c++ )
						diff [ r * 4 + c ] = static_cast < int16_t > ( want [ r * pitch + c ] - at [ r * sy + c ] );

				vp8_fdct ( diff, transformed [ b ] );
				dcs [ b ] = transformed [ b ] [ 0 ];
			}

			vp8_fwalsh ( dcs, second );

			for ( int32_t i = 0; i < 16; i++ ) {
				int32_t step = i == 0 ? q.y2_dc : q.y2_ac;

				levels [ i ] = static_cast < int16_t > ( vp8_quantize ( second [ vp8_zigzag [ i ] ], step ) );
				dequantized [ vp8_zigzag [ i ] ] = static_cast < int16_t > ( levels [ i ] * step );
			}

			bool coded = vp8_write_tokens ( body, 1, above [ 8 ] + left [ 8 ], 0, levels );

			above [ 8 ] = left [ 8 ] = coded ? 1 : 0;
			vp8_walsh ( dequantized, spread );

			for ( int32_t b = 0; b < 16; b++ )
				coefficients [ b * 16 ] = spread [ b ];

			for ( int32_t b = 0; b < 16; b++ ) {
				int32_t col = b & 3;
				int32_t row = b >> 2;

				levels [ 0 ] = 0;

				for ( int32_t i = 1; i < 16; i++ ) {
					levels [ i ] = static_cast < int16_t > ( vp8_quantize ( transformed [ b ] [ vp8_zigzag [ i ] ], q.y_ac ) );
					coefficients [ b * 16 + vp8_zigzag [ i ] ] = static_cast < int16_t > ( levels [ i ] * q.y_ac );
				}

				coded = vp8_write_tokens ( body, 0, above [ col ] + left [ row ], 1, levels );
				above [ col ] = left [ row ] = coded ? 1 : 0;
			}

			for ( int32_t b = 0; b < 16; b++ )
				vp8_idct_add ( coefficients + b * 16, y + ( b >> 2 ) * 4 * sy + ( b & 3 ) * 4, sy );

			for ( int32_t plane = 0; plane < 2; plane++ ) {
				uint8_t* target = plane == 0 ? u : v;
				const uint8_t* want_plane = plane == 0 ? want_u : want_v;

				for ( int32_t b = 0; b < 4; b++ ) {
					uint8_t* at = target + ( b >> 1 ) * 4 * sc + ( b & 1 ) * 4;
					const uint8_t* want = want_plane + ( b >> 1 ) * 4 * half + ( b & 1 ) * 4;
					int16_t* slot = coefficients + ( 16 + plane * 4 + b ) * 16;
					int32_t col = 4 + plane * 2 + ( b & 1 );
					int32_t row = 4 + plane * 2 + ( b >> 1 );

					for ( int32_t r = 0; r < 4; r++ )
						for ( int32_t c = 0; c < 4; c++ )
							diff [ r * 4 + c ] = static_cast < int16_t > ( want [ r * half + c ] - at [ r * sc + c ] );

					vp8_fdct ( diff, transformed [ 0 ] );

					for ( int32_t i = 0; i < 16; i++ ) {
						int32_t step = i == 0 ? q.uv_dc : q.uv_ac;

						levels [ i ] = static_cast < int16_t > ( vp8_quantize ( transformed [ 0 ] [ vp8_zigzag [ i ] ], step ) );
						slot [ vp8_zigzag [ i ] ] = static_cast < int16_t > ( levels [ i ] * step );
					}

					coded = vp8_write_tokens ( body, 2, above [ col ] + left [ row ], 0, levels );
					above [ col ] = left [ row ] = coded ? 1 : 0;
					vp8_idct_add ( slot, at, sc );
				}
			}
		}

		int32_t last = ( my * 16 + 16 ) * sy + source.mb_w * 16;

		for ( int32_t i = 1; i <= 4; i++ )
			picture.y [ last + i ] = picture.y [ last ];
	}

	vp8_write_flush ( head );
	vp8_write_flush ( body );
	base::release ( coefficients );
	delete coder;

	uint32_t first_size = static_cast < uint32_t > ( head.out.count ( ) );
	uint32_t tag = ( first_size << 5 ) | ( 1u << 4 );

	out.clear ( );
	out.push ( static_cast < uint8_t > ( tag & 0xFFu ) );
	out.push ( static_cast < uint8_t > ( ( tag >> 8 ) & 0xFFu ) );
	out.push ( static_cast < uint8_t > ( ( tag >> 16 ) & 0xFFu ) );
	out.push ( 0x9D );
	out.push ( 0x01 );
	out.push ( 0x2A );
	out.push ( static_cast < uint8_t > ( from.width & 0xFF ) );
	out.push ( static_cast < uint8_t > ( ( from.width >> 8 ) & 0x3F ) );
	out.push ( static_cast < uint8_t > ( from.height & 0xFF ) );
	out.push ( static_cast < uint8_t > ( ( from.height >> 8 ) & 0x3F ) );

	for ( uint8_t each : head.out )
		out.push ( each );

	for ( uint8_t each : body.out )
		out.push ( each );

	return first_size < ( 1u << 19 );
}