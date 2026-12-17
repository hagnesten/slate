#include "script/py_digest/py_digest.h"
#include "base/digest/digest.h"
#include "base/sha/sha.h"
#include "base/keccak/keccak.h"
#include "base/strings/strings.h"

int32_t script::py_digest_kind ( const char* name ) {
	const char* names [ 14 ] = { "md5", "sha1", "sha224", "sha256", "sha384", "sha512", "sha3_224", "sha3_256", "sha3_384", "sha3_512", "shake_128", "shake_256", "blake2b", "blake2s" };
	base::writer clean;

	for ( const char* at = name; at && *at; at++ )
		clean.letter ( base::lower ( *at ) );

	for ( int32_t i = 0; i < 14; i++ )
		if ( base::equal ( clean.size ( ) ? clean.get ( ) : "", names [ i ] ) )
			return i;

	return -1;
}

int32_t script::py_digest_size ( int32_t kind ) {
	const int32_t sizes [ 14 ] = { 16, 20, 28, 32, 48, 64, 28, 32, 48, 64, 0, 0, 64, 32 };

	return kind >= 0 && kind < 14 ? sizes [ kind ] : 0;
}

int32_t script::py_digest_block ( int32_t kind ) {
	const int32_t blocks [ 14 ] = { 64, 64, 64, 64, 128, 128, 144, 136, 104, 72, 168, 136, 128, 64 };

	return kind >= 0 && kind < 14 ? blocks [ kind ] : 0;
}

void script::py_digest_run ( int32_t kind, const uint8_t* data, int64_t size, int64_t wanted, const base::blake2_options& options, uint8_t* out ) {
	switch ( kind ) {
		case 0:
			base::md5 ( data, size, out );
			break;
		case 1:
			base::sha1 ( data, size, out );
			break;
		case 2:
		case 3:
			base::sha256 ( data, size, out, kind == 2 );
			break;
		case 4:
		case 5:
			base::sha512 ( data, size, out, kind == 4 );
			break;
		case 6:
		case 7:
		case 8:
		case 9:
			base::sha3 ( data, size, kind == 6 ? 224 : kind == 7 ? 256 : kind == 8 ? 384 : 512, out );
			break;
		case 10:
		case 11:
			base::shake ( data, size, kind == 10 ? 128 : 256, out, wanted );
			break;
		case 12:
			base::blake2b ( data, size, options, out );
			break;
		default:
			base::blake2s ( data, size, options, out );
			break;
	}
}

void script::py_hmac_run ( int32_t kind, const uint8_t* key, int32_t key_size, const uint8_t* data, int64_t size, uint8_t* out ) {
	int32_t block = py_digest_block ( kind );
	int32_t digest = py_digest_size ( kind );
	base::blake2_options options;
	uint8_t padded [ 256 ] = { };
	uint8_t inner [ 64 ];
	base::list < uint8_t > joined;

	options.digest = digest;

	if ( key_size > block )
		py_digest_run ( kind, key, key_size, digest, options, padded );
	else
		for ( int32_t i = 0; i < key_size; i++ )
			padded [ i ] = key [ i ];

	for ( int32_t i = 0; i < block; i++ )
		joined.push ( padded [ i ] ^ 0x36 );

	for ( int64_t i = 0; i < size; i++ )
		joined.push ( data [ i ] );

	py_digest_run ( kind, joined.data ( ), joined.count ( ), digest, options, inner );
	joined.clear ( );

	for ( int32_t i = 0; i < block; i++ )
		joined.push ( padded [ i ] ^ 0x5C );

	for ( int32_t i = 0; i < digest; i++ )
		joined.push ( inner [ i ] );

	py_digest_run ( kind, joined.data ( ), joined.count ( ), digest, options, out );
}

bool script::py_bytes_of ( machine& m, const value& one, base::list < uint8_t >& out ) {
	out.clear ( );

	if ( one.type == kind::TEXT )
		return vm_raise ( m, "TypeError", "Strings must be encoded before hashing" );

	if ( one.type != kind::BYTES ) {
		base::writer text;

		text.add ( "object supporting the buffer API required" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	for ( int32_t i = 0; i < one.ref->text.size; i++ )
		out.push ( static_cast < uint8_t > ( one.ref->text.chars [ i ] ) );

	return true;
}

bool script::py_digest_call ( machine& m, py which, py_args& given, value& out ) {
	if ( given.count < 2 || given.items [ 0 ].type != kind::TEXT )
		return vm_raise ( m, "TypeError", "a hash name and data are needed" );

	int32_t kind_of = py_digest_kind ( given.items [ 0 ].ref->text.get ( ) );

	if ( kind_of < 0 ) {
		base::writer text;

		text.add ( "unsupported hash type " ).add ( given.items [ 0 ].ref->text.get ( ) );

		return vm_raise ( m, "ValueError", text.get ( ) );
	}

	if ( which == py::HASH_PBKDF2 ) {
		base::list < uint8_t > password;
		base::list < uint8_t > salt;

		if ( given.count < 4 || !py_bytes_of ( m, given.items [ 1 ], password ) || !py_bytes_of ( m, given.items [ 2 ], salt ) )
			return m.failed ? false : vm_raise ( m, "TypeError", "pbkdf2_hmac() needs a password, a salt and iterations" );

		if ( given.items [ 3 ].type != kind::INT )
			return vm_raise ( m, "TypeError", "'float' object cannot be interpreted as an integer" );

		int64_t rounds = given.items [ 3 ].whole;
		int32_t digest = py_digest_size ( kind_of );
		int64_t length = given.count > 4 && given.items [ 4 ].type == kind::INT ? given.items [ 4 ].whole : digest;

		if ( rounds < 1 )
			return vm_raise ( m, "ValueError", "iteration value must be greater than 0." );

		if ( length < 1 )
			return vm_raise ( m, "ValueError", "key length must be greater than 0." );

		if ( digest == 0 || kind_of >= 10 )
			return vm_raise ( m, "ValueError", "unsupported hash type" );

		base::list < char > made;

		for ( uint32_t block = 1; made.count ( ) < length; block++ ) {
			base::list < uint8_t > first = salt;
			uint8_t step [ 64 ];
			uint8_t sum [ 64 ];

			first.push ( static_cast < uint8_t > ( block >> 24 ) );
			first.push ( static_cast < uint8_t > ( block >> 16 ) );
			first.push ( static_cast < uint8_t > ( block >> 8 ) );
			first.push ( static_cast < uint8_t > ( block ) );
			py_hmac_run ( kind_of, password.data ( ), password.count ( ), first.data ( ), first.count ( ), step );

			for ( int32_t i = 0; i < digest; i++ )
				sum [ i ] = step [ i ];

			for ( int64_t round = 1; round < rounds; round++ ) {
				uint8_t next [ 64 ];

				py_hmac_run ( kind_of, password.data ( ), password.count ( ), step, digest, next );

				for ( int32_t i = 0; i < digest; i++ ) {
					step [ i ] = next [ i ];
					sum [ i ] ^= next [ i ];
				}
			}

			for ( int32_t i = 0; i < digest && made.count ( ) < length; i++ )
				made.push ( static_cast < char > ( sum [ i ] ) );
		}

		out = make_bytes ( *m.memory, made.data ( ), made.count ( ), true );

		return true;
	}

	base::list < uint8_t > data;
	base::list < uint8_t > key;
	base::list < uint8_t > salt;
	base::list < uint8_t > person;
	base::blake2_options options;
	int64_t wanted = given.count > 2 && given.items [ 2 ].type == kind::INT ? given.items [ 2 ].whole : py_digest_size ( kind_of );

	if ( !py_bytes_of ( m, given.items [ 1 ], data ) )
		return false;

	if ( given.count > 3 && given.items [ 3 ].type == kind::BYTES && !py_bytes_of ( m, given.items [ 3 ], key ) )
		return false;

	if ( given.count > 4 && given.items [ 4 ].type == kind::BYTES && !py_bytes_of ( m, given.items [ 4 ], salt ) )
		return false;

	if ( given.count > 5 && given.items [ 5 ].type == kind::BYTES && !py_bytes_of ( m, given.items [ 5 ], person ) )
		return false;

	if ( wanted < 0 )
		return vm_raise ( m, "ValueError", "length must be non-negative" );

	options.digest = static_cast < int32_t > ( wanted );
	options.key = key.data ( );
	options.key_size = key.count ( );
	options.salt = salt.data ( );
	options.salt_size = salt.count ( );
	options.person = person.data ( );
	options.person_size = person.count ( );

	base::list < char > made;

	made.resize ( static_cast < int32_t > ( wanted > 64 && kind_of < 10 ? 64 : wanted ) );

	if ( wanted > 0 )
		py_digest_run ( kind_of, data.data ( ), data.count ( ), wanted, options, reinterpret_cast < uint8_t* > ( made.data ( ) ) );

	out = make_bytes ( *m.memory, made.data ( ), made.count ( ), true );

	return true;
}