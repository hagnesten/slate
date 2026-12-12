#include "media/video/h264_read/h264_read.h"
#include "media/video/h264_tables/h264_tables.h"
#include "base/math/math.h"

uint32_t media::h264_take ( h264_source& from, int32_t count ) {
	uint32_t value = 0;

	for ( int32_t i = 0; i < count; i++ ) {
		if ( from.at >= from.size ) {
			from.broken = true;

			return 0;
		}

		value = value << 1 | ( from.data [ from.at >> 3 ] >> ( 7 - ( from.at & 7 ) ) & 1 );
		from.at++;
	}

	return value;
}

uint32_t media::h264_peek ( const h264_source& from, int32_t count ) {
	uint32_t value = 0;

	for ( int32_t i = 0; i < count; i++ ) {
		int64_t at = from.at + i;

		value = value << 1 | ( at < from.size ? from.data [ at >> 3 ] >> ( 7 - ( at & 7 ) ) & 1 : 0 );
	}

	return value;
}

uint32_t media::h264_take_count ( h264_source& from ) {
	int32_t zeros = 0;

	while ( zeros < 32 && !from.broken && h264_take ( from, 1 ) == 0 )
		zeros++;

	if ( zeros >= 32 )
		from.broken = true;

	if ( zeros == 0 || from.broken )
		return 0;

	return ( 1u << zeros ) - 1 + h264_take ( from, zeros );
}

int32_t media::h264_take_signed ( h264_source& from ) {
	uint32_t value = h264_take_count ( from );

	return value & 1 ? static_cast < int32_t > ( ( value + 1 ) / 2 ) : -static_cast < int32_t > ( value / 2 );
}

void media::h264_plain ( const uint8_t* unit, int32_t size, base::list < uint8_t >& out ) {
	int32_t zeros = 0;

	out.clear ( );
	out.reserve ( size );

	for ( int32_t i = 0; i < size; i++ ) {
		if ( zeros >= 2 && unit [ i ] == 3 ) {
			zeros = 0;

			continue;
		}

		out.push ( unit [ i ] );
		zeros = unit [ i ] == 0 ? zeros + 1 : 0;
	}
}

void media::h264_open ( h264_source& into, const base::list < uint8_t >& plain ) {
	int32_t last = plain.count ( ) - 1;

	into = h264_source { };
	into.data = plain.data ( );

	while ( last >= 0 && plain [ last ] == 0 )
		last--;

	if ( last < 0 )
		return;

	for ( int32_t bit = 0; bit < 8; bit++ ) {
		if ( plain [ last ] >> bit & 1 ) {
			into.size = static_cast < int64_t > ( last ) * 8 + 7 - bit;

			return;
		}
	}
}

bool media::h264_read_sequence ( h264_stream& into, h264_source& from ) {
	uint32_t profile = h264_take ( from, 8 );
	int32_t crop [ 4 ] = { 0, 0, 0, 0 };

	h264_take ( from, 16 );
	h264_take_count ( from );

	if ( profile == 100 || profile == 110 || profile == 122 || profile == 244 || profile == 44 || profile == 83 || profile == 86 || profile == 118 || profile == 128 ) {
		uint32_t color = h264_take_count ( from );
		uint32_t deep = color == 3 ? h264_take ( from, 1 ) : 0;

		deep += h264_take_count ( from );
		deep += h264_take_count ( from );
		h264_take ( from, 1 );

		if ( color != 1 || deep != 0 || h264_take ( from, 1 ) != 0 )
			return false;
	}

	into.number_bits = static_cast < int32_t > ( h264_take_count ( from ) ) + 4;
	into.order_kind = static_cast < int32_t > ( h264_take_count ( from ) );

	if ( into.order_kind == 0 )
		into.order_bits = static_cast < int32_t > ( h264_take_count ( from ) ) + 4;

	if ( into.order_kind == 1 || into.number_bits > 16 || into.order_bits > 16 )
		return false;

	h264_take_count ( from );
	h264_take ( from, 1 );
	into.wide = static_cast < int32_t > ( h264_take_count ( from ) ) + 1;
	into.tall = static_cast < int32_t > ( h264_take_count ( from ) ) + 1;

	if ( h264_take ( from, 1 ) == 0 )
		return false;

	h264_take ( from, 1 );

	if ( h264_take ( from, 1 ) != 0 )
		for ( int32_t i = 0; i < 4; i++ )
			crop [ i ] = static_cast < int32_t > ( h264_take_count ( from ) );

	if ( from.broken || into.wide < 1 || into.tall < 1 || into.wide > 1024 || into.tall > 1024 )
		return false;

	into.width = into.wide * 16 - ( crop [ 0 ] + crop [ 1 ] ) * 2;
	into.height = into.tall * 16 - ( crop [ 2 ] + crop [ 3 ] ) * 2;
	into.crop_left = crop [ 0 ] * 2;
	into.crop_top = crop [ 2 ] * 2;

	if ( into.width < 1 || into.height < 1 || crop [ 0 ] < 0 || crop [ 2 ] < 0 || crop [ 1 ] < 0 || crop [ 3 ] < 0 )
		return false;

	into.luma.resize ( into.wide * into.tall * 256 );
	into.blue.resize ( into.wide * into.tall * 64 );
	into.red.resize ( into.wide * into.tall * 64 );
	into.luma_count.resize ( into.wide * into.tall * 16 );
	into.blue_count.resize ( into.wide * into.tall * 4 );
	into.red_count.resize ( into.wide * into.tall * 4 );
	into.sized = true;

	return true;
}

bool media::h264_read_choices ( h264_stream& into, h264_source& from ) {
	h264_take_count ( from );
	h264_take_count ( from );

	if ( h264_take ( from, 1 ) != 0 )
		return false;

	into.order_pairs = h264_take ( from, 1 ) != 0;

	if ( h264_take_count ( from ) != 0 )
		return false;

	h264_take_count ( from );
	h264_take_count ( from );
	h264_take ( from, 3 );
	into.first_step = 26 + h264_take_signed ( from );
	h264_take_signed ( from );
	into.color_shift = h264_take_signed ( from );
	into.filter_named = h264_take ( from, 1 ) != 0;
	h264_take ( from, 1 );
	into.spare_counted = h264_take ( from, 1 ) != 0;
	into.chosen = !from.broken;

	return into.chosen;
}

bool media::h264_read_unit ( h264_stream& into, const uint8_t* unit, int32_t size ) {
	base::list < uint8_t > plain;
	h264_source from;

	if ( size < 2 )
		return true;

	int32_t kind = unit [ 0 ] & 31;

	if ( kind != 1 && kind != 5 && kind != 7 && kind != 8 )
		return true;

	h264_plain ( unit + 1, size - 1, plain );
	h264_open ( from, plain );

	if ( kind == 7 )
		return h264_read_sequence ( into, from );

	if ( kind == 8 )
		return h264_read_choices ( into, from );

	return into.sized && into.chosen && h264_read_slice ( into, from, unit [ 0 ] );
}

bool media::h264_read_setup ( h264_stream& into, const uint8_t* setup, int32_t size ) {
	if ( size < 8 || setup [ 0 ] != 1 )
		return false;

	int32_t at = 6;

	into.length_bytes = ( setup [ 4 ] & 3 ) + 1;

	for ( int32_t pass = 0; pass < 2; pass++ ) {
		int32_t count = pass == 0 ? setup [ 5 ] & 31 : at < size ? setup [ at++ ] : 0;

		for ( int32_t i = 0; i < count; i++ ) {
			if ( at + 2 > size )
				return false;

			int32_t length = setup [ at ] << 8 | setup [ at + 1 ];

			if ( at + 2 + length > size || !h264_read_unit ( into, setup + at + 2, length ) )
				return false;

			at += 2 + length;
		}
	}

	return into.sized && into.chosen;
}

int32_t media::h264_read_tokens ( h264_source& from, int32_t* levels, int32_t room, int32_t guess ) {
	int32_t found [ 16 ];
	int32_t total = -1;
	int32_t ones = 0;
	int32_t zeros = 0;
	int32_t table = guess < 2 ? 0 : guess < 4 ? 1 : guess < 8 ? 2 : 3;
	uint32_t window = h264_peek ( from, 16 );

	for ( int32_t i = 0; i < room; i++ )
		levels [ i ] = 0;

	for ( int32_t i = 0; i < ( guess < 0 ? 20 : 68 ) && total < 0; i++ ) {
		int32_t size = guess < 0 ? h264_small_token_size [ i ] : h264_token_size [ table ] [ i ];
		uint32_t code = guess < 0 ? h264_small_token_code [ i ] : h264_token_code [ table ] [ i ];

		if ( size > 0 && window >> ( 16 - size ) == code ) {
			total = i / 4;
			ones = i % 4;
			h264_take ( from, size );
		}
	}

	if ( total < 0 || total > room || from.broken ) {
		from.broken = true;

		return 0;
	}

	if ( total == 0 )
		return 0;

	int32_t suffix = total > 10 && ones < 3 ? 1 : 0;

	for ( int32_t i = 0; i < total; i++ ) {
		if ( i < ones ) {
			found [ i ] = h264_take ( from, 1 ) ? -1 : 1;

			continue;
		}

		int32_t prefix = 0;

		while ( prefix < 20 && !from.broken && h264_take ( from, 1 ) == 0 )
			prefix++;

		if ( prefix >= 20 || from.broken ) {
			from.broken = true;

			return 0;
		}

		int32_t code = base::least ( prefix, 15 ) << suffix;
		int32_t extra = prefix == 14 && suffix == 0 ? 4 : prefix >= 15 ? prefix - 3 : suffix;

		code += extra > 0 ? static_cast < int32_t > ( h264_take ( from, extra ) ) : 0;

		if ( prefix >= 15 && suffix == 0 )
			code += 15;

		if ( prefix >= 16 )
			code += ( 1 << ( prefix - 3 ) ) - 4096;

		if ( i == ones && ones < 3 )
			code += 2;

		found [ i ] = code & 1 ? ( -code - 1 ) >> 1 : ( code + 2 ) >> 1;

		if ( suffix == 0 )
			suffix = 1;

		if ( base::absolute ( found [ i ] ) > 3 << ( suffix - 1 ) && suffix < 6 )
			suffix++;
	}

	if ( total < room ) {
		int32_t seen = -1;

		window = h264_peek ( from, 16 );

		for ( int32_t i = 0; i < ( room == 4 ? 4 : 16 ) && seen < 0; i++ ) {
			int32_t size = room == 4 ? h264_small_zeros_size [ total - 1 ] [ i ] : h264_zeros_size [ total - 1 ] [ i ];
			uint32_t code = room == 4 ? h264_small_zeros_code [ total - 1 ] [ i ] : h264_zeros_code [ total - 1 ] [ i ];

			if ( size > 0 && window >> ( 16 - size ) == code ) {
				seen = i;
				h264_take ( from, size );
			}
		}

		if ( seen < 0 ) {
			from.broken = true;

			return 0;
		}

		zeros = seen;
	}

	int32_t at = total + zeros - 1;

	for ( int32_t i = 0; i < total; i++ ) {
		int32_t run = 0;

		if ( at < 0 || at >= room ) {
			from.broken = true;

			return 0;
		}

		levels [ at ] = found [ i ];

		if ( i + 1 < total && zeros > 0 ) {
			int32_t row = base::least ( zeros, 7 ) - 1;
			int32_t seen = -1;

			window = h264_peek ( from, 16 );

			for ( int32_t k = 0; k < 16 && seen < 0; k++ ) {
				int32_t size = h264_run_size [ row ] [ k ];

				if ( size > 0 && window >> ( 16 - size ) == h264_run_code [ row ] [ k ] ) {
					seen = k;
					h264_take ( from, size );
				}
			}

			if ( seen < 0 || seen > zeros ) {
				from.broken = true;

				return 0;
			}

			run = seen;
			zeros -= run;
		}

		at -= 1 + run;
	}

	return total;
}

bool media::h264_read_color ( h264_stream& into, base::list < uint8_t >& plane, const int32_t* flat, const int32_t levels [ 4 ] [ 16 ], int32_t row, int32_t column, int32_t mode, int32_t step ) {
	int32_t half = into.wide * 8;
	int32_t grow = 1 << ( step / 6 );
	uint8_t* here = plane.data ( ) + row * 8 * half + column * 8;
	int32_t mixed [ 4 ];

	if ( mode > 2 || ( mode == 1 && column == 0 ) || ( mode == 2 && row == 0 ) )
		return false;

	mixed [ 0 ] = flat [ 0 ] + flat [ 1 ] + flat [ 2 ] + flat [ 3 ];
	mixed [ 1 ] = flat [ 0 ] - flat [ 1 ] + flat [ 2 ] - flat [ 3 ];
	mixed [ 2 ] = flat [ 0 ] + flat [ 1 ] - flat [ 2 ] - flat [ 3 ];
	mixed [ 3 ] = flat [ 0 ] - flat [ 1 ] - flat [ 2 ] + flat [ 3 ];

	for ( int32_t part = 0; part < 4; part++ ) {
		int32_t px = ( part & 1 ) * 4;
		int32_t py = ( part >> 1 ) * 4;
		int32_t above = 0;
		int32_t beside = 0;
		int32_t even = 128;
		int32_t block [ 16 ];

		for ( int32_t i = 0; i < 4; i++ ) {
			above += row > 0 ? here [ px + i - half ] : 0;
			beside += column > 0 ? here [ ( py + i ) * half - 1 ] : 0;
		}

		if ( part == 1 )
			even = row > 0 ? ( above + 2 ) >> 2 : column > 0 ? ( beside + 2 ) >> 2 : 128;
		else if ( part == 2 )
			even = column > 0 ? ( beside + 2 ) >> 2 : row > 0 ? ( above + 2 ) >> 2 : 128;
		else
			even = row > 0 && column > 0 ? ( above + beside + 4 ) >> 3 : row > 0 ? ( above + 2 ) >> 2 : column > 0 ? ( beside + 2 ) >> 2 : 128;

		block [ 0 ] = ( mixed [ part ] * h264_back_scale [ step % 6 ] [ 0 ] * 16 * grow ) >> 5;

		for ( int32_t k = 1; k < 16; k++ )
			block [ k ] = levels [ part ] [ k ] * h264_back_scale [ step % 6 ] [ h264_kind ( k ) ] * grow;

		h264_inverse ( block );

		for ( int32_t y = 0; y < 4; y++ ) {
			for ( int32_t x = 0; x < 4; x++ ) {
				int32_t thought = mode == 0 ? even : mode == 1 ? here [ ( py + y ) * half - 1 ] : here [ px + x - half ];

				here [ ( py + y ) * half + px + x ] = static_cast < uint8_t > ( base::clamp ( thought + block [ y * 4 + x ], 0, 255 ) );
			}
		}
	}

	return true;
}

bool media::h264_read_block ( h264_stream& into, h264_source& from, int32_t row, int32_t column, int32_t& step ) {
	int32_t across = into.wide * 16;
	uint8_t* shown = into.luma.data ( ) + row * 16 * across + column * 16;
	uint32_t type = h264_take_count ( from );
	int32_t work [ 16 ] [ 16 ] = { };
	int32_t tints [ 2 ] [ 4 ] [ 16 ] = { };
	int32_t tint_flats [ 2 ] [ 4 ] = { };
	int32_t flats [ 16 ];
	int32_t scan [ 16 ];
	int32_t above [ 16 ];
	int32_t beside [ 16 ];
	int32_t above_sum = 0;
	int32_t beside_sum = 0;

	if ( type == 25 ) {
		while ( from.at & 7 )
			h264_take ( from, 1 );

		for ( int32_t i = 0; i < 256; i++ )
			shown [ ( i >> 4 ) * across + ( i & 15 ) ] = static_cast < uint8_t > ( h264_take ( from, 8 ) );

		for ( int32_t i = 0; i < 64; i++ )
			into.blue [ ( row * 8 + ( i >> 3 ) ) * ( across / 2 ) + column * 8 + ( i & 7 ) ] = static_cast < uint8_t > ( h264_take ( from, 8 ) );

		for ( int32_t i = 0; i < 64; i++ )
			into.red [ ( row * 8 + ( i >> 3 ) ) * ( across / 2 ) + column * 8 + ( i & 7 ) ] = static_cast < uint8_t > ( h264_take ( from, 8 ) );

		for ( int32_t i = 0; i < 16; i++ )
			into.luma_count [ ( row * 4 + ( i >> 2 ) ) * into.wide * 4 + column * 4 + ( i & 3 ) ] = 16;

		for ( int32_t i = 0; i < 4; i++ ) {
			into.blue_count [ ( row * 2 + ( i >> 1 ) ) * into.wide * 2 + column * 2 + ( i & 1 ) ] = 16;
			into.red_count [ ( row * 2 + ( i >> 1 ) ) * into.wide * 2 + column * 2 + ( i & 1 ) ] = 16;
		}

		return !from.broken;
	}

	if ( type == 0 || type > 25 || from.broken )
		return false;

	int32_t mode = static_cast < int32_t > ( type - 1 ) % 4;
	int32_t depth = static_cast < int32_t > ( type - 1 ) / 4 % 3;
	bool busy = type > 12;
	int32_t color_mode = static_cast < int32_t > ( h264_take_count ( from ) );

	step = ( step + h264_take_signed ( from ) + 52 ) % 52;

	if ( mode == 3 || ( mode == 0 && row == 0 ) || ( mode == 1 && column == 0 ) || from.broken )
		return false;

	h264_read_tokens ( from, scan, 16, h264_guess ( into.luma_count, into.wide * 4, column * 4, row * 4 ) );

	for ( int32_t i = 0; i < 16; i++ )
		flats [ h264_zigzag [ i ] ] = scan [ i ];

	for ( int32_t index = 0; index < 16; index++ ) {
		int32_t r = h264_block_y [ index ] * 4 + h264_block_x [ index ];
		int32_t x = column * 4 + h264_block_x [ index ];
		int32_t y = row * 4 + h264_block_y [ index ];
		int32_t total = 0;

		if ( busy ) {
			total = h264_read_tokens ( from, scan, 15, h264_guess ( into.luma_count, into.wide * 4, x, y ) );

			for ( int32_t i = 1; i < 16; i++ )
				work [ r ] [ h264_zigzag [ i ] ] = scan [ i - 1 ];
		}

		into.luma_count [ y * into.wide * 4 + x ] = static_cast < uint8_t > ( total );
	}

	if ( depth > 0 ) {
		h264_read_tokens ( from, tint_flats [ 0 ], 4, -1 );
		h264_read_tokens ( from, tint_flats [ 1 ], 4, -1 );
	}

	for ( int32_t plane = 0; plane < 2; plane++ ) {
		base::list < uint8_t >& counts = plane == 0 ? into.blue_count : into.red_count;

		for ( int32_t index = 0; index < 4; index++ ) {
			int32_t x = column * 2 + ( index & 1 );
			int32_t y = row * 2 + ( index >> 1 );
			int32_t total = 0;

			if ( depth == 2 ) {
				total = h264_read_tokens ( from, scan, 15, h264_guess ( counts, into.wide * 2, x, y ) );

				for ( int32_t i = 1; i < 16; i++ )
					tints [ plane ] [ index ] [ h264_zigzag [ i ] ] = scan [ i - 1 ];
			}

			counts [ y * into.wide * 2 + x ] = static_cast < uint8_t > ( total );
		}
	}

	if ( from.broken )
		return false;

	for ( int32_t i = 0; i < 16; i++ ) {
		above [ i ] = row > 0 ? shown [ i - across ] : 0;
		beside [ i ] = column > 0 ? shown [ i * across - 1 ] : 0;
		above_sum += above [ i ];
		beside_sum += beside [ i ];
	}

	int32_t even = row > 0 && column > 0 ? ( above_sum + beside_sum + 16 ) >> 5 : row > 0 ? ( above_sum + 8 ) >> 4 : column > 0 ? ( beside_sum + 8 ) >> 4 : 128;
	int32_t part = step / 6;
	int32_t turn = step % 6;
	int32_t scale = h264_back_scale [ turn ] [ 0 ] * 16;

	h264_mix ( flats );

	for ( int32_t r = 0; r < 16; r++ ) {
		int32_t bx = ( r & 3 ) * 4;
		int32_t by = ( r >> 2 ) * 4;
		int32_t block [ 16 ];

		block [ 0 ] = part >= 6 ? flats [ r ] * scale * ( 1 << ( part - 6 ) ) : ( flats [ r ] * scale + ( 1 << ( 5 - part ) ) ) >> ( 6 - part );

		for ( int32_t k = 1; k < 16; k++ )
			block [ k ] = work [ r ] [ k ] * h264_back_scale [ turn ] [ h264_kind ( k ) ] * ( 1 << part );

		h264_inverse ( block );

		for ( int32_t y = 0; y < 4; y++ ) {
			for ( int32_t x = 0; x < 4; x++ ) {
				int32_t thought = mode == 0 ? above [ bx + x ] : mode == 1 ? beside [ by + y ] : even;

				shown [ ( by + y ) * across + bx + x ] = static_cast < uint8_t > ( base::clamp ( thought + block [ y * 4 + x ], 0, 255 ) );
			}
		}
	}

	int32_t tint_step = h264_color_step [ base::clamp ( step + into.color_shift, 0, 51 ) ];

	return h264_read_color ( into, into.blue, tint_flats [ 0 ], tints [ 0 ], row, column, color_mode, tint_step ) && h264_read_color ( into, into.red, tint_flats [ 1 ], tints [ 1 ], row, column, color_mode, tint_step );
}

bool media::h264_read_slice ( h264_stream& into, h264_source& from, uint8_t head ) {
	int32_t kind = head & 31;
	uint32_t first = h264_take_count ( from );
	uint32_t type = h264_take_count ( from );

	h264_take_count ( from );

	if ( first != 0 || type % 5 != 2 || from.broken )
		return false;

	h264_take ( from, into.number_bits );

	if ( kind == 5 )
		h264_take_count ( from );

	if ( into.order_kind == 0 ) {
		h264_take ( from, into.order_bits );

		if ( into.order_pairs )
			h264_take_signed ( from );
	}

	if ( into.spare_counted )
		h264_take_count ( from );

	if ( ( head >> 5 & 3 ) != 0 && kind == 5 )
		h264_take ( from, 2 );

	if ( ( head >> 5 & 3 ) != 0 && kind != 5 && h264_take ( from, 1 ) != 0 )
		return false;

	int32_t step = into.first_step + h264_take_signed ( from );

	if ( into.filter_named && h264_take_count ( from ) != 1 ) {
		h264_take_signed ( from );
		h264_take_signed ( from );
	}

	if ( from.broken || step < 0 || step > 51 )
		return false;

	for ( int32_t row = 0; row < into.tall; row++ )
		for ( int32_t column = 0; column < into.wide; column++ )
			if ( !h264_read_block ( into, from, row, column, step ) )
				return false;

	return true;
}

void media::h264_show ( const h264_stream& from, picture& out ) {
	int32_t across = from.wide * 16;
	int32_t half = across / 2;
	int32_t rows = from.tall * 8;

	out.width = from.width;
	out.height = from.height;
	out.rgba.resize ( from.width * from.height * 4 );

	for ( int32_t y = 0; y < from.height; y++ ) {
		int32_t sy = y + from.crop_top;
		int32_t y_main = sy / 2;
		int32_t y_side = base::clamp ( sy & 1 ? y_main + 1 : y_main - 1, 0, rows - 1 );

		for ( int32_t x = 0; x < from.width; x++ ) {
			int32_t sx = x + from.crop_left;
			int32_t x_main = sx / 2;
			int32_t x_side = base::clamp ( sx & 1 ? x_main + 1 : x_main - 1, 0, half - 1 );
			int32_t blue = from.blue [ y_main * half + x_main ] * 9 + from.blue [ y_main * half + x_side ] * 3 + from.blue [ y_side * half + x_main ] * 3 + from.blue [ y_side * half + x_side ];
			int32_t red = from.red [ y_main * half + x_main ] * 9 + from.red [ y_main * half + x_side ] * 3 + from.red [ y_side * half + x_main ] * 3 + from.red [ y_side * half + x_side ];
			float light = ( static_cast < float > ( from.luma [ sy * across + sx ] ) - 16.0f ) * 1.16438f;
			float b = static_cast < float > ( blue ) / 16.0f - 128.0f;
			float r = static_cast < float > ( red ) / 16.0f - 128.0f;
			uint8_t* pixel = out.rgba.data ( ) + ( y * from.width + x ) * 4;

			pixel [ 0 ] = static_cast < uint8_t > ( base::clamp ( light + 1.79274f * r + 0.5f, 0.0f, 255.0f ) );
			pixel [ 1 ] = static_cast < uint8_t > ( base::clamp ( light - 0.21325f * b - 0.53291f * r + 0.5f, 0.0f, 255.0f ) );
			pixel [ 2 ] = static_cast < uint8_t > ( base::clamp ( light + 2.11240f * b + 0.5f, 0.0f, 255.0f ) );
			pixel [ 3 ] = 255;
		}
	}
}

bool media::h264_picture ( const uint8_t* setup, int32_t setup_size, const uint8_t* sample, int32_t size, picture& out ) {
	h264_stream stream;
	bool drawn = false;

	if ( !h264_read_setup ( stream, setup, setup_size ) )
		return false;

	for ( int32_t at = 0; at + stream.length_bytes <= size; ) {
		int32_t length = 0;

		for ( int32_t i = 0; i < stream.length_bytes; i++ )
			length = length << 8 | sample [ at + i ];

		at += stream.length_bytes;

		if ( length < 1 || at + length > size )
			return false;

		int32_t kind = sample [ at ] & 31;

		if ( !h264_read_unit ( stream, sample + at, length ) )
			return false;

		drawn = drawn || kind == 1 || kind == 5;
		at += length;
	}

	if ( !drawn )
		return false;

	h264_show ( stream, out );

	return true;
}