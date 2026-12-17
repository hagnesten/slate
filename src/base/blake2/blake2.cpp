#include "base/blake2/blake2.h"
#include "base/sha/sha.h"
#include "base/memory/memory.h"

const uint8_t base::blake2_order [ 10 ] [ 16 ] = {
	{ 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 },
	{ 14, 10, 4, 8, 9, 15, 13, 6, 1, 12, 0, 2, 11, 7, 5, 3 },
	{ 11, 8, 12, 0, 5, 2, 15, 13, 10, 14, 3, 6, 7, 1, 9, 4 },
	{ 7, 9, 3, 1, 13, 12, 11, 14, 2, 6, 5, 10, 4, 0, 15, 8 },
	{ 9, 0, 5, 7, 2, 4, 10, 15, 14, 1, 11, 12, 6, 8, 3, 13 },
	{ 2, 12, 6, 10, 0, 11, 8, 3, 4, 13, 7, 5, 15, 14, 1, 9 },
	{ 12, 5, 1, 15, 14, 13, 4, 10, 0, 7, 6, 3, 9, 2, 8, 11 },
	{ 13, 11, 7, 14, 12, 1, 3, 9, 5, 0, 15, 4, 8, 6, 2, 10 },
	{ 6, 15, 14, 9, 11, 3, 0, 8, 12, 2, 13, 7, 1, 4, 10, 5 },
	{ 10, 2, 8, 4, 7, 6, 1, 5, 15, 11, 9, 14, 3, 12, 13, 0 }
};

void base::blake2b_block ( uint64_t* state, const uint8_t* block, uint64_t counted, bool last ) {
	const int32_t lanes [ 8 ] [ 4 ] = { { 0, 4, 8, 12 }, { 1, 5, 9, 13 }, { 2, 6, 10, 14 }, { 3, 7, 11, 15 }, { 0, 5, 10, 15 }, { 1, 6, 11, 12 }, { 2, 7, 8, 13 }, { 3, 4, 9, 14 } };
	uint64_t words [ 16 ];
	uint64_t work [ 16 ];

	for ( int32_t i = 0; i < 16; i++ ) {
		words [ i ] = 0;

		for ( int32_t k = 7; k >= 0; k-- )
			words [ i ] = words [ i ] << 8 | block [ i * 8 + k ];
	}

	for ( int32_t i = 0; i < 8; i++ ) {
		work [ i ] = state [ i ];
		work [ i + 8 ] = sha512_start [ i ];
	}

	work [ 12 ] ^= counted;

	if ( last )
		work [ 14 ] = ~work [ 14 ];

	for ( int32_t round = 0; round < 12; round++ ) {
		const uint8_t* order = blake2_order [ round % 10 ];

		for ( int32_t g = 0; g < 8; g++ ) {
			uint64_t& a = work [ lanes [ g ] [ 0 ] ];
			uint64_t& b = work [ lanes [ g ] [ 1 ] ];
			uint64_t& c = work [ lanes [ g ] [ 2 ] ];
			uint64_t& d = work [ lanes [ g ] [ 3 ] ];

			a = a + b + words [ order [ g * 2 ] ];
			d = sha_rotate_wide ( d ^ a, 32 );
			c = c + d;
			b = sha_rotate_wide ( b ^ c, 24 );
			a = a + b + words [ order [ g * 2 + 1 ] ];
			d = sha_rotate_wide ( d ^ a, 16 );
			c = c + d;
			b = sha_rotate_wide ( b ^ c, 63 );
		}
	}

	for ( int32_t i = 0; i < 8; i++ )
		state [ i ] ^= work [ i ] ^ work [ i + 8 ];
}

void base::blake2s_block ( uint32_t* state, const uint8_t* block, uint32_t counted, bool last ) {
	const int32_t lanes [ 8 ] [ 4 ] = { { 0, 4, 8, 12 }, { 1, 5, 9, 13 }, { 2, 6, 10, 14 }, { 3, 7, 11, 15 }, { 0, 5, 10, 15 }, { 1, 6, 11, 12 }, { 2, 7, 8, 13 }, { 3, 4, 9, 14 } };
	uint32_t words [ 16 ];
	uint32_t work [ 16 ];

	for ( int32_t i = 0; i < 16; i++ )
		words [ i ] = static_cast < uint32_t > ( block [ i * 4 ] ) | static_cast < uint32_t > ( block [ i * 4 + 1 ] ) << 8 | static_cast < uint32_t > ( block [ i * 4 + 2 ] ) << 16 | static_cast < uint32_t > ( block [ i * 4 + 3 ] ) << 24;

	for ( int32_t i = 0; i < 8; i++ ) {
		work [ i ] = state [ i ];
		work [ i + 8 ] = sha256_start [ i ];
	}

	work [ 12 ] ^= counted;

	if ( last )
		work [ 14 ] = ~work [ 14 ];

	for ( int32_t round = 0; round < 10; round++ ) {
		const uint8_t* order = blake2_order [ round ];

		for ( int32_t g = 0; g < 8; g++ ) {
			uint32_t& a = work [ lanes [ g ] [ 0 ] ];
			uint32_t& b = work [ lanes [ g ] [ 1 ] ];
			uint32_t& c = work [ lanes [ g ] [ 2 ] ];
			uint32_t& d = work [ lanes [ g ] [ 3 ] ];

			a = a + b + words [ order [ g * 2 ] ];
			d = sha_rotate ( d ^ a, 16 );
			c = c + d;
			b = sha_rotate ( b ^ c, 12 );
			a = a + b + words [ order [ g * 2 + 1 ] ];
			d = sha_rotate ( d ^ a, 8 );
			c = c + d;
			b = sha_rotate ( b ^ c, 7 );
		}
	}

	for ( int32_t i = 0; i < 8; i++ )
		state [ i ] ^= work [ i ] ^ work [ i + 8 ];
}

void base::blake2b ( const uint8_t* data, int64_t size, const blake2_options& options, uint8_t* out ) {
	uint64_t state [ 8 ];
	uint8_t block [ 128 ];
	uint64_t counted = 0;
	int64_t at = 0;

	for ( int32_t i = 0; i < 8; i++ )
		state [ i ] = sha512_start [ i ];

	state [ 0 ] ^= 0x01010000ull ^ ( static_cast < uint64_t > ( options.key_size ) << 8 ) ^ static_cast < uint64_t > ( options.digest );

	for ( int32_t i = 0; i < options.salt_size && i < 16; i++ )
		state [ 4 + i / 8 ] ^= static_cast < uint64_t > ( options.salt [ i ] ) << ( ( i % 8 ) * 8 );

	for ( int32_t i = 0; i < options.person_size && i < 16; i++ )
		state [ 6 + i / 8 ] ^= static_cast < uint64_t > ( options.person [ i ] ) << ( ( i % 8 ) * 8 );

	if ( options.key_size > 0 ) {
		base::fill ( block, 0, 128 );
		base::copy ( block, options.key, static_cast < size_t > ( options.key_size ) );
		counted = 128;
		blake2b_block ( state, block, counted, size == 0 );
	}

	for ( ; size - at > 128; at += 128 ) {
		counted += 128;
		blake2b_block ( state, data + at, counted, false );
	}

	if ( size > 0 || options.key_size == 0 ) {
		base::fill ( block, 0, 128 );
		base::copy ( block, data + at, static_cast < size_t > ( size - at ) );
		counted += static_cast < uint64_t > ( size - at );
		blake2b_block ( state, block, counted, true );
	}

	for ( int32_t i = 0; i < options.digest; i++ )
		out [ i ] = static_cast < uint8_t > ( state [ i / 8 ] >> ( ( i % 8 ) * 8 ) );
}

void base::blake2s ( const uint8_t* data, int64_t size, const blake2_options& options, uint8_t* out ) {
	uint32_t state [ 8 ];
	uint8_t block [ 64 ];
	uint32_t counted = 0;
	int64_t at = 0;

	for ( int32_t i = 0; i < 8; i++ )
		state [ i ] = sha256_start [ i ];

	state [ 0 ] ^= 0x01010000u ^ ( static_cast < uint32_t > ( options.key_size ) << 8 ) ^ static_cast < uint32_t > ( options.digest );

	for ( int32_t i = 0; i < options.salt_size && i < 8; i++ )
		state [ 4 + i / 4 ] ^= static_cast < uint32_t > ( options.salt [ i ] ) << ( ( i % 4 ) * 8 );

	for ( int32_t i = 0; i < options.person_size && i < 8; i++ )
		state [ 6 + i / 4 ] ^= static_cast < uint32_t > ( options.person [ i ] ) << ( ( i % 4 ) * 8 );

	if ( options.key_size > 0 ) {
		base::fill ( block, 0, 64 );
		base::copy ( block, options.key, static_cast < size_t > ( options.key_size ) );
		counted = 64;
		blake2s_block ( state, block, counted, size == 0 );
	}

	for ( ; size - at > 64; at += 64 ) {
		counted += 64;
		blake2s_block ( state, data + at, counted, false );
	}

	if ( size > 0 || options.key_size == 0 ) {
		base::fill ( block, 0, 64 );
		base::copy ( block, data + at, static_cast < size_t > ( size - at ) );
		counted += static_cast < uint32_t > ( size - at );
		blake2s_block ( state, block, counted, true );
	}

	for ( int32_t i = 0; i < options.digest; i++ )
		out [ i ] = static_cast < uint8_t > ( state [ i / 4 ] >> ( ( i % 4 ) * 8 ) );
}