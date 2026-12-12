#include "draw/shader_words/shader_words.h"
#include "base/digest/digest.h"
#include "base/memory/memory.h"

uint32_t draw::words_mask ( uint32_t mask ) {
	return 2u | ( mask & 15u ) << 4;
}

uint32_t draw::words_swizzle ( uint32_t x, uint32_t y, uint32_t z, uint32_t w ) {
	return 2u | 1u << 2 | ( x | y << 2 | z << 4 | w << 6 ) << 4;
}

uint32_t draw::words_select ( uint32_t part ) {
	return 2u | 2u << 2 | ( part & 3u ) << 4;
}

uint32_t draw::words_operand ( uint32_t parts, int32_t place, int32_t dims ) {
	return parts | static_cast < uint32_t > ( place ) << 12 | static_cast < uint32_t > ( dims ) << 20;
}

void draw::words_start ( shader_words& into, uint32_t kind ) {
	into.tokens.clear ( );
	into.open = -1;
	into.tokens.push ( kind << 16 | 0x50u );
	into.tokens.push ( 0 );
}

void draw::words_op ( shader_words& into, uint32_t opcode, uint32_t extra ) {
	if ( into.open >= 0 )
		words_done ( into );

	into.open = into.tokens.count ( );
	into.tokens.push ( opcode | extra );
}

void draw::words_add ( shader_words& into, uint32_t value ) {
	into.tokens.push ( value );
}

void draw::words_done ( shader_words& into ) {
	if ( into.open < 0 )
		return;

	uint32_t length = static_cast < uint32_t > ( into.tokens.count ( ) - into.open );

	into.tokens [ into.open ] = ( into.tokens [ into.open ] & ~( 0x7Fu << 24 ) ) | ( length & 0x7Fu ) << 24;
	into.open = -1;
}

void draw::words_one ( shader_words& into, uint32_t opcode, uint32_t extra ) {
	words_op ( into, opcode, extra );
	words_done ( into );
}

void draw::words_finish ( shader_words& into ) {
	words_done ( into );

	if ( into.tokens.count ( ) >= 2 )
		into.tokens [ 1 ] = static_cast < uint32_t > ( into.tokens.count ( ) );
}

void draw::words_checksum ( const uint8_t* data, int32_t size, uint8_t* out ) {
	uint32_t state [ 4 ];
	uint8_t block [ 64 ];
	const uint8_t* body = data + 20;
	int32_t length = size - 20;
	int32_t whole = length / 64 * 64;
	int32_t left = length - whole;
	uint32_t bits = static_cast < uint32_t > ( length ) * 8u;
	uint32_t odd = bits >> 2 | 1u;

	base::md5_start ( state );

	for ( int32_t at = 0; at < whole; at += 64 )
		base::md5_block ( state, body + at );

	base::fill ( block, 0, 64 );

	if ( left >= 56 ) {
		base::copy ( block, body + whole, static_cast < size_t > ( left ) );
		block [ left ] = 0x80;
		base::md5_block ( state, block );
		base::fill ( block, 0, 64 );
		base::copy ( block, &bits, 4 );
		base::copy ( block + 60, &odd, 4 );
		base::md5_block ( state, block );
	} else {
		base::copy ( block, &bits, 4 );
		base::copy ( block + 4, body + whole, static_cast < size_t > ( left ) );
		block [ 4 + left ] = 0x80;
		base::copy ( block + 60, &odd, 4 );
		base::md5_block ( state, block );
	}

	for ( int32_t i = 0; i < 16; i++ )
		out [ i ] = static_cast < uint8_t > ( state [ i / 4 ] >> ( ( i % 4 ) * 8 ) );
}

void draw::words_pack ( const shader_words& from, base::list < uint8_t >& out ) {
	const char* kinds [ 3 ] = { "ISGN", "OSGN", "SHEX" };
	uint32_t code_bytes = static_cast < uint32_t > ( from.tokens.count ( ) ) * 4u;
	uint32_t total = 32u + 3u * 4u + 2u * 16u + 8u + code_bytes;
	uint32_t offset = 44u;

	out.clear ( );
	out.resize ( static_cast < int32_t > ( total ) );
	base::fill ( out.data ( ), 0, total );
	base::copy ( out.data ( ), "DXBC", 4 );

	uint32_t head [ 3 ] = { 1u, total, 3u };

	base::copy ( out.data ( ) + 20, head, 12 );

	for ( int32_t i = 0; i < 3; i++ ) {
		uint32_t chunk = i < 2 ? 8u : code_bytes;
		uint32_t empty [ 2 ] = { 0u, 8u };

		base::copy ( out.data ( ) + 32 + i * 4, &offset, 4 );
		base::copy ( out.data ( ) + offset, kinds [ i ], 4 );
		base::copy ( out.data ( ) + offset + 4, &chunk, 4 );

		if ( i < 2 )
			base::copy ( out.data ( ) + offset + 8, empty, 8 );
		else
			base::copy ( out.data ( ) + offset + 8, from.tokens.data ( ), code_bytes );

		offset += 8u + chunk;
	}

	words_checksum ( out.data ( ), static_cast < int32_t > ( total ), out.data ( ) + 4 );
}