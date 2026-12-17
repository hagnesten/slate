#include "script/jit/jit_arm/jit_arm.h"

void script::arm_word ( jit_buffer& out, uint32_t word ) {
	for ( int32_t i = 0; i < 4; i++ )
		out.bytes.push ( static_cast < uint8_t > ( ( word >> ( i * 8 ) ) & 0xFF ) );
}

void script::arm_load ( jit_buffer& out, int32_t bytes, bool sign, int32_t to, int32_t base, int32_t offset ) {
	uint32_t code = bytes == 8 ? 0xF9400000u : bytes == 4 ? ( sign ? 0xB9800000u : 0xB9400000u ) : 0x39400000u;

	if ( offset >= 0 && offset % bytes == 0 && offset / bytes < 4096 ) {
		arm_word ( out, code | ( static_cast < uint32_t > ( offset / bytes ) << 10 ) | ( static_cast < uint32_t > ( base ) << 5 ) | static_cast < uint32_t > ( to ) );

		return;
	}

	arm_move_value ( out, arm_scratch, offset );
	arm_register ( out, 0x8B000000u, arm_scratch, base, arm_scratch );
	arm_word ( out, code | ( static_cast < uint32_t > ( arm_scratch ) << 5 ) | static_cast < uint32_t > ( to ) );
}

void script::arm_store ( jit_buffer& out, int32_t bytes, int32_t from, int32_t base, int32_t offset ) {
	uint32_t code = bytes == 8 ? 0xF9000000u : bytes == 4 ? 0xB9000000u : 0x39000000u;

	if ( offset >= 0 && offset % bytes == 0 && offset / bytes < 4096 ) {
		arm_word ( out, code | ( static_cast < uint32_t > ( offset / bytes ) << 10 ) | ( static_cast < uint32_t > ( base ) << 5 ) | static_cast < uint32_t > ( from ) );

		return;
	}

	arm_move_value ( out, arm_scratch, offset );
	arm_register ( out, 0x8B000000u, arm_scratch, base, arm_scratch );
	arm_word ( out, code | ( static_cast < uint32_t > ( arm_scratch ) << 5 ) | static_cast < uint32_t > ( from ) );
}

void script::arm_move_value ( jit_buffer& out, int32_t to, int64_t value ) {
	uint64_t bits = static_cast < uint64_t > ( value );

	arm_word ( out, 0xD2800000u | ( static_cast < uint32_t > ( bits & 0xFFFF ) << 5 ) | static_cast < uint32_t > ( to ) );

	for ( uint32_t part = 1; part < 4; part++ ) {
		uint32_t chunk = static_cast < uint32_t > ( ( bits >> ( part * 16 ) ) & 0xFFFF );

		if ( chunk != 0 )
			arm_word ( out, 0xF2800000u | ( part << 21 ) | ( chunk << 5 ) | static_cast < uint32_t > ( to ) );
	}
}

void script::arm_add_value ( jit_buffer& out, int32_t to, int32_t from, int32_t value, bool wide ) {
	if ( value >= 0 && value < 4096 ) {
		arm_word ( out, ( wide ? 0x91000000u : 0x11000000u ) | ( static_cast < uint32_t > ( value ) << 10 ) | ( static_cast < uint32_t > ( from ) << 5 ) | static_cast < uint32_t > ( to ) );

		return;
	}

	if ( value < 0 && value > -4096 ) {
		arm_word ( out, ( wide ? 0xD1000000u : 0x51000000u ) | ( static_cast < uint32_t > ( -value ) << 10 ) | ( static_cast < uint32_t > ( from ) << 5 ) | static_cast < uint32_t > ( to ) );

		return;
	}

	arm_move_value ( out, arm_scratch, value );
	arm_register ( out, wide ? 0x8B000000u : 0x0B000000u, to, from, arm_scratch );
}

void script::arm_add_shifted ( jit_buffer& out, int32_t to, int32_t from, int32_t other, int32_t shift ) {
	arm_word ( out, 0x8B000000u | ( static_cast < uint32_t > ( other ) << 16 ) | ( static_cast < uint32_t > ( shift ) << 10 ) | ( static_cast < uint32_t > ( from ) << 5 ) | static_cast < uint32_t > ( to ) );
}

void script::arm_register ( jit_buffer& out, uint32_t code, int32_t to, int32_t from, int32_t other ) {
	arm_word ( out, code | ( static_cast < uint32_t > ( other ) << 16 ) | ( static_cast < uint32_t > ( from ) << 5 ) | static_cast < uint32_t > ( to ) );
}

void script::arm_compare ( jit_buffer& out, int32_t left, int32_t right, bool wide ) {
	arm_register ( out, wide ? 0xEB000000u : 0x6B000000u, arm_zero, left, right );
}

void script::arm_compare_value ( jit_buffer& out, int32_t left, int32_t value, bool wide ) {
	arm_word ( out, ( wide ? 0xF1000000u : 0x71000000u ) | ( static_cast < uint32_t > ( value & 0xFFF ) << 10 ) | ( static_cast < uint32_t > ( left ) << 5 ) | static_cast < uint32_t > ( arm_zero ) );
}

void script::arm_set_when ( jit_buffer& out, int32_t to, arm_when when ) {
	arm_word ( out, 0x1A9F07E0u | ( ( static_cast < uint32_t > ( when ) ^ 1u ) << 12 ) | static_cast < uint32_t > ( to ) );
}

void script::arm_pair ( jit_buffer& out, bool load, int32_t first, int32_t second, int32_t base, int32_t offset ) {
	arm_word ( out, ( load ? 0xA9400000u : 0xA9000000u ) | ( ( static_cast < uint32_t > ( offset / 8 ) & 0x7F ) << 15 ) | ( static_cast < uint32_t > ( second ) << 10 ) | ( static_cast < uint32_t > ( base ) << 5 ) | static_cast < uint32_t > ( first ) );
}

void script::arm_copy_value ( jit_buffer& out, int32_t to, int32_t from ) {
	arm_pair ( out, true, 8, 9, from, 0 );
	arm_pair ( out, true, 10, 11, from, 16 );
	arm_pair ( out, false, 8, 9, to, 0 );
	arm_pair ( out, false, 10, 11, to, 16 );
}

void script::arm_clear_value ( jit_buffer& out, int32_t to ) {
	arm_pair ( out, false, arm_zero, arm_zero, to, 0 );
	arm_pair ( out, false, arm_zero, arm_zero, to, 16 );
}

void script::arm_branch ( jit_buffer& out, arm_when when, int32_t target ) {
	jit_patch made;

	made.at = out.bytes.count ( );
	made.target = target;
	out.patches.push ( made );
	arm_word ( out, when == arm_when::ALWAYS ? 0x14000000u : 0x54000000u | static_cast < uint32_t > ( when ) );
}

void script::arm_return ( jit_buffer& out ) {
	arm_word ( out, 0xD65F03C0u );
}

void script::arm_patch_all ( jit_buffer& out, const base::list < int32_t >& exit_places ) {
	for ( const jit_patch& each : out.patches ) {
		int32_t destination = each.target >= 0 ? out.places [ each.target ] : exit_places [ -1 - each.target ];
		int32_t delta = ( destination - each.at ) / 4;
		uint32_t word = 0;

		for ( int32_t i = 0; i < 4; i++ )
			word |= static_cast < uint32_t > ( out.bytes [ each.at + i ] ) << ( i * 8 );

		if ( ( word & 0xFC000000u ) == 0x14000000u )
			word |= static_cast < uint32_t > ( delta ) & 0x3FFFFFFu;
		else
			word |= ( static_cast < uint32_t > ( delta ) & 0x7FFFFu ) << 5;

		for ( int32_t i = 0; i < 4; i++ )
			out.bytes [ each.at + i ] = static_cast < uint8_t > ( ( word >> ( i * 8 ) ) & 0xFF );
	}
}