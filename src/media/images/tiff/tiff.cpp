#include "media/images/tiff/tiff.h"
#include "media/pack/deflate/deflate.h"
#include "base/math/math.h"

bool media::tiff_is ( const uint8_t* data, int64_t size ) {
	return size > 8 && ( ( data [ 0 ] == 'I' && data [ 1 ] == 'I' && data [ 2 ] == 42 && data [ 3 ] == 0 ) || ( data [ 0 ] == 'M' && data [ 1 ] == 'M' && data [ 2 ] == 0 && data [ 3 ] == 42 ) );
}

uint32_t media::tiff_number ( const tiff_reader& from, int64_t at, int32_t bytes ) {
	uint32_t value = 0;

	if ( at < 0 || at + bytes > from.size )
		return 0;

	for ( int32_t i = 0; i < bytes; i++ )
		value |= static_cast < uint32_t > ( from.data [ at + i ] ) << ( ( from.little ? i : bytes - 1 - i ) * 8 );

	return value;
}

uint32_t media::tiff_value ( const tiff_reader& from, int64_t entry, int32_t index ) {
	uint32_t kind = tiff_number ( from, entry + 2, 2 );
	uint32_t count = tiff_number ( from, entry + 4, 4 );
	int32_t wide = kind == 3 ? 2 : kind == 4 ? 4 : 1;
	int64_t at = static_cast < int64_t > ( count ) * wide <= 4 ? entry + 8 : tiff_number ( from, entry + 8, 4 );

	return static_cast < uint32_t > ( index ) < count ? tiff_number ( from, at + static_cast < int64_t > ( index ) * wide, wide ) : 0;
}

bool media::tiff_unpack_bits ( const uint8_t* data, int32_t size, base::list < uint8_t >& out, int32_t wanted ) {
	for ( int32_t at = 0; at < size && out.count ( ) < wanted; ) {
		int32_t head = static_cast < int8_t > ( data [ at++ ] );

		if ( head >= 0 ) {
			for ( int32_t i = 0; i <= head && at < size; i++ )
				out.push ( data [ at++ ] );
		} else if ( head != -128 && at < size ) {
			for ( int32_t i = 0; i < 1 - head; i++ )
				out.push ( data [ at ] );

			at++;
		}
	}

	return true;
}

bool media::tiff_unpack_lzw ( const uint8_t* data, int32_t size, base::list < uint8_t >& out, int32_t wanted ) {
	base::list < uint16_t > before;
	base::list < uint8_t > last;
	base::list < uint8_t > stack;
	int32_t next = 258;
	int32_t bits = 9;
	int32_t previous = -1;
	uint32_t held = 0;
	int32_t have = 0;
	int32_t at = 0;

	before.resize ( 4096 );
	last.resize ( 4096 );
	stack.resize ( 4097 );

	while ( out.count ( ) < wanted ) {
		while ( have < bits && at < size ) {
			held = held << 8 | data [ at++ ];
			have += 8;
		}

		if ( have < bits )
			break;

		int32_t code = static_cast < int32_t > ( ( held >> ( have - bits ) ) & ( ( 1u << bits ) - 1u ) );

		have -= bits;

		if ( code == 256 ) {
			next = 258;
			bits = 9;
			previous = -1;

			continue;
		}

		if ( code == 257 )
			break;

		if ( code > next || ( code == next && previous < 0 ) )
			return false;

		int32_t depth = 0;
		int32_t walk = code == next ? previous : code;

		if ( code == next )
			depth = 1;

		while ( walk >= 258 && depth < 4096 ) {
			stack [ depth++ ] = last [ walk ];
			walk = before [ walk ];
		}

		stack [ depth++ ] = static_cast < uint8_t > ( walk );

		if ( code == next )
			stack [ 0 ] = static_cast < uint8_t > ( walk );

		for ( int32_t i = depth - 1; i >= 0; i-- )
			out.push ( stack [ i ] );

		if ( previous >= 0 && next < 4096 ) {
			before [ next ] = static_cast < uint16_t > ( previous );
			last [ next ] = static_cast < uint8_t > ( walk );
			next++;

			if ( next + 1 >= ( 1 << bits ) && bits < 12 )
				bits++;
		}

		previous = code;
	}

	return true;
}

bool media::tiff_read ( const uint8_t* data, int64_t size, picture& out ) {
	tiff_reader from;

	out = picture ( );

	if ( !tiff_is ( data, size ) )
		return false;

	from.data = data;
	from.size = size;
	from.little = data [ 0 ] == 'I';

	int64_t folder = tiff_number ( from, 4, 4 );
	int32_t entries = static_cast < int32_t > ( tiff_number ( from, folder, 2 ) );

	if ( folder < 8 || folder + 2 + static_cast < int64_t > ( entries ) * 12 > size )
		return false;

	for ( int32_t i = 0; i < entries; i++ ) {
		int64_t entry = folder + 2 + i * 12;
		uint32_t tag = tiff_number ( from, entry, 2 );
		uint32_t count = tiff_number ( from, entry + 4, 4 );
		uint32_t value = tiff_value ( from, entry, 0 );

		if ( tag == 256 )
			from.width = static_cast < int32_t > ( value );
		else if ( tag == 257 )
			from.height = static_cast < int32_t > ( value );
		else if ( tag == 258 )
			from.bits = static_cast < int32_t > ( value );
		else if ( tag == 259 )
			from.packing = static_cast < int32_t > ( value );
		else if ( tag == 262 )
			from.meaning = static_cast < int32_t > ( value );
		else if ( tag == 277 )
			from.parts = static_cast < int32_t > ( value );
		else if ( tag == 278 )
			from.rows_per_strip = static_cast < int32_t > ( value );
		else if ( tag == 284 )
			from.planar = static_cast < int32_t > ( value );
		else if ( tag == 317 )
			from.predictor = static_cast < int32_t > ( value );
		else if ( tag == 338 )
			from.extra = static_cast < int32_t > ( count );

		for ( uint32_t k = 0; ( tag == 273 || tag == 279 ) && k < count && k < 65536; k++ )
			( tag == 273 ? from.offsets : from.counts ).push ( tiff_value ( from, entry, static_cast < int32_t > ( k ) ) );

		for ( uint32_t k = 0; tag == 320 && k < count && k < 768; k++ )
			from.palette.push ( static_cast < uint16_t > ( tiff_value ( from, entry, static_cast < int32_t > ( k ) ) ) );
	}

	bool sized = from.width > 0 && from.height > 0 && static_cast < int64_t > ( from.width ) * from.height <= 268435456;
	bool known = ( from.bits == 8 || from.bits == 16 ) && from.parts >= 1 && from.parts <= 5 && from.planar == 1 && ( from.packing == 1 || from.packing == 5 || from.packing == 8 || from.packing == 32946 || from.packing == 32773 ) && from.meaning <= 3 && from.offsets.count ( ) == from.counts.count ( ) && !from.offsets.empty ( );

	if ( !sized || !known || ( from.meaning == 3 && from.palette.count ( ) < 768 ) )
		return false;

	int32_t wide = from.bits / 8;
	int32_t row_bytes = from.width * from.parts * wide;
	int32_t strip_rows = from.rows_per_strip > 0 ? base::least ( from.rows_per_strip, from.height ) : from.height;
	base::list < uint8_t > strip;

	out.width = from.width;
	out.height = from.height;
	out.rgba.resize ( from.width * from.height * 4 );

	for ( int32_t s = 0; s < from.offsets.count ( ); s++ ) {
		int32_t top = s * strip_rows;
		int32_t rows = base::least ( strip_rows, from.height - top );
		int64_t at = from.offsets [ s ];
		int64_t count = from.counts [ s ];

		if ( rows <= 0 )
			break;

		if ( at + count > size || count > 0x7FFFFFF0 )
			return false;

		strip.clear ( );

		if ( from.packing == 1 ) {
			for ( int64_t i = 0; i < count; i++ )
				strip.push ( data [ at + i ] );
		} else if ( from.packing == 32773 ) {
			tiff_unpack_bits ( data + at, static_cast < int32_t > ( count ), strip, rows * row_bytes );
		} else if ( from.packing == 5 ) {
			if ( !tiff_unpack_lzw ( data + at, static_cast < int32_t > ( count ), strip, rows * row_bytes ) )
				return false;
		} else if ( !zlib_unpack ( data + at, count, strip ) ) {
			return false;
		}

		if ( strip.count ( ) < rows * row_bytes )
			return false;

		for ( int32_t y = 0; y < rows; y++ ) {
			uint8_t* row = strip.data ( ) + y * row_bytes;

			for ( int32_t i = from.parts * wide; from.predictor == 2 && i < row_bytes; i++ ) {
				if ( wide == 1 ) {
					row [ i ] = static_cast < uint8_t > ( row [ i ] + row [ i - from.parts ] );
				} else if ( i % 2 == 0 ) {
					uint32_t here = from.little ? row [ i ] | row [ i + 1 ] << 8 : row [ i + 1 ] | row [ i ] << 8;
					uint32_t left = from.little ? row [ i - from.parts * 2 ] | row [ i - from.parts * 2 + 1 ] << 8 : row [ i - from.parts * 2 + 1 ] | row [ i - from.parts * 2 ] << 8;
					uint32_t sum = ( here + left ) & 0xFFFF;

					row [ i + ( from.little ? 0 : 1 ) ] = static_cast < uint8_t > ( sum );
					row [ i + ( from.little ? 1 : 0 ) ] = static_cast < uint8_t > ( sum >> 8 );
				}
			}

			for ( int32_t x = 0; x < from.width; x++ ) {
				uint8_t* pixel = out.rgba.data ( ) + ( ( top + y ) * from.width + x ) * 4;
				uint8_t part [ 5 ] = { 0, 0, 0, 255, 255 };

				for ( int32_t c = 0; c < from.parts; c++ )
					part [ c ] = row [ ( x * from.parts + c ) * wide + ( wide == 2 && from.little ? 1 : 0 ) ];

				if ( from.meaning == 3 ) {
					pixel [ 0 ] = static_cast < uint8_t > ( from.palette [ part [ 0 ] ] >> 8 );
					pixel [ 1 ] = static_cast < uint8_t > ( from.palette [ 256 + part [ 0 ] ] >> 8 );
					pixel [ 2 ] = static_cast < uint8_t > ( from.palette [ 512 + part [ 0 ] ] >> 8 );
					pixel [ 3 ] = 255;
				} else if ( from.parts < 3 ) {
					uint8_t light = from.meaning == 0 ? static_cast < uint8_t > ( 255 - part [ 0 ] ) : part [ 0 ];

					pixel [ 0 ] = light;
					pixel [ 1 ] = light;
					pixel [ 2 ] = light;
					pixel [ 3 ] = from.parts == 2 ? part [ 1 ] : 255;
				} else {
					pixel [ 0 ] = part [ 0 ];
					pixel [ 1 ] = part [ 1 ];
					pixel [ 2 ] = part [ 2 ];
					pixel [ 3 ] = from.parts >= 4 && from.extra > 0 ? part [ 3 ] : 255;
				}
			}
		}
	}

	return true;
}

bool media::tiff_write ( const picture& from, base::list < uint8_t >& out ) {
	const uint16_t tags [ 12 ] [ 2 ] = { { 256, 4 }, { 257, 4 }, { 258, 3 }, { 259, 3 }, { 262, 3 }, { 273, 4 }, { 277, 3 }, { 278, 4 }, { 279, 4 }, { 284, 3 }, { 338, 3 }, { 0, 0 } };
	uint32_t bytes = static_cast < uint32_t > ( from.width * from.height * 4 );
	uint32_t folder = 8 + bytes + ( bytes & 1 );
	uint32_t values [ 11 ] = { static_cast < uint32_t > ( from.width ), static_cast < uint32_t > ( from.height ), folder + 2 + 11 * 12 + 4, 1, 2, 8, 4, static_cast < uint32_t > ( from.height ), bytes, 1, 2 };

	out.clear ( );

	if ( from.width < 1 || from.height < 1 || from.rgba.count ( ) < from.width * from.height * 4 )
		return false;

	out.reserve ( static_cast < int32_t > ( folder ) + 160 );
	out.push ( 'I' );
	out.push ( 'I' );
	out.push ( 42 );
	out.push ( 0 );

	for ( int32_t i = 0; i < 4; i++ )
		out.push ( static_cast < uint8_t > ( folder >> ( i * 8 ) ) );

	for ( uint32_t i = 0; i < bytes; i++ )
		out.push ( from.rgba [ static_cast < int32_t > ( i ) ] );

	if ( bytes & 1 )
		out.push ( 0 );

	out.push ( 11 );
	out.push ( 0 );

	for ( int32_t i = 0; i < 11; i++ ) {
		uint32_t count = tags [ i ] [ 0 ] == 258 ? 4 : 1;

		out.push ( static_cast < uint8_t > ( tags [ i ] [ 0 ] ) );
		out.push ( static_cast < uint8_t > ( tags [ i ] [ 0 ] >> 8 ) );
		out.push ( static_cast < uint8_t > ( tags [ i ] [ 1 ] ) );
		out.push ( 0 );

		for ( int32_t k = 0; k < 4; k++ )
			out.push ( static_cast < uint8_t > ( count >> ( k * 8 ) ) );

		for ( int32_t k = 0; k < 4; k++ )
			out.push ( static_cast < uint8_t > ( values [ i ] >> ( k * 8 ) ) );
	}

	for ( int32_t i = 0; i < 4; i++ )
		out.push ( 0 );

	for ( int32_t i = 0; i < 4; i++ ) {
		out.push ( 8 );
		out.push ( 0 );
	}

	return true;
}