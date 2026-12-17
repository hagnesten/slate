#pragma once

#include "script/jit/jit_types/jit_types.h"

namespace script {
	enum class arm_when : int32_t {
		EQUAL = 0x0,
		NOT_EQUAL = 0x1,
		OVERFLOW = 0x6,
		AT_LEAST = 0xA,
		LESS = 0xB,
		GREATER = 0xC,
		AT_MOST = 0xD,
		ALWAYS = 0xE
	};

	constexpr int32_t arm_zero = 31;

	constexpr int32_t arm_scratch = 16;

	void arm_word ( jit_buffer& out, uint32_t word );

	void arm_load ( jit_buffer& out, int32_t bytes, bool sign, int32_t to, int32_t base, int32_t offset );

	void arm_store ( jit_buffer& out, int32_t bytes, int32_t from, int32_t base, int32_t offset );

	void arm_move_value ( jit_buffer& out, int32_t to, int64_t value );

	void arm_add_value ( jit_buffer& out, int32_t to, int32_t from, int32_t value, bool wide );

	void arm_add_shifted ( jit_buffer& out, int32_t to, int32_t from, int32_t other, int32_t shift );

	void arm_register ( jit_buffer& out, uint32_t code, int32_t to, int32_t from, int32_t other );

	void arm_compare ( jit_buffer& out, int32_t left, int32_t right, bool wide );

	void arm_compare_value ( jit_buffer& out, int32_t left, int32_t value, bool wide );

	void arm_set_when ( jit_buffer& out, int32_t to, arm_when when );

	void arm_pair ( jit_buffer& out, bool load, int32_t first, int32_t second, int32_t base, int32_t offset );

	void arm_copy_value ( jit_buffer& out, int32_t to, int32_t from );

	void arm_clear_value ( jit_buffer& out, int32_t to );

	void arm_branch ( jit_buffer& out, arm_when when, int32_t target );

	void arm_return ( jit_buffer& out );

	void arm_patch_all ( jit_buffer& out, const base::list < int32_t >& exit_places );
}