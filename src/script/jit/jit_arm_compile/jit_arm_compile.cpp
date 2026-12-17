#include "script/jit/jit_arm_compile/jit_arm_compile.h"
#include "script/jit/jit_memory/jit_memory.h"
#include "base/memory/memory.h"

void script::arm_step_check ( jit_buffer& out, const jit_layout& at, int32_t pc ) {
	arm_load ( out, 8, false, 4, 0, at.steps );
	arm_add_value ( out, 4, 4, 1, true );
	arm_load ( out, 8, false, 5, 0, at.step_limit );
	arm_compare ( out, 4, 5, true );
	arm_branch ( out, arm_when::GREATER, -1 - pc );
}

void script::arm_steps_store ( jit_buffer& out, const jit_layout& at ) {
	arm_store ( out, 8, 4, 0, at.steps );
}

void script::arm_top ( jit_buffer& out, const jit_layout& at, int32_t into, int32_t below ) {
	arm_load ( out, 4, false, 5, 0, at.used );
	arm_add_value ( out, 5, 5, -1 - below, false );
	arm_load ( out, 8, false, 6, 0, at.items );
	arm_add_shifted ( out, into, 6, 5, 5 );
}

void script::arm_room_check ( jit_buffer& out, const jit_layout& at, int32_t pc ) {
	arm_load ( out, 4, false, 5, 0, at.used );
	arm_load ( out, 4, false, 6, 0, at.room );
	arm_compare ( out, 5, 6, false );
	arm_branch ( out, arm_when::AT_LEAST, -1 - pc );
}

void script::arm_used_add ( jit_buffer& out, const jit_layout& at, int32_t amount ) {
	arm_load ( out, 4, false, 5, 0, at.used );
	arm_add_value ( out, 5, 5, amount, false );
	arm_store ( out, 4, 5, 0, at.used );
}

void script::arm_slot ( jit_buffer& out, const jit_layout& at, int32_t into ) {
	arm_load ( out, 4, false, 12, 0, at.used );
	arm_load ( out, 8, false, 13, 0, at.items );
	arm_add_shifted ( out, into, 13, 12, 5 );
}

void script::arm_push_from ( jit_buffer& out, const jit_layout& at, int32_t from ) {
	arm_slot ( out, at, 14 );
	arm_copy_value ( out, 14, from );
	arm_used_add ( out, at, 1 );
}

void script::arm_type_check ( jit_buffer& out, const jit_layout& at, int32_t where, kind wanted, arm_when leave_when, int32_t target ) {
	arm_load ( out, 1, false, 5, where, at.type );
	arm_compare_value ( out, 5, static_cast < int32_t > ( wanted ), false );
	arm_branch ( out, leave_when, target );
}

void script::arm_local ( jit_buffer& out, const jit_layout& at, int32_t into, int32_t operand ) {
	arm_load ( out, 4, true, 5, 1, at.base );
	arm_add_value ( out, 5, 5, operand, true );
	arm_load ( out, 8, false, 6, 0, at.items );
	arm_add_shifted ( out, into, 6, 5, 5 );
}

void script::arm_jump_out ( jit_buffer& out, int32_t leave ) {
	int32_t delta = ( leave - jit_here ( out ) ) / 4;

	arm_word ( out, 0x14000000u | ( static_cast < uint32_t > ( delta ) & 0x3FFFFFFu ) );
}

bool script::arm_binary ( jit_buffer& out, const jit_layout& at, style dialect, op how, int32_t pc ) {
	bool javascript = dialect == style::JAVASCRIPT;
	bool sums = how == op::ADD || ( !javascript && ( how == op::SUBTRACT || how == op::MULTIPLY ) );
	arm_when when = arm_when::EQUAL;
	bool compare = true;

	if ( how == op::LESS )
		when = arm_when::LESS;
	else if ( how == op::LESS_EQUAL )
		when = arm_when::AT_MOST;
	else if ( how == op::GREATER )
		when = arm_when::GREATER;
	else if ( how == op::GREATER_EQUAL )
		when = arm_when::AT_LEAST;
	else if ( how == op::EQUAL || how == op::STRICT_EQUAL )
		when = arm_when::EQUAL;
	else if ( how == op::NOT_EQUAL || how == op::STRICT_NOT_EQUAL )
		when = arm_when::NOT_EQUAL;
	else
		compare = false;

	if ( !javascript && ( how == op::STRICT_EQUAL || how == op::STRICT_NOT_EQUAL ) )
		return false;

	if ( !sums && !compare )
		return false;

	arm_step_check ( out, at, pc );
	arm_top ( out, at, 7, 1 );
	arm_top ( out, at, 12, 0 );
	arm_type_check ( out, at, 7, kind::INT, arm_when::NOT_EQUAL, -1 - pc );
	arm_type_check ( out, at, 12, kind::INT, arm_when::NOT_EQUAL, -1 - pc );
	arm_load ( out, 8, false, 13, 7, at.whole );
	arm_load ( out, 8, false, 14, 12, at.whole );

	if ( sums ) {
		if ( how == op::ADD ) {
			arm_register ( out, 0xAB000000u, 13, 13, 14 );
			arm_branch ( out, arm_when::OVERFLOW, -1 - pc );
		} else if ( how == op::SUBTRACT ) {
			arm_register ( out, 0xEB000000u, 13, 13, 14 );
			arm_branch ( out, arm_when::OVERFLOW, -1 - pc );
		} else {
			arm_register ( out, 0x9B007C00u, 15, 13, 14 );
			arm_register ( out, 0x9B407C00u, 17, 13, 14 );
			arm_word ( out, 0xEB80FC1Fu | ( 15u << 16 ) | ( 17u << 5 ) );
			arm_branch ( out, arm_when::NOT_EQUAL, -1 - pc );
			arm_word ( out, 0xAA0003E0u | ( 15u << 16 ) | 13u );
		}

		if ( javascript ) {
			arm_move_value ( out, 15, 9007199254740992ll );
			arm_compare ( out, 13, 15, true );
			arm_branch ( out, arm_when::AT_LEAST, -1 - pc );
			arm_move_value ( out, 15, -9007199254740992ll );
			arm_compare ( out, 13, 15, true );
			arm_branch ( out, arm_when::AT_MOST, -1 - pc );
		}

		arm_steps_store ( out, at );
		arm_store ( out, 8, 13, 7, at.whole );
		arm_store ( out, 1, arm_zero, 7, at.flag );
		arm_store ( out, 8, arm_zero, 7, at.real );
		arm_store ( out, 8, arm_zero, 7, at.ref );
	} else {
		arm_compare ( out, 13, 14, true );
		arm_set_when ( out, 13, when );
		arm_steps_store ( out, at );
		arm_clear_value ( out, 7 );
		arm_move_value ( out, 15, static_cast < int64_t > ( kind::BOOL ) );
		arm_store ( out, 1, 15, 7, at.type );
		arm_store ( out, 1, 13, 7, at.flag );
	}

	arm_used_add ( out, at, -1 );

	return true;
}

bool script::arm_instruction ( jit_buffer& out, const jit_layout& at, const proto& code, style dialect, int32_t pc ) {
	code_op what = static_cast < code_op > ( code.code [ pc ] );
	int32_t operand = code_operands ( what ) > 0 ? code.code [ pc + 1 ] : 0;

	switch ( what ) {
		case code_op::CONSTANT:
			if ( operand < 0 || operand >= code.constants.count ( ) )
				return false;

			arm_step_check ( out, at, pc );
			arm_room_check ( out, at, pc );
			arm_steps_store ( out, at );
			arm_move_value ( out, 7, reinterpret_cast < int64_t > ( &code.constants [ operand ] ) );
			arm_push_from ( out, at, 7 );
			return true;
		case code_op::NONE_VALUE:
		case code_op::TRUE_VALUE:
		case code_op::FALSE_VALUE:
			arm_step_check ( out, at, pc );
			arm_room_check ( out, at, pc );
			arm_steps_store ( out, at );
			arm_slot ( out, at, 14 );
			arm_clear_value ( out, 14 );

			if ( what != code_op::NONE_VALUE ) {
				arm_move_value ( out, 15, static_cast < int64_t > ( kind::BOOL ) );
				arm_store ( out, 1, 15, 14, at.type );
				arm_move_value ( out, 15, what == code_op::TRUE_VALUE ? 1 : 0 );
				arm_store ( out, 1, 15, 14, at.flag );
			}

			arm_used_add ( out, at, 1 );
			return true;
		case code_op::POP:
			arm_step_check ( out, at, pc );
			arm_steps_store ( out, at );
			arm_top ( out, at, 7, 0 );
			arm_add_value ( out, 12, 0, at.last, true );
			arm_copy_value ( out, 12, 7 );
			arm_used_add ( out, at, -1 );
			return true;
		case code_op::GET_LOCAL:
			arm_step_check ( out, at, pc );
			arm_local ( out, at, 7, operand );
			arm_type_check ( out, at, 7, kind::NONE, arm_when::EQUAL, -1 - pc );
			arm_room_check ( out, at, pc );
			arm_steps_store ( out, at );
			arm_push_from ( out, at, 7 );
			return true;
		case code_op::SET_LOCAL:
			arm_step_check ( out, at, pc );
			arm_steps_store ( out, at );
			arm_local ( out, at, 12, operand );
			arm_top ( out, at, 7, 0 );
			arm_copy_value ( out, 12, 7 );
			return true;
		case code_op::JUMP:
			arm_step_check ( out, at, pc );
			arm_steps_store ( out, at );
			arm_branch ( out, arm_when::ALWAYS, operand );
			return true;
		case code_op::JUMP_FALSE:
		case code_op::JUMP_FALSE_KEEP:
		case code_op::JUMP_TRUE_KEEP:
			arm_step_check ( out, at, pc );
			arm_top ( out, at, 7, 0 );
			arm_type_check ( out, at, 7, kind::BOOL, arm_when::NOT_EQUAL, -1 - pc );
			arm_steps_store ( out, at );

			if ( what == code_op::JUMP_FALSE )
				arm_used_add ( out, at, -1 );

			arm_load ( out, 1, false, 13, 7, at.flag );
			arm_compare_value ( out, 13, 0, false );
			arm_branch ( out, what == code_op::JUMP_TRUE_KEEP ? arm_when::NOT_EQUAL : arm_when::EQUAL, operand );

			if ( what != code_op::JUMP_FALSE )
				arm_used_add ( out, at, -1 );

			return true;
		case code_op::BINARY:
			return arm_binary ( out, at, dialect, static_cast < op > ( operand & 0xff ), pc );
		default:
			return false;
	}
}

bool script::jit_arm_compile ( machine& m, int32_t proto_index, jit_code& out ) {
	const proto& code = m.code->protos [ proto_index ];
	base::list < int32_t > starts;
	jit_layout at;
	jit_buffer made;
	int32_t size = code.code.count ( );
	int32_t fast = 0;

	if ( !jit_available ( ) || sizeof ( value ) != 32 || sizeof ( kind ) != 1 || !jit_walk ( code, starts ) )
		return false;

	jit_measure ( m, at );

	for ( int32_t i = 0; i < size; i++ )
		made.places.push ( -1 );

	arm_load ( made, 8, false, 5, 0, at.memory );
	arm_load ( made, 8, false, 5, 5, at.bytes );
	arm_move_value ( made, 6, heap_limit );
	arm_compare ( made, 5, 6, true );
	arm_branch ( made, arm_when::GREATER, -1 - size );
	arm_word ( made, 0xF8637850u );
	arm_word ( made, 0xD61F0200u );

	int32_t leave = jit_here ( made );

	arm_return ( made );

	for ( int32_t pc = 0; pc < size; pc++ ) {
		if ( !starts [ pc ] )
			continue;

		made.places [ pc ] = jit_here ( made );

		int32_t kept = jit_here ( made );
		int32_t patches = made.patches.count ( );

		if ( arm_instruction ( made, at, code, m.dialect, pc ) ) {
			fast++;
			continue;
		}

		made.bytes.resize ( kept );

		while ( made.patches.count ( ) > patches )
			made.patches.pop ( );

		arm_move_value ( made, 5, pc );
		arm_store ( made, 4, 5, 1, at.pc );
		arm_jump_out ( made, leave );
	}

	base::list < int32_t > exit_places;

	for ( int32_t pc = 0; pc <= size; pc++ )
		exit_places.push ( -1 );

	exit_places [ size ] = leave;

	for ( const jit_patch& each : made.patches ) {
		int32_t pc = -1 - each.target;

		if ( each.target >= 0 || pc >= size || exit_places [ pc ] >= 0 )
			continue;

		exit_places [ pc ] = jit_here ( made );
		arm_move_value ( made, 5, pc );
		arm_store ( made, 4, 5, 1, at.pc );
		arm_jump_out ( made, leave );
	}

	arm_patch_all ( made, exit_places );

	if ( fast == 0 )
		return false;

	out.size = static_cast < size_t > ( made.bytes.count ( ) );
	out.memory = jit_memory_take ( out.size );

	if ( !out.memory )
		return false;

	base::copy ( out.memory, made.bytes.data ( ), made.bytes.count ( ) );
	jit_memory_ready ( out.memory, out.size );
	out.table.clear ( );

	for ( int32_t pc = 0; pc < size; pc++ )
		out.table.push ( out.memory + ( made.places [ pc ] >= 0 ? made.places [ pc ] : leave ) );

	return true;
}