#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace base {
	uint64_t keccak_rotate ( uint64_t value, int32_t by );

	void keccak_steps ( uint64_t* out );

	void keccak_turns ( int32_t* out );

	void keccak_permute ( uint64_t* lanes );

	void keccak_sponge ( const uint8_t* data, int64_t size, int32_t rate, uint8_t pad, uint8_t* out, int64_t wanted );

	void sha3 ( const uint8_t* data, int64_t size, int32_t bits, uint8_t* out );

	void shake ( const uint8_t* data, int64_t size, int32_t strength, uint8_t* out, int64_t wanted );
}