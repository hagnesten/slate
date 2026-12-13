#include "media/images/webp/webp.h"
#include "media/video/vp8/vp8.h"
#include "base/memory/memory.h"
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

int64_t media::webp_chunk_size ( const uint8_t* at ) {
	return static_cast < int64_t > ( at [ 4 ] ) | ( static_cast < int64_t > ( at [ 5 ] ) << 8 ) | ( static_cast < int64_t > ( at [ 6 ] ) << 16 ) | ( static_cast < int64_t > ( at [ 7 ] ) << 24 );
}

bool media::webp_named ( const uint8_t* at, const char* name ) {
	return at [ 0 ] == name [ 0 ] && at [ 1 ] == name [ 1 ] && at [ 2 ] == name [ 2 ] && at [ 3 ] == name [ 3 ];
}

bool media::webp_lossless ( const uint8_t* body, int64_t bytes, picture& out ) {
	base::list < uint32_t > pixels;
	bit_reader from;

	if ( bytes < 5 || body [ 0 ] != 0x2F )
		return false;

	from.data = body + 1;
	from.size = bytes - 1;

	int32_t width = static_cast < int32_t > ( bits_take ( from, 14 ) ) + 1;
	int32_t height = static_cast < int32_t > ( bits_take ( from, 14 ) ) + 1;
	bool clear = bits_take ( from, 1 ) != 0;

	if ( bits_take ( from, 3 ) != 0 || from.failed || !webp_stream ( from, width, height, pixels ) )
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

bool media::webp_alpha ( const uint8_t* body, int64_t bytes, int32_t width, int32_t height, uint8_t* alpha ) {
	if ( bytes < 1 )
		return false;

	int32_t packing = body [ 0 ] & 3;
	int32_t filter = ( body [ 0 ] >> 2 ) & 3;

	if ( packing == 0 ) {
		if ( bytes - 1 < static_cast < int64_t > ( width ) * height )
			return false;

		base::copy ( alpha, body + 1, static_cast < size_t > ( width * height ) );
	} else if ( packing == 1 ) {
		base::list < uint32_t > pixels;
		bit_reader from;

		from.data = body + 1;
		from.size = bytes - 1;

		if ( !webp_stream ( from, width, height, pixels ) )
			return false;

		for ( int32_t i = 0; i < width * height; i++ )
			alpha [ i ] = static_cast < uint8_t > ( pixels [ i ] >> 8 );
	} else {
		return false;
	}

	for ( int32_t y = 0; y < height && filter != 0; y++ ) {
		for ( int32_t x = 0; x < width; x++ ) {
			uint8_t* at = alpha + y * width + x;
			int32_t left = x > 0 ? at [ -1 ] : y > 0 ? at [ -width ] : 0;
			int32_t top = y > 0 ? at [ -width ] : left;
			int32_t corner = x > 0 && y > 0 ? at [ -width - 1 ] : top;
			int32_t guess = filter == 1 ? ( x > 0 || y == 0 ? left : top ) : filter == 2 ? ( y > 0 ? top : left ) : ( x > 0 && y > 0 ? base::clamp ( left + top - corner, 0, 255 ) : x > 0 ? left : top );

			if ( x == 0 && y == 0 )
				guess = 0;

			*at = static_cast < uint8_t > ( *at + guess );
		}
	}

	return true;
}

bool media::webp_lossy ( const uint8_t* body, int64_t bytes, const uint8_t* alpha, int64_t alpha_bytes, picture& out ) {
	vp8_picture decoded;

	if ( !vp8_decode ( body, bytes, decoded ) )
		return false;

	out.width = decoded.width;
	out.height = decoded.height;
	out.rgba.resize ( decoded.width * decoded.height * 4 );
	vp8_to_rgba ( decoded, out.rgba.data ( ) );

	if ( !alpha )
		return true;

	base::list < uint8_t > plane;

	plane.resize ( decoded.width * decoded.height );

	if ( !webp_alpha ( alpha, alpha_bytes, decoded.width, decoded.height, plane.data ( ) ) )
		return false;

	for ( int32_t i = 0; i < decoded.width * decoded.height; i++ )
		out.rgba [ i * 4 + 3 ] = plane [ i ];

	return true;
}

bool media::webp_frame ( const uint8_t* data, int64_t at, int64_t end, picture& out ) {
	const uint8_t* alpha = nullptr;
	int64_t alpha_bytes = 0;

	while ( at + 8 <= end ) {
		int64_t bytes = webp_chunk_size ( data + at );

		if ( bytes < 0 || at + 8 + bytes > end )
			return false;

		if ( webp_named ( data + at, "ALPH" ) ) {
			alpha = data + at + 8;
			alpha_bytes = bytes;
		}

		if ( webp_named ( data + at, "VP8L" ) )
			return webp_lossless ( data + at + 8, bytes, out );

		if ( webp_named ( data + at, "VP8 " ) )
			return webp_lossy ( data + at + 8, bytes, alpha, alpha_bytes, out );

		if ( webp_named ( data + at, "ANMF" ) && bytes > 16 )
			return webp_frame ( data, at + 8 + 16, at + 8 + bytes, out );

		at += 8 + bytes + ( bytes & 1 );
	}

	return false;
}

bool media::webp_read ( const uint8_t* data, int64_t size, picture& out ) {
	if ( !webp_is ( data, size ) )
		return false;

	return webp_frame ( data, 12, size, out );
}

bool media::webp_stream ( bit_reader& from, int32_t width, int32_t height, base::list < uint32_t >& pixels ) {
	base::list < webp_change > changes;
	int32_t across = width;
	int32_t seen = 0;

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

	return pixels.count ( ) == width * height;
}

const uint8_t media::webp_tried_modes [ 6 ] = { 1, 2, 5, 11, 12, 13 };

uint32_t media::webp_sub ( uint32_t a, uint32_t b ) {
	return ( ( ( a | 0x00FF00FFu ) - ( b & 0xFF00FF00u ) ) & 0xFF00FF00u ) | ( ( ( a | 0xFF00FF00u ) - ( b & 0x00FF00FFu ) ) & 0x00FF00FFu );
}

int32_t media::webp_weight ( uint32_t rest ) {
	int32_t sum = 0;

	for ( int32_t shift = 0; shift < 32; shift += 8 ) {
		int32_t value = static_cast < int32_t > ( ( rest >> shift ) & 255 );

		sum += value < 128 ? value : 256 - value;
	}

	return sum;
}

void media::webp_lengths ( const uint32_t* counts, int32_t size, int32_t limit, uint8_t* lengths ) {
	base::list < uint64_t > weights;
	base::list < int32_t > parents;
	base::list < uint8_t > open;
	int32_t used = 0;
	int32_t only = 0;

	for ( int32_t i = 0; i < size; i++ ) {
		lengths [ i ] = 0;

		if ( counts [ i ] ) {
			used++;
			only = i;
		}
	}

	if ( used == 1 )
		lengths [ only ] = 1;

	if ( used < 2 )
		return;

	for ( uint64_t floor = 1; ; floor *= 2 ) {
		int32_t deepest = 0;

		weights.clear ( );
		parents.clear ( );
		open.clear ( );

		for ( int32_t i = 0; i < size; i++ ) {
			weights.push ( counts [ i ] ? base::most ( static_cast < uint64_t > ( counts [ i ] ), floor ) : 0 );
			parents.push ( -1 );
			open.push ( counts [ i ] ? 1 : 0 );
		}

		for ( int32_t left = used; left > 1; left-- ) {
			int32_t first = -1;
			int32_t second = -1;

			for ( int32_t i = 0; i < weights.count ( ); i++ ) {
				if ( !open [ i ] )
					continue;

				if ( first < 0 || weights [ i ] < weights [ first ] ) {
					second = first;
					first = i;
				} else if ( second < 0 || weights [ i ] < weights [ second ] ) {
					second = i;
				}
			}

			open [ first ] = 0;
			open [ second ] = 0;
			parents [ first ] = weights.count ( );
			parents [ second ] = weights.count ( );
			weights.push ( weights [ first ] + weights [ second ] );
			parents.push ( -1 );
			open.push ( 1 );
		}

		for ( int32_t i = 0; i < size; i++ ) {
			int32_t depth = 0;

			for ( int32_t at = i; counts [ i ] && parents [ at ] >= 0; at = parents [ at ] )
				depth++;

			lengths [ i ] = static_cast < uint8_t > ( base::least ( depth, 255 ) );
			deepest = base::most ( deepest, depth );
		}

		if ( deepest <= limit )
			return;
	}
}

void media::webp_codes ( const uint8_t* lengths, int32_t size, uint16_t* codes ) {
	int32_t counts [ 17 ] = { };
	int32_t next [ 17 ] = { };

	for ( int32_t i = 0; i < size; i++ )
		counts [ lengths [ i ] ]++;

	counts [ 0 ] = 0;

	for ( int32_t i = 1; i < 17; i++ )
		next [ i ] = ( next [ i - 1 ] + counts [ i - 1 ] ) << 1;

	for ( int32_t i = 0; i < size; i++ )
		codes [ i ] = lengths [ i ] ? static_cast < uint16_t > ( next [ lengths [ i ] ]++ ) : 0;
}

void media::webp_put_code ( bit_writer& to, const uint32_t* counts, int32_t size, uint8_t* lengths, uint16_t* codes ) {
	uint32_t seen [ 19 ] = { };
	uint8_t short_lengths [ 19 ] = { };
	uint16_t short_codes [ 19 ] = { };
	int32_t used = 0;
	int32_t only = 0;
	int32_t kinds = 0;

	for ( int32_t i = 0; i < size; i++ ) {
		if ( counts [ i ] ) {
			used++;
			only = i;
		}
	}

	if ( used < 2 && only < 256 ) {
		for ( int32_t i = 0; i < size; i++ )
			lengths [ i ] = 0;

		bits_put ( to, 1, 2 );
		bits_put ( to, only > 1 ? 1 : 0, 1 );
		bits_put ( to, static_cast < uint32_t > ( only ), only > 1 ? 8 : 1 );

		return;
	}

	webp_lengths ( counts, size, 15, lengths );
	webp_codes ( lengths, size, codes );

	for ( int32_t i = 0; i < size; i++ )
		seen [ lengths [ i ] ]++;

	for ( int32_t i = 0; i < 16; i++ )
		kinds += seen [ i ] ? 1 : 0;

	if ( kinds < 2 )
		seen [ seen [ 0 ] ? 1 : 0 ] = 1;

	webp_lengths ( seen, 19, 7, short_lengths );
	webp_codes ( short_lengths, 19, short_codes );
	bits_put ( to, 0, 1 );
	bits_put ( to, 15, 4 );

	for ( int32_t i = 0; i < 19; i++ )
		bits_put ( to, short_lengths [ webp_length_order [ i ] ], 3 );

	bits_put ( to, 0, 1 );

	for ( int32_t i = 0; i < size; i++ )
		bits_code ( to, short_codes [ lengths [ i ] ], short_lengths [ lengths [ i ] ] );
}

void media::webp_put_image ( bit_writer& to, const uint32_t* pixels, int32_t count, bool top ) {
	base::list < uint32_t > counts;
	uint8_t lengths [ 4 ] [ 280 ];
	uint16_t codes [ 4 ] [ 280 ];
	const int32_t shifts [ 4 ] = { 8, 16, 0, 24 };

	counts.resize ( 4 * 280 );

	for ( uint32_t& each : counts )
		each = 0;

	for ( int32_t pass = 0; pass < 2; pass++ ) {
		if ( pass ) {
			bits_put ( to, 0, top ? 2 : 1 );

			for ( int32_t part = 0; part < 4; part++ )
				webp_put_code ( to, counts.data ( ) + part * 280, part ? 256 : 280, lengths [ part ], codes [ part ] );

			bits_put ( to, 9, 4 );
		}

		for ( int32_t i = 0; i < count; ) {
			int32_t run = 0;

			while ( i > 0 && run < webp_run_limit && i + run < count && pixels [ i + run ] == pixels [ i - 1 ] )
				run++;

			if ( run >= webp_run_least ) {
				int32_t symbol = run - 1;
				int32_t extra = 0;
				int32_t spare = 0;

				if ( run > 4 ) {
					int32_t high = 0;

					while ( ( ( run - 1 ) >> ( high + 1 ) ) > 0 )
						high++;

					extra = high - 1;
					spare = ( run - 1 ) & ( ( 1 << extra ) - 1 );
					symbol = 2 * high + ( ( ( run - 1 ) >> extra ) & 1 );
				}

				if ( !pass )
					counts [ 256 + symbol ]++;
				else if ( lengths [ 0 ] [ 256 + symbol ] )
					bits_code ( to, codes [ 0 ] [ 256 + symbol ], lengths [ 0 ] [ 256 + symbol ] );

				if ( pass )
					bits_put ( to, static_cast < uint32_t > ( spare ), extra );

				i += run;

				continue;
			}

			for ( int32_t part = 0; part < 4; part++ ) {
				int32_t value = static_cast < int32_t > ( ( pixels [ i ] >> shifts [ part ] ) & 255 );

				if ( !pass )
					counts [ part * 280 + value ]++;
				else if ( lengths [ part ] [ value ] )
					bits_code ( to, codes [ part ] [ value ], lengths [ part ] [ value ] );
			}

			i++;
		}
	}
}

bool media::webp_write ( const picture& from, base::list < uint8_t >& out ) {
	base::list < uint8_t > body;
	base::list < uint32_t > plain;
	base::list < uint32_t > rest;
	base::list < uint32_t > modes;
	bit_writer to;

	if ( from.width < 1 || from.height < 1 || from.width > webp_side_limit || from.height > webp_side_limit || from.rgba.count ( ) < from.width * from.height * 4 )
		return false;

	int32_t width = from.width;
	int32_t height = from.height;
	int32_t side = 1 << webp_block_bits;
	int32_t across = ( width + side - 1 ) >> webp_block_bits;
	int32_t down = ( height + side - 1 ) >> webp_block_bits;

	plain.resize ( width * height );
	rest.resize ( width * height );
	modes.resize ( across * down );

	for ( int32_t i = 0; i < width * height; i++ ) {
		const uint8_t* pixel = from.rgba.data ( ) + i * 4;
		uint32_t green = pixel [ 1 ];

		plain [ i ] = ( static_cast < uint32_t > ( pixel [ 3 ] ) << 24 ) | ( ( ( pixel [ 0 ] - green ) & 255 ) << 16 ) | ( green << 8 ) | ( ( pixel [ 2 ] - green ) & 255 );
	}

	for ( int32_t block_y = 0; block_y < down; block_y++ ) {
		for ( int32_t block_x = 0; block_x < across; block_x++ ) {
			int32_t best = 0;
			int64_t least = -1;

			for ( int32_t tried = 0; tried < 6; tried++ ) {
				int64_t cost = 0;

				for ( int32_t y = block_y * side; y < base::least ( height, ( block_y + 1 ) * side ); y++ ) {
					for ( int32_t x = block_x * side; x < base::least ( width, ( block_x + 1 ) * side ); x++ ) {
						int32_t at = y * width + x;

						if ( y > 0 && x > 0 )
							cost += webp_weight ( webp_sub ( plain [ at ], webp_predict ( webp_tried_modes [ tried ], plain [ at - 1 ], plain [ at - width ], plain [ at - width - 1 ], plain [ at - width + 1 ] ) ) );
					}
				}

				if ( least < 0 || cost < least ) {
					least = cost;
					best = webp_tried_modes [ tried ];
				}
			}

			modes [ block_y * across + block_x ] = 0xFF000000u | ( static_cast < uint32_t > ( best ) << 8 );
		}
	}

	for ( int32_t y = 0; y < height; y++ ) {
		for ( int32_t x = 0; x < width; x++ ) {
			int32_t at = y * width + x;
			uint32_t guess = 0xFF000000u;

			if ( y == 0 && x > 0 )
				guess = plain [ at - 1 ];
			else if ( y > 0 && x == 0 )
				guess = plain [ at - width ];
			else if ( y > 0 )
				guess = webp_predict ( static_cast < int32_t > ( ( modes [ ( y >> webp_block_bits ) * across + ( x >> webp_block_bits ) ] >> 8 ) & 15 ), plain [ at - 1 ], plain [ at - width ], plain [ at - width - 1 ], plain [ at - width + 1 ] );

			rest [ at ] = webp_sub ( plain [ at ], guess );
		}
	}

	body.push ( 0x2F );
	to.out = &body;
	bits_put ( to, static_cast < uint32_t > ( width - 1 ), 14 );
	bits_put ( to, static_cast < uint32_t > ( height - 1 ), 14 );
	bits_put ( to, 1, 1 );
	bits_put ( to, 0, 3 );
	bits_put ( to, 1, 1 );
	bits_put ( to, 2, 2 );
	bits_put ( to, 1, 1 );
	bits_put ( to, 0, 2 );
	bits_put ( to, webp_block_bits - 2, 3 );
	webp_put_image ( to, modes.data ( ), modes.count ( ), false );
	bits_put ( to, 0, 1 );
	webp_put_image ( to, rest.data ( ), rest.count ( ), true );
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