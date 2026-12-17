#pragma once

#include "base/types/types.h"

namespace base {
	struct blake2_options {
		int32_t digest = 64;
		const uint8_t* key = nullptr;
		int32_t key_size = 0;
		const uint8_t* salt = nullptr;
		int32_t salt_size = 0;
		const uint8_t* person = nullptr;
		int32_t person_size = 0;
	};

	extern const uint8_t blake2_order [ 10 ] [ 16 ];

	void blake2b_block ( uint64_t* state, const uint8_t* block, uint64_t counted, bool last );

	void blake2s_block ( uint32_t* state, const uint8_t* block, uint32_t counted, bool last );

	void blake2b ( const uint8_t* data, int64_t size, const blake2_options& options, uint8_t* out );

	void blake2s ( const uint8_t* data, int64_t size, const blake2_options& options, uint8_t* out );
}