#include "media/images/exr/exr.h"
#include "media/pack/deflate/deflate.h"
#include "base/math/math.h"
#include "base/memory/memory.h"
#include "base/strings/strings.h"

bool media::exr_is ( const uint8_t* data, int64_t size ) {
	return size > 16 && data [ 0 ] == 0x76 && data [ 1 ] == 0x2F && data [ 2 ] == 0x31 && data [ 3 ] == 0x01;
}

float media::exr_half_to_float ( uint16_t half ) {
	uint32_t sign = static_cast < uint32_t > ( half >> 15 ) << 31;
	int32_t power = ( half >> 10 ) & 31;
	uint32_t part = half & 1023;
	uint32_t bits = sign;
	float value = 0.0f;

	if ( power == 31 ) {
		bits = sign | 0x7F800000u | ( part << 13 );
	} else if ( power > 0 ) {
		bits = sign | ( static_cast < uint32_t > ( power + 112 ) << 23 ) | ( part << 13 );
	} else if ( part ) {
		power = 1;

		while ( !( part & 1024 ) ) {
			part <<= 1;
			power--;
		}

		bits = sign | ( static_cast < uint32_t > ( power + 112 ) << 23 ) | ( ( part & 1023 ) << 13 );
	}

	base::copy ( &value, &bits, 4 );

	return value;
}

uint16_t media::exr_float_to_half ( float value ) {
	uint32_t bits = 0;

	base::copy ( &bits, &value, 4 );

	uint32_t sign = ( bits >> 16 ) & 0x8000u;
	int32_t power = static_cast < int32_t > ( ( bits >> 23 ) & 255 ) - 112;
	uint32_t part = bits & 0x7FFFFFu;

	if ( power == 143 )
		return static_cast < uint16_t > ( sign | 0x7C00u | ( part ? ( part >> 13 ) | 1u : 0u ) );

	if ( power > 30 )
		return static_cast < uint16_t > ( sign | 0x7C00u );

	if ( power <= 0 ) {
		if ( power < -10 )
			return static_cast < uint16_t > ( sign );

		part |= 0x800000u;

		int32_t shift = 14 - power;
		uint32_t small = part >> shift;

		if ( ( part >> ( shift - 1 ) ) & 1u )
			small++;

		return static_cast < uint16_t > ( sign | small );
	}

	uint32_t made = sign | ( static_cast < uint32_t > ( power ) << 10 ) | ( part >> 13 );

	if ( part & 0x1000u )
		made++;

	return static_cast < uint16_t > ( made );
}

uint32_t media::exr_number ( exr_reader& from, int32_t bytes ) {
	uint32_t value = 0;

	if ( from.at < 0 || from.at + bytes > from.size ) {
		from.failed = true;

		return 0;
	}

	for ( int32_t i = 0; i < bytes; i++ )
		value |= static_cast < uint32_t > ( from.data [ from.at + i ] ) << ( i * 8 );

	from.at += bytes;

	return value;
}

void media::exr_text ( exr_reader& from, char* out, int32_t room ) {
	int32_t used = 0;

	while ( from.at < from.size && from.data [ from.at ] ) {
		if ( used + 1 < room )
			out [ used++ ] = static_cast < char > ( from.data [ from.at ] );

		from.at++;
	}

	if ( from.at >= from.size )
		from.failed = true;

	from.at++;
	out [ used ] = 0;
}

void media::exr_channels ( exr_reader& from, int64_t end ) {
	char name [ 256 ];

	while ( from.at < end && !from.failed ) {
		exr_text ( from, name, 256 );

		if ( !name [ 0 ] )
			return;

		exr_channel& made = from.channels.emplace ( );

		made.kind = static_cast < int32_t > ( exr_number ( from, 4 ) );
		from.at += 4;

		uint32_t across = exr_number ( from, 4 );
		uint32_t down = exr_number ( from, 4 );

		if ( across != 1 || down != 1 || made.kind < 0 || made.kind > 2 )
			from.failed = true;

		made.slot = base::equal ( name, "R" ) ? 0 : base::equal ( name, "G" ) ? 1 : base::equal ( name, "B" ) ? 2 : base::equal ( name, "A" ) ? 3 : base::equal ( name, "Y" ) ? 4 : -1;
	}
}

void media::exr_filter ( const uint8_t* raw, int32_t size, base::list < uint8_t >& out ) {
	int32_t half = ( size + 1 ) / 2;

	out.resize ( size );

	for ( int32_t i = 0; i < size; i++ )
		out [ ( i & 1 ? half : 0 ) + i / 2 ] = raw [ i ];

	for ( int32_t i = size - 1; i > 0; i-- )
		out [ i ] = static_cast < uint8_t > ( out [ i ] - out [ i - 1 ] + 128 );
}

void media::exr_unfilter ( const uint8_t* packed, int32_t size, base::list < uint8_t >& out ) {
	base::list < uint8_t > summed;
	int32_t half = ( size + 1 ) / 2;

	summed.resize ( size );
	out.resize ( size );

	for ( int32_t i = 0; i < size; i++ )
		summed [ i ] = i ? static_cast < uint8_t > ( summed [ i - 1 ] + packed [ i ] - 128 ) : packed [ 0 ];

	for ( int32_t i = 0; i < size; i++ )
		out [ i ] = summed [ ( i & 1 ? half : 0 ) + i / 2 ];
}

bool media::exr_unpack_runs ( const uint8_t* data, int32_t size, base::list < uint8_t >& out, int32_t wanted ) {
	for ( int32_t at = 0; at < size; ) {
		int32_t head = static_cast < int8_t > ( data [ at++ ] );

		if ( head < 0 ) {
			if ( at - head > size || out.count ( ) - head > wanted )
				return false;

			for ( int32_t i = 0; i < -head; i++ )
				out.push ( data [ at++ ] );
		} else {
			if ( at >= size || out.count ( ) + head + 1 > wanted )
				return false;

			for ( int32_t i = 0; i <= head; i++ )
				out.push ( data [ at ] );

			at++;
		}
	}

	return out.count ( ) == wanted;
}

void media::exr_put ( base::list < uint8_t >& out, uint32_t value, int32_t bytes ) {
	for ( int32_t i = 0; i < bytes; i++ )
		out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );
}

void media::exr_put_text ( base::list < uint8_t >& out, const char* text ) {
	for ( int32_t i = 0; text [ i ]; i++ )
		out.push ( static_cast < uint8_t > ( text [ i ] ) );

	out.push ( 0 );
}

void media::exr_put_real ( base::list < uint8_t >& out, float value ) {
	uint32_t bits = 0;

	base::copy ( &bits, &value, 4 );
	exr_put ( out, bits, 4 );
}

void media::exr_put_field ( base::list < uint8_t >& out, const char* name, const char* kind, int32_t bytes ) {
	exr_put_text ( out, name );
	exr_put_text ( out, kind );
	exr_put ( out, static_cast < uint32_t > ( bytes ), 4 );
}

bool media::exr_read ( const uint8_t* data, int64_t size, int32_t& width, int32_t& height, base::list < float >& rgba ) {
	exr_reader from;
	base::list < uint8_t > opened;
	base::list < uint8_t > plain;
	char name [ 256 ];
	char kind [ 64 ];

	if ( !exr_is ( data, size ) )
		return false;

	from.data = data;
	from.size = size;
	from.at = 4;

	uint32_t version = exr_number ( from, 4 );

	if ( ( version & 0xFF ) != 2 || ( version & 0x1A00u ) )
		return false;

	for ( ; ; ) {
		exr_text ( from, name, 256 );

		if ( from.failed )
			return false;

		if ( !name [ 0 ] )
			break;

		exr_text ( from, kind, 64 );

		int32_t bytes = static_cast < int32_t > ( exr_number ( from, 4 ) );
		int64_t next = from.at + bytes;

		if ( from.failed || bytes < 0 || next > size )
			return false;

		if ( base::equal ( name, "channels" ) ) {
			exr_channels ( from, next );
		} else if ( base::equal ( name, "compression" ) && bytes >= 1 ) {
			from.packing = data [ from.at ];
		} else if ( base::equal ( name, "dataWindow" ) && bytes >= 16 ) {
			from.left = static_cast < int32_t > ( exr_number ( from, 4 ) );
			from.top = static_cast < int32_t > ( exr_number ( from, 4 ) );
			from.right = static_cast < int32_t > ( exr_number ( from, 4 ) );
			from.bottom = static_cast < int32_t > ( exr_number ( from, 4 ) );
		}

		if ( from.failed )
			return false;

		from.at = next;
	}

	int64_t wide = static_cast < int64_t > ( from.right ) - from.left + 1;
	int64_t tall = static_cast < int64_t > ( from.bottom ) - from.top + 1;

	if ( wide < 1 || tall < 1 || wide > exr_side_limit || tall > exr_side_limit || from.channels.empty ( ) || from.packing < 0 || from.packing > 3 )
		return false;

	width = static_cast < int32_t > ( wide );
	height = static_cast < int32_t > ( tall );

	int32_t lines = from.packing == 3 ? exr_block_lines : 1;
	int32_t blocks = ( height + lines - 1 ) / lines;
	int64_t table = from.at;
	int64_t row_bytes = 0;
	bool has_alpha = false;

	for ( const exr_channel& each : from.channels ) {
		row_bytes += static_cast < int64_t > ( width ) * ( each.kind == 1 ? 2 : 4 );
		has_alpha = has_alpha || each.slot == 3;
	}

	if ( table + static_cast < int64_t > ( blocks ) * 8 > size || row_bytes * lines > 0x7FFFFFF0 )
		return false;

	rgba.resize ( width * height * 4 );

	for ( int32_t i = 0; i < width * height; i++ ) {
		rgba [ i * 4 ] = 0.0f;
		rgba [ i * 4 + 1 ] = 0.0f;
		rgba [ i * 4 + 2 ] = 0.0f;
		rgba [ i * 4 + 3 ] = has_alpha ? 0.0f : 1.0f;
	}

	for ( int32_t block = 0; block < blocks; block++ ) {
		from.at = table + static_cast < int64_t > ( block ) * 8;

		uint32_t low = exr_number ( from, 4 );
		uint32_t high = exr_number ( from, 4 );

		from.at = static_cast < int64_t > ( low ) | ( static_cast < int64_t > ( high ) << 32 );

		int32_t y = static_cast < int32_t > ( exr_number ( from, 4 ) );
		int32_t packed = static_cast < int32_t > ( exr_number ( from, 4 ) );

		if ( from.failed || y < from.top || y > from.bottom || packed < 0 || from.at + packed > size )
			return false;

		int32_t rows = base::least ( lines, from.bottom - y + 1 );
		int32_t wanted = static_cast < int32_t > ( row_bytes * rows );
		const uint8_t* raw = data + from.at;

		if ( packed != wanted ) {
			opened.clear ( );

			if ( from.packing == 0 )
				return false;

			if ( from.packing == 1 && !exr_unpack_runs ( raw, packed, opened, wanted ) )
				return false;

			if ( from.packing > 1 && ( !zlib_unpack ( raw, packed, opened ) || opened.count ( ) != wanted ) )
				return false;

			exr_unfilter ( opened.data ( ), wanted, plain );
			raw = plain.data ( );
		}

		for ( int32_t row = 0; row < rows; row++ ) {
			float* line = rgba.data ( ) + static_cast < int64_t > ( y - from.top + row ) * width * 4;

			for ( const exr_channel& each : from.channels ) {
				int32_t step = each.kind == 1 ? 2 : 4;

				if ( each.slot < 0 ) {
					raw += static_cast < int64_t > ( width ) * step;

					continue;
				}

				for ( int32_t x = 0; x < width; x++, raw += step ) {
					uint32_t bits = static_cast < uint32_t > ( raw [ 0 ] ) | ( static_cast < uint32_t > ( raw [ 1 ] ) << 8 );
					float value = 0.0f;

					if ( step == 4 )
						bits |= ( static_cast < uint32_t > ( raw [ 2 ] ) << 16 ) | ( static_cast < uint32_t > ( raw [ 3 ] ) << 24 );

					if ( each.kind == 0 )
						value = static_cast < float > ( bits );
					else if ( each.kind == 1 )
						value = exr_half_to_float ( static_cast < uint16_t > ( bits ) );
					else
						base::copy ( &value, &bits, 4 );

					if ( !base::finite ( value ) )
						value = 0.0f;

					if ( each.slot == 4 ) {
						line [ x * 4 ] = value;
						line [ x * 4 + 1 ] = value;
						line [ x * 4 + 2 ] = value;
					} else {
						line [ x * 4 + each.slot ] = value;
					}
				}
			}
		}
	}

	return true;
}

bool media::exr_write ( const float* rgba, int32_t width, int32_t height, bool full, base::list < uint8_t >& out ) {
	const char* names [ 4 ] = { "A", "B", "G", "R" };
	const int32_t slots [ 4 ] = { 3, 2, 1, 0 };
	base::list < uint8_t > raw;
	base::list < uint8_t > mixed;
	base::list < uint8_t > packed;

	if ( width < 1 || height < 1 || width > exr_side_limit || height > exr_side_limit )
		return false;

	out.clear ( );
	exr_put ( out, 0x01312F76u, 4 );
	exr_put ( out, 2, 4 );
	exr_put_field ( out, "channels", "chlist", 4 * 18 + 1 );

	for ( int32_t i = 0; i < 4; i++ ) {
		exr_put_text ( out, names [ i ] );
		exr_put ( out, full ? 2 : 1, 4 );
		exr_put ( out, 0, 4 );
		exr_put ( out, 1, 4 );
		exr_put ( out, 1, 4 );
	}

	out.push ( 0 );
	exr_put_field ( out, "compression", "compression", 1 );
	out.push ( 3 );

	for ( int32_t i = 0; i < 2; i++ ) {
		exr_put_field ( out, i ? "displayWindow" : "dataWindow", "box2i", 16 );
		exr_put ( out, 0, 4 );
		exr_put ( out, 0, 4 );
		exr_put ( out, static_cast < uint32_t > ( width - 1 ), 4 );
		exr_put ( out, static_cast < uint32_t > ( height - 1 ), 4 );
	}

	exr_put_field ( out, "lineOrder", "lineOrder", 1 );
	out.push ( 0 );
	exr_put_field ( out, "pixelAspectRatio", "float", 4 );
	exr_put_real ( out, 1.0f );
	exr_put_field ( out, "screenWindowCenter", "v2f", 8 );
	exr_put_real ( out, 0.0f );
	exr_put_real ( out, 0.0f );
	exr_put_field ( out, "screenWindowWidth", "float", 4 );
	exr_put_real ( out, 1.0f );
	out.push ( 0 );

	int32_t blocks = ( height + exr_block_lines - 1 ) / exr_block_lines;
	int32_t table = out.count ( );

	for ( int32_t i = 0; i < blocks * 8; i++ )
		out.push ( 0 );

	for ( int32_t block = 0; block < blocks; block++ ) {
		int32_t y = block * exr_block_lines;
		int32_t rows = base::least ( exr_block_lines, height - y );
		uint32_t start = static_cast < uint32_t > ( out.count ( ) );

		raw.clear ( );

		for ( int32_t row = 0; row < rows; row++ ) {
			const float* line = rgba + static_cast < int64_t > ( y + row ) * width * 4;

			for ( int32_t part = 0; part < 4; part++ ) {
				for ( int32_t x = 0; x < width; x++ ) {
					float value = line [ x * 4 + slots [ part ] ];

					if ( full )
						exr_put_real ( raw, value );
					else
						exr_put ( raw, exr_float_to_half ( value ), 2 );
				}
			}
		}

		packed.clear ( );
		exr_filter ( raw.data ( ), raw.count ( ), mixed );
		zlib_pack ( mixed.data ( ), mixed.count ( ), packed );

		const base::list < uint8_t >& kept = packed.count ( ) < raw.count ( ) ? packed : raw;

		for ( int32_t i = 0; i < 4; i++ )
			out [ table + block * 8 + i ] = static_cast < uint8_t > ( start >> ( i * 8 ) );

		exr_put ( out, static_cast < uint32_t > ( y ), 4 );
		exr_put ( out, static_cast < uint32_t > ( kept.count ( ) ), 4 );

		for ( int32_t i = 0; i < kept.count ( ); i++ )
			out.push ( kept [ i ] );
	}

	return true;
}