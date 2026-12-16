#include "media/images/png/png.h"
#include "media/pack/deflate/deflate.h"

void media::png_number ( base::list < uint8_t >& out, uint32_t value ) {
	for ( int32_t shift = 24; shift >= 0; shift -= 8 )
		out.push ( static_cast < uint8_t > ( value >> shift ) );
}

void media::png_chunk ( base::list < uint8_t >& out, const char* kind, const uint8_t* data, int32_t size ) {
	png_number ( out, static_cast < uint32_t > ( size ) );

	int32_t start = out.count ( );

	for ( int32_t i = 0; i < 4; i++ )
		out.push ( static_cast < uint8_t > ( kind [ i ] ) );

	for ( int32_t i = 0; i < size; i++ )
		out.push ( data [ i ] );

	png_number ( out, crc32 ( out.data ( ) + start, size + 4 ) );
}

bool media::png_write ( const picture& from, bool with_alpha, base::list < uint8_t >& out ) {
	const uint8_t mark [ 8 ] = { 137, 80, 78, 71, 13, 10, 26, 10 };
	int32_t parts = with_alpha ? 4 : 3;

	out.clear ( );

	if ( from.width < 1 || from.height < 1 || from.rgba.count ( ) < from.width * from.height * 4 )
		return false;

	for ( uint8_t byte : mark )
		out.push ( byte );

	base::list < uint8_t > head;

	png_number ( head, static_cast < uint32_t > ( from.width ) );
	png_number ( head, static_cast < uint32_t > ( from.height ) );
	head.push ( 8 );
	head.push ( with_alpha ? 6 : 2 );
	head.push ( 0 );
	head.push ( 0 );
	head.push ( 0 );
	png_chunk ( out, "IHDR", head.data ( ), head.count ( ) );

	base::list < uint8_t > rows;
	base::list < uint8_t > packed;

	rows.reserve ( ( from.width * parts + 1 ) * from.height );

	for ( int32_t y = 0; y < from.height; y++ ) {
		rows.push ( 1 );

		for ( int32_t x = 0; x < from.width; x++ )
			for ( int32_t k = 0; k < parts; k++ ) {
				uint8_t here = from.rgba [ ( y * from.width + x ) * 4 + k ];
				uint8_t left = x > 0 ? from.rgba [ ( y * from.width + x - 1 ) * 4 + k ] : 0;

				rows.push ( static_cast < uint8_t > ( here - left ) );
			}
	}

	zlib_pack ( rows.data ( ), rows.count ( ), packed );
	png_chunk ( out, "IDAT", packed.data ( ), packed.count ( ) );
	png_chunk ( out, "IEND", nullptr, 0 );

	return true;
}

uint8_t media::png_predict ( int32_t left, int32_t above, int32_t corner ) {
	int32_t guess = left + above - corner;
	int32_t by_left = guess > left ? guess - left : left - guess;
	int32_t by_above = guess > above ? guess - above : above - guess;
	int32_t by_corner = guess > corner ? guess - corner : corner - guess;

	return static_cast < uint8_t > ( by_left <= by_above && by_left <= by_corner ? left : by_above <= by_corner ? above : corner );
}

bool media::png_read ( const uint8_t* data, int64_t size, picture& out ) {
	out = picture ( );

	if ( size < 33 || data [ 0 ] != 137 || data [ 1 ] != 80 || data [ 2 ] != 78 || data [ 3 ] != 71 )
		return false;

	base::list < uint8_t > packed;
	base::list < uint8_t > rows;
	uint8_t palette [ 256 * 4 ];
	int32_t depth = 0;
	int32_t kind = 0;
	int32_t interlace = 0;
	int64_t at = 8;

	for ( int32_t i = 0; i < 256 * 4; i++ )
		palette [ i ] = 255;

	while ( at + 12 <= size ) {
		uint32_t length = ( static_cast < uint32_t > ( data [ at ] ) << 24 ) | ( static_cast < uint32_t > ( data [ at + 1 ] ) << 16 ) | ( static_cast < uint32_t > ( data [ at + 2 ] ) << 8 ) | data [ at + 3 ];
		const uint8_t* name = data + at + 4;
		const uint8_t* body = data + at + 8;

		if ( at + 12 + length > size )
			return false;

		if ( name [ 0 ] == 'I' && name [ 1 ] == 'H' && length >= 13 ) {
			out.width = static_cast < int32_t > ( ( static_cast < uint32_t > ( body [ 0 ] ) << 24 ) | ( static_cast < uint32_t > ( body [ 1 ] ) << 16 ) | ( static_cast < uint32_t > ( body [ 2 ] ) << 8 ) | body [ 3 ] );
			out.height = static_cast < int32_t > ( ( static_cast < uint32_t > ( body [ 4 ] ) << 24 ) | ( static_cast < uint32_t > ( body [ 5 ] ) << 16 ) | ( static_cast < uint32_t > ( body [ 6 ] ) << 8 ) | body [ 7 ] );
			depth = body [ 8 ];
			kind = body [ 9 ];
			interlace = body [ 12 ];
		} else if ( name [ 0 ] == 'P' && name [ 1 ] == 'L' ) {
			for ( uint32_t i = 0; i < length / 3 && i < 256; i++ )
				for ( uint32_t k = 0; k < 3; k++ )
					palette [ i * 4 + k ] = body [ i * 3 + k ];
		} else if ( name [ 0 ] == 't' && name [ 1 ] == 'R' && kind == 3 ) {
			for ( uint32_t i = 0; i < length && i < 256; i++ )
				palette [ i * 4 + 3 ] = body [ i ];
		} else if ( name [ 0 ] == 'I' && name [ 1 ] == 'D' ) {
			packed.reserve ( packed.count ( ) + static_cast < int32_t > ( length ) );
			base::copy ( packed.data ( ) + packed.count ( ), body, length );
			packed.used += static_cast < int32_t > ( length );
		} else if ( name [ 0 ] == 'I' && name [ 1 ] == 'E' )
			break;

		at += 12 + length;
	}

	int32_t parts = kind == 0 ? 1 : kind == 2 ? 3 : kind == 3 ? 1 : kind == 4 ? 2 : kind == 6 ? 4 : 0;

	if ( out.width < 1 || out.height < 1 || out.width > 32768 || out.height > 32768 || parts == 0 || interlace != 0 || ( depth != 8 && depth != 16 ) || ( kind == 3 && depth != 8 ) )
		return false;

	int32_t bytes = depth / 8;
	int32_t step = parts * bytes;
	int32_t line = out.width * step;

	if ( static_cast < int64_t > ( line + 1 ) * out.height < 0x40000000 )
		rows.reserve ( ( line + 1 ) * out.height );

	if ( !zlib_unpack ( packed.data ( ), packed.count ( ), rows ) || rows.count ( ) < ( line + 1 ) * out.height )
		return false;

	out.rgba.resize_raw ( out.width * out.height * 4 );

	for ( int32_t y = 0; y < out.height; y++ ) {
		uint8_t* row = rows.data ( ) + y * ( line + 1 ) + 1;
		const uint8_t* above = y > 0 ? row - ( line + 1 ) : nullptr;
		int32_t filter = row [ -1 ];

		if ( filter == 1 ) {
			for ( int32_t i = step; i < line; i++ )
				row [ i ] = static_cast < uint8_t > ( row [ i ] + row [ i - step ] );
		} else if ( filter == 2 && above ) {
			for ( int32_t i = 0; i < line; i++ )
				row [ i ] = static_cast < uint8_t > ( row [ i ] + above [ i ] );
		} else if ( filter == 3 && above ) {
			for ( int32_t i = 0; i < step; i++ )
				row [ i ] = static_cast < uint8_t > ( row [ i ] + above [ i ] / 2 );

			for ( int32_t i = step; i < line; i++ )
				row [ i ] = static_cast < uint8_t > ( row [ i ] + ( row [ i - step ] + above [ i ] ) / 2 );
		} else if ( filter == 4 && above ) {
			for ( int32_t i = 0; i < step; i++ )
				row [ i ] = static_cast < uint8_t > ( row [ i ] + above [ i ] );

			for ( int32_t i = step; i < line; i++ ) {
				int32_t left = row [ i - step ];
				int32_t up = above [ i ];
				int32_t corner = above [ i - step ];
				int32_t by_left = up > corner ? up - corner : corner - up;
				int32_t by_above = left > corner ? left - corner : corner - left;
				int32_t both = left + up - corner * 2;
				int32_t by_corner = both < 0 ? -both : both;

				row [ i ] = static_cast < uint8_t > ( row [ i ] + ( by_left <= by_above && by_left <= by_corner ? left : by_above <= by_corner ? up : corner ) );
			}
		} else {
			for ( int32_t i = 0; i < line && filter >= 3 && filter <= 4; i++ ) {
				int32_t left = i >= step ? row [ i - step ] : 0;

				row [ i ] = static_cast < uint8_t > ( row [ i ] + ( filter == 3 ? left / 2 : png_predict ( left, 0, 0 ) ) );
			}
		}

		if ( kind == 6 && depth == 8 ) {
			base::copy ( out.rgba.data ( ) + static_cast < int64_t > ( y ) * out.width * 4, row, static_cast < size_t > ( out.width ) * 4 );

			continue;
		}

		if ( kind == 2 && depth == 8 ) {
			uint8_t* pixel = out.rgba.data ( ) + static_cast < int64_t > ( y ) * out.width * 4;

			for ( int32_t x = 0; x < out.width; x++ ) {
				pixel [ x * 4 ] = row [ x * 3 ];
				pixel [ x * 4 + 1 ] = row [ x * 3 + 1 ];
				pixel [ x * 4 + 2 ] = row [ x * 3 + 2 ];
				pixel [ x * 4 + 3 ] = 255;
			}

			continue;
		}

		for ( int32_t x = 0; x < out.width; x++ ) {
			const uint8_t* in = row + x * step;
			uint8_t* pixel = out.rgba.data ( ) + ( y * out.width + x ) * 4;

			if ( kind == 3 ) {
				for ( int32_t k = 0; k < 4; k++ )
					pixel [ k ] = palette [ in [ 0 ] * 4 + k ];
			} else if ( kind == 0 || kind == 4 ) {
				pixel [ 0 ] = pixel [ 1 ] = pixel [ 2 ] = in [ 0 ];
				pixel [ 3 ] = kind == 4 ? in [ bytes ] : 255;
			} else {
				pixel [ 0 ] = in [ 0 ];
				pixel [ 1 ] = in [ bytes ];
				pixel [ 2 ] = in [ bytes * 2 ];
				pixel [ 3 ] = kind == 6 ? in [ bytes * 3 ] : 255;
			}
		}
	}

	return true;
}