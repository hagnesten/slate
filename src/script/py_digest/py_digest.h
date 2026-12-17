#pragma once

#include "script/py_builtins/py_builtins.h"
#include "base/blake2/blake2.h"

namespace script {
	int32_t py_digest_kind ( const char* name );

	int32_t py_digest_size ( int32_t kind );

	int32_t py_digest_block ( int32_t kind );

	void py_digest_run ( int32_t kind, const uint8_t* data, int64_t size, int64_t wanted, const base::blake2_options& options, uint8_t* out );

	void py_hmac_run ( int32_t kind, const uint8_t* key, int32_t key_size, const uint8_t* data, int64_t size, uint8_t* out );

	bool py_bytes_of ( machine& m, const value& one, base::list < uint8_t >& out );

	bool py_digest_call ( machine& m, py which, py_args& given, value& out );
}