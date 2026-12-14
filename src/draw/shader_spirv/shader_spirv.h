#pragma once

#include "base/list/list.h"

namespace draw {
	struct spirv_block {
		int32_t kind = 0;
		uint32_t merge = 0;
		uint32_t other = 0;
		uint32_t header = 0;
	};

	struct spirv_target {
		int32_t kind = 0;
		uint32_t index = 0;
		uint32_t mask = 0;
	};

	struct spirv_operand {
		uint32_t value = 0;
		int32_t modifier = 0;
	};

	struct spirv_builder {
		base::list < uint32_t > header;
		base::list < uint32_t > notes;
		base::list < uint32_t > types;
		base::list < uint32_t > body;
		uint32_t next = 1;
		uint32_t t_void = 0;
		uint32_t t_function = 0;
		uint32_t t_bool = 0;
		uint32_t t_bool4 = 0;
		uint32_t t_uint = 0;
		uint32_t t_int = 0;
		uint32_t t_float = 0;
		uint32_t t_uint3 = 0;
		uint32_t t_uint4 = 0;
		uint32_t t_int4 = 0;
		uint32_t t_float4 = 0;
		uint32_t p_temp = 0;
		uint32_t p_thread = 0;
		uint32_t p_element = 0;
		uint32_t glsl = 0;
		uint32_t thread = 0;
		uint32_t constants = 0;
		uint32_t reads [ 8 ] = { };
		uint32_t target = 0;
		uint32_t entry = 0;
		base::list < uint32_t > temps;
		base::list < uint32_t > known_values;
		base::list < uint32_t > known_ids;
		base::list < spirv_block > blocks;
		uint32_t group [ 3 ] = { 1, 1, 1 };
		uint32_t constant_count = 1;
		int32_t temp_count = 0;
		bool failed = false;
	};

	void spirv_put ( base::list < uint32_t >& into, uint32_t opcode, int32_t count, uint32_t a = 0, uint32_t b = 0, uint32_t c = 0, uint32_t d = 0, uint32_t e = 0, uint32_t f = 0, uint32_t g = 0, uint32_t h = 0 );

	uint32_t spirv_id ( spirv_builder& in );

	uint32_t spirv_uint ( spirv_builder& in, uint32_t value );

	uint32_t spirv_uint4 ( spirv_builder& in, uint32_t x, uint32_t y, uint32_t z, uint32_t w );

	uint32_t spirv_buffer_type ( spirv_builder& in, uint32_t count, bool block );

	uint32_t spirv_binding ( spirv_builder& in, uint32_t pointer, uint32_t binding );

	void spirv_types ( spirv_builder& in );

	uint32_t spirv_unary ( spirv_builder& in, uint32_t opcode, uint32_t type, uint32_t value );

	uint32_t spirv_binary ( spirv_builder& in, uint32_t opcode, uint32_t type, uint32_t a, uint32_t b );

	uint32_t spirv_ext ( spirv_builder& in, uint32_t type, uint32_t which, uint32_t a, uint32_t b = 0, uint32_t c = 0, int32_t count = 1 );

	uint32_t spirv_shuffle ( spirv_builder& in, uint32_t value, uint32_t x, uint32_t y, uint32_t z, uint32_t w );

	uint32_t spirv_raw ( spirv_builder& in, const uint32_t* tokens, int32_t size, int32_t& at, int32_t& modifier );

	uint32_t spirv_read ( spirv_builder& in, const uint32_t* tokens, int32_t size, int32_t& at, int32_t mode );

	spirv_target spirv_dest ( spirv_builder& in, const uint32_t* tokens, int32_t size, int32_t& at );

	void spirv_write ( spirv_builder& in, const spirv_target& to, uint32_t raw );

	uint32_t spirv_as_raw ( spirv_builder& in, uint32_t value, int32_t mode, bool saturate );

	uint32_t spirv_select ( spirv_builder& in, uint32_t compare );

	uint32_t spirv_floats ( spirv_builder& in, float value );

	uint32_t spirv_choose ( spirv_builder& in, uint32_t when, uint32_t yes, uint32_t no );

	uint32_t spirv_sine ( spirv_builder& in, uint32_t angle );

	uint32_t spirv_scalar ( spirv_builder& in, uint32_t raw );

	uint32_t spirv_element ( spirv_builder& in, uint32_t buffer, uint32_t index );

	void spirv_label ( spirv_builder& in, uint32_t label );

	bool spirv_instruction ( spirv_builder& in, const uint32_t* tokens, int32_t start, int32_t length );

	bool shader_program ( const uint8_t* dxbc, int32_t size, const uint32_t*& tokens, int32_t& length );

	bool shader_to_spirv ( const uint8_t* dxbc, int32_t size, base::list < uint8_t >& out );
}