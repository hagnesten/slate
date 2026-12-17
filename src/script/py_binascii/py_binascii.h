#pragma once

#include "script/py_builtins/py_builtins.h"

namespace script {
	int32_t py_base64_digit ( char letter );

	void py_base64_encode ( const char* data, int32_t size, base::list < char >& out );

	const char* py_base64_decode ( const char* data, int32_t size, bool strict, base::list < char >& out, int32_t& counted );

	uint32_t py_crc32 ( const char* data, int32_t size, uint32_t start );

	uint32_t py_crc_hqx ( const char* data, int32_t size, uint32_t start );

	uint32_t py_adler32 ( const char* data, int32_t size, uint32_t start );

	bool py_binascii_call ( machine& m, py_args& given, value& out );
}