#include "script/jit/jit_compile/jit_compile.h"
#include "script/jit/jit_memory/jit_memory.h"
#include "script/jit/jit_arm_compile/jit_arm_compile.h"
#include "base/memory/memory.h"

int32_t script::jit_offset ( const void* whole, const void* part ) {
	return static_cast < int32_t > ( static_cast < const uint8_t* > ( part ) - static_cast < const uint8_t* > ( whole ) );
}

void script::jit_measure ( machine& m, jit_layout& out ) {
	frame sample;
	value one;

	out.steps = jit_offset ( &m, &m.steps );
	out.step_limit = jit_offset ( &m, &m.step_limit );
	out.memory = jit_offset ( &m, &m.memory );
	out.bytes = jit_offset ( m.memory, &m.memory->bytes );
	out.items = jit_offset ( &m, &m.stack.items );
	out.used = jit_offset ( &m, &m.stack.used );
	out.room = jit_offset ( &m, &m.stack.room );
	out.last = jit_offset ( &m, &m.last );
	out.base = jit_offset ( &sample, &sample.base );
	out.pc = jit_offset ( &sample, &sample.pc );
	out.type = jit_offset ( &one, &one.type );
	out.flag = jit_offset ( &one, &one.flag );
	out.whole = jit_offset ( &one, &one.whole );
	out.real = jit_offset ( &one, &one.real );
	out.ref = jit_offset ( &one, &one.ref );
}

bool script::jit_walk ( const proto& code, base::list < int32_t >& starts ) {
	int32_t size = code.code.count ( );
	int32_t pc = 0;

	starts.clear ( );

	for ( int32_t i = 0; i < size; i++ )
		starts.push ( 0 );

	while ( pc < size ) {
		int32_t count = code_operands ( static_cast < code_op > ( code.code [ pc ] ) );

		if ( count < 0 )
			return false;

		starts [ pc ] = 1;
		pc += 1 + count;
	}

	if ( pc != size )
		return false;

	pc = 0;

	while ( pc < size ) {
		code_op what = static_cast < code_op > ( code.code [ pc ] );

		if ( what == code_op::JUMP || what == code_op::JUMP_FALSE || what == code_op::JUMP_FALSE_KEEP || what == code_op::JUMP_TRUE_KEEP ) {
			int32_t target = code.code [ pc + 1 ];

			if ( target < 0 || target >= size || !starts [ target ] )
				return false;
		}

		pc += 1 + code_operands ( what );
	}

	return true;
}

void script::jit_type_check ( jit_buffer& out, const jit_layout& at, jit_reg where, kind wanted, jit_when leave_when, int32_t target ) {
	jit_compare8_value ( out, where, at.type, static_cast < int32_t > ( wanted ) );
	jit_jump_when ( out, leave_when, target );
}

void script::jit_type_store ( jit_buffer& out, const jit_layout& at, jit_reg where, kind made ) {
	jit_store8_value ( out, where, at.type, static_cast < int32_t > ( made ) );
}

void script::jit_step_check ( jit_buffer& out, const jit_layout& at, int32_t pc ) {
	jit_load ( out, jit_reg::AX, jit_reg::BX, at.steps );
	jit_add_value ( out, jit_reg::AX, 1, true );
	jit_compare_memory ( out, jit_reg::AX, jit_reg::BX, at.step_limit );
	jit_jump_when ( out, jit_when::GREATER, -1 - pc );
}

void script::jit_top ( jit_buffer& out, const jit_layout& at, jit_reg into, int32_t below ) {
	jit_load32 ( out, into, jit_reg::BX, at.used );
	jit_add_value ( out, into, -1 - below, false );
	jit_shift_left ( out, into, 5 );
	jit_load ( out, jit_reg::R11, jit_reg::BX, at.items );
	jit_add ( out, into, jit_reg::R11 );
}

void script::jit_room_check ( jit_buffer& out, const jit_layout& at, int32_t pc ) {
	jit_load32 ( out, jit_reg::R10, jit_reg::BX, at.used );
	jit_compare32_memory ( out, jit_reg::R10, jit_reg::BX, at.room );
	jit_jump_when ( out, jit_when::AT_LEAST, -1 - pc );
}

void script::jit_push_from ( jit_buffer& out, const jit_layout& at, jit_reg from ) {
	jit_load32 ( out, jit_reg::R10, jit_reg::BX, at.used );
	jit_shift_left ( out, jit_reg::R10, 5 );
	jit_load ( out, jit_reg::R11, jit_reg::BX, at.items );
	jit_add ( out, jit_reg::R10, jit_reg::R11 );
	jit_copy_value ( out, jit_reg::R10, 0, from, 0 );
	jit_add32_value ( out, jit_reg::BX, at.used, 1 );
}

bool script::jit_binary ( jit_buffer& out, const jit_layout& at, style dialect, op how, int32_t pc ) {
	bool javascript = dialect == style::JAVASCRIPT;
	bool sums = how == op::ADD || ( !javascript && ( how == op::SUBTRACT || how == op::MULTIPLY ) );
	jit_when when = jit_when::EQUAL;
	bool compare = true;

	if ( how == op::LESS )
		when = jit_when::LESS;
	else if ( how == op::LESS_EQUAL )
		when = jit_when::AT_MOST;
	else if ( how == op::GREATER )
		when = jit_when::GREATER;
	else if ( how == op::GREATER_EQUAL )
		when = jit_when::AT_LEAST;
	else if ( how == op::EQUAL || how == op::STRICT_EQUAL )
		when = jit_when::EQUAL;
	else if ( how == op::NOT_EQUAL || how == op::STRICT_NOT_EQUAL )
		when = jit_when::NOT_EQUAL;
	else
		compare = false;

	if ( !javascript && ( how == op::STRICT_EQUAL || how == op::STRICT_NOT_EQUAL ) )
		return false;

	if ( !sums && !compare )
		return false;

	jit_step_check ( out, at, pc );
	jit_top ( out, at, jit_reg::R8, 1 );
	jit_top ( out, at, jit_reg::R9, 0 );
	jit_type_check ( out, at, jit_reg::R8, kind::INT, jit_when::NOT_EQUAL, -1 - pc );
	jit_type_check ( out, at, jit_reg::R9, kind::INT, jit_when::NOT_EQUAL, -1 - pc );
	jit_load ( out, jit_reg::CX, jit_reg::R8, at.whole );
	jit_load ( out, jit_reg::DX, jit_reg::R9, at.whole );

	if ( sums ) {
		if ( how == op::ADD )
			jit_add ( out, jit_reg::CX, jit_reg::DX );
		else if ( how == op::SUBTRACT )
			jit_subtract ( out, jit_reg::CX, jit_reg::DX );
		else
			jit_multiply ( out, jit_reg::CX, jit_reg::DX );

		jit_jump_when ( out, jit_when::OVERFLOW, -1 - pc );

		if ( javascript ) {
			jit_move_value ( out, jit_reg::R10, 9007199254740992ll );
			jit_compare ( out, jit_reg::CX, jit_reg::R10 );
			jit_jump_when ( out, jit_when::AT_LEAST, -1 - pc );
			jit_move_value ( out, jit_reg::R10, -9007199254740992ll );
			jit_compare ( out, jit_reg::CX, jit_reg::R10 );
			jit_jump_when ( out, jit_when::AT_MOST, -1 - pc );
		}

		jit_store ( out, jit_reg::BX, at.steps, jit_reg::AX );
		jit_store ( out, jit_reg::R8, at.whole, jit_reg::CX );
		jit_store8_value ( out, jit_reg::R8, at.flag, 0 );
		jit_store_zero ( out, jit_reg::R8, at.real );
		jit_store_zero ( out, jit_reg::R8, at.ref );
	} else {
		jit_compare ( out, jit_reg::CX, jit_reg::DX );
		jit_set_when ( out, when, jit_reg::CX );
		jit_store ( out, jit_reg::BX, at.steps, jit_reg::AX );
		jit_clear_value ( out, jit_reg::R8, 0 );
		jit_type_store ( out, at, jit_reg::R8, kind::BOOL );
		jit_store8 ( out, jit_reg::R8, at.flag, jit_reg::CX );
	}

	jit_add32_value ( out, jit_reg::BX, at.used, -1 );

	return true;
}

bool script::jit_instruction ( jit_buffer& out, const jit_layout& at, const proto& code, style dialect, int32_t pc ) {
	code_op what = static_cast < code_op > ( code.code [ pc ] );
	int32_t operand = code_operands ( what ) > 0 ? code.code [ pc + 1 ] : 0;

	switch ( what ) {
		case code_op::CONSTANT:
			if ( operand < 0 || operand >= code.constants.count ( ) )
				return false;

			jit_step_check ( out, at, pc );
			jit_room_check ( out, at, pc );
			jit_store ( out, jit_reg::BX, at.steps, jit_reg::AX );
			jit_move_value ( out, jit_reg::CX, reinterpret_cast < int64_t > ( &code.constants [ operand ] ) );
			jit_push_from ( out, at, jit_reg::CX );
			return true;
		case code_op::NONE_VALUE:
		case code_op::TRUE_VALUE:
		case code_op::FALSE_VALUE:
			jit_step_check ( out, at, pc );
			jit_room_check ( out, at, pc );
			jit_store ( out, jit_reg::BX, at.steps, jit_reg::AX );
			jit_load32 ( out, jit_reg::R10, jit_reg::BX, at.used );
			jit_shift_left ( out, jit_reg::R10, 5 );
			jit_load ( out, jit_reg::R11, jit_reg::BX, at.items );
			jit_add ( out, jit_reg::R10, jit_reg::R11 );
			jit_clear_value ( out, jit_reg::R10, 0 );

			if ( what != code_op::NONE_VALUE ) {
				jit_type_store ( out, at, jit_reg::R10, kind::BOOL );
				jit_store8_value ( out, jit_reg::R10, at.flag, what == code_op::TRUE_VALUE ? 1 : 0 );
			}

			jit_add32_value ( out, jit_reg::BX, at.used, 1 );
			return true;
		case code_op::POP:
			jit_step_check ( out, at, pc );
			jit_store ( out, jit_reg::BX, at.steps, jit_reg::AX );
			jit_top ( out, at, jit_reg::R8, 0 );
			jit_move ( out, jit_reg::CX, jit_reg::BX );
			jit_add_value ( out, jit_reg::CX, at.last, true );
			jit_copy_value ( out, jit_reg::CX, 0, jit_reg::R8, 0 );
			jit_add32_value ( out, jit_reg::BX, at.used, -1 );
			return true;
		case code_op::GET_LOCAL:
			jit_step_check ( out, at, pc );
			jit_load32_signed ( out, jit_reg::CX, jit_reg::R12, at.base );
			jit_add_value ( out, jit_reg::CX, operand, true );
			jit_shift_left ( out, jit_reg::CX, 5 );
			jit_load ( out, jit_reg::R11, jit_reg::BX, at.items );
			jit_add ( out, jit_reg::CX, jit_reg::R11 );
			jit_type_check ( out, at, jit_reg::CX, kind::NONE, jit_when::EQUAL, -1 - pc );
			jit_room_check ( out, at, pc );
			jit_store ( out, jit_reg::BX, at.steps, jit_reg::AX );
			jit_push_from ( out, at, jit_reg::CX );
			return true;
		case code_op::SET_LOCAL:
			jit_step_check ( out, at, pc );
			jit_store ( out, jit_reg::BX, at.steps, jit_reg::AX );
			jit_load32_signed ( out, jit_reg::CX, jit_reg::R12, at.base );
			jit_add_value ( out, jit_reg::CX, operand, true );
			jit_shift_left ( out, jit_reg::CX, 5 );
			jit_load ( out, jit_reg::R11, jit_reg::BX, at.items );
			jit_add ( out, jit_reg::CX, jit_reg::R11 );
			jit_top ( out, at, jit_reg::R8, 0 );
			jit_copy_value ( out, jit_reg::CX, 0, jit_reg::R8, 0 );
			return true;
		case code_op::JUMP:
			jit_step_check ( out, at, pc );
			jit_store ( out, jit_reg::BX, at.steps, jit_reg::AX );
			jit_jump_to ( out, operand );
			return true;
		case code_op::JUMP_FALSE:
		case code_op::JUMP_FALSE_KEEP:
		case code_op::JUMP_TRUE_KEEP:
			jit_step_check ( out, at, pc );
			jit_top ( out, at, jit_reg::R8, 0 );
			jit_type_check ( out, at, jit_reg::R8, kind::BOOL, jit_when::NOT_EQUAL, -1 - pc );
			jit_store ( out, jit_reg::BX, at.steps, jit_reg::AX );

			if ( what == code_op::JUMP_FALSE )
				jit_add32_value ( out, jit_reg::BX, at.used, -1 );

			jit_compare8_value ( out, jit_reg::R8, at.flag, 0 );
			jit_jump_when ( out, what == code_op::JUMP_TRUE_KEEP ? jit_when::NOT_EQUAL : jit_when::EQUAL, operand );

			if ( what != code_op::JUMP_FALSE )
				jit_add32_value ( out, jit_reg::BX, at.used, -1 );

			return true;
		case code_op::BINARY:
			return jit_binary ( out, at, dialect, static_cast < op > ( operand & 0xff ), pc );
		default:
			return false;
	}
}

bool script::jit_compile ( machine& m, int32_t proto_index, jit_code& out ) {
#if defined ( __aarch64__ )
	return jit_arm_compile ( m, proto_index, out );
#endif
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

	jit_push ( made, jit_reg::BX );
	jit_push ( made, jit_reg::R12 );
	jit_push ( made, jit_reg::R13 );
	jit_push ( made, jit_reg::R14 );
	jit_push ( made, jit_reg::R15 );
#if defined ( _WIN32 )
	jit_move ( made, jit_reg::BX, jit_reg::CX );
	jit_move ( made, jit_reg::R12, jit_reg::DX );
	jit_move ( made, jit_reg::R14, jit_reg::R8 );
	jit_move ( made, jit_reg::AX, jit_reg::R9 );
#else
	jit_move ( made, jit_reg::BX, jit_reg::DI );
	jit_move ( made, jit_reg::R12, jit_reg::SI );
	jit_move ( made, jit_reg::R14, jit_reg::DX );
	jit_move ( made, jit_reg::AX, jit_reg::CX );
#endif
	jit_load ( made, jit_reg::CX, jit_reg::BX, at.memory );
	jit_load ( made, jit_reg::CX, jit_reg::CX, at.bytes );
	jit_move_value ( made, jit_reg::DX, heap_limit );
	jit_compare ( made, jit_reg::CX, jit_reg::DX );

	int32_t refuse = jit_here ( made ) + 2;

	jit_byte ( made, 0x0F );
	jit_byte ( made, 0x8F );
	jit_int32 ( made, 0 );
	jit_jump_table ( made );

	int32_t leave = jit_here ( made );

	jit_pop ( made, jit_reg::R15 );
	jit_pop ( made, jit_reg::R14 );
	jit_pop ( made, jit_reg::R13 );
	jit_pop ( made, jit_reg::R12 );
	jit_pop ( made, jit_reg::BX );
	jit_return ( made );

	uint32_t back = static_cast < uint32_t > ( leave - ( refuse + 4 ) );

	for ( int32_t i = 0; i < 4; i++ )
		made.bytes [ refuse + i ] = static_cast < uint8_t > ( ( back >> ( i * 8 ) ) & 0xFF );

	for ( int32_t pc = 0; pc < size; pc++ ) {
		if ( !starts [ pc ] )
			continue;

		made.places [ pc ] = jit_here ( made );

		int32_t kept = jit_here ( made );
		int32_t patches = made.patches.count ( );

		if ( jit_instruction ( made, at, code, m.dialect, pc ) ) {
			fast++;
			continue;
		}

		made.bytes.resize ( kept );

		while ( made.patches.count ( ) > patches )
			made.patches.pop ( );

		jit_store32_value ( made, jit_reg::R12, at.pc, pc );
		jit_jump_to ( made, -1 - size );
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
		jit_store32_value ( made, jit_reg::R12, at.pc, pc );
		jit_byte ( made, 0xE9 );
		jit_int32 ( made, leave - ( jit_here ( made ) + 4 ) );
	}

	jit_patch_all ( made, exit_places );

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