#include "draw/shader_spirv/shader_spirv.h"
#include "base/memory/memory.h"
#include "base/math/math.h"

void draw::spirv_put ( base::list < uint32_t >& into, uint32_t opcode, int32_t count, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f, uint32_t g, uint32_t h ) {
	uint32_t values [ 8 ] = { a, b, c, d, e, f, g, h };

	into.push ( static_cast < uint32_t > ( count + 1 ) << 16 | opcode );

	for ( int32_t i = 0; i < count; i++ )
		into.push ( values [ i ] );
}

uint32_t draw::spirv_id ( spirv_builder& in ) {
	return in.next++;
}

uint32_t draw::spirv_uint ( spirv_builder& in, uint32_t value ) {
	for ( int32_t i = 0; i < in.known_values.count ( ); i++ )
		if ( in.known_values [ i ] == value )
			return in.known_ids [ i ];

	uint32_t made = spirv_id ( in );

	spirv_put ( in.types, 43, 3, in.t_uint, made, value );
	in.known_values.push ( value );
	in.known_ids.push ( made );

	return made;
}

uint32_t draw::spirv_uint4 ( spirv_builder& in, uint32_t x, uint32_t y, uint32_t z, uint32_t w ) {
	uint32_t a = spirv_uint ( in, x );
	uint32_t b = spirv_uint ( in, y );
	uint32_t c = spirv_uint ( in, z );
	uint32_t d = spirv_uint ( in, w );
	uint32_t made = spirv_id ( in );

	spirv_put ( in.types, 44, 6, in.t_uint4, made, a, b, c, d );

	return made;
}

uint32_t draw::spirv_buffer_type ( spirv_builder& in, uint32_t count, bool block ) {
	uint32_t array = spirv_id ( in );
	uint32_t holder = spirv_id ( in );
	uint32_t pointer = spirv_id ( in );

	if ( count > 0 ) {
		uint32_t length = spirv_uint ( in, count );

		spirv_put ( in.types, 28, 3, array, in.t_uint4, length );
	}
	else
		spirv_put ( in.types, 29, 2, array, in.t_uint4 );

	spirv_put ( in.types, 30, 2, holder, array );
	spirv_put ( in.types, 32, 3, pointer, 2, holder );
	spirv_put ( in.notes, 71, 3, array, 6, 16 );
	spirv_put ( in.notes, 71, 2, holder, block ? 2u : 3u );
	spirv_put ( in.notes, 72, 4, holder, 0, 35, 0 );

	return pointer;
}

uint32_t draw::spirv_binding ( spirv_builder& in, uint32_t pointer, uint32_t binding ) {
	uint32_t made = spirv_id ( in );

	spirv_put ( in.types, 59, 3, pointer, made, 2 );
	spirv_put ( in.notes, 71, 3, made, 34, 0 );
	spirv_put ( in.notes, 71, 3, made, 33, binding );

	return made;
}

void draw::spirv_types ( spirv_builder& in ) {
	in.glsl = spirv_id ( in );
	in.t_void = spirv_id ( in );
	in.t_function = spirv_id ( in );
	in.t_bool = spirv_id ( in );
	in.t_bool4 = spirv_id ( in );
	in.t_uint = spirv_id ( in );
	in.t_int = spirv_id ( in );
	in.t_float = spirv_id ( in );
	in.t_uint3 = spirv_id ( in );
	in.t_uint4 = spirv_id ( in );
	in.t_int4 = spirv_id ( in );
	in.t_float4 = spirv_id ( in );
	in.p_temp = spirv_id ( in );
	in.p_thread = spirv_id ( in );
	in.p_element = spirv_id ( in );
	spirv_put ( in.types, 19, 1, in.t_void );
	spirv_put ( in.types, 33, 2, in.t_function, in.t_void );
	spirv_put ( in.types, 20, 1, in.t_bool );
	spirv_put ( in.types, 23, 3, in.t_bool4, in.t_bool, 4 );
	spirv_put ( in.types, 21, 3, in.t_uint, 32, 0 );
	spirv_put ( in.types, 21, 3, in.t_int, 32, 1 );
	spirv_put ( in.types, 22, 2, in.t_float, 32 );
	spirv_put ( in.types, 23, 3, in.t_uint3, in.t_uint, 3 );
	spirv_put ( in.types, 23, 3, in.t_uint4, in.t_uint, 4 );
	spirv_put ( in.types, 23, 3, in.t_int4, in.t_int, 4 );
	spirv_put ( in.types, 23, 3, in.t_float4, in.t_float, 4 );
	spirv_put ( in.types, 32, 3, in.p_temp, 7, in.t_uint4 );
	spirv_put ( in.types, 32, 3, in.p_thread, 1, in.t_uint3 );
	spirv_put ( in.types, 32, 3, in.p_element, 2, in.t_uint4 );
}

uint32_t draw::spirv_unary ( spirv_builder& in, uint32_t opcode, uint32_t type, uint32_t value ) {
	uint32_t made = spirv_id ( in );

	spirv_put ( in.body, opcode, 3, type, made, value );

	return made;
}

uint32_t draw::spirv_binary ( spirv_builder& in, uint32_t opcode, uint32_t type, uint32_t a, uint32_t b ) {
	uint32_t made = spirv_id ( in );

	spirv_put ( in.body, opcode, 4, type, made, a, b );

	if ( opcode == 129 || opcode == 131 || opcode == 133 )
		spirv_put ( in.notes, 71, 2, made, 42 );

	return made;
}

uint32_t draw::spirv_ext ( spirv_builder& in, uint32_t type, uint32_t which, uint32_t a, uint32_t b, uint32_t c, int32_t count ) {
	uint32_t made = spirv_id ( in );

	spirv_put ( in.body, 12, 4 + count, type, made, in.glsl, which, a, b, c );

	return made;
}

uint32_t draw::spirv_shuffle ( spirv_builder& in, uint32_t value, uint32_t x, uint32_t y, uint32_t z, uint32_t w ) {
	if ( x == 0 && y == 1 && z == 2 && w == 3 )
		return value;

	uint32_t made = spirv_id ( in );

	spirv_put ( in.body, 79, 8, in.t_uint4, made, value, value, x, y, z, w );

	return made;
}

uint32_t draw::spirv_raw ( spirv_builder& in, const uint32_t* tokens, int32_t size, int32_t& at, int32_t& modifier ) {
	uint32_t token = tokens [ at++ ];
	uint32_t parts = token & 3u;
	uint32_t mode = token >> 2 & 3u;
	uint32_t bits = token >> 4 & 0xFFu;
	uint32_t type = token >> 12 & 0xFFu;
	uint32_t dims = token >> 20 & 3u;
	uint32_t index [ 3 ] = { };
	uint32_t raw = 0;
	bool extended = token >> 31;

	modifier = 0;

	while ( extended && at < size ) {
		uint32_t more = tokens [ at++ ];

		if ( ( more & 0x3Fu ) == 1 )
			modifier = static_cast < int32_t > ( more >> 6 & 0xFFu );

		extended = more >> 31;
	}

	for ( uint32_t d = 0; d < dims; d++ ) {
		uint32_t kind = d == 0 ? token >> 22 & 7u : token >> 25 & 7u;

		if ( kind != 0 || at >= size ) {
			in.failed = true;

			return 0;
		}

		index [ d ] = tokens [ at++ ];
	}

	if ( type == 4 ) {
		if ( parts == 1 ) {
			uint32_t value = tokens [ at++ ];

			return spirv_uint4 ( in, value, value, value, value );
		}

		uint32_t made = spirv_uint4 ( in, tokens [ at ], tokens [ at + 1 ], tokens [ at + 2 ], tokens [ at + 3 ] );

		at += 4;

		return made;
	}

	if ( type == 0 && static_cast < int32_t > ( index [ 0 ] ) < in.temps.count ( ) ) {
		raw = spirv_id ( in );
		spirv_put ( in.body, 61, 3, in.t_uint4, raw, in.temps [ static_cast < int32_t > ( index [ 0 ] ) ] );
	}
	else if ( type == 8 ) {
		uint32_t pointer = spirv_id ( in );

		spirv_put ( in.body, 65, 5, in.p_element, pointer, in.constants, spirv_uint ( in, 0 ), spirv_uint ( in, index [ 1 ] ) );
		raw = spirv_id ( in );
		spirv_put ( in.body, 61, 3, in.t_uint4, raw, pointer );
	}
	else if ( type == 32 ) {
		uint32_t three = spirv_id ( in );

		spirv_put ( in.body, 61, 3, in.t_uint3, three, in.thread );
		raw = spirv_id ( in );
		spirv_put ( in.body, 79, 8, in.t_uint4, raw, three, three, 0, 1, 2, 2 );
	}
	else {
		in.failed = true;

		return 0;
	}

	if ( parts == 1 )
		return spirv_shuffle ( in, raw, 0, 0, 0, 0 );

	if ( mode == 1 )
		return spirv_shuffle ( in, raw, bits & 3u, bits >> 2 & 3u, bits >> 4 & 3u, bits >> 6 & 3u );

	if ( mode == 2 )
		return spirv_shuffle ( in, raw, bits & 3u, bits & 3u, bits & 3u, bits & 3u );

	return raw;
}

uint32_t draw::spirv_read ( spirv_builder& in, const uint32_t* tokens, int32_t size, int32_t& at, int32_t mode ) {
	int32_t modifier = 0;
	uint32_t raw = spirv_raw ( in, tokens, size, at, modifier );

	if ( mode == 0 && modifier != 0 )
		mode = 1;

	if ( mode == 0 )
		return raw;

	uint32_t typed = spirv_unary ( in, 124, mode == 1 ? in.t_float4 : in.t_int4, raw );

	if ( mode == 1 ) {
		if ( modifier == 2 || modifier == 3 )
			typed = spirv_ext ( in, in.t_float4, 4, typed );

		if ( modifier == 1 || modifier == 3 )
			typed = spirv_unary ( in, 127, in.t_float4, typed );
	}
	else if ( modifier == 1 )
		typed = spirv_unary ( in, 126, in.t_int4, typed );

	return typed;
}

draw::spirv_target draw::spirv_dest ( spirv_builder& in, const uint32_t* tokens, int32_t size, int32_t& at ) {
	spirv_target made;
	uint32_t token = tokens [ at++ ];
	uint32_t type = token >> 12 & 0xFFu;
	uint32_t dims = token >> 20 & 3u;
	bool extended = token >> 31;

	while ( extended && at < size )
		extended = tokens [ at++ ] >> 31;

	made.mask = ( token & 3u ) == 2 && ( token >> 2 & 3u ) == 0 ? token >> 4 & 15u : 15u;

	for ( uint32_t d = 0; d < dims; d++ ) {
		if ( d == 0 )
			made.index = tokens [ at ];

		at++;
	}

	if ( type == 0 && static_cast < int32_t > ( made.index ) < in.temps.count ( ) )
		made.kind = 1;
	else if ( type == 30 )
		made.kind = 2;
	else if ( type != 13 )
		in.failed = true;

	return made;
}

void draw::spirv_write ( spirv_builder& in, const spirv_target& to, uint32_t raw ) {
	if ( to.kind != 1 || to.mask == 0 )
		return;

	uint32_t place = in.temps [ static_cast < int32_t > ( to.index ) ];

	if ( to.mask != 15 ) {
		uint32_t old = spirv_id ( in );
		uint32_t mixed = spirv_id ( in );
		uint32_t pick [ 4 ];

		for ( uint32_t i = 0; i < 4; i++ )
			pick [ i ] = to.mask >> i & 1u ? 4 + i : i;

		spirv_put ( in.body, 61, 3, in.t_uint4, old, place );
		spirv_put ( in.body, 79, 8, in.t_uint4, mixed, old, raw, pick [ 0 ], pick [ 1 ], pick [ 2 ], pick [ 3 ] );
		raw = mixed;
	}

	spirv_put ( in.body, 62, 2, place, raw );
}

uint32_t draw::spirv_as_raw ( spirv_builder& in, uint32_t value, int32_t mode, bool saturate ) {
	if ( mode == 1 && saturate ) {
		uint32_t zero = spirv_unary ( in, 124, in.t_float4, spirv_uint4 ( in, 0, 0, 0, 0 ) );
		uint32_t one = spirv_unary ( in, 124, in.t_float4, spirv_uint4 ( in, 0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3f800000u ) );

		value = spirv_ext ( in, in.t_float4, 43, value, zero, one, 3 );
	}

	if ( mode == 0 )
		return value;

	return spirv_unary ( in, 124, in.t_uint4, value );
}

uint32_t draw::spirv_select ( spirv_builder& in, uint32_t compare ) {
	uint32_t made = spirv_id ( in );

	spirv_put ( in.body, 169, 5, in.t_uint4, made, compare, spirv_uint4 ( in, ~0u, ~0u, ~0u, ~0u ), spirv_uint4 ( in, 0, 0, 0, 0 ) );

	return made;
}

uint32_t draw::spirv_floats ( spirv_builder& in, float value ) {
	uint32_t bits = 0;

	base::copy ( &bits, &value, sizeof ( bits ) );

	return spirv_unary ( in, 124, in.t_float4, spirv_uint4 ( in, bits, bits, bits, bits ) );
}

uint32_t draw::spirv_choose ( spirv_builder& in, uint32_t when, uint32_t yes, uint32_t no ) {
	uint32_t made = spirv_id ( in );

	spirv_put ( in.body, 169, 5, in.t_float4, made, when, yes, no );

	return made;
}

uint32_t draw::spirv_sine ( spirv_builder& in, uint32_t angle ) {
	uint32_t turn = spirv_floats ( in, 6.28318530718f );
	uint32_t turns = spirv_ext ( in, in.t_float4, 8, spirv_binary ( in, 129, in.t_float4, spirv_binary ( in, 133, in.t_float4, angle, spirv_floats ( in, 0.159154943092f ) ), spirv_floats ( in, 0.5f ) ) );
	uint32_t near = spirv_binary ( in, 131, in.t_float4, angle, spirv_binary ( in, 133, in.t_float4, turns, turn ) );
	uint32_t half = spirv_floats ( in, 1.57079632679f );
	uint32_t whole = spirv_floats ( in, 3.14159265359f );
	uint32_t above = spirv_binary ( in, 186, in.t_bool4, near, half );
	uint32_t below = spirv_binary ( in, 184, in.t_bool4, near, spirv_unary ( in, 127, in.t_float4, half ) );
	uint32_t folded = spirv_choose ( in, above, spirv_binary ( in, 131, in.t_float4, whole, near ), near );

	folded = spirv_choose ( in, below, spirv_binary ( in, 131, in.t_float4, spirv_unary ( in, 127, in.t_float4, whole ), near ), folded );

	uint32_t square = spirv_binary ( in, 133, in.t_float4, folded, folded );
	uint32_t sum = spirv_floats ( in, 2.7525562e-6f );
	const float terms [ 4 ] = { -1.98408735e-4f, 8.33333107e-3f, -1.66666667e-1f, 1.0f };

	for ( int32_t i = 0; i < 4; i++ )
		sum = spirv_binary ( in, 129, in.t_float4, spirv_binary ( in, 133, in.t_float4, sum, square ), spirv_floats ( in, terms [ i ] ) );

	return spirv_binary ( in, 133, in.t_float4, sum, folded );
}

uint32_t draw::spirv_scalar ( spirv_builder& in, uint32_t raw ) {
	uint32_t made = spirv_id ( in );

	spirv_put ( in.body, 81, 4, in.t_uint, made, raw, 0 );

	return made;
}

uint32_t draw::spirv_element ( spirv_builder& in, uint32_t buffer, uint32_t index ) {
	uint32_t made = spirv_id ( in );

	spirv_put ( in.body, 65, 5, in.p_element, made, buffer, spirv_uint ( in, 0 ), index );

	return made;
}

void draw::spirv_label ( spirv_builder& in, uint32_t label ) {
	spirv_put ( in.body, 248, 1, label );
}

bool draw::spirv_instruction ( spirv_builder& in, const uint32_t* tokens, int32_t start, int32_t length ) {
	uint32_t token = tokens [ start ];
	uint32_t op = token & 0x7FFu;
	bool saturate = token & ( 1u << 13 );
	bool nonzero = token & ( 1u << 18 );
	int32_t end = start + length;
	int32_t at = start + 1;
	bool extended = token >> 31;

	while ( extended && at < end )
		extended = tokens [ at++ ] >> 31;

	if ( op >= 89 && op <= 106 )
		return true;

	if ( op == 155 || op == 158 || op == 162 || op == 58 )
		return true;

	if ( op == 0 || op == 56 || op == 14 || op == 51 || op == 52 ) {
		spirv_target to = spirv_dest ( in, tokens, end, at );
		uint32_t a = spirv_read ( in, tokens, end, at, 1 );
		uint32_t b = spirv_read ( in, tokens, end, at, 1 );
		uint32_t made = 0;

		if ( op == 0 )
			made = spirv_binary ( in, 129, in.t_float4, a, b );
		else if ( op == 56 )
			made = spirv_binary ( in, 133, in.t_float4, a, b );
		else if ( op == 14 )
			made = spirv_binary ( in, 136, in.t_float4, a, b );
		else
			made = spirv_ext ( in, in.t_float4, op == 51 ? 37u : 40u, a, b, 0, 2 );

		spirv_write ( in, to, spirv_as_raw ( in, made, 1, saturate ) );

		return !in.failed;
	}

	if ( op == 50 ) {
		spirv_target to = spirv_dest ( in, tokens, end, at );
		uint32_t a = spirv_read ( in, tokens, end, at, 1 );
		uint32_t b = spirv_read ( in, tokens, end, at, 1 );
		uint32_t c = spirv_read ( in, tokens, end, at, 1 );
		uint32_t made = spirv_binary ( in, 129, in.t_float4, spirv_binary ( in, 133, in.t_float4, a, b ), c );

		spirv_write ( in, to, spirv_as_raw ( in, made, 1, saturate ) );

		return !in.failed;
	}

	if ( op == 54 ) {
		spirv_target to = spirv_dest ( in, tokens, end, at );
		int32_t peek = at;
		int32_t modifier = 0;
		uint32_t raw = spirv_raw ( in, tokens, end, peek, modifier );

		if ( modifier != 0 || saturate ) {
			uint32_t value = spirv_read ( in, tokens, end, at, 1 );

			spirv_write ( in, to, spirv_as_raw ( in, value, 1, saturate ) );
		}
		else {
			at = peek;
			spirv_write ( in, to, raw );
		}

		return !in.failed;
	}

	if ( op == 55 ) {
		spirv_target to = spirv_dest ( in, tokens, end, at );
		uint32_t test = spirv_read ( in, tokens, end, at, 0 );
		uint32_t a = spirv_read ( in, tokens, end, at, 0 );
		uint32_t b = spirv_read ( in, tokens, end, at, 0 );
		uint32_t compare = spirv_binary ( in, 171, in.t_bool4, test, spirv_uint4 ( in, 0, 0, 0, 0 ) );
		uint32_t made = spirv_id ( in );

		spirv_put ( in.body, 169, 5, in.t_uint4, made, compare, a, b );
		spirv_write ( in, to, made );

		return !in.failed;
	}

	if ( op == 25 || op == 47 || op == 75 || op == 68 || op == 26 || op == 65 ) {
		spirv_target to = spirv_dest ( in, tokens, end, at );
		uint32_t a = spirv_read ( in, tokens, end, at, 1 );
		uint32_t which = op == 25 ? 29u : op == 47 ? 30u : op == 75 ? 31u : op == 68 ? 32u : op == 26 ? 10u : 8u;

		spirv_write ( in, to, spirv_as_raw ( in, spirv_ext ( in, in.t_float4, which, a ), 1, saturate ) );

		return !in.failed;
	}

	if ( op == 16 || op == 17 ) {
		spirv_target to = spirv_dest ( in, tokens, end, at );
		uint32_t a = spirv_read ( in, tokens, end, at, 1 );
		uint32_t b = spirv_read ( in, tokens, end, at, 1 );

		if ( op == 16 ) {
			uint32_t zero = spirv_unary ( in, 124, in.t_float4, spirv_uint4 ( in, 0, 0, 0, 0 ) );
			uint32_t cut = spirv_id ( in );

			spirv_put ( in.body, 79, 8, in.t_float4, cut, a, zero, 0, 1, 2, 4 );
			a = cut;
		}

		uint32_t dot = spirv_binary ( in, 148, in.t_float, a, b );
		uint32_t spread = spirv_id ( in );

		spirv_put ( in.body, 80, 6, in.t_float4, spread, dot, dot, dot, dot );
		spirv_write ( in, to, spirv_as_raw ( in, spread, 1, saturate ) );

		return !in.failed;
	}

	if ( op == 49 || op == 29 || op == 34 || op == 33 || op == 80 ) {
		spirv_target to = spirv_dest ( in, tokens, end, at );
		int32_t mode = op == 49 || op == 29 ? 1 : op == 80 ? 0 : 2;
		uint32_t a = spirv_read ( in, tokens, end, at, mode );
		uint32_t b = spirv_read ( in, tokens, end, at, mode );
		uint32_t opcode = op == 49 ? 184u : op == 29 ? 190u : op == 34 ? 177u : op == 33 ? 175u : 174u;

		spirv_write ( in, to, spirv_select ( in, spirv_binary ( in, opcode, in.t_bool4, a, b ) ) );

		return !in.failed;
	}

	if ( op == 30 || op == 36 || op == 37 ) {
		spirv_target to = spirv_dest ( in, tokens, end, at );
		uint32_t a = spirv_read ( in, tokens, end, at, 2 );
		uint32_t b = spirv_read ( in, tokens, end, at, 2 );
		uint32_t made = op == 30 ? spirv_binary ( in, 128, in.t_int4, a, b ) : spirv_ext ( in, in.t_int4, op == 36 ? 42u : 39u, a, b, 0, 2 );

		spirv_write ( in, to, spirv_as_raw ( in, made, 2, false ) );

		return !in.failed;
	}

	if ( op == 38 || op == 35 ) {
		spirv_target high = op == 38 ? spirv_dest ( in, tokens, end, at ) : spirv_target { };
		spirv_target to = spirv_dest ( in, tokens, end, at );
		uint32_t a = spirv_read ( in, tokens, end, at, 2 );
		uint32_t b = spirv_read ( in, tokens, end, at, 2 );
		uint32_t made = spirv_binary ( in, 132, in.t_int4, a, b );

		if ( high.kind != 0 )
			return false;

		if ( op == 35 )
			made = spirv_binary ( in, 128, in.t_int4, made, spirv_read ( in, tokens, end, at, 2 ) );

		spirv_write ( in, to, spirv_as_raw ( in, made, 2, false ) );

		return !in.failed;
	}

	if ( op == 1 || op == 87 || op == 85 ) {
		spirv_target to = spirv_dest ( in, tokens, end, at );
		uint32_t a = spirv_read ( in, tokens, end, at, 0 );
		uint32_t b = spirv_read ( in, tokens, end, at, 0 );
		uint32_t made = 0;

		if ( op == 85 )
			made = spirv_binary ( in, 194, in.t_uint4, a, spirv_binary ( in, 199, in.t_uint4, b, spirv_uint4 ( in, 31, 31, 31, 31 ) ) );
		else
			made = spirv_binary ( in, op == 1 ? 199u : 198u, in.t_uint4, a, b );

		spirv_write ( in, to, made );

		return !in.failed;
	}

	if ( op == 78 ) {
		spirv_target quotient = spirv_dest ( in, tokens, end, at );
		spirv_target rest = spirv_dest ( in, tokens, end, at );
		uint32_t a = spirv_read ( in, tokens, end, at, 0 );
		uint32_t b = spirv_read ( in, tokens, end, at, 0 );

		spirv_write ( in, quotient, spirv_binary ( in, 134, in.t_uint4, a, b ) );
		spirv_write ( in, rest, spirv_binary ( in, 137, in.t_uint4, a, b ) );

		return !in.failed;
	}

	if ( op == 27 || op == 28 || op == 86 ) {
		spirv_target to = spirv_dest ( in, tokens, end, at );
		uint32_t a = spirv_read ( in, tokens, end, at, op == 86 ? 0 : 1 );
		uint32_t made = 0;

		if ( op == 27 )
			made = spirv_unary ( in, 124, in.t_uint4, spirv_unary ( in, 110, in.t_int4, a ) );
		else if ( op == 28 )
			made = spirv_unary ( in, 109, in.t_uint4, a );
		else
			made = spirv_unary ( in, 124, in.t_uint4, spirv_unary ( in, 112, in.t_float4, a ) );

		spirv_write ( in, to, made );

		return !in.failed;
	}

	if ( op == 77 ) {
		spirv_target sine = spirv_dest ( in, tokens, end, at );
		spirv_target cosine = spirv_dest ( in, tokens, end, at );
		uint32_t a = spirv_read ( in, tokens, end, at, 1 );

		if ( sine.kind )
			spirv_write ( in, sine, spirv_as_raw ( in, spirv_sine ( in, a ), 1, saturate ) );

		if ( cosine.kind )
			spirv_write ( in, cosine, spirv_as_raw ( in, spirv_sine ( in, spirv_binary ( in, 129, in.t_float4, a, spirv_floats ( in, 1.57079632679f ) ) ), 1, saturate ) );

		return !in.failed;
	}

	if ( op == 167 || op == 168 ) {
		spirv_target to = spirv_dest ( in, tokens, end, at );
		uint32_t index = spirv_scalar ( in, spirv_read ( in, tokens, end, at, 0 ) );

		if ( at + 1 >= end || ( tokens [ at ] >> 12 & 0xFFu ) != 4 || tokens [ at + 1 ] != 0 )
			return false;

		at += 2;

		if ( op == 168 ) {
			uint32_t value = spirv_read ( in, tokens, end, at, 0 );
			uint32_t pointer = spirv_element ( in, in.target, index );

			if ( to.mask != 15 ) {
				uint32_t old = spirv_id ( in );
				uint32_t mixed = spirv_id ( in );
				uint32_t pick [ 4 ];

				for ( uint32_t i = 0; i < 4; i++ )
					pick [ i ] = to.mask >> i & 1u ? 4 + i : i;

				spirv_put ( in.body, 61, 3, in.t_uint4, old, pointer );
				spirv_put ( in.body, 79, 8, in.t_uint4, mixed, old, value, pick [ 0 ], pick [ 1 ], pick [ 2 ], pick [ 3 ] );
				value = mixed;
			}

			spirv_put ( in.body, 62, 2, pointer, value );

			return !in.failed;
		}

		uint32_t resource = tokens [ at++ ];
		uint32_t kind = resource >> 12 & 0xFFu;
		uint32_t slot = tokens [ at++ ];
		uint32_t bits = resource >> 4 & 0xFFu;
		uint32_t buffer = kind == 30 ? in.target : slot < 8 ? in.reads [ slot ] : 0;

		if ( !buffer || ( kind != 7 && kind != 30 ) )
			return false;

		uint32_t loaded = spirv_id ( in );

		spirv_put ( in.body, 61, 3, in.t_uint4, loaded, spirv_element ( in, buffer, index ) );
		spirv_write ( in, to, spirv_shuffle ( in, loaded, bits & 3u, bits >> 2 & 3u, bits >> 4 & 3u, bits >> 6 & 3u ) );

		return !in.failed;
	}

	if ( op == 31 || op == 3 ) {
		uint32_t value = spirv_scalar ( in, spirv_read ( in, tokens, end, at, 0 ) );
		uint32_t test = spirv_binary ( in, nonzero ? 171u : 170u, in.t_bool, value, spirv_uint ( in, 0 ) );

		if ( op == 3 ) {
			int32_t loop = in.blocks.count ( ) - 1;

			while ( loop >= 0 && in.blocks [ loop ].kind != 2 )
				loop--;

			if ( loop < 0 )
				return false;

			uint32_t after = spirv_id ( in );

			spirv_put ( in.body, 247, 2, after, 0 );
			spirv_put ( in.body, 250, 3, test, in.blocks [ loop ].merge, after );
			spirv_label ( in, after );

			return !in.failed;
		}

		spirv_block block;
		uint32_t then = spirv_id ( in );

		block.kind = 1;
		block.merge = spirv_id ( in );
		block.other = spirv_id ( in );
		spirv_put ( in.body, 247, 2, block.merge, 0 );
		spirv_put ( in.body, 250, 3, test, then, block.other );
		spirv_label ( in, then );
		in.blocks.push ( block );

		return !in.failed;
	}

	if ( op == 18 || op == 21 ) {
		if ( in.blocks.empty ( ) || in.blocks.back ( ).kind != 1 )
			return false;

		spirv_block& block = in.blocks.back ( );

		spirv_put ( in.body, 249, 1, block.merge );

		if ( block.other ) {
			spirv_label ( in, block.other );
			block.other = 0;

			if ( op == 18 )
				return true;

			spirv_put ( in.body, 249, 1, block.merge );
		}
		else if ( op == 18 )
			return false;

		spirv_label ( in, block.merge );
		in.blocks.pop ( );

		return true;
	}

	if ( op == 48 ) {
		spirv_block block;
		uint32_t body = spirv_id ( in );

		block.kind = 2;
		block.header = spirv_id ( in );
		block.merge = spirv_id ( in );
		block.other = spirv_id ( in );
		spirv_put ( in.body, 249, 1, block.header );
		spirv_label ( in, block.header );
		spirv_put ( in.body, 246, 3, block.merge, block.other, 0 );
		spirv_put ( in.body, 249, 1, body );
		spirv_label ( in, body );
		in.blocks.push ( block );

		return true;
	}

	if ( op == 22 ) {
		if ( in.blocks.empty ( ) || in.blocks.back ( ).kind != 2 )
			return false;

		spirv_block block = in.blocks.back ( );

		spirv_put ( in.body, 249, 1, block.other );
		spirv_label ( in, block.other );
		spirv_put ( in.body, 249, 1, block.header );
		spirv_label ( in, block.merge );
		in.blocks.pop ( );

		return true;
	}

	if ( op == 2 ) {
		int32_t loop = in.blocks.count ( ) - 1;

		while ( loop >= 0 && in.blocks [ loop ].kind != 2 )
			loop--;

		if ( loop < 0 )
			return false;

		spirv_put ( in.body, 249, 1, in.blocks [ loop ].merge );
		spirv_label ( in, spirv_id ( in ) );

		return true;
	}

	if ( op == 62 ) {
		spirv_put ( in.body, 253, 0 );
		spirv_label ( in, spirv_id ( in ) );

		return true;
	}

	return false;
}

bool draw::shader_program ( const uint8_t* dxbc, int32_t size, const uint32_t*& tokens, int32_t& length ) {
	int32_t count = 0;

	tokens = nullptr;
	length = 0;

	if ( size < 32 || dxbc [ 0 ] != 'D' || dxbc [ 1 ] != 'X' || dxbc [ 2 ] != 'B' || dxbc [ 3 ] != 'C' )
		return false;

	uint32_t chunks = 0;

	base::copy ( &chunks, dxbc + 28, 4 );

	for ( uint32_t i = 0; i < chunks && 32 + static_cast < int32_t > ( i ) * 4 + 4 <= size; i++ ) {
		uint32_t offset = 0;
		uint32_t bytes = 0;

		base::copy ( &offset, dxbc + 32 + i * 4, 4 );

		if ( static_cast < int32_t > ( offset ) + 8 > size )
			return false;

		base::copy ( &bytes, dxbc + offset + 4, 4 );

		if ( ( dxbc [ offset ] == 'S' && dxbc [ offset + 1 ] == 'H' && ( dxbc [ offset + 2 ] == 'E' || dxbc [ offset + 2 ] == 'D' ) ) && static_cast < int32_t > ( offset + 8 + bytes ) <= size ) {
			tokens = reinterpret_cast < const uint32_t* > ( dxbc + offset + 8 );
			count = static_cast < int32_t > ( bytes / 4 );
		}
	}

	if ( !tokens || count < 2 )
		return false;

	length = base::least ( static_cast < int32_t > ( tokens [ 1 ] ), count );

	return true;
}

bool draw::shader_to_spirv ( const uint8_t* dxbc, int32_t size, base::list < uint8_t >& out ) {
	spirv_builder in;
	const uint32_t* tokens = nullptr;
	int32_t length = 0;

	out.clear ( );

	if ( !shader_program ( dxbc, size, tokens, length ) )
		return false;

	for ( int32_t at = 2; at < length; ) {
		uint32_t op = tokens [ at ] & 0x7FFu;
		int32_t span = static_cast < int32_t > ( tokens [ at ] >> 24 & 0x7Fu );

		if ( op == 53 && at + 1 < length )
			span = static_cast < int32_t > ( tokens [ at + 1 ] );

		if ( span <= 0 )
			return false;

		if ( op == 89 && at + 3 < length )
			in.constant_count = base::most ( tokens [ at + 3 ], 1u );

		if ( op == 104 && at + 1 < length )
			in.temp_count = static_cast < int32_t > ( tokens [ at + 1 ] );

		if ( op == 155 && at + 3 < length ) {
			in.group [ 0 ] = tokens [ at + 1 ];
			in.group [ 1 ] = tokens [ at + 2 ];
			in.group [ 2 ] = tokens [ at + 3 ];
		}

		at += span;
	}

	spirv_types ( in );

	uint32_t constant_pointer = spirv_buffer_type ( in, in.constant_count, true );
	uint32_t storage_pointer = spirv_buffer_type ( in, 0, false );

	in.constants = spirv_binding ( in, constant_pointer, 0 );

	for ( uint32_t i = 0; i < 8; i++ )
		in.reads [ i ] = spirv_binding ( in, storage_pointer, 1 + i );

	in.target = spirv_binding ( in, storage_pointer, 9 );
	in.thread = spirv_id ( in );
	spirv_put ( in.types, 59, 3, in.p_thread, in.thread, 1 );
	spirv_put ( in.notes, 71, 3, in.thread, 11, 28 );
	in.entry = spirv_id ( in );
	spirv_put ( in.body, 54, 4, in.t_void, in.entry, 0, in.t_function );
	spirv_label ( in, spirv_id ( in ) );

	uint32_t cleared = spirv_uint4 ( in, 0, 0, 0, 0 );

	for ( int32_t i = 0; i < in.temp_count; i++ ) {
		uint32_t made = spirv_id ( in );

		spirv_put ( in.body, 59, 4, in.p_temp, made, 7, cleared );
		in.temps.push ( made );
	}

	for ( int32_t at = 2; at < length; ) {
		uint32_t op = tokens [ at ] & 0x7FFu;
		int32_t span = static_cast < int32_t > ( tokens [ at ] >> 24 & 0x7Fu );

		if ( op == 53 && at + 1 < length )
			span = static_cast < int32_t > ( tokens [ at + 1 ] );

		if ( span <= 0 )
			return false;

		if ( op != 53 && !spirv_instruction ( in, tokens, at, span ) )
			return false;

		at += span;
	}

	if ( !in.blocks.empty ( ) )
		return false;

	spirv_put ( in.body, 253, 0 );
	spirv_put ( in.body, 56, 0 );

	base::list < uint32_t > words;
	uint32_t name [ 4 ] = { 0x4c534c47u, 0x6474732eu, 0x3035342eu, 0 };

	words.push ( 0x07230203u );
	words.push ( 0x00010000u );
	words.push ( 0 );
	words.push ( in.next );
	words.push ( 0 );
	spirv_put ( words, 17, 1, 1 );
	spirv_put ( words, 11, 5, in.glsl, name [ 0 ], name [ 1 ], name [ 2 ], name [ 3 ] );
	spirv_put ( words, 14, 2, 0, 1 );
	spirv_put ( words, 15, 5, 5, in.entry, 0x6e69616du, 0, in.thread );
	spirv_put ( words, 16, 5, in.entry, 17, in.group [ 0 ], in.group [ 1 ], in.group [ 2 ] );

	for ( uint32_t each : in.notes )
		words.push ( each );

	for ( uint32_t each : in.types )
		words.push ( each );

	for ( uint32_t each : in.body )
		words.push ( each );

	out.resize ( words.count ( ) * 4 );
	base::copy ( out.data ( ), words.data ( ), static_cast < size_t > ( words.count ( ) ) * 4 );

	return true;
}