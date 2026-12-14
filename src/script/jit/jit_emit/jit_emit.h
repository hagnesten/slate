#pragma once

#include "script/jit/jit_types/jit_types.h"

namespace script {
	enum class jit_reg : int32_t {
		AX,
		CX,
		DX,
		BX,
		SP,
		BP,
		SI,
		DI,
		R8,
		R9,
		R10,
		R11,
		R12,
		R13,
		R14,
		R15
	};

	enum class jit_when : int32_t {
		OVERFLOW = 0x0,
		EQUAL = 0x4,
		NOT_EQUAL = 0x5,
		LESS = 0xC,
		AT_LEAST = 0xD,
		AT_MOST = 0xE,
		GREATER = 0xF
	};

	int32_t jit_here ( const jit_buffer& out );

	void jit_byte ( jit_buffer& out, int32_t one );

	void jit_int32 ( jit_buffer& out, int32_t one );

	void jit_int64 ( jit_buffer& out, int64_t one );

	void jit_rex ( jit_buffer& out, bool wide, int32_t reg, int32_t index, int32_t base, bool always = false );

	void jit_address ( jit_buffer& out, int32_t reg, int32_t base, int32_t disp );

	void jit_memory_op ( jit_buffer& out, bool wide, int32_t code, int32_t reg, jit_reg base, int32_t disp );

	void jit_load ( jit_buffer& out, jit_reg to, jit_reg base, int32_t disp );

	void jit_load32 ( jit_buffer& out, jit_reg to, jit_reg base, int32_t disp );

	void jit_load32_signed ( jit_buffer& out, jit_reg to, jit_reg base, int32_t disp );

	void jit_store ( jit_buffer& out, jit_reg base, int32_t disp, jit_reg from );

	void jit_store8 ( jit_buffer& out, jit_reg base, int32_t disp, jit_reg from );

	void jit_store32_value ( jit_buffer& out, jit_reg base, int32_t disp, int32_t value );

	void jit_store8_value ( jit_buffer& out, jit_reg base, int32_t disp, int32_t value );

	void jit_store_zero ( jit_buffer& out, jit_reg base, int32_t disp );

	void jit_add32_value ( jit_buffer& out, jit_reg base, int32_t disp, int32_t value );

	void jit_compare8_value ( jit_buffer& out, jit_reg base, int32_t disp, int32_t value );

	void jit_compare_memory ( jit_buffer& out, jit_reg reg, jit_reg base, int32_t disp );

	void jit_compare32_memory ( jit_buffer& out, jit_reg reg, jit_reg base, int32_t disp );

	void jit_register_op ( jit_buffer& out, bool wide, int32_t code, jit_reg to, jit_reg from );

	void jit_move ( jit_buffer& out, jit_reg to, jit_reg from );

	void jit_move_value ( jit_buffer& out, jit_reg to, int64_t value );

	void jit_add ( jit_buffer& out, jit_reg to, jit_reg from );

	void jit_subtract ( jit_buffer& out, jit_reg to, jit_reg from );

	void jit_multiply ( jit_buffer& out, jit_reg to, jit_reg from );

	void jit_compare ( jit_buffer& out, jit_reg left, jit_reg right );

	void jit_add_value ( jit_buffer& out, jit_reg to, int32_t value, bool wide );

	void jit_shift_left ( jit_buffer& out, jit_reg to, int32_t count );

	void jit_set_when ( jit_buffer& out, jit_when when, jit_reg to );

	void jit_copy_value ( jit_buffer& out, jit_reg to, int32_t to_disp, jit_reg from, int32_t from_disp );

	void jit_clear_value ( jit_buffer& out, jit_reg to, int32_t disp );

	void jit_push ( jit_buffer& out, jit_reg reg );

	void jit_pop ( jit_buffer& out, jit_reg reg );

	void jit_return ( jit_buffer& out );

	void jit_jump_to ( jit_buffer& out, int32_t target );

	void jit_jump_when ( jit_buffer& out, jit_when when, int32_t target );

	void jit_jump_table ( jit_buffer& out );

	void jit_patch_all ( jit_buffer& out, const base::list < int32_t >& exit_places );
}