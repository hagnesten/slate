#include "proof/base_proof/base_proof.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "base/math/math.h"
#include "base/memory/memory.h"
#include "base/ring/ring.h"
#include "host/threads/threads.h"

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