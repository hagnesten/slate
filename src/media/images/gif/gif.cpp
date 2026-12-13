#include "media/images/gif/gif.h"
#include "base/math/math.h"

void media::gif_begin ( gif_writer& into, int32_t width, int32_t height ) {
	const uint8_t head [ 13 ] = { 'G', 'I', 'F', '8', '9', 'a', static_cast < uint8_t > ( width ), static_cast < uint8_t > ( width >> 8 ), static_cast < uint8_t > ( height ), static_cast < uint8_t > ( height >> 8 ), 0x70, 0, 0 };
	const uint8_t loop [ 19 ] = { 0x21, 0xFF, 0x0B, 'N', 'E', 'T', 'S', 'C', 'A', 'P', 'E', '2', '.', '0', 0x03, 0x01, 0x00, 0x00, 0x00 };

	into = gif_writer { };
	into.width = width;
	into.height = height;

	for ( uint8_t each : head )
		into.file.push ( each );

	for ( uint8_t each : loop )
		into.file.push ( each );
}

int32_t media::gif_slot ( const gif_palette& in, uint32_t color ) {
	uint32_t at = ( ( color * 2654435761u ) >> 19 ) & ( gif_hash_room - 1 );

	for ( int32_t probe = 0; probe < gif_hash_room; probe++ ) {
		if ( in.counts [ at ] == 0 || in.keys [ at ] == color )
			return static_cast < int32_t > ( at );

		at = ( at + 1 ) & ( gif_hash_room - 1 );
	}

	return -1;
}

int32_t media::gif_nearest ( const gif_palette& in, uint32_t color ) {
	int32_t best = 1;
	int32_t best_far = 1 << 30;
	int32_t r = static_cast < int32_t > ( ( color >> 16 ) & 255 );
	int32_t g = static_cast < int32_t > ( ( color >> 8 ) & 255 );
	int32_t b = static_cast < int32_t > ( color & 255 );

	for ( int32_t i = 1; i < in.count; i++ ) {
		int32_t dr = r - static_cast < int32_t > ( ( in.colors [ i ] >> 16 ) & 255 );
		int32_t dg = g - static_cast < int32_t > ( ( in.colors [ i ] >> 8 ) & 255 );
		int32_t db = b - static_cast < int32_t > ( in.colors [ i ] & 255 );
		int32_t far = dr * dr * 3 + dg * dg * 6 + db * db;

		if ( far < best_far ) {
			best_far = far;
			best = i;
		}
	}

	return best;
}

void media::gif_count ( gif_palette& out, uint32_t color ) {
	int32_t at = gif_slot ( out, color );

	if ( at < 0 || ( out.counts [ at ] == 0 && out.filled >= gif_hash_room * 3 / 4 ) )
		return;

	if ( out.counts [ at ] == 0 ) {
		out.keys [ at ] = color;
		out.slots [ at ] = -1;
		out.filled++;
	}

	out.counts [ at ]++;
}

void media::gif_choose ( gif_palette& out ) {
	for ( out.count = 1; out.count < 256; out.count++ ) {
		int32_t best = -1;
		uint32_t most = 0;

		for ( int32_t at = 0; at < gif_hash_room; at++ ) {
			if ( out.counts [ at ] > most && out.slots [ at ] < 0 ) {
				most = out.counts [ at ];
				best = at;
			}
		}

		if ( best < 0 )
			break;

		out.colors [ out.count ] = out.keys [ best ];
		out.slots [ best ] = static_cast < int16_t > ( out.count );
	}
}

int32_t media::gif_index ( gif_palette& in, uint32_t color ) {
	int32_t at = gif_slot ( in, color );

	if ( at < 0 || in.counts [ at ] == 0 )
		return gif_nearest ( in, color );

	if ( in.slots [ at ] < 0 )
		in.slots [ at ] = static_cast < int16_t > ( gif_nearest ( in, color ) );

	return in.slots [ at ];
}

void media::gif_code ( gif_packer& into, uint32_t code, int32_t size ) {
	into.held |= code << into.bits;
	into.bits += size;

	while ( into.bits >= 8 ) {
		into.block [ into.filled++ ] = static_cast < uint8_t > ( into.held );
		into.held >>= 8;
		into.bits -= 8;

		if ( into.filled == 255 )
			gif_flush ( into );
	}
}

void media::gif_flush ( gif_packer& into ) {
	if ( into.filled == 0 )
		return;

	into.out->push ( static_cast < uint8_t > ( into.filled ) );

	for ( int32_t i = 0; i < into.filled; i++ )
		into.out->push ( into.block [ i ] );

	into.filled = 0;
}

void media::gif_pack ( const uint8_t* indexes, int32_t count, base::list < uint8_t >& out ) {
	base::list < int32_t > keys;
	base::list < int16_t > codes;
	gif_packer packer;
	int32_t size = 9;
	int32_t top = 257;
	int32_t now = -1;

	keys.resize ( gif_hash_room );
	codes.resize ( gif_hash_room );

	for ( int32_t i = 0; i < gif_hash_room; i++ )
		keys [ i ] = -1;

	packer.out = &out;
	out.push ( 8 );
	gif_code ( packer, 256, size );

	for ( int32_t i = 0; i < count; i++ ) {
		int32_t next = indexes [ i ];

		if ( now < 0 ) {
			now = next;

			continue;
		}

		int32_t key = ( now << 8 ) | next;
		uint32_t at = ( ( static_cast < uint32_t > ( key ) * 2654435761u ) >> 19 ) & ( gif_hash_room - 1 );

		while ( keys [ at ] >= 0 && keys [ at ] != key )
			at = ( at + 1 ) & ( gif_hash_room - 1 );

		if ( keys [ at ] == key ) {
			now = codes [ at ];

			continue;
		}

		gif_code ( packer, static_cast < uint32_t > ( now ), size );
		top++;
		keys [ at ] = key;
		codes [ at ] = static_cast < int16_t > ( top );

		if ( top >= ( 1 << size ) )
			size++;

		if ( top == 4095 ) {
			gif_code ( packer, 256, size );

			for ( int32_t k = 0; k < gif_hash_room; k++ )
				keys [ k ] = -1;

			size = 9;
			top = 257;
		}

		now = next;
	}

	if ( now >= 0 )
		gif_code ( packer, static_cast < uint32_t > ( now ), size );

	gif_code ( packer, 257, size );

	if ( packer.bits > 0 )
		gif_code ( packer, 0, 8 - packer.bits );

	gif_flush ( packer );
	out.push ( 0 );
}

void media::gif_frame ( gif_writer& into, const uint32_t* pixels, int32_t hundredths ) {
	gif_palette* palette = new gif_palette;
	base::list < uint8_t > indexes;
	bool first = into.frames == 0;
	int32_t left = into.width;
	int32_t top = into.height;
	int32_t right = -1;
	int32_t bottom = -1;

	for ( int32_t y = 0; y < into.height && !first; y++ ) {
		for ( int32_t x = 0; x < into.width; x++ ) {
			if ( ( pixels [ y * into.width + x ] & 0xFFFFFFu ) == ( into.last [ y * into.width + x ] & 0xFFFFFFu ) )
				continue;

			left = base::least ( left, x );
			right = base::most ( right, x );
			top = base::least ( top, y );
			bottom = base::most ( bottom, y );
		}
	}

	if ( first ) {
		left = 0;
		top = 0;
		right = into.width - 1;
		bottom = into.height - 1;
	}

	if ( right < left ) {
		left = 0;
		top = 0;
		right = 0;
		bottom = 0;
	}

	int32_t wide = right - left + 1;
	int32_t tall = bottom - top + 1;

	for ( int32_t y = top; y <= bottom; y++ ) {
		for ( int32_t x = left; x <= right; x++ ) {
			uint32_t color = pixels [ y * into.width + x ] & 0xFFFFFFu;

			if ( first || ( into.last [ y * into.width + x ] & 0xFFFFFFu ) != color )
				gif_count ( *palette, color );
		}
	}

	gif_choose ( *palette );
	indexes.resize ( wide * tall );

	for ( int32_t y = top; y <= bottom; y++ ) {
		for ( int32_t x = left; x <= right; x++ ) {
			uint32_t color = pixels [ y * into.width + x ] & 0xFFFFFFu;
			bool same = !first && ( into.last [ y * into.width + x ] & 0xFFFFFFu ) == color;

			indexes [ ( y - top ) * wide + ( x - left ) ] = same ? 0 : static_cast < uint8_t > ( gif_index ( *palette, color ) );
		}
	}

	const uint8_t control [ 8 ] = { 0x21, 0xF9, 0x04, 0x05, static_cast < uint8_t > ( hundredths ), static_cast < uint8_t > ( hundredths >> 8 ), 0x00, 0x00 };
	const uint8_t place [ 10 ] = { 0x2C, static_cast < uint8_t > ( left ), static_cast < uint8_t > ( left >> 8 ), static_cast < uint8_t > ( top ), static_cast < uint8_t > ( top >> 8 ), static_cast < uint8_t > ( wide ), static_cast < uint8_t > ( wide >> 8 ), static_cast < uint8_t > ( tall ), static_cast < uint8_t > ( tall >> 8 ), 0x87 };

	for ( uint8_t each : control )
		into.file.push ( each );

	for ( uint8_t each : place )
		into.file.push ( each );

	for ( int32_t i = 0; i < 256; i++ ) {
		into.file.push ( static_cast < uint8_t > ( palette->colors [ i ] >> 16 ) );
		into.file.push ( static_cast < uint8_t > ( palette->colors [ i ] >> 8 ) );
		into.file.push ( static_cast < uint8_t > ( palette->colors [ i ] ) );
	}

	gif_pack ( indexes.data ( ), indexes.count ( ), into.file );
	into.last.resize ( into.width * into.height );

	for ( int32_t i = 0; i < into.width * into.height; i++ )
		into.last [ i ] = pixels [ i ];

	into.frames++;
	delete palette;
	spill_flush ( into.disk, into.file );
}

void media::gif_end ( gif_writer& into ) {
	into.file.push ( 0x3B );
}