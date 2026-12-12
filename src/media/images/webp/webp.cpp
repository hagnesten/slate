#include "media/images/webp/webp.h"
#include "base/math/math.h"

const uint8_t media::webp_length_order [ 19 ] = { 17, 18, 0, 1, 2, 3, 4, 5, 16, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };

const int8_t media::webp_near [ 120 ] [ 2 ] = {
	{ 0, 1 }, { 1, 0 }, { 1, 1 }, { -1, 1 }, { 0, 2 }, { 2, 0 }, { 1, 2 }, { -1, 2 }, { 2, 1 }, { -2, 1 },
	{ 2, 2 }, { -2, 2 }, { 0, 3 }, { 3, 0 }, { 1, 3 }, { -1, 3 }, { 3, 1 }, { -3, 1 }, { 2, 3 }, { -2, 3 },
	{ 3, 2 }, { -3, 2 }, { 0, 4 }, { 4, 0 }, { 1, 4 }, { -1, 4 }, { 4, 1 }, { -4, 1 }, { 3, 3 }, { -3, 3 },
	{ 2, 4 }, { -2, 4 }, { 4, 2 }, { -4, 2 }, { 0, 5 }, { 3, 4 }, { -3, 4 }, { 4, 3 }, { -4, 3 }, { 5, 0 },
	{ 1, 5 }, { -1, 5 }, { 5, 1 }, { -5, 1 }, { 2, 5 }, { -2, 5 }, { 5, 2 }, { -5, 2 }, { 4, 4 }, { -4, 4 },
	{ 3, 5 }, { -3, 5 }, { 5, 3 }, { -5, 3 }, { 0, 6 }, { 6, 0 }, { 1, 6 }, { -1, 6 }, { 6, 1 }, { -6, 1 },
	{ 2, 6 }, { -2, 6 }, { 6, 2 }, { -6, 2 }, { 4, 5 }, { -4, 5 }, { 5, 4 }, { -5, 4 }, { 3, 6 }, { -3, 6 },
	{ 6, 3 }, { -6, 3 }, { 0, 7 }, { 7, 0 }, { 1, 7 }, { -1, 7 }, { 5, 5 }, { -5, 5 }, { 7, 1 }, { -7, 1 },
	{ 4, 6 }, { -4, 6 }, { 6, 4 }, { -6, 4 }, { 2, 7 }, { -2, 7 }, { 7, 2 }, { -7, 2 }, { 3, 7 }, { -3, 7 },
	{ 7, 3 }, { -7, 3 }, { 5, 6 }, { -5, 6 }, { 6, 5 }, { -6, 5 }, { 8, 0 }, { 4, 7 }, { -4, 7 }, { 7, 4 },
	{ -7, 4 }, { 8, 1 }, { 8, 2 }, { 6, 6 }, { -6, 6 }, { 8, 3 }, { 5, 7 }, { -5, 7 }, { 7, 5 }, { -7, 5 },
	{ 8, 4 }, { 6, 7 }, { -6, 7 }, { 7, 6 }, { -7, 6 }, { 8, 5 }, { 7, 7 }, { -7, 7 }, { 8, 6 }, { 8, 7 }
};

bool media::webp_is ( const uint8_t* data, int64_t size ) {
	return size > 20 && data [ 0 ] == 'R' && data [ 1 ] == 'I' && data [ 2 ] == 'F' && data [ 3 ] == 'F' && data [ 8 ] == 'W' && data [ 9 ] == 'E' && data [ 10 ] == 'B' && data [ 11 ] == 'P';
}

void media::webp_code_build ( webp_code& code, const uint8_t* lengths, int32_t count ) {
	uint16_t starts [ 16 ] = { };
	int32_t used = 0;

	code.only = -1;
	code.symbols.clear ( );

	for ( int32_t i = 0; i < 16; i++ )
		code.counts [ i ] = 0;

	for ( int32_t i = 0; i < count; i++ ) {
		if ( !lengths [ i ] )
			continue;

		code.counts [ lengths [ i ] ]++;
		code.only = i;
		used++;
	}

	if ( used != 1 )
		code.only = used ? -1 : 0;

	for ( int32_t i = 1; i < 16; i++ )
		starts [ i ] = static_cast < uint16_t > ( starts [ i - 1 ] + code.counts [ i - 1 ] );

	code.symbols.resize ( used );

	for ( int32_t i = 0; i < count; i++ )
		if ( lengths [ i ] )
			code.symbols [ starts [ lengths [ i ] ]++ ] = static_cast < uint16_t > ( i );
}

int32_t media::webp_code_take ( bit_reader& from, const webp_code& code ) {
	int32_t held = 0;
	int32_t first = 0;
	int32_t index = 0;

	if ( code.only >= 0 )
		return code.only;

	for ( int32_t length = 1; length < 16; length++ ) {
		held |= static_cast < int32_t > ( bits_take ( from, 1 ) );

		if ( from.failed )
			return -1;

		int32_t count = code.counts [ length ];

		if ( held - count < first )
			return code.symbols [ index + ( held - first ) ];

		index += count;
		first = ( first + count ) << 1;
		held <<= 1;
	}

	from.failed = true;

	return -1;
}

bool media::webp_code_read ( bit_reader& from, int32_t alphabet, webp_code& code ) {
	base::list < uint8_t > lengths;
	webp_code shorts;
	uint8_t few [ 19 ] = { };

	lengths.resize ( alphabet );

	for ( int32_t i = 0; i < alphabet; i++ )
		lengths [ i ] = 0;

	if ( bits_take ( from, 1 ) ) {
		int32_t count = static_cast < int32_t > ( bits_take ( from, 1 ) ) + 1;
		int32_t first = static_cast < int32_t > ( bits_take ( from, bits_take ( from, 1 ) ? 8 : 1 ) );
		int32_t second = count == 2 ? static_cast < int32_t > ( bits_take ( from, 8 ) ) : first;

		if ( from.failed || first >= alphabet || second >= alphabet )
			return false;

		lengths [ first ] = 1;
		lengths [ second ] = 1;
		webp_code_build ( code, lengths.data ( ), alphabet );

		return true;
	}

	int32_t given = 4 + static_cast < int32_t > ( bits_take ( from, 4 ) );

	for ( int32_t i = 0; i < given; i++ )
		few [ webp_length_order [ i ] ] = static_cast < uint8_t > ( bits_take ( from, 3 ) );

	webp_code_build ( shorts, few, 19 );

	int32_t limit = alphabet;

	if ( bits_take ( from, 1 ) ) {
		int32_t wide = 2 + 2 * static_cast < int32_t > ( bits_take ( from, 3 ) );

		limit = 2 + static_cast < int32_t > ( bits_take ( from, wide ) );
	}

	if ( from.failed || limit > alphabet )
		return false;

	int32_t before = 8;

	for ( int32_t at = 0; at < alphabet && limit > 0; limit-- ) {
		int32_t symbol = webp_code_take ( from, shorts );

		if ( symbol < 0 || from.failed )
			return false;

		if ( symbol < 16 ) {
			lengths [ at++ ] = static_cast < uint8_t > ( symbol );

			if ( symbol )
				before = symbol;

			continue;
		}

		int32_t run = symbol == 16 ? 3 + static_cast < int32_t > ( bits_take ( from, 2 ) ) : symbol == 17 ? 3 + static_cast < int32_t > ( bits_take ( from, 3 ) ) : 11 + static_cast < int32_t > ( bits_take ( from, 7 ) );

		if ( at + run > alphabet )
			return false;

		for ( int32_t i = 0; i < run; i++ )
			lengths [ at++ ] = static_cast < uint8_t > ( symbol == 16 ? before : 0 );
	}

	webp_code_build ( code, lengths.data ( ), alphabet );

	return !from.failed;
}

int32_t media::webp_prefix ( bit_reader& from, int32_t prefix ) {
	if ( prefix < 4 )
		return prefix + 1;

	int32_t extra = ( prefix - 2 ) >> 1;
	int32_t start = ( 2 + ( prefix & 1 ) ) << extra;

	return start + static_cast < int32_t > ( bits_take ( from, extra ) ) + 1;
}

uint32_t media::webp_add ( uint32_t a, uint32_t b ) {
	return ( ( ( a & 0xFF00FF00u ) + ( b & 0xFF00FF00u ) ) & 0xFF00FF00u ) | ( ( ( a & 0x00FF00FFu ) + ( b & 0x00FF00FFu ) ) & 0x00FF00FFu );
}

uint32_t media::webp_average ( uint32_t a, uint32_t b ) {
	return ( ( ( a ^ b ) & 0xFEFEFEFEu ) >> 1 ) + ( a & b );
}

uint32_t media::webp_select ( uint32_t left, uint32_t top, uint32_t corner ) {
	int32_t to_left = 0;
	int32_t to_top = 0;

	for ( int32_t shift = 0; shift < 32; shift += 8 ) {
		int32_t l = static_cast < int32_t > ( ( left >> shift ) & 255 );
		int32_t t = static_cast < int32_t > ( ( top >> shift ) & 255 );
		int32_t c = static_cast < int32_t > ( ( corner >> shift ) & 255 );

		to_left += t > c ? t - c : c - t;
		to_top += l > c ? l - c : c - l;
	}

	return to_left < to_top ? left : top;
}

uint32_t media::webp_clamp_full ( uint32_t left, uint32_t top, uint32_t corner ) {
	uint32_t made = 0;

	for ( int32_t shift = 0; shift < 32; shift += 8 ) {
		int32_t value = static_cast < int32_t > ( ( left >> shift ) & 255 ) + static_cast < int32_t > ( ( top >> shift ) & 255 ) - static_cast < int32_t > ( ( corner >> shift ) & 255 );

		made |= static_cast < uint32_t > ( base::clamp ( value, 0, 255 ) ) << shift;
	}

	return made;
}

uint32_t media::webp_clamp_half ( uint32_t mean, uint32_t corner ) {
	uint32_t made = 0;

	for ( int32_t shift = 0; shift < 32; shift += 8 ) {
		int32_t a = static_cast < int32_t > ( ( mean >> shift ) & 255 );
		int32_t b = static_cast < int32_t > ( ( corner >> shift ) & 255 );

		made |= static_cast < uint32_t > ( base::clamp ( a + ( a - b ) / 2, 0, 255 ) ) << shift;
	}

	return made;
}

uint32_t media::webp_predict ( int32_t mode, uint32_t left, uint32_t top, uint32_t corner, uint32_t right ) {
	if ( mode == 1 )
		return left;

	if ( mode == 2 )
		return top;

	if ( mode == 3 )
		return right;

	if ( mode == 4 )
		return corner;

	if ( mode == 5 )
		return webp_average ( webp_average ( left, right ), top );

	if ( mode == 6 )
		return webp_average ( left, corner );

	if ( mode == 7 )
		return webp_average ( left, top );

	if ( mode == 8 )
		return webp_average ( corner, top );

	if ( mode == 9 )
		return webp_average ( top, right );

	if ( mode == 10 )
		return webp_average ( webp_average ( left, corner ), webp_average ( top, right ) );

	if ( mode == 11 )
		return webp_select ( left, top, corner );

	if ( mode == 12 )
		return webp_clamp_full ( left, top, corner );

	if ( mode == 13 )
		return webp_clamp_half ( webp_average ( left, top ), corner );

	return 0xFF000000u;
}

bool media::webp_image ( bit_reader& from, int32_t width, int32_t height, bool top, base::list < uint32_t >& out ) {
	base::list < uint32_t > which;
	base::list < uint32_t > recent;
	base::list < webp_group > groups;
	int32_t recent_bits = 0;
	int32_t group_bits = 0;
	int32_t group_width = 0;
	int32_t group_count = 1;

	if ( bits_take ( from, 1 ) ) {
		recent_bits = static_cast < int32_t > ( bits_take ( from, 4 ) );

		if ( recent_bits < 1 || recent_bits > 11 )
			return false;

		recent.resize ( 1 << recent_bits );

		for ( uint32_t& each : recent )
			each = 0;
	}

	if ( top && bits_take ( from, 1 ) ) {
		group_bits = static_cast < int32_t > ( bits_take ( from, 3 ) ) + 2;
		group_width = ( width + ( 1 << group_bits ) - 1 ) >> group_bits;

		if ( !webp_image ( from, group_width, ( height + ( 1 << group_bits ) - 1 ) >> group_bits, false, which ) )
			return false;

		for ( uint32_t& each : which ) {
			each = ( each >> 8 ) & 0xFFFFu;
			group_count = base::most ( group_count, static_cast < int32_t > ( each ) + 1 );
		}
	}

	groups.resize ( group_count );

	for ( webp_group& each : groups )
		for ( int32_t part = 0; part < 5; part++ )
			if ( !webp_code_read ( from, part == 0 ? 280 + ( recent_bits ? 1 << recent_bits : 0 ) : part == 4 ? 40 : 256, each.codes [ part ] ) )
				return false;

	int32_t total = width * height;

	out.resize ( total );

	for ( int32_t at = 0; at < total; ) {
		int32_t x = at % width;
		int32_t y = at / width;
		const webp_group& group = groups [ which.empty ( ) ? 0 : static_cast < int32_t > ( which [ ( y >> group_bits ) * group_width + ( x >> group_bits ) ] ) ];
		int32_t symbol = webp_code_take ( from, group.codes [ 0 ] );

		if ( symbol < 0 || from.failed )
			return false;

		if ( symbol < 256 ) {
			uint32_t red = static_cast < uint32_t > ( webp_code_take ( from, group.codes [ 1 ] ) );
			uint32_t blue = static_cast < uint32_t > ( webp_code_take ( from, group.codes [ 2 ] ) );
			uint32_t alpha = static_cast < uint32_t > ( webp_code_take ( from, group.codes [ 3 ] ) );

			if ( from.failed )
				return false;

			uint32_t pixel = ( alpha << 24 ) | ( red << 16 ) | ( static_cast < uint32_t > ( symbol ) << 8 ) | blue;

			out [ at++ ] = pixel;

			if ( recent_bits )
				recent [ static_cast < int32_t > ( ( 0x1E35A7BDu * pixel ) >> ( 32 - recent_bits ) ) ] = pixel;
		} else if ( symbol < 280 ) {
			int32_t length = webp_prefix ( from, symbol - 256 );
			int32_t far_symbol = webp_code_take ( from, group.codes [ 4 ] );

			if ( far_symbol < 0 || from.failed )
				return false;

			int32_t far = webp_prefix ( from, far_symbol );

			if ( far > 120 )
				far -= 120;
			else
				far = base::most ( 1, webp_near [ far - 1 ] [ 0 ] + webp_near [ far - 1 ] [ 1 ] * width );

			if ( from.failed || far > at || length > total - at )
				return false;

			for ( int32_t i = 0; i < length; i++, at++ ) {
				uint32_t pixel = out [ at - far ];

				out [ at ] = pixel;

				if ( recent_bits )
					recent [ static_cast < int32_t > ( ( 0x1E35A7BDu * pixel ) >> ( 32 - recent_bits ) ) ] = pixel;
			}
		} else {
			if ( symbol - 280 >= recent.count ( ) )
				return false;

			out [ at++ ] = recent [ symbol - 280 ];
		}
	}

	return !from.failed;
}

void media::webp_undo ( const webp_change& change, int32_t height, base::list < uint32_t >& pixels ) {
	int32_t width = change.width;
	int32_t blocks = ( width + ( 1 << change.bits ) - 1 ) >> change.bits;

	if ( change.kind == 2 ) {
		for ( uint32_t& each : pixels ) {
			uint32_t green = ( each >> 8 ) & 255;

			each = ( each & 0xFF00FF00u ) | ( ( ( ( each >> 16 ) + green ) & 255 ) << 16 ) | ( ( each + green ) & 255 );
		}

		return;
	}

	if ( change.kind == 3 ) {
		base::list < uint32_t > spread;
		int32_t each_bits = 8 >> change.bits;

		spread.resize ( width * height );

		for ( int32_t y = 0; y < height; y++ ) {
			for ( int32_t x = 0; x < width; x++ ) {
				uint32_t packed = ( pixels [ y * blocks + ( x >> change.bits ) ] >> 8 ) & 255;
				int32_t index = static_cast < int32_t > ( ( packed >> ( ( x & ( ( 1 << change.bits ) - 1 ) ) * each_bits ) ) & ( ( 1u << each_bits ) - 1u ) );

				spread [ y * width + x ] = index < change.data.count ( ) ? change.data [ index ] : 0;
			}
		}

		pixels = static_cast < base::list < uint32_t >&& > ( spread );

		return;
	}

	for ( int32_t y = 0; y < height; y++ ) {
		for ( int32_t x = 0; x < width; x++ ) {
			int32_t at = y * width + x;
			uint32_t guide = change.data [ ( y >> change.bits ) * blocks + ( x >> change.bits ) ];

			if ( change.kind == 1 ) {
				uint32_t pixel = pixels [ at ];
				int32_t green = static_cast < int8_t > ( ( pixel >> 8 ) & 255 );
				int32_t red = static_cast < int32_t > ( ( pixel >> 16 ) & 255 ) + ( ( static_cast < int8_t > ( guide & 255 ) * green ) >> 5 );
				int32_t blue = static_cast < int32_t > ( pixel & 255 ) + ( ( static_cast < int8_t > ( ( guide >> 8 ) & 255 ) * green ) >> 5 );

				blue += ( static_cast < int8_t > ( ( guide >> 16 ) & 255 ) * static_cast < int8_t > ( red & 255 ) ) >> 5;
				pixels [ at ] = ( pixel & 0xFF00FF00u ) | ( static_cast < uint32_t > ( red & 255 ) << 16 ) | static_cast < uint32_t > ( blue & 255 );

				continue;
			}

			uint32_t guess = 0xFF000000u;

			if ( y == 0 && x > 0 )
				guess = pixels [ at - 1 ];
			else if ( y > 0 && x == 0 )
				guess = pixels [ at - width ];
			else if ( y > 0 )
				guess = webp_predict ( static_cast < int32_t > ( ( guide >> 8 ) & 15 ), pixels [ at - 1 ], pixels [ at - width ], pixels [ at - width - 1 ], pixels [ at - width + 1 ] );

			pixels [ at ] = webp_add ( pixels [ at ], guess );
		}
	}
}

bool media::webp_read ( const uint8_t* data, int64_t size, picture& out ) {
	base::list < webp_change > changes;
	base::list < uint32_t > pixels;
	bit_reader from;
	int64_t at = 12;
	int64_t body = 0;
	int32_t seen = 0;

	if ( !webp_is ( data, size ) )
		return false;

	while ( at + 8 <= size ) {
		int64_t bytes = static_cast < int64_t > ( data [ at + 4 ] ) | ( static_cast < int64_t > ( data [ at + 5 ] ) << 8 ) | ( static_cast < int64_t > ( data [ at + 6 ] ) << 16 ) | ( static_cast < int64_t > ( data [ at + 7 ] ) << 24 );

		if ( data [ at ] == 'V' && data [ at + 1 ] == 'P' && data [ at + 2 ] == '8' && data [ at + 3 ] == 'L' && at + 8 + bytes <= size && bytes > 5 ) {
			body = at + 8;
			from.size = bytes - 1;

			break;
		}

		at += 8 + bytes + ( bytes & 1 );
	}

	if ( !body || data [ body ] != 0x2F )
		return false;

	from.data = data + body + 1;

	int32_t width = static_cast < int32_t > ( bits_take ( from, 14 ) ) + 1;
	int32_t height = static_cast < int32_t > ( bits_take ( from, 14 ) ) + 1;
	bool clear = bits_take ( from, 1 ) != 0;
	int32_t across = width;

	if ( bits_take ( from, 3 ) != 0 || from.failed )
		return false;

	while ( bits_take ( from, 1 ) ) {
		webp_change& made = changes.emplace ( );

		made.kind = static_cast < int32_t > ( bits_take ( from, 2 ) );
		made.width = across;

		if ( from.failed || ( seen & ( 1 << made.kind ) ) )
			return false;

		seen |= 1 << made.kind;

		if ( made.kind < 2 ) {
			made.bits = static_cast < int32_t > ( bits_take ( from, 3 ) ) + 2;

			if ( !webp_image ( from, ( across + ( 1 << made.bits ) - 1 ) >> made.bits, ( height + ( 1 << made.bits ) - 1 ) >> made.bits, false, made.data ) )
				return false;
		} else if ( made.kind == 3 ) {
			int32_t colors = static_cast < int32_t > ( bits_take ( from, 8 ) ) + 1;

			if ( !webp_image ( from, colors, 1, false, made.data ) )
				return false;

			for ( int32_t i = 1; i < colors; i++ )
				made.data [ i ] = webp_add ( made.data [ i ], made.data [ i - 1 ] );

			made.bits = colors <= 2 ? 3 : colors <= 4 ? 2 : colors <= 16 ? 1 : 0;
			across = ( across + ( 1 << made.bits ) - 1 ) >> made.bits;
		}
	}

	if ( from.failed || !webp_image ( from, across, height, true, pixels ) )
		return false;

	for ( int32_t i = changes.count ( ) - 1; i >= 0; i-- )
		webp_undo ( changes [ i ], height, pixels );

	if ( pixels.count ( ) != width * height )
		return false;

	out.width = width;
	out.height = height;
	out.rgba.resize ( width * height * 4 );

	for ( int32_t i = 0; i < width * height; i++ ) {
		out.rgba [ i * 4 ] = static_cast < uint8_t > ( pixels [ i ] >> 16 );
		out.rgba [ i * 4 + 1 ] = static_cast < uint8_t > ( pixels [ i ] >> 8 );
		out.rgba [ i * 4 + 2 ] = static_cast < uint8_t > ( pixels [ i ] );
		out.rgba [ i * 4 + 3 ] = clear ? static_cast < uint8_t > ( pixels [ i ] >> 24 ) : 255;
	}

	return true;
}

bool media::webp_write ( const picture& from, base::list < uint8_t >& out ) {
	base::list < uint8_t > body;
	bit_writer to;

	if ( from.width < 1 || from.height < 1 || from.width > webp_side_limit || from.height > webp_side_limit || from.rgba.count ( ) < from.width * from.height * 4 )
		return false;

	body.push ( 0x2F );
	to.out = &body;
	bits_put ( to, static_cast < uint32_t > ( from.width - 1 ), 14 );
	bits_put ( to, static_cast < uint32_t > ( from.height - 1 ), 14 );
	bits_put ( to, 1, 1 );
	bits_put ( to, 0, 3 );
	bits_put ( to, 0, 3 );

	for ( int32_t part = 0; part < 4; part++ ) {
		bits_put ( to, 0, 1 );
		bits_put ( to, 8, 4 );

		for ( int32_t i = 0; i < 12; i++ )
			bits_put ( to, i == 2 || i == 11 ? 1 : 0, 3 );

		bits_put ( to, 0, 1 );

		for ( int32_t i = 0; i < ( part ? 256 : 280 ); i++ )
			bits_put ( to, i < 256 ? 1 : 0, 1 );
	}

	bits_put ( to, 1, 4 );

	for ( int32_t i = 0; i < from.width * from.height; i++ ) {
		const uint8_t* pixel = from.rgba.data ( ) + i * 4;

		bits_code ( to, pixel [ 1 ], 8 );
		bits_code ( to, pixel [ 0 ], 8 );
		bits_code ( to, pixel [ 2 ], 8 );
		bits_code ( to, pixel [ 3 ], 8 );
	}

	bits_flush ( to );

	uint32_t bytes = static_cast < uint32_t > ( body.count ( ) );
	uint32_t whole = 12 + bytes + ( bytes & 1 );
	const char* head = "RIFF";
	const char* kind = "WEBPVP8L";

	out.clear ( );

	for ( int32_t i = 0; i < 4; i++ )
		out.push ( static_cast < uint8_t > ( head [ i ] ) );

	for ( int32_t i = 0; i < 4; i++ )
		out.push ( static_cast < uint8_t > ( whole >> ( i * 8 ) ) );

	for ( int32_t i = 0; i < 8; i++ )
		out.push ( static_cast < uint8_t > ( kind [ i ] ) );

	for ( int32_t i = 0; i < 4; i++ )
		out.push ( static_cast < uint8_t > ( bytes >> ( i * 8 ) ) );

	for ( int32_t i = 0; i < body.count ( ); i++ )
		out.push ( body [ i ] );

	if ( bytes & 1 )
		out.push ( 0 );

	return true;
}