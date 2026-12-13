#include "media/fonts/names/names.h"
#include "base/strings/strings.h"

uint32_t media::names_u16 ( const uint8_t* data, uint32_t size, uint32_t at ) {
	return at + 2 <= size ? ( static_cast < uint32_t > ( data [ at ] ) << 8 ) | data [ at + 1 ] : 0;
}

bool media::names_find ( const uint8_t* data, uint32_t size, int32_t id, base::writer& out ) {
	uint32_t count = names_u16 ( data, size, 2 );
	uint32_t strings = names_u16 ( data, size, 4 );
	int32_t best = -1;
	uint32_t best_record = 0;

	for ( uint32_t i = 0; i < count; i++ ) {
		uint32_t record = 6 + i * 12;
		uint32_t system = names_u16 ( data, size, record );
		uint32_t language = names_u16 ( data, size, record + 4 );
		int32_t rank = system == 3 && language == 0x409 ? 3 : system == 3 ? 2 : system == 1 && language == 0 ? 1 : system == 0 ? 2 : -1;

		if ( static_cast < int32_t > ( names_u16 ( data, size, record + 6 ) ) != id || rank <= best )
			continue;

		best = rank;
		best_record = record;
	}

	if ( best < 0 )
		return false;

	uint32_t system = names_u16 ( data, size, best_record );
	uint32_t length = names_u16 ( data, size, best_record + 8 );
	uint32_t at = strings + names_u16 ( data, size, best_record + 10 );

	out.clear ( );

	if ( at + length > size )
		return false;

	if ( system == 1 ) {
		for ( uint32_t i = 0; i < length; i++ )
			if ( data [ at + i ] >= 32 && data [ at + i ] < 127 )
				out.letter ( static_cast < char > ( data [ at + i ] ) );
	} else {
		for ( uint32_t i = 0; i + 1 < length; i += 2 ) {
			uint32_t code = names_u16 ( data, size, at + i );

			if ( code >= 0xD800 && code < 0xDC00 && i + 3 < length ) {
				code = 0x10000 + ( ( code - 0xD800 ) << 10 ) + ( names_u16 ( data, size, at + i + 2 ) - 0xDC00 );
				i += 2;
			}

			char bytes [ 8 ] = { };

			if ( code >= 32 )
				out.add ( bytes, base::put_code ( code, bytes ) );
		}
	}

	return out.size ( ) > 0;
}

bool media::names_family ( const uint8_t* data, uint32_t size, base::writer& family, base::writer& style ) {
	if ( !names_find ( data, size, 16, family ) && !names_find ( data, size, 1, family ) )
		return false;

	if ( !names_find ( data, size, 17, style ) && !names_find ( data, size, 2, style ) )
		style.add ( "Regular" );

	return true;
}