#include "base/sha/sha.h"
#include "base/memory/memory.h"

const uint32_t base::sha256_steps [ 64 ] = {
	0x428A2F98u, 0x71374491u, 0xB5C0FBCFu, 0xE9B5DBA5u, 0x3956C25Bu, 0x59F111F1u, 0x923F82A4u, 0xAB1C5ED5u,
	0xD807AA98u, 0x12835B01u, 0x243185BEu, 0x550C7DC3u, 0x72BE5D74u, 0x80DEB1FEu, 0x9BDC06A7u, 0xC19BF174u,
	0xE49B69C1u, 0xEFBE4786u, 0x0FC19DC6u, 0x240CA1CCu, 0x2DE92C6Fu, 0x4A7484AAu, 0x5CB0A9DCu, 0x76F988DAu,
	0x983E5152u, 0xA831C66Du, 0xB00327C8u, 0xBF597FC7u, 0xC6E00BF3u, 0xD5A79147u, 0x06CA6351u, 0x14292967u,
	0x27B70A85u, 0x2E1B2138u, 0x4D2C6DFCu, 0x53380D13u, 0x650A7354u, 0x766A0ABBu, 0x81C2C92Eu, 0x92722C85u,
	0xA2BFE8A1u, 0xA81A664Bu, 0xC24B8B70u, 0xC76C51A3u, 0xD192E819u, 0xD6990624u, 0xF40E3585u, 0x106AA070u,
	0x19A4C116u, 0x1E376C08u, 0x2748774Cu, 0x34B0BCB5u, 0x391C0CB3u, 0x4ED8AA4Au, 0x5B9CCA4Fu, 0x682E6FF3u,
	0x748F82EEu, 0x78A5636Fu, 0x84C87814u, 0x8CC70208u, 0x90BEFFFAu, 0xA4506CEBu, 0xBEF9A3F7u, 0xC67178F2u
};

const uint32_t base::sha256_start [ 8 ] = { 0x6A09E667u, 0xBB67AE85u, 0x3C6EF372u, 0xA54FF53Au, 0x510E527Fu, 0x9B05688Cu, 0x1F83D9ABu, 0x5BE0CD19u };

const uint32_t base::sha224_start [ 8 ] = { 0xC1059ED8u, 0x367CD507u, 0x3070DD17u, 0xF70E5939u, 0xFFC00B31u, 0x68581511u, 0x64F98FA7u, 0xBEFA4FA4u };

const uint64_t base::sha512_steps [ 80 ] = {
	0x428A2F98D728AE22ull, 0x7137449123EF65CDull, 0xB5C0FBCFEC4D3B2Full, 0xE9B5DBA58189DBBCull,
	0x3956C25BF348B538ull, 0x59F111F1B605D019ull, 0x923F82A4AF194F9Bull, 0xAB1C5ED5DA6D8118ull,
	0xD807AA98A3030242ull, 0x12835B0145706FBEull, 0x243185BE4EE4B28Cull, 0x550C7DC3D5FFB4E2ull,
	0x72BE5D74F27B896Full, 0x80DEB1FE3B1696B1ull, 0x9BDC06A725C71235ull, 0xC19BF174CF692694ull,
	0xE49B69C19EF14AD2ull, 0xEFBE4786384F25E3ull, 0x0FC19DC68B8CD5B5ull, 0x240CA1CC77AC9C65ull,
	0x2DE92C6F592B0275ull, 0x4A7484AA6EA6E483ull, 0x5CB0A9DCBD41FBD4ull, 0x76F988DA831153B5ull,
	0x983E5152EE66DFABull, 0xA831C66D2DB43210ull, 0xB00327C898FB213Full, 0xBF597FC7BEEF0EE4ull,
	0xC6E00BF33DA88FC2ull, 0xD5A79147930AA725ull, 0x06CA6351E003826Full, 0x142929670A0E6E70ull,
	0x27B70A8546D22FFCull, 0x2E1B21385C26C926ull, 0x4D2C6DFC5AC42AEDull, 0x53380D139D95B3DFull,
	0x650A73548BAF63DEull, 0x766A0ABB3C77B2A8ull, 0x81C2C92E47EDAEE6ull, 0x92722C851482353Bull,
	0xA2BFE8A14CF10364ull, 0xA81A664BBC423001ull, 0xC24B8B70D0F89791ull, 0xC76C51A30654BE30ull,
	0xD192E819D6EF5218ull, 0xD69906245565A910ull, 0xF40E35855771202Aull, 0x106AA07032BBD1B8ull,
	0x19A4C116B8D2D0C8ull, 0x1E376C085141AB53ull, 0x2748774CDF8EEB99ull, 0x34B0BCB5E19B48A8ull,
	0x391C0CB3C5C95A63ull, 0x4ED8AA4AE3418ACBull, 0x5B9CCA4F7763E373ull, 0x682E6FF3D6B2B8A3ull,
	0x748F82EE5DEFB2FCull, 0x78A5636F43172F60ull, 0x84C87814A1F0AB72ull, 0x8CC702081A6439ECull,
	0x90BEFFFA23631E28ull, 0xA4506CEBDE82BDE9ull, 0xBEF9A3F7B2C67915ull, 0xC67178F2E372532Bull,
	0xCA273ECEEA26619Cull, 0xD186B8C721C0C207ull, 0xEADA7DD6CDE0EB1Eull, 0xF57D4F7FEE6ED178ull,
	0x06F067AA72176FBAull, 0x0A637DC5A2C898A6ull, 0x113F9804BEF90DAEull, 0x1B710B35131C471Bull,
	0x28DB77F523047D84ull, 0x32CAAB7B40C72493ull, 0x3C9EBE0A15C9BEBCull, 0x431D67C49C100D4Cull,
	0x4CC5D4BECB3E42B6ull, 0x597F299CFC657E2Aull, 0x5FCB6FAB3AD6FAECull, 0x6C44198C4A475817ull
};

const uint64_t base::sha512_start [ 8 ] = { 0x6A09E667F3BCC908ull, 0xBB67AE8584CAA73Bull, 0x3C6EF372FE94F82Bull, 0xA54FF53A5F1D36F1ull, 0x510E527FADE682D1ull, 0x9B05688C2B3E6C1Full, 0x1F83D9ABFB41BD6Bull, 0x5BE0CD19137E2179ull };

const uint64_t base::sha384_start [ 8 ] = { 0xCBBB9D5DC1059ED8ull, 0x629A292A367CD507ull, 0x9159015A3070DD17ull, 0x152FECD8F70E5939ull, 0x67332667FFC00B31ull, 0x8EB44A8768581511ull, 0xDB0C2E0D64F98FA7ull, 0x47B5481DBEFA4FA4ull };

uint32_t base::sha_rotate ( uint32_t value, int32_t by ) {
	return ( value >> by ) | ( value << ( 32 - by ) );
}

uint64_t base::sha_rotate_wide ( uint64_t value, int32_t by ) {
	return ( value >> by ) | ( value << ( 64 - by ) );
}

void base::sha1_block ( uint32_t* state, const uint8_t* block ) {
	uint32_t words [ 80 ];
	uint32_t a = state [ 0 ];
	uint32_t b = state [ 1 ];
	uint32_t c = state [ 2 ];
	uint32_t d = state [ 3 ];
	uint32_t e = state [ 4 ];

	for ( int32_t i = 0; i < 16; i++ )
		words [ i ] = static_cast < uint32_t > ( block [ i * 4 ] ) << 24 | static_cast < uint32_t > ( block [ i * 4 + 1 ] ) << 16 | static_cast < uint32_t > ( block [ i * 4 + 2 ] ) << 8 | static_cast < uint32_t > ( block [ i * 4 + 3 ] );

	for ( int32_t i = 16; i < 80; i++ )
		words [ i ] = sha_rotate ( words [ i - 3 ] ^ words [ i - 8 ] ^ words [ i - 14 ] ^ words [ i - 16 ], 31 );

	for ( int32_t i = 0; i < 80; i++ ) {
		uint32_t mixed = i < 20 ? ( b & c ) | ( ~b & d ) : i < 40 ? b ^ c ^ d : i < 60 ? ( b & c ) | ( b & d ) | ( c & d ) : b ^ c ^ d;
		uint32_t step = i < 20 ? 0x5A827999u : i < 40 ? 0x6ED9EBA1u : i < 60 ? 0x8F1BBCDCu : 0xCA62C1D6u;
		uint32_t next = sha_rotate ( a, 27 ) + mixed + e + step + words [ i ];

		e = d;
		d = c;
		c = sha_rotate ( b, 2 );
		b = a;
		a = next;
	}

	state [ 0 ] += a;
	state [ 1 ] += b;
	state [ 2 ] += c;
	state [ 3 ] += d;
	state [ 4 ] += e;
}

void base::sha256_block ( uint32_t* state, const uint8_t* block ) {
	uint32_t words [ 64 ];
	uint32_t work [ 8 ];

	for ( int32_t i = 0; i < 16; i++ )
		words [ i ] = static_cast < uint32_t > ( block [ i * 4 ] ) << 24 | static_cast < uint32_t > ( block [ i * 4 + 1 ] ) << 16 | static_cast < uint32_t > ( block [ i * 4 + 2 ] ) << 8 | static_cast < uint32_t > ( block [ i * 4 + 3 ] );

	for ( int32_t i = 16; i < 64; i++ ) {
		uint32_t low = sha_rotate ( words [ i - 15 ], 7 ) ^ sha_rotate ( words [ i - 15 ], 18 ) ^ ( words [ i - 15 ] >> 3 );
		uint32_t high = sha_rotate ( words [ i - 2 ], 17 ) ^ sha_rotate ( words [ i - 2 ], 19 ) ^ ( words [ i - 2 ] >> 10 );

		words [ i ] = words [ i - 16 ] + low + words [ i - 7 ] + high;
	}

	for ( int32_t i = 0; i < 8; i++ )
		work [ i ] = state [ i ];

	for ( int32_t i = 0; i < 64; i++ ) {
		uint32_t big_e = sha_rotate ( work [ 4 ], 6 ) ^ sha_rotate ( work [ 4 ], 11 ) ^ sha_rotate ( work [ 4 ], 25 );
		uint32_t choose = ( work [ 4 ] & work [ 5 ] ) ^ ( ~work [ 4 ] & work [ 6 ] );
		uint32_t first = work [ 7 ] + big_e + choose + sha256_steps [ i ] + words [ i ];
		uint32_t big_a = sha_rotate ( work [ 0 ], 2 ) ^ sha_rotate ( work [ 0 ], 13 ) ^ sha_rotate ( work [ 0 ], 22 );
		uint32_t major = ( work [ 0 ] & work [ 1 ] ) ^ ( work [ 0 ] & work [ 2 ] ) ^ ( work [ 1 ] & work [ 2 ] );
		uint32_t second = big_a + major;

		for ( int32_t k = 7; k > 0; k-- )
			work [ k ] = work [ k - 1 ];

		work [ 4 ] += first;
		work [ 0 ] = first + second;
	}

	for ( int32_t i = 0; i < 8; i++ )
		state [ i ] += work [ i ];
}

void base::sha512_block ( uint64_t* state, const uint8_t* block ) {
	uint64_t words [ 80 ];
	uint64_t work [ 8 ];

	for ( int32_t i = 0; i < 16; i++ ) {
		words [ i ] = 0;

		for ( int32_t k = 0; k < 8; k++ )
			words [ i ] = words [ i ] << 8 | static_cast < uint64_t > ( block [ i * 8 + k ] );
	}

	for ( int32_t i = 16; i < 80; i++ ) {
		uint64_t low = sha_rotate_wide ( words [ i - 15 ], 1 ) ^ sha_rotate_wide ( words [ i - 15 ], 8 ) ^ ( words [ i - 15 ] >> 7 );
		uint64_t high = sha_rotate_wide ( words [ i - 2 ], 19 ) ^ sha_rotate_wide ( words [ i - 2 ], 61 ) ^ ( words [ i - 2 ] >> 6 );

		words [ i ] = words [ i - 16 ] + low + words [ i - 7 ] + high;
	}

	for ( int32_t i = 0; i < 8; i++ )
		work [ i ] = state [ i ];

	for ( int32_t i = 0; i < 80; i++ ) {
		uint64_t big_e = sha_rotate_wide ( work [ 4 ], 14 ) ^ sha_rotate_wide ( work [ 4 ], 18 ) ^ sha_rotate_wide ( work [ 4 ], 41 );
		uint64_t choose = ( work [ 4 ] & work [ 5 ] ) ^ ( ~work [ 4 ] & work [ 6 ] );
		uint64_t first = work [ 7 ] + big_e + choose + sha512_steps [ i ] + words [ i ];
		uint64_t big_a = sha_rotate_wide ( work [ 0 ], 28 ) ^ sha_rotate_wide ( work [ 0 ], 34 ) ^ sha_rotate_wide ( work [ 0 ], 39 );
		uint64_t major = ( work [ 0 ] & work [ 1 ] ) ^ ( work [ 0 ] & work [ 2 ] ) ^ ( work [ 1 ] & work [ 2 ] );
		uint64_t second = big_a + major;

		for ( int32_t k = 7; k > 0; k-- )
			work [ k ] = work [ k - 1 ];

		work [ 4 ] += first;
		work [ 0 ] = first + second;
	}

	for ( int32_t i = 0; i < 8; i++ )
		state [ i ] += work [ i ];
}

void base::sha1 ( const uint8_t* data, int64_t size, uint8_t* out ) {
	uint32_t state [ 5 ] = { 0x67452301u, 0xEFCDAB89u, 0x98BADCFEu, 0x10325476u, 0xC3D2E1F0u };
	uint8_t tail [ 128 ];
	int64_t whole = size / 64 * 64;
	int32_t left = static_cast < int32_t > ( size - whole );
	int32_t blocks = left < 56 ? 1 : 2;
	uint64_t bits = static_cast < uint64_t > ( size ) * 8;

	for ( int64_t at = 0; at < whole; at += 64 )
		sha1_block ( state, data + at );

	base::fill ( tail, 0, 128 );
	base::copy ( tail, data + whole, static_cast < size_t > ( left ) );
	tail [ left ] = 0x80;

	for ( int32_t i = 0; i < 8; i++ )
		tail [ blocks * 64 - 1 - i ] = static_cast < uint8_t > ( bits >> ( i * 8 ) );

	for ( int32_t i = 0; i < blocks; i++ )
		sha1_block ( state, tail + i * 64 );

	for ( int32_t i = 0; i < 20; i++ )
		out [ i ] = static_cast < uint8_t > ( state [ i / 4 ] >> ( 24 - ( i % 4 ) * 8 ) );
}

void base::sha256 ( const uint8_t* data, int64_t size, uint8_t* out, bool short_form ) {
	uint32_t state [ 8 ];
	uint8_t tail [ 128 ];
	int64_t whole = size / 64 * 64;
	int32_t left = static_cast < int32_t > ( size - whole );
	int32_t blocks = left < 56 ? 1 : 2;
	uint64_t bits = static_cast < uint64_t > ( size ) * 8;

	for ( int32_t i = 0; i < 8; i++ )
		state [ i ] = short_form ? sha224_start [ i ] : sha256_start [ i ];

	for ( int64_t at = 0; at < whole; at += 64 )
		sha256_block ( state, data + at );

	base::fill ( tail, 0, 128 );
	base::copy ( tail, data + whole, static_cast < size_t > ( left ) );
	tail [ left ] = 0x80;

	for ( int32_t i = 0; i < 8; i++ )
		tail [ blocks * 64 - 1 - i ] = static_cast < uint8_t > ( bits >> ( i * 8 ) );

	for ( int32_t i = 0; i < blocks; i++ )
		sha256_block ( state, tail + i * 64 );

	for ( int32_t i = 0; i < ( short_form ? 28 : 32 ); i++ )
		out [ i ] = static_cast < uint8_t > ( state [ i / 4 ] >> ( 24 - ( i % 4 ) * 8 ) );
}

void base::sha512 ( const uint8_t* data, int64_t size, uint8_t* out, bool short_form ) {
	uint64_t state [ 8 ];
	uint8_t tail [ 256 ];
	int64_t whole = size / 128 * 128;
	int32_t left = static_cast < int32_t > ( size - whole );
	int32_t blocks = left < 112 ? 1 : 2;
	uint64_t bits = static_cast < uint64_t > ( size ) * 8;

	for ( int32_t i = 0; i < 8; i++ )
		state [ i ] = short_form ? sha384_start [ i ] : sha512_start [ i ];

	for ( int64_t at = 0; at < whole; at += 128 )
		sha512_block ( state, data + at );

	base::fill ( tail, 0, 256 );
	base::copy ( tail, data + whole, static_cast < size_t > ( left ) );
	tail [ left ] = 0x80;

	for ( int32_t i = 0; i < 8; i++ )
		tail [ blocks * 128 - 1 - i ] = static_cast < uint8_t > ( bits >> ( i * 8 ) );

	for ( int32_t i = 0; i < blocks; i++ )
		sha512_block ( state, tail + i * 128 );

	for ( int32_t i = 0; i < ( short_form ? 48 : 64 ); i++ )
		out [ i ] = static_cast < uint8_t > ( state [ i / 8 ] >> ( 56 - ( i % 8 ) * 8 ) );
}