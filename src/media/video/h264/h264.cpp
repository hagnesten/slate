#include "media/video/h264/h264.h"
#include "media/video/h264_tables/h264_tables.h"
#include "base/math/math.h"

void media::h264_put ( h264_bits& into, uint32_t value, int32_t count ) {
	for ( int32_t i = count - 1; i >= 0; i-- ) {
		into.hold = into.hold << 1 | ( value >> i & 1 );
		into.held++;

		if ( into.held == 8 ) {
			into.bytes.push ( static_cast < uint8_t > ( into.hold ) );
			into.hold = 0;
			into.held = 0;
		}
	}
}

void media::h264_count ( h264_bits& into, uint32_t value ) {
	uint32_t coded = value + 1;
	int32_t size = 0;

	while ( coded >> size > 1 )
		size++;

	h264_put ( into, 0, size );
	h264_put ( into, coded, size + 1 );
}

void media::h264_signed ( h264_bits& into, int32_t value ) {
	h264_count ( into, value > 0 ? static_cast < uint32_t > ( value * 2 - 1 ) : static_cast < uint32_t > ( -value * 2 ) );
}

void media::h264_finish ( h264_bits& into ) {
	h264_put ( into, 1, 1 );

	while ( into.held != 0 )
		h264_put ( into, 0, 1 );
}

void media::h264_unit ( base::list < uint8_t >& out, uint8_t head, const h264_bits& body ) {
	int32_t zeros = 0;

	out.reserve ( out.count ( ) + body.bytes.count ( ) + body.bytes.count ( ) / 64 + 8 );
	out.push ( head );

	for ( uint8_t each : body.bytes ) {
		if ( zeros >= 2 && each <= 3 ) {
			out.push ( 3 );
			zeros = 0;
		}

		out.push ( each );
		zeros = each == 0 ? zeros + 1 : 0;
	}
}

void media::h264_forward ( int32_t* block ) {
	for ( int32_t pass = 0; pass < 2; pass++ ) {
		for ( int32_t i = 0; i < 4; i++ ) {
			int32_t* at = pass == 0 ? block + i * 4 : block + i;
			int32_t hop = pass == 0 ? 1 : 4;
			int32_t a = at [ 0 ] + at [ hop * 3 ];
			int32_t b = at [ hop ] + at [ hop * 2 ];
			int32_t c = at [ hop ] - at [ hop * 2 ];
			int32_t d = at [ 0 ] - at [ hop * 3 ];

			at [ 0 ] = a + b;
			at [ hop ] = d * 2 + c;
			at [ hop * 2 ] = a - b;
			at [ hop * 3 ] = d - c * 2;
		}
	}
}

void media::h264_inverse ( int32_t* block ) {
	for ( int32_t pass = 0; pass < 2; pass++ ) {
		for ( int32_t i = 0; i < 4; i++ ) {
			int32_t* at = pass == 0 ? block + i * 4 : block + i;
			int32_t hop = pass == 0 ? 1 : 4;
			int32_t a = at [ 0 ] + at [ hop * 2 ];
			int32_t b = at [ 0 ] - at [ hop * 2 ];
			int32_t c = ( at [ hop ] >> 1 ) - at [ hop * 3 ];
			int32_t d = at [ hop ] + ( at [ hop * 3 ] >> 1 );

			at [ 0 ] = a + d;
			at [ hop ] = b + c;
			at [ hop * 2 ] = b - c;
			at [ hop * 3 ] = a - d;
		}
	}

	for ( int32_t i = 0; i < 16; i++ )
		block [ i ] = ( block [ i ] + 32 ) >> 6;
}

void media::h264_mix ( int32_t* block ) {
	for ( int32_t pass = 0; pass < 2; pass++ ) {
		for ( int32_t i = 0; i < 4; i++ ) {
			int32_t* at = pass == 0 ? block + i * 4 : block + i;
			int32_t hop = pass == 0 ? 1 : 4;
			int32_t a = at [ 0 ] + at [ hop ];
			int32_t b = at [ 0 ] - at [ hop ];
			int32_t c = at [ hop * 2 ] + at [ hop * 3 ];
			int32_t d = at [ hop * 2 ] - at [ hop * 3 ];

			at [ 0 ] = a + c;
			at [ hop ] = a - c;
			at [ hop * 2 ] = b - d;
			at [ hop * 3 ] = b + d;
		}
	}
}

int32_t media::h264_level ( int32_t value, int32_t factor, int32_t round, int32_t shift ) {
	int64_t size = value < 0 ? -value : value;
	int32_t level = static_cast < int32_t > ( ( size * factor + round ) >> shift );

	level = base::least ( level, 2000 );

	return value < 0 ? -level : level;
}

int32_t media::h264_kind ( int32_t index ) {
	int32_t odd = ( index >> 2 & 1 ) + ( index & 1 );

	return odd == 0 ? 0 : odd == 2 ? 1 : 2;
}

int32_t media::h264_guess ( const base::list < uint8_t >& counts, int32_t across, int32_t x, int32_t y ) {
	int32_t beside = x > 0 ? counts [ y * across + x - 1 ] : 0;
	int32_t above = y > 0 ? counts [ ( y - 1 ) * across + x ] : 0;

	return x > 0 && y > 0 ? ( beside + above + 1 ) >> 1 : beside + above;
}

int32_t media::h264_tokens ( h264_bits& into, const int32_t* levels, int32_t room, int32_t guess ) {
	int32_t found [ 16 ];
	int32_t place [ 16 ];
	int32_t total = 0;
	int32_t ones = 0;

	for ( int32_t i = room - 1; i >= 0; i-- ) {
		if ( levels [ i ] == 0 )
			continue;

		found [ total ] = levels [ i ];
		place [ total ] = i;
		total++;
	}

	while ( ones < total && ones < 3 && ( found [ ones ] == 1 || found [ ones ] == -1 ) )
		ones++;

	if ( guess < 0 ) {
		h264_put ( into, h264_small_token_code [ total * 4 + ones ], h264_small_token_size [ total * 4 + ones ] );
	} else {
		int32_t table = guess < 2 ? 0 : guess < 4 ? 1 : guess < 8 ? 2 : 3;

		h264_put ( into, h264_token_code [ table ] [ total * 4 + ones ], h264_token_size [ table ] [ total * 4 + ones ] );
	}

	if ( total == 0 )
		return 0;

	int32_t suffix = total > 10 && ones < 3 ? 1 : 0;
	int32_t zeros = place [ 0 ] + 1 - total;

	for ( int32_t i = 0; i < ones; i++ )
		h264_put ( into, found [ i ] < 0 ? 1 : 0, 1 );

	for ( int32_t i = ones; i < total; i++ ) {
		int32_t value = found [ i ];
		int32_t size = value < 0 ? -value : value;
		int32_t code = value > 0 ? value * 2 - 2 : -value * 2 - 1;

		if ( i == ones && ones < 3 )
			code -= 2;

		if ( suffix == 0 && code < 14 ) {
			h264_put ( into, 1, code + 1 );
		} else if ( suffix == 0 && code < 30 ) {
			h264_put ( into, 1, 15 );
			h264_put ( into, static_cast < uint32_t > ( code - 14 ), 4 );
		} else if ( suffix == 0 ) {
			h264_put ( into, 1, 16 );
			h264_put ( into, static_cast < uint32_t > ( code - 30 ), 12 );
		} else if ( code < 15 << suffix ) {
			h264_put ( into, 1, ( code >> suffix ) + 1 );
			h264_put ( into, static_cast < uint32_t > ( code & ( ( 1 << suffix ) - 1 ) ), suffix );
		} else {
			h264_put ( into, 1, 16 );
			h264_put ( into, static_cast < uint32_t > ( code - ( 15 << suffix ) ), 12 );
		}

		if ( suffix == 0 )
			suffix = 1;

		if ( size > 3 << ( suffix - 1 ) && suffix < 6 )
			suffix++;
	}

	if ( total < room && room == 4 )
		h264_put ( into, h264_small_zeros_code [ total - 1 ] [ zeros ], h264_small_zeros_size [ total - 1 ] [ zeros ] );

	if ( total < room && room != 4 )
		h264_put ( into, h264_zeros_code [ total - 1 ] [ zeros ], h264_zeros_size [ total - 1 ] [ zeros ] );

	for ( int32_t i = 0; i + 1 < total && zeros > 0; i++ ) {
		int32_t run = place [ i ] - place [ i + 1 ] - 1;
		int32_t table = base::least ( zeros, 7 ) - 1;

		h264_put ( into, h264_run_code [ table ] [ run ], h264_run_size [ table ] [ run ] );
		zeros -= run;
	}

	return total;
}

void media::h264_color_plan ( const h264_writer& from, const uint8_t* source, const uint8_t* shown, int32_t row, int32_t column, h264_color& out ) {
	int32_t half = from.wide * 8;
	int32_t step = h264_color_step [ from.step ];
	int32_t shift = 15 + step / 6;
	int32_t round = ( 1 << shift ) / 3;
	const uint8_t* here = shown + row * 8 * half + column * 8;
	const uint8_t* want = source + row * 8 * half + column * 8;
	int32_t mixed [ 4 ];

	out.busy = false;
	out.lit = false;

	for ( int32_t part = 0; part < 4; part++ ) {
		int32_t px = ( part & 1 ) * 4;
		int32_t py = ( part >> 1 ) * 4;
		int32_t above = 0;
		int32_t beside = 0;
		int32_t flat = 128;

		for ( int32_t i = 0; i < 4; i++ ) {
			above += row > 0 ? here [ px + i - half ] : 0;
			beside += column > 0 ? here [ ( py + i ) * half - 1 ] : 0;
		}

		if ( part == 1 )
			flat = row > 0 ? ( above + 2 ) >> 2 : column > 0 ? ( beside + 2 ) >> 2 : 128;
		else if ( part == 2 )
			flat = column > 0 ? ( beside + 2 ) >> 2 : row > 0 ? ( above + 2 ) >> 2 : 128;
		else
			flat = row > 0 && column > 0 ? ( above + beside + 4 ) >> 3 : row > 0 ? ( above + 2 ) >> 2 : column > 0 ? ( beside + 2 ) >> 2 : 128;

		for ( int32_t y = 0; y < 4; y++ ) {
			for ( int32_t x = 0; x < 4; x++ ) {
				out.guess [ ( py + y ) * 8 + px + x ] = flat;
				out.level [ part ] [ y * 4 + x ] = static_cast < int32_t > ( want [ ( py + y ) * half + px + x ] ) - flat;
			}
		}

		h264_forward ( out.level [ part ] );
		mixed [ part ] = out.level [ part ] [ 0 ];
		out.level [ part ] [ 0 ] = 0;

		for ( int32_t k = 1; k < 16; k++ ) {
			out.level [ part ] [ k ] = h264_level ( out.level [ part ] [ k ], h264_forward_scale [ step % 6 ] [ h264_kind ( k ) ], round, shift );
			out.busy = out.busy || out.level [ part ] [ k ] != 0;
		}
	}

	out.flat [ 0 ] = mixed [ 0 ] + mixed [ 1 ] + mixed [ 2 ] + mixed [ 3 ];
	out.flat [ 1 ] = mixed [ 0 ] - mixed [ 1 ] + mixed [ 2 ] - mixed [ 3 ];
	out.flat [ 2 ] = mixed [ 0 ] + mixed [ 1 ] - mixed [ 2 ] - mixed [ 3 ];
	out.flat [ 3 ] = mixed [ 0 ] - mixed [ 1 ] - mixed [ 2 ] + mixed [ 3 ];

	for ( int32_t i = 0; i < 4; i++ ) {
		out.flat [ i ] = h264_level ( out.flat [ i ], h264_forward_scale [ step % 6 ] [ 0 ], round * 2, shift + 1 );
		out.lit = out.lit || out.flat [ i ] != 0;
	}
}

void media::h264_color_show ( const h264_writer& from, uint8_t* shown, int32_t row, int32_t column, int32_t depth, const h264_color& plan ) {
	int32_t half = from.wide * 8;
	int32_t step = h264_color_step [ from.step ];
	int32_t grow = 1 << ( step / 6 );
	uint8_t* here = shown + row * 8 * half + column * 8;
	int32_t c [ 4 ];
	int32_t mixed [ 4 ];

	for ( int32_t i = 0; i < 4; i++ )
		c [ i ] = depth > 0 ? plan.flat [ i ] : 0;

	mixed [ 0 ] = c [ 0 ] + c [ 1 ] + c [ 2 ] + c [ 3 ];
	mixed [ 1 ] = c [ 0 ] - c [ 1 ] + c [ 2 ] - c [ 3 ];
	mixed [ 2 ] = c [ 0 ] + c [ 1 ] - c [ 2 ] - c [ 3 ];
	mixed [ 3 ] = c [ 0 ] - c [ 1 ] - c [ 2 ] + c [ 3 ];

	for ( int32_t part = 0; part < 4; part++ ) {
		int32_t px = ( part & 1 ) * 4;
		int32_t py = ( part >> 1 ) * 4;
		int32_t block [ 16 ];

		block [ 0 ] = ( mixed [ part ] * h264_back_scale [ step % 6 ] [ 0 ] * 16 * grow ) >> 5;

		for ( int32_t k = 1; k < 16; k++ )
			block [ k ] = depth == 2 ? plan.level [ part ] [ k ] * h264_back_scale [ step % 6 ] [ h264_kind ( k ) ] * grow : 0;

		h264_inverse ( block );

		for ( int32_t y = 0; y < 4; y++ )
			for ( int32_t x = 0; x < 4; x++ )
				here [ ( py + y ) * half + px + x ] = static_cast < uint8_t > ( base::clamp ( plan.guess [ ( py + y ) * 8 + px + x ] + block [ y * 4 + x ], 0, 255 ) );
	}
}

void media::h264_block ( h264_writer& into, h264_bits& bits, int32_t row, int32_t column ) {
	int32_t across = into.wide * 16;
	int32_t spot = row * 16 * across + column * 16;
	const uint8_t* want = into.luma.data ( ) + spot;
	uint8_t* shown = into.shown_luma.data ( ) + spot;
	int32_t part = into.step / 6;
	int32_t turn = into.step % 6;
	int32_t shift = 15 + part;
	int32_t round = ( 1 << shift ) / 3;
	int32_t above [ 16 ];
	int32_t beside [ 16 ];
	int32_t above_sum = 0;
	int32_t beside_sum = 0;
	int32_t cost [ 3 ] = { 0, 0, 0 };
	int32_t guess [ 256 ];
	int32_t work [ 16 ] [ 16 ];
	int32_t flats [ 16 ];
	int32_t back [ 16 ];
	int32_t scan [ 16 ];
	h264_color blue;
	h264_color red;
	bool busy = false;

	for ( int32_t i = 0; i < 16; i++ ) {
		above [ i ] = row > 0 ? shown [ i - across ] : 0;
		beside [ i ] = column > 0 ? shown [ i * across - 1 ] : 0;
		above_sum += above [ i ];
		beside_sum += beside [ i ];
	}

	int32_t flat = row > 0 && column > 0 ? ( above_sum + beside_sum + 16 ) >> 5 : row > 0 ? ( above_sum + 8 ) >> 4 : column > 0 ? ( beside_sum + 8 ) >> 4 : 128;

	for ( int32_t y = 0; y < 16; y++ ) {
		for ( int32_t x = 0; x < 16; x++ ) {
			int32_t value = want [ y * across + x ];

			cost [ 0 ] += base::absolute ( value - above [ x ] );
			cost [ 1 ] += base::absolute ( value - beside [ y ] );
			cost [ 2 ] += base::absolute ( value - flat );
		}
	}

	int32_t mode = 2;

	if ( row > 0 && cost [ 0 ] < cost [ mode ] )
		mode = 0;

	if ( column > 0 && cost [ 1 ] < cost [ mode ] )
		mode = 1;

	for ( int32_t r = 0; r < 16; r++ ) {
		int32_t bx = ( r & 3 ) * 4;
		int32_t by = ( r >> 2 ) * 4;

		for ( int32_t y = 0; y < 4; y++ ) {
			for ( int32_t x = 0; x < 4; x++ ) {
				int32_t thought = mode == 0 ? above [ bx + x ] : mode == 1 ? beside [ by + y ] : flat;

				guess [ ( by + y ) * 16 + bx + x ] = thought;
				work [ r ] [ y * 4 + x ] = static_cast < int32_t > ( want [ ( by + y ) * across + bx + x ] ) - thought;
			}
		}

		h264_forward ( work [ r ] );
		flats [ r ] = work [ r ] [ 0 ];

		for ( int32_t k = 1; k < 16; k++ ) {
			work [ r ] [ k ] = h264_level ( work [ r ] [ k ], h264_forward_scale [ turn ] [ h264_kind ( k ) ], round, shift );
			busy = busy || work [ r ] [ k ] != 0;
		}
	}

	h264_mix ( flats );

	for ( int32_t r = 0; r < 16; r++ ) {
		flats [ r ] = h264_level ( flats [ r ] / 2, h264_forward_scale [ turn ] [ 0 ], round * 2, shift + 1 );
		back [ r ] = flats [ r ];
	}

	h264_color_plan ( into, into.blue.data ( ), into.shown_blue.data ( ), row, column, blue );
	h264_color_plan ( into, into.red.data ( ), into.shown_red.data ( ), row, column, red );

	int32_t depth = blue.busy || red.busy ? 2 : blue.lit || red.lit ? 1 : 0;

	h264_count ( bits, static_cast < uint32_t > ( 1 + mode + 4 * depth + ( busy ? 12 : 0 ) ) );
	h264_count ( bits, 0 );
	h264_signed ( bits, 0 );

	for ( int32_t i = 0; i < 16; i++ )
		scan [ i ] = flats [ h264_zigzag [ i ] ];

	h264_tokens ( bits, scan, 16, h264_guess ( into.luma_count, into.wide * 4, column * 4, row * 4 ) );

	for ( int32_t index = 0; index < 16; index++ ) {
		int32_t r = h264_block_y [ index ] * 4 + h264_block_x [ index ];
		int32_t x = column * 4 + h264_block_x [ index ];
		int32_t y = row * 4 + h264_block_y [ index ];
		int32_t total = 0;

		for ( int32_t i = 1; i < 16; i++ )
			scan [ i - 1 ] = work [ r ] [ h264_zigzag [ i ] ];

		if ( busy )
			total = h264_tokens ( bits, scan, 15, h264_guess ( into.luma_count, into.wide * 4, x, y ) );

		into.luma_count [ y * into.wide * 4 + x ] = static_cast < uint8_t > ( total );
	}

	if ( depth > 0 ) {
		h264_tokens ( bits, blue.flat, 4, -1 );
		h264_tokens ( bits, red.flat, 4, -1 );
	}

	for ( int32_t plane = 0; plane < 2; plane++ ) {
		const h264_color& plan = plane == 0 ? blue : red;
		base::list < uint8_t >& counts = plane == 0 ? into.blue_count : into.red_count;

		for ( int32_t index = 0; index < 4; index++ ) {
			int32_t x = column * 2 + ( index & 1 );
			int32_t y = row * 2 + ( index >> 1 );
			int32_t total = 0;

			for ( int32_t i = 1; i < 16; i++ )
				scan [ i - 1 ] = plan.level [ index ] [ h264_zigzag [ i ] ];

			if ( depth == 2 )
				total = h264_tokens ( bits, scan, 15, h264_guess ( counts, into.wide * 2, x, y ) );

			counts [ y * into.wide * 2 + x ] = static_cast < uint8_t > ( total );
		}
	}

	h264_mix ( back );

	for ( int32_t r = 0; r < 16; r++ ) {
		int32_t bx = ( r & 3 ) * 4;
		int32_t by = ( r >> 2 ) * 4;
		int32_t scale = h264_back_scale [ turn ] [ 0 ] * 16;
		int32_t block [ 16 ];

		block [ 0 ] = part >= 6 ? back [ r ] * scale * ( 1 << ( part - 6 ) ) : ( back [ r ] * scale + ( 1 << ( 5 - part ) ) ) >> ( 6 - part );

		for ( int32_t k = 1; k < 16; k++ )
			block [ k ] = busy ? work [ r ] [ k ] * h264_back_scale [ turn ] [ h264_kind ( k ) ] * ( 1 << part ) : 0;

		h264_inverse ( block );

		for ( int32_t y = 0; y < 4; y++ )
			for ( int32_t x = 0; x < 4; x++ )
				shown [ ( by + y ) * across + bx + x ] = static_cast < uint8_t > ( base::clamp ( guess [ ( by + y ) * 16 + bx + x ] + block [ y * 4 + x ], 0, 255 ) );
	}

	h264_color_show ( into, into.shown_blue.data ( ), row, column, depth, blue );
	h264_color_show ( into, into.shown_red.data ( ), row, column, depth, red );
}

void media::h264_begin ( h264_writer& into, int32_t width, int32_t height, int32_t quality ) {
	into = h264_writer { };
	into.step = base::clamp ( static_cast < int32_t > ( 48.5f - static_cast < float > ( quality ) * 0.34f ), 10, 48 );
	into.width = base::most ( width + ( width & 1 ), 2 );
	into.height = base::most ( height + ( height & 1 ), 2 );
	into.wide = ( into.width + 15 ) / 16;
	into.tall = ( into.height + 15 ) / 16;
	into.level = into.wide * into.tall <= 3600 ? 31 : into.wide * into.tall <= 8704 ? 42 : 51;
	into.luma.resize ( into.wide * into.tall * 256 );
	into.blue.resize ( into.wide * into.tall * 64 );
	into.red.resize ( into.wide * into.tall * 64 );
	into.shown_luma.resize ( into.wide * into.tall * 256 );
	into.shown_blue.resize ( into.wide * into.tall * 64 );
	into.shown_red.resize ( into.wide * into.tall * 64 );
	into.luma_count.resize ( into.wide * into.tall * 16 );
	into.blue_count.resize ( into.wide * into.tall * 4 );
	into.red_count.resize ( into.wide * into.tall * 4 );
}

void media::h264_sequence ( const h264_writer& from, base::list < uint8_t >& out ) {
	h264_bits bits;
	int32_t right = ( from.wide * 16 - from.width ) / 2;
	int32_t bottom = ( from.tall * 16 - from.height ) / 2;

	h264_put ( bits, 66, 8 );
	h264_put ( bits, 0xC0, 8 );
	h264_put ( bits, static_cast < uint32_t > ( from.level ), 8 );
	h264_count ( bits, 0 );
	h264_count ( bits, 0 );
	h264_count ( bits, 2 );
	h264_count ( bits, 1 );
	h264_put ( bits, 0, 1 );
	h264_count ( bits, static_cast < uint32_t > ( from.wide - 1 ) );
	h264_count ( bits, static_cast < uint32_t > ( from.tall - 1 ) );
	h264_put ( bits, 1, 1 );
	h264_put ( bits, 1, 1 );
	h264_put ( bits, right > 0 || bottom > 0 ? 1 : 0, 1 );

	if ( right > 0 || bottom > 0 ) {
		h264_count ( bits, 0 );
		h264_count ( bits, static_cast < uint32_t > ( right ) );
		h264_count ( bits, 0 );
		h264_count ( bits, static_cast < uint32_t > ( bottom ) );
	}

	h264_put ( bits, 1, 1 );
	h264_put ( bits, 0, 1 );
	h264_put ( bits, 0, 1 );
	h264_put ( bits, 1, 1 );
	h264_put ( bits, 5, 3 );
	h264_put ( bits, 0, 1 );
	h264_put ( bits, 1, 1 );
	h264_put ( bits, 1, 8 );
	h264_put ( bits, 1, 8 );
	h264_put ( bits, 1, 8 );
	h264_put ( bits, 0, 1 );
	h264_put ( bits, 0, 1 );
	h264_put ( bits, 0, 1 );
	h264_put ( bits, 0, 1 );
	h264_put ( bits, 0, 1 );
	h264_put ( bits, 0, 1 );
	h264_finish ( bits );
	h264_unit ( out, 0x67, bits );
}

void media::h264_choices ( const h264_writer& from, base::list < uint8_t >& out ) {
	h264_bits bits;

	h264_count ( bits, 0 );
	h264_count ( bits, 0 );
	h264_put ( bits, 0, 1 );
	h264_put ( bits, 0, 1 );
	h264_count ( bits, 0 );
	h264_count ( bits, 0 );
	h264_count ( bits, 0 );
	h264_put ( bits, 0, 1 );
	h264_put ( bits, 0, 2 );
	h264_signed ( bits, 0 );
	h264_signed ( bits, 0 );
	h264_signed ( bits, 0 );
	h264_put ( bits, 1, 1 );
	h264_put ( bits, 0, 1 );
	h264_put ( bits, 0, 1 );
	h264_finish ( bits );
	h264_unit ( out, 0x68, bits );
	static_cast < void > ( from );
}

void media::h264_setup ( const h264_writer& from, base::list < uint8_t >& out ) {
	base::list < uint8_t > sequence;
	base::list < uint8_t > choices;

	h264_sequence ( from, sequence );
	h264_choices ( from, choices );
	out.clear ( );
	out.push ( 1 );
	out.push ( 66 );
	out.push ( 0xC0 );
	out.push ( static_cast < uint8_t > ( from.level ) );
	out.push ( 0xFF );
	out.push ( 0xE1 );
	out.push ( static_cast < uint8_t > ( sequence.count ( ) >> 8 ) );
	out.push ( static_cast < uint8_t > ( sequence.count ( ) ) );

	for ( uint8_t each : sequence )
		out.push ( each );

	out.push ( 1 );
	out.push ( static_cast < uint8_t > ( choices.count ( ) >> 8 ) );
	out.push ( static_cast < uint8_t > ( choices.count ( ) ) );

	for ( uint8_t each : choices )
		out.push ( each );
}

void media::h264_planes ( h264_writer& into, const picture& from ) {
	int32_t across = into.wide * 16;
	int32_t down = into.tall * 16;
	base::list < float > blue;
	base::list < float > red;

	blue.resize ( across * down );
	red.resize ( across * down );

	for ( int32_t y = 0; y < down; y++ ) {
		for ( int32_t x = 0; x < across; x++ ) {
			const uint8_t* pixel = from.rgba.data ( ) + ( base::least ( y, from.height - 1 ) * from.width + base::least ( x, from.width - 1 ) ) * 4;
			float r = static_cast < float > ( pixel [ 0 ] );
			float g = static_cast < float > ( pixel [ 1 ] );
			float b = static_cast < float > ( pixel [ 2 ] );
			float light = 0.2126f * r + 0.7152f * g + 0.0722f * b;

			into.luma [ y * across + x ] = static_cast < uint8_t > ( 16.0f + light * 219.0f / 255.0f + 0.5f );
			blue [ y * across + x ] = ( b - light ) / 1.8556f;
			red [ y * across + x ] = ( r - light ) / 1.5748f;
		}
	}

	for ( int32_t y = 0; y < down / 2; y++ ) {
		for ( int32_t x = 0; x < across / 2; x++ ) {
			int32_t at = y * 2 * across + x * 2;
			float b = ( blue [ at ] + blue [ at + 1 ] + blue [ at + across ] + blue [ at + across + 1 ] ) * 0.25f;
			float r = ( red [ at ] + red [ at + 1 ] + red [ at + across ] + red [ at + across + 1 ] ) * 0.25f;

			into.blue [ y * ( across / 2 ) + x ] = static_cast < uint8_t > ( base::clamp ( 128.0f + b * 224.0f / 255.0f + 0.5f, 16.0f, 240.0f ) );
			into.red [ y * ( across / 2 ) + x ] = static_cast < uint8_t > ( base::clamp ( 128.0f + r * 224.0f / 255.0f + 0.5f, 16.0f, 240.0f ) );
		}
	}
}

void media::h264_frame ( h264_writer& into, const picture& from, base::list < uint8_t >& out ) {
	h264_bits bits;
	base::list < uint8_t > unit;

	out.clear ( );

	if ( from.width < 1 || from.height < 1 || from.rgba.count ( ) < from.width * from.height * 4 )
		return;

	h264_planes ( into, from );
	bits.bytes.reserve ( into.wide * into.tall * 64 + 64 );
	h264_count ( bits, 0 );
	h264_count ( bits, 7 );
	h264_count ( bits, 0 );
	h264_put ( bits, 0, 4 );
	h264_count ( bits, static_cast < uint32_t > ( into.made & 1 ) );
	h264_put ( bits, 0, 1 );
	h264_put ( bits, 0, 1 );
	h264_signed ( bits, into.step - 26 );
	h264_count ( bits, 1 );

	for ( int32_t row = 0; row < into.tall; row++ )
		for ( int32_t column = 0; column < into.wide; column++ )
			h264_block ( into, bits, row, column );

	h264_finish ( bits );
	h264_unit ( unit, 0x65, bits );
	out.reserve ( unit.count ( ) + 4 );

	for ( int32_t i = 3; i >= 0; i-- )
		out.push ( static_cast < uint8_t > ( static_cast < uint32_t > ( unit.count ( ) ) >> ( i * 8 ) ) );

	for ( uint8_t each : unit )
		out.push ( each );

	into.made++;
}