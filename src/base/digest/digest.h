#pragma once

#include "base/types/types.h"

namespace base {
	extern const uint32_t md5_steps [ 64 ];

	extern const uint8_t md5_turns [ 16 ];

	uint32_t md5_rotate ( uint32_t value, int32_t by );

	void md5_start ( uint32_t* state );

	void md5_block ( uint32_t* state, const uint8_t* block );

	void md5 ( const uint8_t* data, int64_t size, uint8_t* out );
}