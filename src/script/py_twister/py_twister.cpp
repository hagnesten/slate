#include "script/py_twister/py_twister.h"
#include "script/py_extras/py_extras.h"
#include "base/bigint/bigint.h"
#include "base/sha/sha.h"
#include "base/memory/memory.h"
#include "host/entropy/entropy.h"
#include "host/clock/clock.h"

bool script::py_twister_state ( machine& m, const value& state ) {
	if ( state.type != kind::LIST || state.ref->items.count ( ) != py_twister_size + 1 )
		return vm_raise ( m, "TypeError", "invalid random state" );

	return true;
}

void script::py_twister_seed ( base::list < value >& state, const base::limbs& key ) {
	uint32_t words [ py_twister_size ];
	int32_t length = key.count ( ) > 0 ? key.count ( ) : 1;
	int32_t i = 1;
	int32_t j = 0;

	words [ 0 ] = 19650218u;

	for ( int32_t k = 1; k < py_twister_size; k++ )
		words [ k ] = 1812433253u * ( words [ k - 1 ] ^ ( words [ k - 1 ] >> 30 ) ) + static_cast < uint32_t > ( k );

	for ( int32_t k = py_twister_size > length ? py_twister_size : length; k > 0; k-- ) {
		uint32_t part = key.count ( ) > 0 ? key [ j ] : 0u;

		words [ i ] = ( words [ i ] ^ ( ( words [ i - 1 ] ^ ( words [ i - 1 ] >> 30 ) ) * 1664525u ) ) + part + static_cast < uint32_t > ( j );
		i++;
		j++;

		if ( i >= py_twister_size ) {
			words [ 0 ] = words [ py_twister_size - 1 ];
			i = 1;
		}

		if ( j >= length )
			j = 0;
	}

	for ( int32_t k = py_twister_size - 1; k > 0; k-- ) {
		words [ i ] = ( words [ i ] ^ ( ( words [ i - 1 ] ^ ( words [ i - 1 ] >> 30 ) ) * 1566083941u ) ) - static_cast < uint32_t > ( i );
		i++;

		if ( i >= py_twister_size ) {
			words [ 0 ] = words [ py_twister_size - 1 ];
			i = 1;
		}
	}

	words [ 0 ] = 0x80000000u;
	state.clear ( );

	for ( int32_t k = 0; k < py_twister_size; k++ )
		state.push ( make_int ( words [ k ] ) );

	state.push ( make_int ( py_twister_size ) );
}

uint32_t script::py_twister_next ( base::list < value >& state ) {
	int64_t at = state [ py_twister_size ].whole;

	if ( at >= py_twister_size || at < 0 ) {
		uint32_t words [ py_twister_size ];

		for ( int32_t k = 0; k < py_twister_size; k++ )
			words [ k ] = static_cast < uint32_t > ( state [ k ].whole );

		for ( int32_t k = 0; k < py_twister_size; k++ ) {
			uint32_t mixed = ( words [ k ] & 0x80000000u ) | ( words [ ( k + 1 ) % py_twister_size ] & 0x7FFFFFFFu );

			words [ k ] = words [ ( k + 397 ) % py_twister_size ] ^ ( mixed >> 1 ) ^ ( ( mixed & 1u ) ? 0x9908B0DFu : 0u );
		}

		for ( int32_t k = 0; k < py_twister_size; k++ )
			state [ k ] = make_int ( words [ k ] );

		at = 0;
	}

	uint32_t made = static_cast < uint32_t > ( state [ static_cast < int32_t > ( at ) ].whole );

	state [ py_twister_size ] = make_int ( at + 1 );
	made ^= made >> 11;
	made ^= ( made << 7 ) & 0x9D2C5680u;
	made ^= ( made << 15 ) & 0xEFC60000u;
	made ^= made >> 18;

	return made;
}

bool script::py_twister_key ( machine& m, const value& seed, base::limbs& key ) {
	bool negative = false;

	key.clear ( );

	if ( seed.type == kind::NONE || vm_is_missing ( seed ) ) {
		uint8_t bytes [ py_twister_size * 4 ];

		if ( !host::random_bytes ( bytes, py_twister_size * 4 ) ) {
			double moments [ 2 ] = { host::seconds_now ( ), host::epoch_milliseconds ( ) };
			uint8_t digest [ 64 ];

			base::sha512 ( reinterpret_cast < const uint8_t* > ( moments ), 16, digest, false );

			for ( int32_t k = 0; k < py_twister_size * 4; k++ )
				bytes [ k ] = digest [ k % 64 ] ^ static_cast < uint8_t > ( k * 131 );
		}

		for ( int32_t k = 0; k < py_twister_size; k++ )
			key.push ( static_cast < uint32_t > ( bytes [ k * 4 ] ) | static_cast < uint32_t > ( bytes [ k * 4 + 1 ] ) << 8 | static_cast < uint32_t > ( bytes [ k * 4 + 2 ] ) << 16 | static_cast < uint32_t > ( bytes [ k * 4 + 3 ] ) << 24 );

		return true;
	}

	if ( seed.type == kind::BIG ) {
		key = seed.ref->digits;

		return true;
	}

	if ( seed.type == kind::INT || seed.type == kind::BOOL ) {
		base::big_from_whole ( seed.type == kind::BOOL ? ( seed.flag ? 1 : 0 ) : seed.whole, negative, key );

		return true;
	}

	if ( seed.type == kind::REAL ) {
		int64_t hashed = 0;

		if ( !py_hash_value ( m, seed, hashed ) )
			return false;

		uint64_t bits = static_cast < uint64_t > ( hashed );

		key.push ( static_cast < uint32_t > ( bits & 0xFFFFFFFFull ) );
		key.push ( static_cast < uint32_t > ( bits >> 32 ) );
		base::big_trim ( key );

		return true;
	}

	if ( seed.type == kind::TEXT ) {
		int32_t size = seed.ref->text.size;
		base::list < uint8_t > bytes;
		uint8_t digest [ 64 ];

		for ( int32_t k = 0; k < size; k++ )
			bytes.push ( static_cast < uint8_t > ( seed.ref->text.chars [ k ] ) );

		base::sha512 ( bytes.data ( ), size, digest, false );

		for ( int32_t k = 0; k < 64; k++ )
			bytes.push ( digest [ k ] );

		int32_t total = bytes.count ( );

		for ( int32_t k = 0; k < total; k++ ) {
			int32_t from_end = total - 1 - k;

			while ( key.count ( ) <= from_end / 4 )
				key.push ( 0u );

			key [ from_end / 4 ] |= static_cast < uint32_t > ( bytes [ k ] ) << ( ( from_end % 4 ) * 8 );
		}

		base::big_trim ( key );

		return true;
	}

	return vm_raise ( m, "TypeError", "The only supported seed types are:\nNone, int, float, str, bytes, and bytearray." );
}

bool script::py_twister_call ( machine& m, py which, py_args& given, value& out ) {
	if ( which == py::MT_SEED ) {
		base::limbs key;
		value state = make_list ( *m.memory );

		if ( !py_twister_key ( m, given.count > 0 ? given.items [ 0 ] : make_none ( ), key ) )
			return false;

		base::big_trim ( key );
		py_twister_seed ( state.ref->items, key );
		out = state;

		return true;
	}

	if ( which == py::MT_ENTROPY ) {
		int64_t wanted = given.count > 0 && given.items [ 0 ].type == kind::INT ? given.items [ 0 ].whole : 0;
		int32_t count = static_cast < int32_t > ( ( wanted + 31 ) / 32 );
		base::list < uint8_t > bytes;
		base::limbs words;

		if ( wanted <= 0 || wanted > 1 << 24 ) {
			out = make_int ( 0 );

			return true;
		}

		bytes.resize ( count * 4 );

		if ( !host::random_bytes ( bytes.data ( ), count * 4 ) )
			return vm_raise ( m, "OSError", "no source of randomness on this system" );

		for ( int32_t k = 0; k < count; k++ )
			words.push ( static_cast < uint32_t > ( bytes [ k * 4 ] ) | static_cast < uint32_t > ( bytes [ k * 4 + 1 ] ) << 8 | static_cast < uint32_t > ( bytes [ k * 4 + 2 ] ) << 16 | static_cast < uint32_t > ( bytes [ k * 4 + 3 ] ) << 24 );

		if ( wanted % 32 )
			words [ count - 1 ] >>= 32 - wanted % 32;

		out = make_big ( *m.memory, false, words );

		return true;
	}

	if ( given.count < 1 || !py_twister_state ( m, given.items [ 0 ] ) )
		return given.count < 1 ? vm_raise ( m, "TypeError", "invalid random state" ) : false;

	base::list < value >& state = given.items [ 0 ].ref->items;

	if ( which == py::MT_RANDOM ) {
		uint32_t a = py_twister_next ( state ) >> 5;
		uint32_t b = py_twister_next ( state ) >> 6;

		out = make_real ( ( static_cast < double > ( a ) * 67108864.0 + static_cast < double > ( b ) ) * ( 1.0 / 9007199254740992.0 ) );

		return true;
	}

	if ( given.count != 2 || ( given.items [ 1 ].type != kind::INT && given.items [ 1 ].type != kind::BOOL ) ) {
		base::writer text;

		text.add ( "'" ).add ( given.count > 1 ? type_name_in ( given.items [ 1 ], style::PYTHON ) : "NoneType" ).add ( "' object cannot be interpreted as an integer" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	int64_t wanted = given.items [ 1 ].type == kind::BOOL ? ( given.items [ 1 ].flag ? 1 : 0 ) : given.items [ 1 ].whole;

	if ( wanted < 0 )
		return vm_raise ( m, "ValueError", "Cannot convert negative int" );

	if ( wanted == 0 ) {
		out = make_int ( 0 );

		return true;
	}

	if ( wanted <= 32 ) {
		out = make_int ( py_twister_next ( state ) >> ( 32 - wanted ) );

		return true;
	}

	base::limbs words;

	for ( int64_t left = wanted; left > 0; left -= 32 ) {
		uint32_t part = py_twister_next ( state );

		if ( left < 32 )
			part >>= 32 - left;

		words.push ( part );
	}

	out = make_big ( *m.memory, false, words );

	return true;
}