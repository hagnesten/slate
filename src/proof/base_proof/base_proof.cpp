#include "proof/base_proof/base_proof.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "base/math/math.h"
#include "base/memory/memory.h"
#include "base/ring/ring.h"
#include "base/sha/sha.h"
#include "host/threads/threads.h"
#include "host/files/files.h"

void proof::share_check_inner ( void* context, int32_t first, int32_t last ) {
	share_check& check = *static_cast < share_check* > ( context );

	__atomic_add_fetch ( &check.nested, last - first, __ATOMIC_ACQ_REL );
}

void proof::share_check_rows ( void* context, int32_t first, int32_t last ) {
	share_check& check = *static_cast < share_check* > ( context );

	__atomic_add_fetch ( &check.calls, 1, __ATOMIC_ACQ_REL );

	for ( int32_t row = first; row < last; row++ ) {
		void* block = base::allocate ( static_cast < size_t > ( 64 + row ) );

		base::fill ( block, static_cast < uint8_t > ( row ), static_cast < size_t > ( 64 + row ) );

		if ( static_cast < uint8_t* > ( block ) [ 63 + row ] == static_cast < uint8_t > ( row ) )
			__atomic_add_fetch ( &check.allocated, 1, __ATOMIC_ACQ_REL );

		base::release ( block );
		__atomic_add_fetch ( &check.marks [ row ], 1, __ATOMIC_ACQ_REL );
	}

	if ( first == 0 )
		host::share_rows ( share_check_inner, context, 40, 1 );
}

bool proof::threads_cover_every_row ( ) {
	int64_t before = base::live_blocks ( );
	bool fine = true;

	host::share_start ( );

	for ( int32_t round = 0; round < 200 && fine; round++ ) {
		share_check check;
		int32_t rows = 1 + ( round * 37 ) % 997;

		host::share_rows ( share_check_rows, &check, rows, 1 + round % 5 );

		for ( int32_t row = 0; row < 997; row++ )
			fine = fine && check.marks [ row ] == ( row < rows ? 1 : 0 );

		fine = fine && check.nested == 40 && check.allocated == rows;
	}

	share_check single;
	int32_t kept = host::share_now.limit;

	host::share_now.limit = 1;
	host::share_rows ( share_check_rows, &single, 500, 1 );
	host::share_now.limit = kept;
	fine = fine && single.calls == 1 && single.marks [ 499 ] == 1 && host::share_hands ( ) >= 1;

	return fine && base::live_blocks ( ) == before && ( host::share_cores ( ) < 2 || host::share_now.workers > 0 );
}

bool proof::sound_ring_wraps_and_pads ( ) {
	base::sound_ring ring;
	int16_t in [ 20 ];
	int16_t out [ 20 ];

	for ( int32_t i = 0; i < 20; i++ )
		in [ i ] = static_cast < int16_t > ( 100 + i );

	base::ring_make ( ring, 8 );

	bool first = base::ring_put ( ring, in, 6 ) == 6 && base::ring_room ( ring ) == 2;
	bool taken = base::ring_take ( ring, out, 4 ) == 4 && out [ 0 ] == 100 && out [ 7 ] == 107;
	bool wrapped = base::ring_put ( ring, in, 10 ) == 6 && base::ring_room ( ring ) == 0;
	bool drained = base::ring_take ( ring, out, 10 ) == 8;
	bool ordered = out [ 0 ] == 108 && out [ 3 ] == 111 && out [ 4 ] == 100 && out [ 15 ] == 111 && out [ 16 ] == 0 && out [ 19 ] == 0;

	base::ring_put ( ring, in, 3 );
	base::ring_drop ( ring );

	return first && taken && wrapped && drained && ordered && base::ring_room ( ring ) == 8 && base::ring_take ( ring, out, 2 ) == 0 && out [ 0 ] == 0;
}

bool proof::list_grows_and_removes ( ) {
	base::list < int32_t > numbers;

	for ( int32_t i = 0; i < 1000; i++ )
		numbers.push ( i * 3 );

	if ( numbers.count ( ) != 1000 || numbers [ 999 ] != 2997 )
		return false;

	numbers.remove_at ( 0 );
	numbers.pop ( );

	if ( numbers.count ( ) != 998 || numbers [ 0 ] != 3 || numbers.back ( ) != 2994 )
		return false;

	numbers.resize ( 4 );

	int32_t sum = 0;

	for ( int32_t value : numbers )
		sum += value;

	numbers.clear ( );

	return sum == 3 + 6 + 9 + 12 && numbers.empty ( );
}

bool proof::text_copies_and_moves ( ) {
	base::text first ( "layer" );
	base::text second = first;
	base::text third = static_cast < base::text&& > ( first );

	second.set ( "keyframe", 3 );

	return third.is ( "layer" ) && second.is ( "key" ) && first.empty ( ) && third.size == 5;
}

bool proof::writer_formats_numbers ( ) {
	base::writer line;

	line.add ( "f" ).number ( -120 ).letter ( ' ' ).hex ( 0xBEEF, 6 ).letter ( ' ' ).fixed ( 23.976, 2 ).letter ( ' ' ).padded ( 7, 3 );

	return base::equal ( line.get ( ), "f-120 00beef 23.98 007" );
}

bool proof::strings_parse_and_convert ( ) {
	double number = 0.0;
	int64_t whole = 0;
	uint32_t code = 0;
	char packed [ 8 ] = { };
	wchar_t wide [ 16 ] = { };
	char back [ 16 ] = { };

	if ( !base::parse_number ( "-12.5", number ) || number != -12.5 )
		return false;

	if ( !base::parse_whole ( "4096", whole ) || whole != 4096 )
		return false;

	if ( base::find ( "composition", "posit" ) != 3 || !base::starts ( "slate_layer", "slate_" ) )
		return false;

	int32_t used = base::put_code ( 0x20AC, packed );

	if ( used != 3 || base::next_code ( packed, code ) != 3 || code != 0x20AC )
		return false;

	base::widen ( "caf\xC3\xA9", wide, 16 );
	base::narrow ( wide, back, 16 );

	return base::equal ( back, "caf\xC3\xA9" ) && base::length ( back ) == 5;
}

bool proof::math_matches_known_values ( ) {
	if ( base::absolute ( base::sine ( base::pi * 0.5f ) - 1.0f ) > 0.0001f )
		return false;

	if ( base::absolute ( base::cosine ( base::pi ) + 1.0f ) > 0.0001f )
		return false;

	if ( base::absolute ( base::root ( 2.0f ) - 1.41421356f ) > 0.0001f )
		return false;

	if ( base::absolute ( base::power ( 2.0f, 10.0f ) - 1024.0f ) > 0.05f )
		return false;

	if ( base::absolute ( base::logarithm ( base::exponent ( 1.5f ) ) - 1.5f ) > 0.0001f )
		return false;

	return base::floor ( -1.5f ) == -2.0f && base::ceil ( 1.25f ) == 2.0f && base::round ( 2.5f ) == 3.0f && base::clamp ( 9, 0, 4 ) == 4;
}

bool proof::sha_all_match ( const uint8_t* data, int64_t size, const char* const* expected ) {
	uint8_t digest [ 64 ];
	int32_t sizes [ 5 ] = { 20, 28, 32, 48, 64 };
	bool ok = true;

	for ( int32_t kind = 0; kind < 5; kind++ ) {
		base::writer text;

		if ( kind == 0 )
			base::sha1 ( data, size, digest );
		else if ( kind < 3 )
			base::sha256 ( data, size, digest, kind == 1 );
		else
			base::sha512 ( data, size, digest, kind == 3 );

		for ( int32_t i = 0; i < sizes [ kind ]; i++ )
			text.hex ( digest [ i ], 2 );

		if ( !base::equal_loose ( text.get ( ), expected [ kind ] ) ) {
			base::writer said;

			said.add ( "sha digest " ).number ( kind ).add ( " of " ).number ( size ).add ( " bytes: " ).add ( text.get ( ) ).add ( "\n" );
			host::print ( said.get ( ) );
			ok = false;
		}
	}

	return ok;
}

bool proof::sha_matches_known_digests ( ) {
	const char* abc [ 5 ] = { "a9993e364706816aba3e25717850c26c9cd0d89d", "23097d223405d8228642a477bda255b32aadbce4bda0b3f7e36c9da7", "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", "cb00753f45a35e8bb5a03d699ac65007272c32ab0eded1631a8b605a43ff5bed8086072ba1e7cc2358baeca134c825a7", "ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f" };
	const char* empty [ 5 ] = { "da39a3ee5e6b4b0d3255bfef95601890afd80709", "d14a028c2a3a2bc9476102bb288234c415a2b01f828ea62ac5b3e42f", "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855", "38b060a751ac96384cd9327eb1b1e36a21fdb71114be07434c0cc7bf63f6e1da274edebfe76f65fbd51ad2f14898b95b", "cf83e1357eefb8bdf1542850d66d8007d620e4050b5715dc83f4a921d36ce9ce47d0d13c5d85f2b0ff8318d2877eec2f63b931bd47417a81a538327af927da3e" };
	const char* long_line [ 5 ] = { "84983e441c3bd26ebaae4aa1f95129e5e54670f1", "75388b16512776cc5dba5da1fd890150b0c6455cb4f58b1952522525", "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1", "3391fdddfc8dc7393707a65b1b4709397cf8b1d162af05abfe8f450de5f36bc6b0455a8520bc4e6f5fe95b1fe3c8452b", "204a8fc6dda82f0a0ced7beb8e08a41657c16ef468b228a8279be331a703c33596fd15c13b1b07f9aa1d3bea57789ca031ad85c7a71dd70354ec631238ca3445" };
	const char* million [ 5 ] = { "34aa973cd4c4daa4f61eeb2bdbad27316534016f", "20794655980c91d8bbb4c1ea97618a4bf03f42581948b2ee4ee7ad67", "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0", "9d0e1809716474cb086e834e310a4a1ced149e9c00f248527972cec5704c2a5b07b8b3dc38ecc4ebae97ddd87f3d8985", "e718483d0ce769644e2e42c7bc15b4638e1f98b13b2044285632a803afa973ebde0ff244877ea60a4cb0432ce577c31beb009c5c2c49aa2e4eadb217ad8cc09b" };
	const char* ramp [ 5 ] = { "ac2a264c8ec1f4232a40854e8239bc3a697ab1d2", "591b51555cc8c83f6951d9ec73d834d6d17865fecdb543605471a562", "f3a25aa93aa2fbba28d79260535bbd6a5eb0fc1c24a8b0f04e12b484c1dfe363", "6bee04118003cf5630ccb22cdb53f78dc079231c7d09209955dfc34234cbab03d41da198e30bf1e77ef8b289ddd794ec", "f1721f49518ee462a3d81def26d81037cd474b4254b85ad7c8f1509594d0177bbb996ee9625813852bacac108c2a72c83a8587050fec1dcda64730d6470953e6" };
	const char* line = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
	base::list < uint8_t > many;
	base::list < uint8_t > steps;
	bool ok = true;

	for ( int32_t i = 0; i < 1000000; i++ )
		many.push ( 'a' );

	for ( int32_t i = 0; i < 768; i++ )
		steps.push ( static_cast < uint8_t > ( i & 255 ) );

	ok = sha_all_match ( reinterpret_cast < const uint8_t* > ( "abc" ), 3, abc ) && ok;
	ok = sha_all_match ( reinterpret_cast < const uint8_t* > ( "" ), 0, empty ) && ok;
	ok = sha_all_match ( reinterpret_cast < const uint8_t* > ( line ), base::length ( line ), long_line ) && ok;
	ok = sha_all_match ( many.data ( ), many.count ( ), million ) && ok;
	ok = sha_all_match ( steps.data ( ), steps.count ( ), ramp ) && ok;

	return ok;
}

void proof::big_root ( const base::limbs& number, uint32_t degree, base::limbs& out ) {
	base::limbs one;
	base::limbs guess;
	bool negative = false;

	base::big_from_whole ( 1, negative, one );
	base::big_shift_left ( one, base::big_bit_length ( number ) / degree + 1, guess );

	for ( ;; ) {
		base::limbs power = guess;
		base::limbs quotient;
		base::limbs rest;
		base::limbs scaled;
		base::limbs sum;
		base::limbs next;
		base::limbs factor;

		for ( uint32_t k = 2; k < degree; k++ ) {
			base::limbs grown;

			base::big_multiply ( power, guess, grown );
			power = grown;
		}

		base::big_divide ( number, power, quotient, rest );
		base::big_from_whole ( static_cast < int64_t > ( degree - 1 ), negative, factor );
		base::big_multiply ( guess, factor, scaled );
		base::big_add ( scaled, quotient, sum );
		base::big_divide_small ( sum, degree, next );

		if ( base::big_compare ( next, guess ) >= 0 )
			break;

		guess = next;
	}

	out = guess;
}

uint64_t proof::low_bits ( const base::limbs& number ) {
	uint64_t low = number.count ( ) > 0 ? number [ 0 ] : 0u;
	uint64_t high = number.count ( ) > 1 ? number [ 1 ] : 0u;

	return low | high << 32;
}

bool proof::sha_constants_come_from_primes ( ) {
	int32_t primes [ 80 ];
	int32_t found = 0;
	bool ok = true;

	for ( int32_t k = 2; found < 80; k++ ) {
		bool prime = true;

		for ( int32_t i = 0; i < found && primes [ i ] * primes [ i ] <= k; i++ )
			prime = prime && k % primes [ i ] != 0;

		if ( prime )
			primes [ found++ ] = k;
	}

	for ( int32_t i = 0; i < 80; i++ ) {
		base::limbs prime;
		base::limbs wide;
		base::limbs narrow;
		base::limbs root;
		bool negative = false;

		base::big_from_whole ( primes [ i ], negative, prime );
		base::big_shift_left ( prime, 192, wide );
		big_root ( wide, 3, root );
		ok = ok && low_bits ( root ) == base::sha512_steps [ i ];

		if ( i < 64 ) {
			base::big_shift_left ( prime, 96, narrow );
			big_root ( narrow, 3, root );
			ok = ok && static_cast < uint32_t > ( low_bits ( root ) ) == base::sha256_steps [ i ];
		}

		if ( i < 16 ) {
			base::big_shift_left ( prime, 128, wide );
			big_root ( wide, 2, root );

			uint64_t start = low_bits ( root );

			ok = ok && start == ( i < 8 ? base::sha512_start [ i ] : base::sha384_start [ i - 8 ] );
			ok = ok && static_cast < uint32_t > ( start >> 32 ) == ( i < 8 ? base::sha256_start [ i ] : static_cast < uint32_t > ( base::sha384_start [ i - 8 ] >> 32 ) );
			ok = ok && ( i < 8 || static_cast < uint32_t > ( start ) == base::sha224_start [ i - 8 ] );
		}
	}

	return ok;
}

bool proof::memory_returns_every_block ( ) {
	int64_t before = base::live_blocks ( );
	void* blocks [ 64 ] = { };

	for ( int32_t i = 0; i < 64; i++ ) {
		blocks [ i ] = base::allocate ( static_cast < size_t > ( 16 + i * 257 ) );
		base::fill ( blocks [ i ], static_cast < uint8_t > ( i ), static_cast < size_t > ( 16 + i * 257 ) );
	}

	blocks [ 3 ] = base::reallocate ( blocks [ 3 ], 100000 );

	bool kept = static_cast < uint8_t* > ( blocks [ 3 ] ) [ 700 ] == 3;

	for ( int32_t i = 0; i < 64; i++ )
		base::release ( blocks [ i ] );

	return kept && base::live_blocks ( ) == before;
}