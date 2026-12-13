#include "draw/shader_metal/shader_metal.h"
#include "draw/shader_spirv/shader_spirv.h"

void draw::metal_mask ( base::writer& out, uint32_t mask ) {
	const char names [ 4 ] = { 'x', 'y', 'z', 'w' };

	out.letter ( '.' );

	for ( uint32_t i = 0; i < 4; i++ )
		if ( mask >> i & 1u )
			out.letter ( names [ i ] );
}

void draw::metal_swizzle ( base::writer& out, uint32_t x, uint32_t y, uint32_t z, uint32_t w ) {
	const char names [ 4 ] = { 'x', 'y', 'z', 'w' };

	out.letter ( '.' ).letter ( names [ x & 3u ] ).letter ( names [ y & 3u ] ).letter ( names [ z & 3u ] ).letter ( names [ w & 3u ] );
}

bool draw::metal_raw ( metal_builder& in, const uint32_t* tokens, int32_t size, int32_t& at, base::writer& out, int32_t& modifier ) {
	uint32_t token = tokens [ at++ ];
	uint32_t parts = token & 3u;
	uint32_t mode = token >> 2 & 3u;
	uint32_t bits = token >> 4 & 0xFFu;
	uint32_t type = token >> 12 & 0xFFu;
	uint32_t dims = token >> 20 & 3u;
	uint32_t index [ 3 ] = { };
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

		if ( kind != 0 || at >= size )
			return false;

		index [ d ] = tokens [ at++ ];
	}

	if ( type == 4 ) {
		int32_t count = parts == 1 ? 1 : 4;

		out.add ( "uint4(" );

		for ( int32_t i = 0; i < count; i++ )
			out.add ( i ? ", 0x" : "0x" ).hex ( tokens [ at++ ], 8 ).add ( "u" );

		out.add ( ")" );

		return true;
	}

	if ( type == 0 && static_cast < int32_t > ( index [ 0 ] ) < in.temps )
		out.add ( "r" ).number ( index [ 0 ] );
	else if ( type == 8 )
		out.add ( "cb[" ).number ( index [ 1 ] ).add ( "]" );
	else if ( type == 32 )
		out.add ( "uint4(id.x, id.y, id.z, id.z)" );
	else
		return false;

	if ( parts == 1 )
		metal_swizzle ( out, 0, 0, 0, 0 );
	else if ( mode == 1 )
		metal_swizzle ( out, bits, bits >> 2, bits >> 4, bits >> 6 );
	else if ( mode == 2 )
		metal_swizzle ( out, bits, bits, bits, bits );

	return true;
}

bool draw::metal_read ( metal_builder& in, const uint32_t* tokens, int32_t size, int32_t& at, int32_t mode, base::writer& out ) {
	base::writer raw;
	int32_t modifier = 0;

	if ( !metal_raw ( in, tokens, size, at, raw, modifier ) )
		return false;

	if ( mode == 0 && modifier != 0 )
		mode = 1;

	if ( mode == 0 ) {
		out.add ( raw.get ( ) );

		return true;
	}

	base::writer typed;

	typed.add ( mode == 1 ? "as_type<float4>(" : "as_type<int4>(" ).add ( raw.get ( ) ).add ( ")" );

	if ( mode == 1 && ( modifier == 2 || modifier == 3 ) ) {
		base::writer wrapped;

		wrapped.add ( "abs(" ).add ( typed.get ( ) ).add ( ")" );
		typed.clear ( );
		typed.add ( wrapped.get ( ) );
	}

	if ( modifier == 1 || modifier == 3 )
		out.add ( "(-" ).add ( typed.get ( ) ).add ( ")" );
	else
		out.add ( typed.get ( ) );

	return true;
}

draw::metal_target draw::metal_dest ( metal_builder& in, const uint32_t* tokens, int32_t size, int32_t& at ) {
	metal_target made;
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

	if ( type == 0 && static_cast < int32_t > ( made.index ) < in.temps )
		made.kind = 1;
	else if ( type == 30 )
		made.kind = 2;
	else if ( type != 13 )
		in.failed = true;

	return made;
}

void draw::metal_indent ( metal_builder& in ) {
	for ( int32_t i = 0; i < in.depth; i++ )
		in.text.letter ( '\t' );
}

void draw::metal_write ( metal_builder& in, const metal_target& to, const char* value, int32_t mode, bool saturate ) {
	if ( to.kind != 1 || to.mask == 0 )
		return;

	metal_indent ( in );
	in.text.add ( "{ uint4 v = " );

	if ( mode == 0 )
		in.text.add ( value );
	else if ( mode == 1 && saturate )
		in.text.add ( "as_type<uint4>(saturate(" ).add ( value ).add ( "))" );
	else
		in.text.add ( "as_type<uint4>(" ).add ( value ).add ( ")" );

	in.text.add ( "; r" ).number ( to.index );
	metal_mask ( in.text, to.mask );
	in.text.add ( " = v" );
	metal_mask ( in.text, to.mask );
	in.text.add ( "; }\n" );
}

bool draw::metal_instruction ( metal_builder& in, const uint32_t* tokens, int32_t start, int32_t length ) {
	uint32_t token = tokens [ start ];
	uint32_t op = token & 0x7FFu;
	bool saturate = token & ( 1u << 13 );
	bool nonzero = token & ( 1u << 18 );
	int32_t end = start + length;
	int32_t at = start + 1;
	bool extended = token >> 31;
	base::writer a;
	base::writer b;
	base::writer c;
	base::writer made;

	while ( extended && at < end )
		extended = tokens [ at++ ] >> 31;

	if ( ( op >= 89 && op <= 106 ) || op == 155 || op == 158 || op == 162 || op == 58 )
		return true;

	if ( op == 0 || op == 56 || op == 14 || op == 51 || op == 52 || op == 50 ) {
		metal_target to = metal_dest ( in, tokens, end, at );

		if ( !metal_read ( in, tokens, end, at, 1, a ) || !metal_read ( in, tokens, end, at, 1, b ) )
			return false;

		if ( op == 50 && !metal_read ( in, tokens, end, at, 1, c ) )
			return false;

		if ( op == 51 || op == 52 )
			made.add ( op == 51 ? "fmin(" : "fmax(" ).add ( a.get ( ) ).add ( ", " ).add ( b.get ( ) ).add ( ")" );
		else if ( op == 50 )
			made.add ( "(" ).add ( a.get ( ) ).add ( " * " ).add ( b.get ( ) ).add ( " + " ).add ( c.get ( ) ).add ( ")" );
		else
			made.add ( "(" ).add ( a.get ( ) ).add ( op == 0 ? " + " : op == 56 ? " * " : " / " ).add ( b.get ( ) ).add ( ")" );

		metal_write ( in, to, made.get ( ), 1, saturate );

		return !in.failed;
	}

	if ( op == 54 ) {
		metal_target to = metal_dest ( in, tokens, end, at );
		int32_t peek = at;
		int32_t modifier = 0;

		if ( !metal_raw ( in, tokens, end, peek, a, modifier ) )
			return false;

		if ( modifier != 0 || saturate ) {
			if ( !metal_read ( in, tokens, end, at, 1, b ) )
				return false;

			metal_write ( in, to, b.get ( ), 1, saturate );
		}
		else
			metal_write ( in, to, a.get ( ), 0, false );

		return !in.failed;
	}

	if ( op == 55 ) {
		metal_target to = metal_dest ( in, tokens, end, at );

		if ( !metal_read ( in, tokens, end, at, 0, a ) || !metal_read ( in, tokens, end, at, 0, b ) || !metal_read ( in, tokens, end, at, 0, c ) )
			return false;

		made.add ( "select(" ).add ( c.get ( ) ).add ( ", " ).add ( b.get ( ) ).add ( ", " ).add ( a.get ( ) ).add ( " != uint4(0u))" );
		metal_write ( in, to, made.get ( ), 0, false );

		return !in.failed;
	}

	if ( op == 25 || op == 47 || op == 75 || op == 68 || op == 26 || op == 65 ) {
		metal_target to = metal_dest ( in, tokens, end, at );
		const char* name = op == 25 ? "exp2(" : op == 47 ? "log2(" : op == 75 ? "sqrt(" : op == 68 ? "rsqrt(" : op == 26 ? "fract(" : "floor(";

		if ( !metal_read ( in, tokens, end, at, 1, a ) )
			return false;

		made.add ( name ).add ( a.get ( ) ).add ( ")" );
		metal_write ( in, to, made.get ( ), 1, saturate );

		return !in.failed;
	}

	if ( op == 16 || op == 17 ) {
		metal_target to = metal_dest ( in, tokens, end, at );

		if ( !metal_read ( in, tokens, end, at, 1, a ) || !metal_read ( in, tokens, end, at, 1, b ) )
			return false;

		made.add ( "float4(dot(" ).add ( a.get ( ) ).add ( op == 16 ? ".xyz, " : ", " ).add ( b.get ( ) ).add ( op == 16 ? ".xyz))" : "))" );
		metal_write ( in, to, made.get ( ), 1, saturate );

		return !in.failed;
	}

	if ( op == 49 || op == 29 || op == 34 || op == 33 || op == 80 ) {
		metal_target to = metal_dest ( in, tokens, end, at );
		int32_t mode = op == 49 || op == 29 ? 1 : op == 80 ? 0 : 2;

		if ( !metal_read ( in, tokens, end, at, mode, a ) || !metal_read ( in, tokens, end, at, mode, b ) )
			return false;

		made.add ( "select(uint4(0u), uint4(0xFFFFFFFFu), " ).add ( a.get ( ) ).add ( op == 49 || op == 34 ? " < " : " >= " ).add ( b.get ( ) ).add ( ")" );
		metal_write ( in, to, made.get ( ), 0, false );

		return !in.failed;
	}

	if ( op == 30 || op == 36 || op == 37 || op == 38 || op == 35 ) {
		metal_target high;

		if ( op == 38 )
			high = metal_dest ( in, tokens, end, at );

		metal_target to = metal_dest ( in, tokens, end, at );

		if ( high.kind != 0 || !metal_read ( in, tokens, end, at, 2, a ) || !metal_read ( in, tokens, end, at, 2, b ) )
			return false;

		if ( op == 35 && !metal_read ( in, tokens, end, at, 2, c ) )
			return false;

		if ( op == 30 )
			made.add ( "(" ).add ( a.get ( ) ).add ( " + " ).add ( b.get ( ) ).add ( ")" );
		else if ( op == 36 || op == 37 )
			made.add ( op == 36 ? "max(" : "min(" ).add ( a.get ( ) ).add ( ", " ).add ( b.get ( ) ).add ( ")" );
		else if ( op == 38 )
			made.add ( "(" ).add ( a.get ( ) ).add ( " * " ).add ( b.get ( ) ).add ( ")" );
		else
			made.add ( "(" ).add ( a.get ( ) ).add ( " * " ).add ( b.get ( ) ).add ( " + " ).add ( c.get ( ) ).add ( ")" );

		metal_write ( in, to, made.get ( ), 2, false );

		return !in.failed;
	}

	if ( op == 1 || op == 87 || op == 85 ) {
		metal_target to = metal_dest ( in, tokens, end, at );

		if ( !metal_read ( in, tokens, end, at, 0, a ) || !metal_read ( in, tokens, end, at, 0, b ) )
			return false;

		if ( op == 85 )
			made.add ( "(" ).add ( a.get ( ) ).add ( " >> (" ).add ( b.get ( ) ).add ( " & uint4(31u)))" );
		else
			made.add ( "(" ).add ( a.get ( ) ).add ( op == 1 ? " & " : " ^ " ).add ( b.get ( ) ).add ( ")" );

		metal_write ( in, to, made.get ( ), 0, false );

		return !in.failed;
	}

	if ( op == 78 ) {
		metal_target quotient = metal_dest ( in, tokens, end, at );
		metal_target rest = metal_dest ( in, tokens, end, at );

		if ( !metal_read ( in, tokens, end, at, 0, a ) || !metal_read ( in, tokens, end, at, 0, b ) )
			return false;

		made.add ( "(" ).add ( a.get ( ) ).add ( " / " ).add ( b.get ( ) ).add ( ")" );
		metal_write ( in, quotient, made.get ( ), 0, false );
		made.clear ( );
		made.add ( "(" ).add ( a.get ( ) ).add ( " % " ).add ( b.get ( ) ).add ( ")" );
		metal_write ( in, rest, made.get ( ), 0, false );

		return !in.failed;
	}

	if ( op == 27 || op == 28 || op == 86 ) {
		metal_target to = metal_dest ( in, tokens, end, at );

		if ( !metal_read ( in, tokens, end, at, op == 86 ? 0 : 1, a ) )
			return false;

		if ( op == 27 )
			made.add ( "as_type<uint4>(int4(" ).add ( a.get ( ) ).add ( "))" );
		else if ( op == 28 )
			made.add ( "uint4(" ).add ( a.get ( ) ).add ( ")" );
		else
			made.add ( "as_type<uint4>(float4(" ).add ( a.get ( ) ).add ( "))" );

		metal_write ( in, to, made.get ( ), 0, false );

		return !in.failed;
	}

	if ( op == 77 ) {
		metal_target sine = metal_dest ( in, tokens, end, at );
		metal_target cosine = metal_dest ( in, tokens, end, at );

		if ( !metal_read ( in, tokens, end, at, 1, a ) )
			return false;

		made.add ( "sin(" ).add ( a.get ( ) ).add ( ")" );
		metal_write ( in, sine, made.get ( ), 1, saturate );
		made.clear ( );
		made.add ( "cos(" ).add ( a.get ( ) ).add ( ")" );
		metal_write ( in, cosine, made.get ( ), 1, saturate );

		return !in.failed;
	}

	if ( op == 167 || op == 168 ) {
		metal_target to = metal_dest ( in, tokens, end, at );

		if ( !metal_read ( in, tokens, end, at, 0, a ) )
			return false;

		if ( at + 1 >= end || ( tokens [ at ] >> 12 & 0xFFu ) != 4 || tokens [ at + 1 ] != 0 )
			return false;

		at += 2;

		if ( op == 168 ) {
			if ( !metal_read ( in, tokens, end, at, 0, b ) )
				return false;

			metal_indent ( in );

			if ( to.mask == 15 )
				in.text.add ( "u0[" ).add ( a.get ( ) ).add ( ".x] = " ).add ( b.get ( ) ).add ( ";\n" );
			else {
				in.text.add ( "{ uint4 v = " ).add ( b.get ( ) ).add ( "; uint4 o = u0[" ).add ( a.get ( ) ).add ( ".x]; o" );
				metal_mask ( in.text, to.mask );
				in.text.add ( " = v" );
				metal_mask ( in.text, to.mask );
				in.text.add ( "; u0[" ).add ( a.get ( ) ).add ( ".x] = o; }\n" );
			}

			return !in.failed;
		}

		uint32_t resource = tokens [ at++ ];
		uint32_t kind = resource >> 12 & 0xFFu;
		uint32_t slot = tokens [ at++ ];
		uint32_t bits = resource >> 4 & 0xFFu;

		if ( ( kind != 7 && kind != 30 ) || ( kind == 7 && slot >= 8 ) )
			return false;

		if ( kind == 30 )
			made.add ( "u0[" );
		else
			made.add ( "t" ).number ( slot ).add ( "[" );

		made.add ( a.get ( ) ).add ( ".x]" );
		metal_swizzle ( made, bits, bits >> 2, bits >> 4, bits >> 6 );
		metal_write ( in, to, made.get ( ), 0, false );

		return !in.failed;
	}

	if ( op == 31 || op == 3 ) {
		if ( !metal_read ( in, tokens, end, at, 0, a ) )
			return false;

		metal_indent ( in );
		in.text.add ( "if (" ).add ( a.get ( ) ).add ( nonzero ? ".x != 0u)" : ".x == 0u)" );
		in.text.add ( op == 3 ? " break;\n" : " {\n" );

		if ( op == 31 )
			in.depth++;

		return true;
	}

	if ( op == 18 ) {
		in.depth--;
		metal_indent ( in );
		in.text.add ( "} else {\n" );
		in.depth++;

		return in.depth > 1;
	}

	if ( op == 21 || op == 22 ) {
		in.depth--;
		metal_indent ( in );
		in.text.add ( "}\n" );

		return in.depth >= 1;
	}

	if ( op == 48 ) {
		metal_indent ( in );
		in.text.add ( "while (true) {\n" );
		in.depth++;

		return true;
	}

	if ( op == 2 || op == 62 ) {
		metal_indent ( in );
		in.text.add ( op == 2 ? "break;\n" : "return;\n" );

		return true;
	}

	return false;
}

bool draw::shader_to_metal ( const uint8_t* dxbc, int32_t size, base::writer& out, uint32_t& group ) {
	metal_builder in;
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

		if ( op == 104 && at + 1 < length )
			in.temps = static_cast < int32_t > ( tokens [ at + 1 ] );

		if ( op == 155 && at + 3 < length )
			in.group [ 0 ] = tokens [ at + 1 ];

		at += span;
	}

	for ( int32_t at = 2; at < length; ) {
		uint32_t op = tokens [ at ] & 0x7FFu;
		int32_t span = static_cast < int32_t > ( tokens [ at ] >> 24 & 0x7Fu );

		if ( op == 53 && at + 1 < length )
			span = static_cast < int32_t > ( tokens [ at + 1 ] );

		if ( span <= 0 || ( op != 53 && !metal_instruction ( in, tokens, at, span ) ) || in.failed )
			return false;

		at += span;
	}

	if ( in.depth != 1 )
		return false;

	out.add ( "#include <metal_stdlib>\nusing namespace metal;\n\nkernel void slate_main ( constant uint4* cb [[buffer(0)]]" );

	for ( int32_t i = 0; i < 8; i++ )
		out.add ( ", device const uint4* t" ).number ( i ).add ( " [[buffer(" ).number ( i + 1 ).add ( ")]]" );

	out.add ( ", device uint4* u0 [[buffer(9)]], uint3 id [[thread_position_in_grid]] ) {\n" );

	for ( int32_t i = 0; i < in.temps; i++ )
		out.add ( "\tuint4 r" ).number ( i ).add ( " = uint4(0u);\n" );

	out.add ( in.text.get ( ) ).add ( "}\n" );
	group = in.group [ 0 ];

	return true;
}