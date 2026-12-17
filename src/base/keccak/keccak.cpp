#include "base/keccak/keccak.h"
#include "base/memory/memory.h"

uint64_t base::keccak_rotate ( uint64_t value, int32_t by ) {
	by &= 63;

	return by == 0 ? value : ( value << by ) | ( value >> ( 64 - by ) );
}

void base::keccak_steps ( uint64_t* out ) {
	uint8_t shift = 1;

	for ( int32_t round = 0; round < 24; round++ ) {
		uint64_t made = 0;

		for ( int32_t j = 0; j < 7; j++ ) {
			if ( shift & 1 )
				made ^= 1ull << ( ( 1 << j ) - 1 );

			shift = static_cast < uint8_t > ( ( shift & 0x80 ) ? ( shift << 1 ) ^ 0x71 : shift << 1 );
		}

		out [ round ] = made;
	}
}

void base::keccak_turns ( int32_t* out ) {
	int32_t x = 1;
	int32_t y = 0;

	out [ 0 ] = 0;

	for ( int32_t t = 0; t < 24; t++ ) {
		out [ x + 5 * y ] = ( ( t + 1 ) * ( t + 2 ) / 2 ) % 64;

		int32_t next = ( 2 * x + 3 * y ) % 5;

		x = y;
		y = next;
	}
}

void base::keccak_permute ( uint64_t* lanes ) {
	uint64_t steps [ 24 ];
	int32_t turns [ 25 ];

	keccak_steps ( steps );
	keccak_turns ( turns );

	for ( int32_t round = 0; round < 24; round++ ) {
		uint64_t columns [ 5 ];
		uint64_t moved [ 25 ];

		for ( int32_t x = 0; x < 5; x++ )
			columns [ x ] = lanes [ x ] ^ lanes [ x + 5 ] ^ lanes [ x + 10 ] ^ lanes [ x + 15 ] ^ lanes [ x + 20 ];

		for ( int32_t x = 0; x < 5; x++ ) {
			uint64_t mix = columns [ ( x + 4 ) % 5 ] ^ keccak_rotate ( columns [ ( x + 1 ) % 5 ], 1 );

			for ( int32_t y = 0; y < 5; y++ )
				lanes [ x + 5 * y ] ^= mix;
		}

		for ( int32_t x = 0; x < 5; x++ )
			for ( int32_t y = 0; y < 5; y++ )
				moved [ y + 5 * ( ( 2 * x + 3 * y ) % 5 ) ] = keccak_rotate ( lanes [ x + 5 * y ], turns [ x + 5 * y ] );

		for ( int32_t x = 0; x < 5; x++ )
			for ( int32_t y = 0; y < 5; y++ )
				lanes [ x + 5 * y ] = moved [ x + 5 * y ] ^ ( ~moved [ ( x + 1 ) % 5 + 5 * y ] & moved [ ( x + 2 ) % 5 + 5 * y ] );

		lanes [ 0 ] ^= steps [ round ];
	}
}

void base::keccak_sponge ( const uint8_t* data, int64_t size, int32_t rate, uint8_t pad, uint8_t* out, int64_t wanted ) {
	uint64_t lanes [ 25 ] = { };
	uint8_t block [ 200 ];
	int64_t at = 0;

	for ( ; size - at >= rate; at += rate ) {
		for ( int32_t i = 0; i < rate; i++ )
			lanes [ i / 8 ] ^= static_cast < uint64_t > ( data [ at + i ] ) << ( ( i % 8 ) * 8 );

		keccak_permute ( lanes );
	}

	base::fill ( block, 0, 200 );
	base::copy ( block, data + at, static_cast < size_t > ( size - at ) );
	block [ size - at ] ^= pad;
	block [ rate - 1 ] ^= 0x80;

	for ( int32_t i = 0; i < rate; i++ )
		lanes [ i / 8 ] ^= static_cast < uint64_t > ( block [ i ] ) << ( ( i % 8 ) * 8 );

	keccak_permute ( lanes );

	for ( int64_t written = 0; written < wanted; ) {
		for ( int32_t i = 0; i < rate && written < wanted; i++ )
			out [ written++ ] = static_cast < uint8_t > ( lanes [ i / 8 ] >> ( ( i % 8 ) * 8 ) );

		if ( written < wanted )
			keccak_permute ( lanes );
	}
}

void base::sha3 ( const uint8_t* data, int64_t size, int32_t bits, uint8_t* out ) {
	keccak_sponge ( data, size, 200 - bits / 4, 0x06, out, bits / 8 );
}

void base::shake ( const uint8_t* data, int64_t size, int32_t strength, uint8_t* out, int64_t wanted ) {
	keccak_sponge ( data, size, 200 - strength / 4, 0x1F, out, wanted );
}