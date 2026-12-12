#pragma once

#include "base/list/list.h"

namespace draw {
	constexpr uint32_t words_compute = 5;

	constexpr uint32_t op_add = 0;
	constexpr uint32_t op_div = 14;
	constexpr uint32_t op_endif = 21;
	constexpr uint32_t op_if = 31;
	constexpr uint32_t op_mad = 50;
	constexpr uint32_t op_min = 51;
	constexpr uint32_t op_max = 52;
	constexpr uint32_t op_mov = 54;
	constexpr uint32_t op_movc = 55;
	constexpr uint32_t op_mul = 56;
	constexpr uint32_t op_ret = 62;
	constexpr uint32_t op_uge = 80;
	constexpr uint32_t op_dcl_constant_buffer = 89;
	constexpr uint32_t op_dcl_input = 95;
	constexpr uint32_t op_dcl_temps = 104;
	constexpr uint32_t op_dcl_global_flags = 106;
	constexpr uint32_t op_dcl_thread_group = 155;
	constexpr uint32_t op_dcl_uav_structured = 158;
	constexpr uint32_t op_dcl_resource_structured = 162;
	constexpr uint32_t op_ld_structured = 167;
	constexpr uint32_t op_store_structured = 168;

	constexpr uint32_t test_nonzero = 1u << 18;
	constexpr uint32_t refactoring_allowed = 1u << 11;

	constexpr int32_t place_temp = 0;
	constexpr int32_t place_immediate = 4;
	constexpr int32_t place_resource = 7;
	constexpr int32_t place_constants = 8;
	constexpr int32_t place_access = 30;
	constexpr int32_t place_thread = 32;

	constexpr uint32_t negate_operand = 0x41;

	struct shader_words {
		base::list < uint32_t > tokens;
		int32_t open = -1;
	};

	uint32_t words_mask ( uint32_t mask );

	uint32_t words_swizzle ( uint32_t x, uint32_t y, uint32_t z, uint32_t w );

	uint32_t words_select ( uint32_t part );

	uint32_t words_operand ( uint32_t parts, int32_t place, int32_t dims );

	void words_start ( shader_words& into, uint32_t kind );

	void words_op ( shader_words& into, uint32_t opcode, uint32_t extra = 0 );

	void words_add ( shader_words& into, uint32_t value );

	void words_done ( shader_words& into );

	void words_one ( shader_words& into, uint32_t opcode, uint32_t extra = 0 );

	void words_finish ( shader_words& into );

	void words_checksum ( const uint8_t* data, int32_t size, uint8_t* out );

	void words_pack ( const shader_words& from, base::list < uint8_t >& out );
}