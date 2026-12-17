#pragma once

#include "base/types/types.h"

namespace base {
	extern const uint32_t sha256_steps [ 64 ];

	extern const uint32_t sha256_start [ 8 ];

	extern const uint32_t sha224_start [ 8 ];

	extern const uint64_t sha512_steps [ 80 ];

	extern const uint64_t sha512_start [ 8 ];

	extern const uint64_t sha384_start [ 8 ];

	uint32_t sha_rotate ( uint32_t value, int32_t by );

	uint64_t sha_rotate_wide ( uint64_t value, int32_t by );

	void sha1_block ( uint32_t* state, const uint8_t* block );

	void sha256_block ( uint32_t* state, const uint8_t* block );

	void sha512_block ( uint64_t* state, const uint8_t* block );

	void sha1 ( const uint8_t* data, int64_t size, uint8_t* out );

	void sha256 ( const uint8_t* data, int64_t size, uint8_t* out, bool short_form );

	void sha512 ( const uint8_t* data, int64_t size, uint8_t* out, bool short_form );
}