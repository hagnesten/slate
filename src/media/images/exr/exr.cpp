#include "media/images/exr/exr.h"
#include "media/images/exr_dwa/exr_dwa.h"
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
		made.linear = from.at < from.size && from.data [ from.at ] != 0;
		base::copy ( made.name, name, 256 );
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

bool media::exr_piz_symbols ( const uint8_t* data, int32_t size, base::list < uint16_t >& out, int32_t wanted ) {
	base::list < uint8_t > lengths;
	base::list < uint32_t > sorted;
	uint64_t starts [ exr_piz_longest + 1 ] = { };
	int32_t counts [ exr_piz_longest + 1 ] = { };
	int32_t places [ exr_piz_longest + 1 ] = { };

	out.resize ( wanted );

	for ( int32_t i = 0; i < wanted; i++ )
		out [ i ] = 0;

	if ( size == 0 )
		return true;

	if ( size < 20 )
		return false;

	int32_t first = static_cast < int32_t > ( data [ 0 ] | ( data [ 1 ] << 8 ) | ( data [ 2 ] << 16 ) | ( static_cast < uint32_t > ( data [ 3 ] ) << 24 ) );
	int32_t last = static_cast < int32_t > ( data [ 4 ] | ( data [ 5 ] << 8 ) | ( data [ 6 ] << 16 ) | ( static_cast < uint32_t > ( data [ 7 ] ) << 24 ) );
	int64_t bits = static_cast < int64_t > ( data [ 12 ] | ( data [ 13 ] << 8 ) | ( data [ 14 ] << 16 ) | ( static_cast < uint32_t > ( data [ 15 ] ) << 24 ) );

	if ( first < 0 || last < first || last >= exr_piz_symbol_count || bits < 0 )
		return false;

	lengths.resize ( exr_piz_symbol_count );

	for ( int32_t i = 0; i < exr_piz_symbol_count; i++ )
		lengths [ i ] = 0;

	int64_t at = 20;
	uint64_t held = 0;
	int32_t have = 0;

	for ( int32_t symbol = first; symbol <= last; ) {
		while ( have < 14 ) {
			if ( at >= size )
				return false;

			held = ( held << 8 ) | data [ at++ ];
			have += 8;
		}

		have -= 6;

		int32_t length = static_cast < int32_t > ( ( held >> have ) & 63 );
		int32_t zeros = 0;

		if ( length == 63 ) {
			have -= 8;
			zeros = static_cast < int32_t > ( ( held >> have ) & 255 ) + 6;
		} else if ( length >= 59 ) {
			zeros = length - 59 + 2;
		}

		if ( !zeros ) {
			lengths [ symbol++ ] = static_cast < uint8_t > ( length );

			continue;
		}

		if ( symbol + zeros > last + 1 )
			return false;

		symbol += zeros;
	}

	at -= have / 8;

	if ( bits > ( size - at ) * 8 )
		return false;

	for ( int32_t i = 0; i < exr_piz_symbol_count; i++ )
		counts [ lengths [ i ] ]++;

	uint64_t code = 0;
	int32_t total = 0;

	counts [ 0 ] = 0;

	for ( int32_t i = exr_piz_longest; i > 0; i-- ) {
		uint64_t next = ( code + static_cast < uint64_t > ( counts [ i ] ) ) >> 1;

		starts [ i ] = code;
		code = next;
	}

	for ( int32_t i = 1; i <= exr_piz_longest; i++ ) {
		places [ i ] = total;
		total += counts [ i ];
	}

	sorted.resize ( total );

	for ( int32_t i = 0; i < exr_piz_symbol_count; i++ )
		if ( lengths [ i ] )
			sorted [ places [ lengths [ i ] ]++ ] = static_cast < uint32_t > ( i );

	for ( int32_t i = 1; i <= exr_piz_longest; i++ )
		places [ i ] -= counts [ i ];

	const uint8_t* body = data + at;
	uint64_t value = 0;
	int32_t length = 0;
	int32_t made = 0;

	for ( int64_t bit = 0; bit < bits; ) {
		value = ( value << 1 ) | ( ( body [ bit >> 3 ] >> ( 7 - ( bit & 7 ) ) ) & 1 );
		length++;
		bit++;

		if ( length > exr_piz_longest )
			return false;

		if ( !counts [ length ] || value < starts [ length ] || value - starts [ length ] >= static_cast < uint64_t > ( counts [ length ] ) )
			continue;

		int32_t symbol = static_cast < int32_t > ( sorted [ places [ length ] + static_cast < int32_t > ( value - starts [ length ] ) ] );

		value = 0;
		length = 0;

		if ( symbol != last ) {
			if ( made >= wanted )
				return false;

			out [ made++ ] = static_cast < uint16_t > ( symbol );

			continue;
		}

		int32_t run = 0;

		if ( bit + 8 > bits || made < 1 )
			return false;

		for ( int32_t i = 0; i < 8; i++, bit++ )
			run = ( run << 1 ) | ( ( body [ bit >> 3 ] >> ( 7 - ( bit & 7 ) ) ) & 1 );

		if ( made + run > wanted )
			return false;

		for ( int32_t i = 0; i < run; i++, made++ )
			out [ made ] = out [ made - 1 ];
	}

	return made == wanted;
}

void media::exr_wave_pair ( bool narrow, uint16_t low, uint16_t high, uint16_t& first, uint16_t& second ) {
	if ( narrow ) {
		int32_t wide = static_cast < int16_t > ( high );
		int32_t sum = static_cast < int16_t > ( low ) + ( wide & 1 ) + ( wide >> 1 );

		first = static_cast < uint16_t > ( sum );
		second = static_cast < uint16_t > ( sum - wide );

		return;
	}

	int32_t lower = ( static_cast < int32_t > ( low ) - ( static_cast < int32_t > ( high ) >> 1 ) ) & 0xFFFF;

	first = static_cast < uint16_t > ( ( static_cast < int32_t > ( high ) + lower - 0x8000 ) & 0xFFFF );
	second = static_cast < uint16_t > ( lower );
}

void media::exr_wave_back ( uint16_t* in, int32_t across, int32_t step, int32_t down, int32_t row, uint16_t top ) {
	bool narrow = top < ( 1 << 14 );
	int32_t least = across > down ? down : across;
	int32_t half = 1;

	while ( half <= least )
		half <<= 1;

	half >>= 1;

	int32_t whole = half;

	half >>= 1;

	for ( ; half >= 1; whole = half, half >>= 1 ) {
		int32_t y = 0;

		for ( ; y <= down - whole; y += whole ) {
			int32_t x = 0;

			for ( ; x <= across - whole; x += whole ) {
				uint16_t* a = in + y * row + x * step;
				uint16_t* b = a + half * step;
				uint16_t* c = a + half * row;
				uint16_t* d = c + half * step;
				uint16_t i00 = 0;
				uint16_t i01 = 0;
				uint16_t i10 = 0;
				uint16_t i11 = 0;

				exr_wave_pair ( narrow, *a, *c, i00, i10 );
				exr_wave_pair ( narrow, *b, *d, i01, i11 );
				exr_wave_pair ( narrow, i00, i01, *a, *b );
				exr_wave_pair ( narrow, i10, i11, *c, *d );
			}

			if ( across & half ) {
				uint16_t* a = in + y * row + x * step;
				uint16_t* c = a + half * row;
				uint16_t kept = 0;

				exr_wave_pair ( narrow, *a, *c, kept, *c );
				*a = kept;
			}
		}

		if ( down & half ) {
			for ( int32_t x = 0; x <= across - whole; x += whole ) {
				uint16_t* a = in + y * row + x * step;
				uint16_t* b = a + half * step;
				uint16_t kept = 0;

				exr_wave_pair ( narrow, *a, *b, kept, *b );
				*a = kept;
			}
		}
	}
}

bool media::exr_unpack_piz ( const uint8_t* data, int32_t size, const exr_reader& from, int32_t width, int32_t rows, base::list < uint8_t >& out ) {
	base::list < uint8_t > marks;
	base::list < uint16_t > table;
	base::list < uint16_t > words;
	base::list < int32_t > heads;
	int32_t total = 0;

	if ( size < 8 )
		return false;

	int32_t low = data [ 0 ] | ( data [ 1 ] << 8 );
	int32_t high = data [ 2 ] | ( data [ 3 ] << 8 );
	int32_t at = 4;

	marks.resize ( 8192 );

	for ( int32_t i = 0; i < 8192; i++ )
		marks [ i ] = 0;

	if ( low <= high ) {
		if ( high >= 8192 || at + high - low + 1 > size )
			return false;

		for ( int32_t i = low; i <= high; i++ )
			marks [ i ] = data [ at++ ];
	}

	if ( at + 4 > size )
		return false;

	int32_t bytes = static_cast < int32_t > ( data [ at ] | ( data [ at + 1 ] << 8 ) | ( data [ at + 2 ] << 16 ) | ( static_cast < uint32_t > ( data [ at + 3 ] ) << 24 ) );

	at += 4;

	for ( const exr_channel& each : from.channels ) {
		heads.push ( total );
		total += width * rows * ( each.kind == 1 ? 1 : 2 );
	}

	if ( bytes < 0 || at + bytes > size || !exr_piz_symbols ( data + at, bytes, words, total ) )
		return false;

	table.resize ( 65536 );

	int32_t known = 0;

	for ( int32_t i = 0; i < 65536; i++ )
		if ( i == 0 || ( marks [ i >> 3 ] & ( 1 << ( i & 7 ) ) ) )
			table [ known++ ] = static_cast < uint16_t > ( i );

	uint16_t top = static_cast < uint16_t > ( known - 1 );

	for ( int32_t i = known; i < 65536; i++ )
		table [ i ] = 0;

	for ( int32_t i = 0; i < from.channels.count ( ); i++ ) {
		int32_t parts = from.channels [ i ].kind == 1 ? 1 : 2;

		for ( int32_t part = 0; part < parts; part++ )
			exr_wave_back ( words.data ( ) + heads [ i ] + part, width, parts, rows, width * parts, top );
	}

	for ( uint16_t& each : words )
		each = table [ each ];

	out.clear ( );
	out.reserve ( total * 2 );

	for ( int32_t y = 0; y < rows; y++ ) {
		for ( int32_t i = 0; i < from.channels.count ( ); i++ ) {
			int32_t parts = from.channels [ i ].kind == 1 ? 1 : 2;
			const uint16_t* line = words.data ( ) + heads [ i ] + y * width * parts;

			for ( int32_t x = 0; x < width * parts; x++ ) {
				out.push ( static_cast < uint8_t > ( line [ x ] ) );
				out.push ( static_cast < uint8_t > ( line [ x ] >> 8 ) );
			}
		}
	}

	return true;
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

int32_t media::exr_lines ( int32_t packing ) {
	return packing == 8 ? exr_dwaa_lines : packing == 9 ? exr_dwab_lines : packing == 4 || packing == 6 || packing == 7 ? exr_piz_lines : packing == 3 || packing == 5 ? exr_block_lines : 1;
}

bool media::exr_unpack_pxr24 ( const uint8_t* data, int32_t size, const exr_reader& from, int32_t width, int32_t rows, base::list < uint8_t >& out ) {
	base::list < uint8_t > opened;
	int64_t row_bytes = 0;
	int64_t plane_bytes = 0;

	for ( const exr_channel& each : from.channels ) {
		row_bytes += static_cast < int64_t > ( width ) * ( each.kind == 1 ? 2 : 4 );
		plane_bytes += static_cast < int64_t > ( width ) * ( each.kind == 1 ? 2 : each.kind == 2 ? 3 : 4 );
	}

	if ( !zlib_unpack ( data, size, opened ) || opened.count ( ) != plane_bytes * rows )
		return false;

	out.resize ( static_cast < int32_t > ( row_bytes * rows ) );

	const uint8_t* in = opened.data ( );
	uint8_t* put = out.data ( );

	for ( int32_t y = 0; y < rows; y++ ) {
		for ( const exr_channel& each : from.channels ) {
			int32_t planes = each.kind == 1 ? 2 : each.kind == 2 ? 3 : 4;
			uint32_t pixel = 0;

			for ( int32_t x = 0; x < width; x++ ) {
				uint32_t difference = 0;

				for ( int32_t p = 0; p < planes; p++ )
					difference = ( difference << 8 ) | in [ p * width + x ];

				if ( each.kind == 2 )
					difference <<= 8;

				pixel += difference;

				int32_t bytes = each.kind == 1 ? 2 : 4;

				for ( int32_t b = 0; b < bytes; b++ )
					*put++ = static_cast < uint8_t > ( pixel >> ( b * 8 ) );
			}

			in += planes * width;
		}
	}

	return true;
}

void media::exr_b44_block ( const uint8_t* in, bool flat, uint16_t* out ) {
	if ( flat ) {
		uint16_t value = static_cast < uint16_t > ( in [ 0 ] << 8 | in [ 1 ] );

		value = value & 0x8000u ? static_cast < uint16_t > ( value & 0x7FFFu ) : static_cast < uint16_t > ( ~value );

		for ( int32_t i = 0; i < 16; i++ )
			out [ i ] = value;

		return;
	}

	uint32_t s [ 16 ];
	uint32_t shift = in [ 2 ] >> 2;
	uint32_t bias = 0x20u << shift;

	s [ 0 ] = static_cast < uint32_t > ( in [ 0 ] << 8 | in [ 1 ] );
	s [ 4 ] = s [ 0 ] + ( ( ( ( in [ 2 ] << 4 ) | ( in [ 3 ] >> 4 ) ) & 0x3Fu ) << shift ) - bias;
	s [ 8 ] = s [ 4 ] + ( ( ( ( in [ 3 ] << 2 ) | ( in [ 4 ] >> 6 ) ) & 0x3Fu ) << shift ) - bias;
	s [ 12 ] = s [ 8 ] + ( ( in [ 4 ] & 0x3Fu ) << shift ) - bias;
	s [ 1 ] = s [ 0 ] + ( static_cast < uint32_t > ( in [ 5 ] >> 2 ) << shift ) - bias;
	s [ 5 ] = s [ 4 ] + ( ( ( ( in [ 5 ] << 4 ) | ( in [ 6 ] >> 4 ) ) & 0x3Fu ) << shift ) - bias;
	s [ 9 ] = s [ 8 ] + ( ( ( ( in [ 6 ] << 2 ) | ( in [ 7 ] >> 6 ) ) & 0x3Fu ) << shift ) - bias;
	s [ 13 ] = s [ 12 ] + ( ( in [ 7 ] & 0x3Fu ) << shift ) - bias;
	s [ 2 ] = s [ 1 ] + ( static_cast < uint32_t > ( in [ 8 ] >> 2 ) << shift ) - bias;
	s [ 6 ] = s [ 5 ] + ( ( ( ( in [ 8 ] << 4 ) | ( in [ 9 ] >> 4 ) ) & 0x3Fu ) << shift ) - bias;
	s [ 10 ] = s [ 9 ] + ( ( ( ( in [ 9 ] << 2 ) | ( in [ 10 ] >> 6 ) ) & 0x3Fu ) << shift ) - bias;
	s [ 14 ] = s [ 13 ] + ( ( in [ 10 ] & 0x3Fu ) << shift ) - bias;
	s [ 3 ] = s [ 2 ] + ( static_cast < uint32_t > ( in [ 11 ] >> 2 ) << shift ) - bias;
	s [ 7 ] = s [ 6 ] + ( ( ( ( in [ 11 ] << 4 ) | ( in [ 12 ] >> 4 ) ) & 0x3Fu ) << shift ) - bias;
	s [ 11 ] = s [ 10 ] + ( ( ( ( in [ 12 ] << 2 ) | ( in [ 13 ] >> 6 ) ) & 0x3Fu ) << shift ) - bias;
	s [ 15 ] = s [ 14 ] + ( ( in [ 13 ] & 0x3Fu ) << shift ) - bias;

	for ( int32_t i = 0; i < 16; i++ ) {
		uint16_t value = static_cast < uint16_t > ( s [ i ] );

		out [ i ] = value & 0x8000u ? static_cast < uint16_t > ( value & 0x7FFFu ) : static_cast < uint16_t > ( ~value );
	}
}

bool media::exr_unpack_b44 ( const uint8_t* data, int32_t size, const exr_reader& from, int32_t width, int32_t rows, base::list < uint8_t >& out ) {
	base::list < base::list < uint8_t > > planes;
	const uint8_t* in = data;
	const uint8_t* end = data + size;
	int64_t row_bytes = 0;

	for ( const exr_channel& each : from.channels ) {
		base::list < uint8_t >& plane = planes.emplace ( );
		int32_t bytes = each.kind == 1 ? 2 : 4;

		row_bytes += static_cast < int64_t > ( width ) * bytes;
		plane.resize ( width * rows * bytes );

		if ( each.kind != 1 ) {
			if ( in + plane.count ( ) > end )
				return false;

			base::copy ( plane.data ( ), in, static_cast < size_t > ( plane.count ( ) ) );
			in += plane.count ( );

			continue;
		}

		for ( int32_t by = 0; by < rows; by += 4 ) {
			for ( int32_t bx = 0; bx < width; bx += 4 ) {
				uint16_t block [ 16 ];

				if ( in + 3 > end )
					return false;

				bool flat = in [ 2 ] >= ( 13 << 2 );

				if ( !flat && in + 14 > end )
					return false;

				exr_b44_block ( in, flat, block );
				in += flat ? 3 : 14;

				for ( int32_t y = 0; y < 4 && by + y < rows; y++ ) {
					for ( int32_t x = 0; x < 4 && bx + x < width; x++ ) {
						uint16_t value = block [ y * 4 + x ];
						int32_t at = ( ( by + y ) * width + bx + x ) * 2;

						plane [ at ] = static_cast < uint8_t > ( value );
						plane [ at + 1 ] = static_cast < uint8_t > ( value >> 8 );
					}
				}
			}
		}
	}

	out.resize ( static_cast < int32_t > ( row_bytes * rows ) );

	uint8_t* put = out.data ( );

	for ( int32_t y = 0; y < rows; y++ ) {
		for ( int32_t c = 0; c < from.channels.count ( ); c++ ) {
			int32_t bytes = from.channels [ c ].kind == 1 ? 2 : 4;

			base::copy ( put, planes [ c ].data ( ) + y * width * bytes, static_cast < size_t > ( width * bytes ) );
			put += width * bytes;
		}
	}

	return true;
}

bool media::exr_block ( const exr_reader& from, const uint8_t*& raw, int32_t packed, int32_t width, int32_t rows, base::list < uint8_t >& opened, base::list < uint8_t >& plain ) {
	int64_t row_bytes = 0;

	for ( const exr_channel& each : from.channels )
		row_bytes += static_cast < int64_t > ( width ) * ( each.kind == 1 ? 2 : 4 );

	int32_t wanted = static_cast < int32_t > ( row_bytes * rows );

	if ( packed == wanted )
		return true;

	opened.clear ( );

	if ( from.packing == 0 )
		return false;

	if ( from.packing == 1 && !exr_unpack_runs ( raw, packed, opened, wanted ) )
		return false;

	if ( ( from.packing == 2 || from.packing == 3 ) && ( !zlib_unpack ( raw, packed, opened ) || opened.count ( ) != wanted ) )
		return false;

	if ( from.packing == 4 && ( !exr_unpack_piz ( raw, packed, from, width, rows, plain ) || plain.count ( ) != wanted ) )
		return false;

	if ( from.packing == 5 && ( !exr_unpack_pxr24 ( raw, packed, from, width, rows, plain ) || plain.count ( ) != wanted ) )
		return false;

	if ( ( from.packing == 6 || from.packing == 7 ) && ( !exr_unpack_b44 ( raw, packed, from, width, rows, plain ) || plain.count ( ) != wanted ) )
		return false;

	if ( ( from.packing == 8 || from.packing == 9 ) && ( !exr_unpack_dwa ( raw, packed, from, width, rows, plain ) || plain.count ( ) != wanted ) )
		return false;

	if ( from.packing >= 1 && from.packing <= 3 )
		exr_unfilter ( opened.data ( ), wanted, plain );

	raw = plain.data ( );

	return true;
}

void media::exr_place ( const exr_reader& from, const uint8_t* raw, int32_t width, int32_t rows, int32_t x0, int32_t y0, int32_t image_width, base::list < float >& rgba ) {
	for ( int32_t row = 0; row < rows; row++ ) {
		float* line = rgba.data ( ) + ( static_cast < int64_t > ( y0 + row ) * image_width + x0 ) * 4;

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

	if ( ( version & 0xFF ) != 2 || ( version & 0x1800u ) )
		return false;

	from.tiled = ( version & 0x200u ) != 0;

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
		} else if ( base::equal ( name, "tiles" ) && bytes >= 9 ) {
			from.tile_w = static_cast < int32_t > ( exr_number ( from, 4 ) );
			from.tile_h = static_cast < int32_t > ( exr_number ( from, 4 ) );
		}

		if ( from.failed )
			return false;

		from.at = next;
	}

	int64_t wide = static_cast < int64_t > ( from.right ) - from.left + 1;
	int64_t tall = static_cast < int64_t > ( from.bottom ) - from.top + 1;

	if ( wide < 1 || tall < 1 || wide > exr_side_limit || tall > exr_side_limit || from.channels.empty ( ) || from.packing < 0 || from.packing > 9 )
		return false;

	if ( from.packing == 8 || from.packing == 9 )
		exr_dwa_table ( from.to_linear );

	if ( from.tiled && ( from.tile_w < 1 || from.tile_h < 1 || from.tile_w > exr_side_limit || from.tile_h > exr_side_limit ) )
		return false;

	width = static_cast < int32_t > ( wide );
	height = static_cast < int32_t > ( tall );

	int32_t lines = from.tiled ? from.tile_h : exr_lines ( from.packing );
	int32_t across = from.tiled ? ( width + from.tile_w - 1 ) / from.tile_w : 1;
	int32_t blocks = ( height + lines - 1 ) / lines * across;
	int32_t block_width = from.tiled ? from.tile_w : width;
	int64_t table = from.at;
	int64_t row_bytes = 0;
	bool has_alpha = false;

	for ( const exr_channel& each : from.channels ) {
		row_bytes += static_cast < int64_t > ( block_width ) * ( each.kind == 1 ? 2 : 4 );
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

		int32_t x0 = 0;
		int32_t y0 = 0;
		int32_t cut_width = width;
		int32_t rows = 0;

		if ( from.tiled ) {
			int32_t tile_x = static_cast < int32_t > ( exr_number ( from, 4 ) );
			int32_t tile_y = static_cast < int32_t > ( exr_number ( from, 4 ) );
			int32_t level_x = static_cast < int32_t > ( exr_number ( from, 4 ) );
			int32_t level_y = static_cast < int32_t > ( exr_number ( from, 4 ) );

			x0 = tile_x * from.tile_w;
			y0 = tile_y * from.tile_h;

			if ( from.failed || level_x != 0 || level_y != 0 || tile_x < 0 || tile_y < 0 || x0 >= width || y0 >= height )
				return false;

			cut_width = base::least ( from.tile_w, width - x0 );
			rows = base::least ( from.tile_h, height - y0 );
		} else {
			int32_t y = static_cast < int32_t > ( exr_number ( from, 4 ) );

			if ( y < from.top || y > from.bottom )
				return false;

			y0 = y - from.top;
			rows = base::least ( lines, from.bottom - y + 1 );
		}

		int32_t packed = static_cast < int32_t > ( exr_number ( from, 4 ) );

		if ( from.failed || packed < 0 || from.at + packed > size )
			return false;

		const uint8_t* raw = data + from.at;

		if ( !exr_block ( from, raw, packed, cut_width, rows, opened, plain ) )
			return false;

		exr_place ( from, raw, cut_width, rows, x0, y0, width, rgba );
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