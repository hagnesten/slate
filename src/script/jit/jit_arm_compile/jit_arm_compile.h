#pragma once

#include "script/jit/jit_compile/jit_compile.h"
#include "script/jit/jit_arm/jit_arm.h"

namespace script {
	void arm_step_check ( jit_buffer& out, const jit_layout& at, int32_t pc );

	void arm_steps_store ( jit_buffer& out, const jit_layout& at );

	void arm_top ( jit_buffer& out, const jit_layout& at, int32_t into, int32_t below );

	void arm_room_check ( jit_buffer& out, const jit_layout& at, int32_t pc );

	void arm_used_add ( jit_buffer& out, const jit_layout& at, int32_t amount );

	void arm_slot ( jit_buffer& out, const jit_layout& at, int32_t into );

	void arm_push_from ( jit_buffer& out, const jit_layout& at, int32_t from );

	void arm_type_check ( jit_buffer& out, const jit_layout& at, int32_t where, kind wanted, arm_when leave_when, int32_t target );

	void arm_local ( jit_buffer& out, const jit_layout& at, int32_t into, int32_t operand );

	void arm_jump_out ( jit_buffer& out, int32_t leave );

	bool arm_binary ( jit_buffer& out, const jit_layout& at, style dialect, op how, int32_t pc );

	bool arm_instruction ( jit_buffer& out, const jit_layout& at, const proto& code, style dialect, int32_t pc );

	bool jit_arm_compile ( machine& m, int32_t proto_index, jit_code& out );
}