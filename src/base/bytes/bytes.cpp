#include "base/bytes/bytes.h"

void base::bytes_put32 ( list < uint8_t >& into, uint32_t value ) {
	into.push ( static_cast < uint8_t > ( value ) );
	into.push ( static_cast < uint8_t > ( value >> 8 ) );
	into.push ( static_cast < uint8_t > ( value >> 16 ) );
	into.push ( static_cast < uint8_t > ( value >> 24 ) );
}

void base::bytes_put ( list < uint8_t >& into, const uint8_t* data, int32_t size ) {
	into.reserve ( into.count ( ) + size );

	for ( int32_t i = 0; i < size; i++ )
		into.push ( data [ i ] );
}

bool base::bytes_get32 ( const list < uint8_t >& from, int32_t& at, uint32_t& value ) {
	if ( at < 0 || at + 4 > from.count ( ) )
		return false;

	value = static_cast < uint32_t > ( from [ at ] ) | static_cast < uint32_t > ( from [ at + 1 ] ) << 8 | static_cast < uint32_t > ( from [ at + 2 ] ) << 16 | static_cast < uint32_t > ( from [ at + 3 ] ) << 24;
	at += 4;

	return true;
}

uint16_t base::bytes_le16 ( const uint8_t* at ) {
	return static_cast < uint16_t > ( at [ 0 ] | at [ 1 ] << 8 );
}

uint32_t base::bytes_le32 ( const uint8_t* at ) {
	return static_cast < uint32_t > ( at [ 0 ] ) | static_cast < uint32_t > ( at [ 1 ] ) << 8 | static_cast < uint32_t > ( at [ 2 ] ) << 16 | static_cast < uint32_t > ( at [ 3 ] ) << 24;
}

uint64_t base::bytes_le64 ( const uint8_t* at ) {
	return static_cast < uint64_t > ( bytes_le32 ( at ) ) | static_cast < uint64_t > ( bytes_le32 ( at + 4 ) ) << 32;
}