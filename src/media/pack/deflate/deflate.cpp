#include "media/pack/deflate/deflate.h"

const uint16_t media::deflate_length_base [ 29 ] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };

const uint8_t media::deflate_length_extra [ 29 ] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };

const uint16_t media::deflate_distance_base [ 30 ] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };

const uint8_t media::deflate_distance_extra [ 30 ] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };

void media::bits_put ( bit_writer& w, uint32_t value, int32_t count ) {
	w.held |= value << w.count;
	w.count += count;

	while ( w.count >= 8 ) {
		w.out->push ( static_cast < uint8_t > ( w.held & 255 ) );
		w.held >>= 8;
		w.count -= 8;
	}
}

void media::bits_code ( bit_writer& w, uint32_t code, int32_t count ) {
	uint32_t turned = 0;

	for ( int32_t i = 0; i < count; i++ )
		turned |= ( ( code >> i ) & 1 ) << ( count - 1 - i );

	bits_put ( w, turned, count );
}

void media::bits_flush ( bit_writer& w ) {
	if ( w.count > 0 )
		bits_put ( w, 0, 8 - w.count );
}

uint32_t media::bits_take ( bit_reader& r, int32_t count ) {
	while ( r.count < count ) {
		if ( r.at >= r.size ) {
			r.failed = true;

			return 0;
		}

		r.held |= static_cast < uint32_t > ( r.data [ r.at++ ] ) << r.count;
		r.count += 8;
	}

	uint32_t value = count >= 32 ? r.held : r.held & ( ( 1u << count ) - 1u );

	r.held = count >= 32 ? 0 : r.held >> count;
	r.count -= count;

	return value;
}

void media::deflate_literal ( bit_writer& w, int32_t value ) {
	if ( value < 144 )
		bits_code ( w, static_cast < uint32_t > ( 0x30 + value ), 8 );
	else if ( value < 256 )
		bits_code ( w, static_cast < uint32_t > ( 0x190 + value - 144 ), 9 );
	else if ( value < 280 )
		bits_code ( w, static_cast < uint32_t > ( value - 256 ), 7 );
	else
		bits_code ( w, static_cast < uint32_t > ( 0xC0 + value - 280 ), 8 );
}

void media::deflate_match ( bit_writer& w, int32_t length, int32_t distance ) {
	int32_t slot = 28;

	while ( slot > 0 && deflate_length_base [ slot ] > length )
		slot--;

	deflate_literal ( w, 257 + slot );

	if ( deflate_length_extra [ slot ] )
		bits_put ( w, static_cast < uint32_t > ( length - deflate_length_base [ slot ] ), deflate_length_extra [ slot ] );

	int32_t far_slot = 29;

	while ( far_slot > 0 && deflate_distance_base [ far_slot ] > distance )
		far_slot--;

	bits_code ( w, static_cast < uint32_t > ( far_slot ), 5 );

	if ( deflate_distance_extra [ far_slot ] )
		bits_put ( w, static_cast < uint32_t > ( distance - deflate_distance_base [ far_slot ] ), deflate_distance_extra [ far_slot ] );
}

void media::deflate ( const uint8_t* data, int64_t size, base::list < uint8_t >& out ) {
	bit_writer w;
	base::list < int32_t > heads;
	base::list < int32_t > links;

	w.out = &out;
	heads.resize ( deflate_hash_size );
	links.resize ( deflate_window );

	for ( int32_t& head : heads )
		head = -1;

	bits_put ( w, 1, 1 );
	bits_put ( w, 1, 2 );

	int64_t at = 0;

	while ( at < size ) {
		int32_t best = 0;
		int32_t best_far = 0;

		if ( at + 3 <= size ) {
			uint32_t key = ( ( static_cast < uint32_t > ( data [ at ] ) << 16 ) ^ ( static_cast < uint32_t > ( data [ at + 1 ] ) << 8 ) ^ data [ at + 2 ] ) * 2654435761u >> 17;
			int32_t tries = deflate_chain;
			int64_t limit = size - at < 258 ? size - at : 258;

			for ( int64_t seen = heads [ static_cast < int32_t > ( key ) ]; seen >= 0 && at - seen <= deflate_window - 1 && tries > 0; tries-- ) {
				int32_t length = 0;

				while ( length < limit && data [ seen + length ] == data [ at + length ] )
					length++;

				if ( length > best ) {
					best = length;
					best_far = static_cast < int32_t > ( at - seen );

					if ( length >= limit )
						break;
				}

				int64_t older = links [ static_cast < int32_t > ( seen % deflate_window ) ];

				if ( older >= seen )
					break;

				seen = older;
			}

			links [ static_cast < int32_t > ( at % deflate_window ) ] = heads [ static_cast < int32_t > ( key ) ];
			heads [ static_cast < int32_t > ( key ) ] = static_cast < int32_t > ( at );
		}

		if ( best >= 3 ) {
			deflate_match ( w, best, best_far );

			for ( int64_t skipped = at + 1; skipped < at + best && skipped + 3 <= size; skipped++ ) {
				uint32_t key = ( ( static_cast < uint32_t > ( data [ skipped ] ) << 16 ) ^ ( static_cast < uint32_t > ( data [ skipped + 1 ] ) << 8 ) ^ data [ skipped + 2 ] ) * 2654435761u >> 17;

				links [ static_cast < int32_t > ( skipped % deflate_window ) ] = heads [ static_cast < int32_t > ( key ) ];
				heads [ static_cast < int32_t > ( key ) ] = static_cast < int32_t > ( skipped );
			}

			at += best;
		} else {
			deflate_literal ( w, data [ at ] );
			at++;
		}
	}

	deflate_literal ( w, 256 );
	bits_flush ( w );
}

void media::huffman_build ( huffman& table, const uint8_t* lengths, int32_t count ) {
	uint16_t offsets [ 16 ] = { };

	for ( uint16_t& held : table.counts )
		held = 0;

	for ( int32_t i = 0; i < count; i++ )
		table.counts [ lengths [ i ] ]++;

	table.counts [ 0 ] = 0;

	for ( int32_t i = 1; i < 16; i++ )
		offsets [ i ] = static_cast < uint16_t > ( offsets [ i - 1 ] + table.counts [ i - 1 ] );

	for ( int32_t i = 0; i < count; i++ )
		if ( lengths [ i ] )
			table.symbols [ offsets [ lengths [ i ] ]++ ] = static_cast < uint16_t > ( i );

	uint32_t next [ 16 ] = { };
	uint32_t filled = 0;
	uint32_t code = 0;

	for ( uint16_t& held : table.quick )
		held = 0;

	for ( int32_t length = 1; length < 16; length++ ) {
		next [ length ] = code;
		code = ( code + table.counts [ length ] ) << 1;
		filled += static_cast < uint32_t > ( table.counts [ length ] ) << ( 15 - length );
	}

	if ( filled > 32768u )
		return;

	for ( int32_t i = 0; i < count; i++ ) {
		int32_t length = lengths [ i ];

		if ( length == 0 )
			continue;

		uint32_t straight = next [ length ]++;

		if ( length > huffman_quick_bits )
			continue;

		uint32_t turned = 0;

		for ( int32_t k = 0; k < length; k++ )
			turned |= ( ( straight >> k ) & 1u ) << ( length - 1 - k );

		for ( uint32_t at = turned; at < 1024u; at += 1u << length )
			table.quick [ at ] = static_cast < uint16_t > ( i | ( length << 9 ) );
	}
}

int32_t media::huffman_take ( bit_reader& r, const huffman& table ) {
	int32_t code = 0;
	int32_t first = 0;
	int32_t index = 0;

	while ( r.count <= 24 && r.at < r.size ) {
		r.held |= static_cast < uint32_t > ( r.data [ r.at++ ] ) << r.count;
		r.count += 8;
	}

	int32_t known = table.quick [ r.held & 1023u ];

	if ( known != 0 && ( known >> 9 ) <= r.count ) {
		r.held >>= known >> 9;
		r.count -= known >> 9;

		return known & 511;
	}

	for ( int32_t length = 1; length < 16; length++ ) {
		code |= static_cast < int32_t > ( bits_take ( r, 1 ) );

		if ( r.failed )
			return -1;

		int32_t count = table.counts [ length ];

		if ( code - count < first )
			return table.symbols [ index + ( code - first ) ];

		index += count;
		first = ( first + count ) << 1;
		code <<= 1;
	}

	r.failed = true;

	return -1;
}

bool media::inflate ( const uint8_t* data, int64_t size, base::list < uint8_t >& out ) {
	bit_reader r;
	bool last = false;

	r.data = data;
	r.size = size;

	while ( !last && !r.failed ) {
		last = bits_take ( r, 1 ) != 0;

		uint32_t kind = bits_take ( r, 2 );

		if ( kind == 0 ) {
			r.at -= r.count >> 3;
			r.held = 0;
			r.count = 0;

			if ( r.at + 4 > r.size )
				return false;

			int32_t length = r.data [ r.at ] | ( r.data [ r.at + 1 ] << 8 );

			r.at += 4;

			if ( r.at + length > r.size )
				return false;

			out.reserve ( out.count ( ) + length );
			base::copy ( out.data ( ) + out.count ( ), r.data + r.at, static_cast < size_t > ( length ) );
			out.used += length;
			r.at += length;

			continue;
		}

		if ( kind == 3 )
			return false;

		huffman literals;
		huffman distances;
		uint8_t lengths [ 320 ] = { };

		if ( kind == 1 ) {
			for ( int32_t i = 0; i < 288; i++ )
				lengths [ i ] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;

			huffman_build ( literals, lengths, 288 );

			for ( int32_t i = 0; i < 30; i++ )
				lengths [ i ] = 5;

			huffman_build ( distances, lengths, 30 );
		} else {
			const uint8_t order [ 19 ] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
			int32_t literal_count = static_cast < int32_t > ( bits_take ( r, 5 ) ) + 257;
			int32_t distance_count = static_cast < int32_t > ( bits_take ( r, 5 ) ) + 1;
			int32_t code_count = static_cast < int32_t > ( bits_take ( r, 4 ) ) + 4;
			uint8_t code_lengths [ 19 ] = { };
			huffman codes;

			if ( literal_count > 286 || distance_count > 30 )
				return false;

			for ( int32_t i = 0; i < code_count; i++ )
				code_lengths [ order [ i ] ] = static_cast < uint8_t > ( bits_take ( r, 3 ) );

			huffman_build ( codes, code_lengths, 19 );

			int32_t filled = 0;

			while ( filled < literal_count + distance_count && !r.failed ) {
				int32_t symbol = huffman_take ( r, codes );

				if ( symbol < 0 )
					return false;

				if ( symbol < 16 ) {
					lengths [ filled++ ] = static_cast < uint8_t > ( symbol );

					continue;
				}

				uint8_t repeated = 0;
				int32_t times = 0;

				if ( symbol == 16 ) {
					if ( filled == 0 )
						return false;

					repeated = lengths [ filled - 1 ];
					times = 3 + static_cast < int32_t > ( bits_take ( r, 2 ) );
				} else if ( symbol == 17 )
					times = 3 + static_cast < int32_t > ( bits_take ( r, 3 ) );
				else
					times = 11 + static_cast < int32_t > ( bits_take ( r, 7 ) );

				if ( filled + times > literal_count + distance_count )
					return false;

				for ( int32_t i = 0; i < times; i++ )
					lengths [ filled++ ] = repeated;
			}

			huffman_build ( literals, lengths, literal_count );
			huffman_build ( distances, lengths + literal_count, distance_count );
		}

		for ( bool open = true; open && !r.failed; ) {
			int32_t symbol = huffman_take ( r, literals );

			if ( symbol < 0 )
				return false;

			if ( symbol < 256 ) {
				out.push ( static_cast < uint8_t > ( symbol ) );

				continue;
			}

			if ( symbol == 256 ) {
				open = false;

				continue;
			}

			symbol -= 257;

			if ( symbol >= 29 )
				return false;

			int32_t length = deflate_length_base [ symbol ] + static_cast < int32_t > ( bits_take ( r, deflate_length_extra [ symbol ] ) );
			int32_t slot = huffman_take ( r, distances );

			if ( slot < 0 || slot >= 30 )
				return false;

			int32_t distance = deflate_distance_base [ slot ] + static_cast < int32_t > ( bits_take ( r, deflate_distance_extra [ slot ] ) );

			if ( distance > out.count ( ) )
				return false;

			out.reserve ( out.count ( ) + length );

			uint8_t* to = out.data ( ) + out.count ( );

			for ( int32_t i = 0; i < length; i++ )
				to [ i ] = to [ i - distance ];

			out.used += length;
		}
	}

	return !r.failed;
}

uint32_t media::adler32 ( const uint8_t* data, int64_t size ) {
	uint32_t a = 1;
	uint32_t b = 0;

	for ( int64_t at = 0; at < size; ) {
		int64_t end = at + 5552 < size ? at + 5552 : size;

		for ( ; at < end; at++ ) {
			a += data [ at ];
			b += a;
		}

		a %= 65521u;
		b %= 65521u;
	}

	return ( b << 16 ) | a;
}

uint32_t media::crc32 ( const uint8_t* data, int64_t size, uint32_t start ) {
	uint32_t crc = ~start;

	for ( int64_t i = 0; i < size; i++ ) {
		crc ^= data [ i ];

		for ( int32_t k = 0; k < 8; k++ )
			crc = ( crc >> 1 ) ^ ( 0xEDB88320u & ( 0u - ( crc & 1u ) ) );
	}

	return ~crc;
}

void media::zlib_pack ( const uint8_t* data, int64_t size, base::list < uint8_t >& out ) {
	uint32_t check = adler32 ( data, size );

	out.push ( 0x78 );
	out.push ( 0x9C );
	deflate ( data, size, out );

	for ( int32_t shift = 24; shift >= 0; shift -= 8 )
		out.push ( static_cast < uint8_t > ( check >> shift ) );
}

bool media::zlib_unpack ( const uint8_t* data, int64_t size, base::list < uint8_t >& out ) {
	if ( size < 6 || ( data [ 0 ] & 15 ) != 8 )
		return false;

	if ( !inflate ( data + 2, size - 6, out ) )
		return false;

	uint32_t stored = ( static_cast < uint32_t > ( data [ size - 4 ] ) << 24 ) | ( static_cast < uint32_t > ( data [ size - 3 ] ) << 16 ) | ( static_cast < uint32_t > ( data [ size - 2 ] ) << 8 ) | data [ size - 1 ];

	return stored == adler32 ( out.data ( ), out.count ( ) );
}