#include "script/jit/jit_emit/jit_emit.h"

int32_t script::jit_here ( const jit_buffer& out ) {
	return out.bytes.count ( );
}

void script::jit_byte ( jit_buffer& out, int32_t one ) {
	out.bytes.push ( static_cast < uint8_t > ( one & 0xFF ) );
}

void script::jit_int32 ( jit_buffer& out, int32_t one ) {
	uint32_t bits = static_cast < uint32_t > ( one );

	for ( int32_t i = 0; i < 4; i++ )
		jit_byte ( out, static_cast < int32_t > ( ( bits >> ( i * 8 ) ) & 0xFF ) );
}

void script::jit_int64 ( jit_buffer& out, int64_t one ) {
	uint64_t bits = static_cast < uint64_t > ( one );

	for ( int32_t i = 0; i < 8; i++ )
		jit_byte ( out, static_cast < int32_t > ( ( bits >> ( i * 8 ) ) & 0xFF ) );
}

void script::jit_rex ( jit_buffer& out, bool wide, int32_t reg, int32_t index, int32_t base, bool always ) {
	int32_t made = 0x40 | ( wide ? 8 : 0 ) | ( reg >= 8 ? 4 : 0 ) | ( index >= 8 ? 2 : 0 ) | ( base >= 8 ? 1 : 0 );

	if ( made != 0x40 || always )
		jit_byte ( out, made );
}

void script::jit_address ( jit_buffer& out, int32_t reg, int32_t base, int32_t disp ) {
	jit_byte ( out, 0x80 | ( ( reg & 7 ) << 3 ) | ( base & 7 ) );

	if ( ( base & 7 ) == 4 )
		jit_byte ( out, 0x24 );

	jit_int32 ( out, disp );
}

void script::jit_memory_op ( jit_buffer& out, bool wide, int32_t code, int32_t reg, jit_reg base, int32_t disp ) {
	int32_t at = static_cast < int32_t > ( base );

	jit_rex ( out, wide, reg, 0, at );

	if ( code > 0xFF ) {
		jit_byte ( out, code >> 8 );
		jit_byte ( out, code & 0xFF );
	} else {
		jit_byte ( out, code );
	}

	jit_address ( out, reg, at, disp );
}

void script::jit_load ( jit_buffer& out, jit_reg to, jit_reg base, int32_t disp ) {
	jit_memory_op ( out, true, 0x8B, static_cast < int32_t > ( to ), base, disp );
}

void script::jit_load32 ( jit_buffer& out, jit_reg to, jit_reg base, int32_t disp ) {
	jit_memory_op ( out, false, 0x8B, static_cast < int32_t > ( to ), base, disp );
}

void script::jit_load32_signed ( jit_buffer& out, jit_reg to, jit_reg base, int32_t disp ) {
	jit_memory_op ( out, true, 0x63, static_cast < int32_t > ( to ), base, disp );
}

void script::jit_store ( jit_buffer& out, jit_reg base, int32_t disp, jit_reg from ) {
	jit_memory_op ( out, true, 0x89, static_cast < int32_t > ( from ), base, disp );
}

void script::jit_store8 ( jit_buffer& out, jit_reg base, int32_t disp, jit_reg from ) {
	int32_t reg = static_cast < int32_t > ( from );
	int32_t at = static_cast < int32_t > ( base );

	jit_rex ( out, false, reg, 0, at, reg >= 4 );
	jit_byte ( out, 0x88 );
	jit_address ( out, reg, at, disp );
}

void script::jit_store32_value ( jit_buffer& out, jit_reg base, int32_t disp, int32_t value ) {
	jit_memory_op ( out, false, 0xC7, 0, base, disp );
	jit_int32 ( out, value );
}

void script::jit_store8_value ( jit_buffer& out, jit_reg base, int32_t disp, int32_t value ) {
	jit_memory_op ( out, false, 0xC6, 0, base, disp );
	jit_byte ( out, value );
}

void script::jit_store_zero ( jit_buffer& out, jit_reg base, int32_t disp ) {
	jit_memory_op ( out, true, 0xC7, 0, base, disp );
	jit_int32 ( out, 0 );
}

void script::jit_add32_value ( jit_buffer& out, jit_reg base, int32_t disp, int32_t value ) {
	jit_memory_op ( out, false, 0x83, 0, base, disp );
	jit_byte ( out, value );
}

void script::jit_compare8_value ( jit_buffer& out, jit_reg base, int32_t disp, int32_t value ) {
	jit_memory_op ( out, false, 0x80, 7, base, disp );
	jit_byte ( out, value );
}

void script::jit_compare_memory ( jit_buffer& out, jit_reg reg, jit_reg base, int32_t disp ) {
	jit_memory_op ( out, true, 0x3B, static_cast < int32_t > ( reg ), base, disp );
}

void script::jit_compare32_memory ( jit_buffer& out, jit_reg reg, jit_reg base, int32_t disp ) {
	jit_memory_op ( out, false, 0x3B, static_cast < int32_t > ( reg ), base, disp );
}

void script::jit_register_op ( jit_buffer& out, bool wide, int32_t code, jit_reg to, jit_reg from ) {
	int32_t a = static_cast < int32_t > ( to );
	int32_t b = static_cast < int32_t > ( from );

	jit_rex ( out, wide, b, 0, a );
	jit_byte ( out, code );
	jit_byte ( out, 0xC0 | ( ( b & 7 ) << 3 ) | ( a & 7 ) );
}

void script::jit_move ( jit_buffer& out, jit_reg to, jit_reg from ) {
	jit_register_op ( out, true, 0x89, to, from );
}

void script::jit_move_value ( jit_buffer& out, jit_reg to, int64_t value ) {
	int32_t at = static_cast < int32_t > ( to );

	jit_rex ( out, true, 0, 0, at );
	jit_byte ( out, 0xB8 + ( at & 7 ) );
	jit_int64 ( out, value );
}

void script::jit_add ( jit_buffer& out, jit_reg to, jit_reg from ) {
	jit_register_op ( out, true, 0x01, to, from );
}

void script::jit_subtract ( jit_buffer& out, jit_reg to, jit_reg from ) {
	jit_register_op ( out, true, 0x29, to, from );
}

void script::jit_multiply ( jit_buffer& out, jit_reg to, jit_reg from ) {
	int32_t a = static_cast < int32_t > ( to );
	int32_t b = static_cast < int32_t > ( from );

	jit_rex ( out, true, a, 0, b );
	jit_byte ( out, 0x0F );
	jit_byte ( out, 0xAF );
	jit_byte ( out, 0xC0 | ( ( a & 7 ) << 3 ) | ( b & 7 ) );
}

void script::jit_compare ( jit_buffer& out, jit_reg left, jit_reg right ) {
	jit_register_op ( out, true, 0x39, left, right );
}

void script::jit_add_value ( jit_buffer& out, jit_reg to, int32_t value, bool wide ) {
	int32_t at = static_cast < int32_t > ( to );

	jit_rex ( out, wide, 0, 0, at );
	jit_byte ( out, 0x81 );
	jit_byte ( out, 0xC0 | ( at & 7 ) );
	jit_int32 ( out, value );
}

void script::jit_shift_left ( jit_buffer& out, jit_reg to, int32_t count ) {
	int32_t at = static_cast < int32_t > ( to );

	jit_rex ( out, true, 0, 0, at );
	jit_byte ( out, 0xC1 );
	jit_byte ( out, 0xE0 | ( at & 7 ) );
	jit_byte ( out, count );
}

void script::jit_set_when ( jit_buffer& out, jit_when when, jit_reg to ) {
	int32_t at = static_cast < int32_t > ( to );

	jit_rex ( out, false, 0, 0, at, at >= 4 );
	jit_byte ( out, 0x0F );
	jit_byte ( out, 0x90 + static_cast < int32_t > ( when ) );
	jit_byte ( out, 0xC0 | ( at & 7 ) );
}

void script::jit_copy_value ( jit_buffer& out, jit_reg to, int32_t to_disp, jit_reg from, int32_t from_disp ) {
	for ( int32_t half = 0; half < 2; half++ ) {
		jit_byte ( out, 0xF3 );
		jit_memory_op ( out, false, 0x0F6F, half, from, from_disp + half * 16 );
	}

	for ( int32_t half = 0; half < 2; half++ ) {
		jit_byte ( out, 0xF3 );
		jit_memory_op ( out, false, 0x0F7F, half, to, to_disp + half * 16 );
	}
}

void script::jit_clear_value ( jit_buffer& out, jit_reg to, int32_t disp ) {
	jit_byte ( out, 0x66 );
	jit_byte ( out, 0x0F );
	jit_byte ( out, 0xEF );
	jit_byte ( out, 0xC0 );

	for ( int32_t half = 0; half < 2; half++ ) {
		jit_byte ( out, 0xF3 );
		jit_memory_op ( out, false, 0x0F7F, 0, to, disp + half * 16 );
	}
}

void script::jit_push ( jit_buffer& out, jit_reg reg ) {
	int32_t at = static_cast < int32_t > ( reg );

	jit_rex ( out, false, 0, 0, at );
	jit_byte ( out, 0x50 + ( at & 7 ) );
}

void script::jit_pop ( jit_buffer& out, jit_reg reg ) {
	int32_t at = static_cast < int32_t > ( reg );

	jit_rex ( out, false, 0, 0, at );
	jit_byte ( out, 0x58 + ( at & 7 ) );
}

void script::jit_return ( jit_buffer& out ) {
	jit_byte ( out, 0xC3 );
}

void script::jit_jump_to ( jit_buffer& out, int32_t target ) {
	jit_byte ( out, 0xE9 );

	jit_patch& made = out.patches.emplace ( );

	made.at = jit_here ( out );
	made.target = target;
	jit_int32 ( out, 0 );
}

void script::jit_jump_when ( jit_buffer& out, jit_when when, int32_t target ) {
	jit_byte ( out, 0x0F );
	jit_byte ( out, 0x80 + static_cast < int32_t > ( when ) );

	jit_patch& made = out.patches.emplace ( );

	made.at = jit_here ( out );
	made.target = target;
	jit_int32 ( out, 0 );
}

void script::jit_jump_table ( jit_buffer& out ) {
	jit_byte ( out, 0x41 );
	jit_byte ( out, 0xFF );
	jit_byte ( out, 0x24 );
	jit_byte ( out, 0xC6 );
}

void script::jit_patch_all ( jit_buffer& out, const base::list < int32_t >& exit_places ) {
	for ( const jit_patch& each : out.patches ) {
		int32_t goal = each.target >= 0 ? out.places [ each.target ] : exit_places [ -1 - each.target ];
		int32_t relative = goal - ( each.at + 4 );
		uint32_t bits = static_cast < uint32_t > ( relative );

		for ( int32_t i = 0; i < 4; i++ )
			out.bytes [ each.at + i ] = static_cast < uint8_t > ( ( bits >> ( i * 8 ) ) & 0xFF );
	}
}