#include "draw/shader_tree/shader_tree.h"
#include "draw/gpu_kernels/gpu_kernels.h"
#include "base/strings/strings.h"
#include "base/memory/memory.h"

const draw::shader_function draw::shader_functions [ 12 ] = {
	{ "min", op_min, 2, 0 }, { "max", op_max, 2, 0 }, { "dot", op_dp4, 2, 0 }, { "dot3", op_dp3, 2, 0 },
	{ "sqrt", op_sqrt, 1, 0 }, { "rsqrt", op_rsq, 1, 0 }, { "floor", op_round_ni, 1, 0 }, { "fract", op_frc, 1, 0 },
	{ "exp2", op_exp, 1, 0 }, { "log2", op_log, 1, 0 }, { "saturate", op_mov, 1, saturate_result }, { "copy", op_mov, 1, 0 }
};

void draw::shader_fail ( shader_parser& in, const char* message ) {
	if ( in.failed )
		return;

	in.failed = true;

	if ( in.error )
		in.error->add ( message );
}

void draw::shader_blank ( shader_parser& in ) {
	for ( ; ; ) {
		while ( *in.at == ' ' || *in.at == '\t' || *in.at == '\n' || *in.at == '\r' )
			in.at++;

		if ( in.at [ 0 ] != '/' || in.at [ 1 ] != '/' )
			return;

		while ( *in.at && *in.at != '\n' )
			in.at++;
	}
}

bool draw::shader_take ( shader_parser& in, char letter ) {
	shader_blank ( in );

	if ( *in.at != letter )
		return false;

	in.at++;

	return true;
}

int32_t draw::shader_name ( shader_parser& in, char* out, int32_t room ) {
	int32_t used = 0;

	shader_blank ( in );

	while ( ( *in.at >= 'a' && *in.at <= 'z' ) || ( *in.at >= 'A' && *in.at <= 'Z' ) || *in.at == '_' || ( used > 0 && *in.at >= '0' && *in.at <= '9' ) ) {
		if ( used + 1 < room )
			out [ used++ ] = *in.at;

		in.at++;
	}

	out [ used ] = 0;

	return used;
}

int32_t draw::shader_temp ( shader_parser& in ) {
	if ( in.temps >= 4000 )
		shader_fail ( in, "the program is too long" );

	return in.temps++;
}

void draw::shader_operand ( shader_parser& in, const shader_value& value ) {
	uint32_t parts = 2u | 1u << 2 | ( value.swizzle & 0xFFu ) << 4;
	uint32_t extended = value.modifier ? 1u << 31 : 0u;

	if ( value.source == shader_source::NUMBER ) {
		words_add ( in.body, words_operand ( 2, place_immediate, 0 ) );

		for ( int32_t i = 0; i < 4; i++ ) {
			uint32_t bits = 0;

			base::copy ( &bits, &value.number [ ( value.swizzle >> ( i * 2 ) ) & 3u ], 4 );
			words_add ( in.body, bits );
		}

		return;
	}

	words_add ( in.body, words_operand ( parts, value.source == shader_source::TEMP ? place_temp : place_constants, value.source == shader_source::TEMP ? 1 : 2 ) | extended );

	if ( value.modifier )
		words_add ( in.body, 1u | value.modifier << 6 );

	if ( value.source == shader_source::PARAM )
		words_add ( in.body, 0 );

	words_add ( in.body, static_cast < uint32_t > ( value.source == shader_source::PARAM ? value.index + 1 : value.index ) );
}

draw::shader_value draw::shader_emit ( shader_parser& in, uint32_t opcode, const shader_value* sources, int32_t count, uint32_t extra ) {
	shader_value made;

	made.source = shader_source::TEMP;
	made.index = shader_temp ( in );
	words_op ( in.body, opcode | extra );
	words_add ( in.body, words_operand ( words_mask ( 15 ), place_temp, 1 ) );
	words_add ( in.body, static_cast < uint32_t > ( made.index ) );

	for ( int32_t i = 0; i < count; i++ )
		shader_operand ( in, sources [ i ] );

	words_done ( in.body );

	return made;
}

draw::shader_value draw::shader_number ( float value ) {
	shader_value made;

	for ( int32_t i = 0; i < 4; i++ )
		made.number [ i ] = value;

	return made;
}

draw::shader_value draw::shader_load ( shader_parser& in, int32_t which, bool under ) {
	shader_value made;
	int32_t& known = under ? in.under_temp : in.input_temps [ which ];

	made.source = shader_source::TEMP;

	if ( known < 0 ) {
		known = shader_temp ( in );
		words_done ( in.body );
		kernel_load ( in.body, known, under ? place_access : place_resource, under ? 0 : which );

		if ( !under )
			in.inputs = in.inputs > which + 1 ? in.inputs : which + 1;
	}

	made.index = known;

	return made;
}

draw::shader_value draw::shader_flip ( shader_value value ) {
	if ( value.source == shader_source::NUMBER ) {
		for ( float& each : value.number )
			each = -each;
	} else {
		value.modifier ^= 1;
	}

	return value;
}

draw::shader_value draw::shader_two ( shader_parser& in, uint32_t opcode, const shader_value& a, const shader_value& b ) {
	shader_value pair [ 2 ] = { a, b };

	return shader_emit ( in, opcode, pair, 2 );
}

draw::shader_value draw::shader_step ( shader_parser& in, const shader_value& edge, const shader_value& x ) {
	return shader_two ( in, 1, shader_two ( in, op_ge, x, edge ), shader_number ( 1.0f ) );
}

draw::shader_value draw::shader_mix ( shader_parser& in, const shader_value& a, const shader_value& b, const shader_value& t ) {
	shader_value three [ 3 ] = { shader_two ( in, op_add, b, shader_flip ( a ) ), t, a };

	return shader_emit ( in, op_mad, three, 3 );
}

draw::shader_value draw::shader_pow ( shader_parser& in, const shader_value& a, const shader_value& b ) {
	shader_value scaled = shader_two ( in, op_mul, shader_emit ( in, op_log, &a, 1 ), b );

	return shader_emit ( in, op_exp, &scaled, 1 );
}

draw::shader_value draw::shader_curve ( shader_parser& in, const shader_value& value, bool encode ) {
	shader_value kept = shader_two ( in, op_min, shader_two ( in, op_max, value, shader_number ( 0.0f ) ), shader_number ( 1.0f ) );

	if ( encode ) {
		shader_value low = shader_two ( in, op_mul, kept, shader_number ( 12.92f ) );
		shader_value raised = shader_pow ( in, kept, shader_number ( 1.0f / 2.4f ) );
		shader_value three [ 3 ] = { raised, shader_number ( 1.055f ), shader_number ( -0.055f ) };
		shader_value high = shader_emit ( in, op_mad, three, 3 );

		return shader_mix ( in, low, high, shader_step ( in, shader_number ( 0.0031308f ), kept ) );
	}

	shader_value low = shader_two ( in, op_div, kept, shader_number ( 12.92f ) );
	shader_value three [ 3 ] = { kept, shader_number ( 1.0f / 1.055f ), shader_number ( 0.055f / 1.055f ) };
	shader_value high = shader_pow ( in, shader_emit ( in, op_mad, three, 3 ), shader_number ( 2.4f ) );

	return shader_mix ( in, low, high, shader_step ( in, shader_number ( 0.04045f ), kept ) );
}

draw::shader_value draw::shader_call ( shader_parser& in, const char* name ) {
	shader_value args [ 4 ];
	int32_t count = 0;

	if ( !shader_take ( in, ')' ) ) {
		do {
			if ( count >= 4 ) {
				shader_fail ( in, "too many values in a call" );

				return shader_number ( 0.0f );
			}

			args [ count++ ] = shader_expr ( in );
		} while ( !in.failed && shader_take ( in, ',' ) );

		if ( !shader_take ( in, ')' ) )
			shader_fail ( in, "expected ) after the call" );
	}

	if ( in.failed )
		return shader_number ( 0.0f );

	for ( const shader_function& each : shader_functions ) {
		if ( !base::equal ( name, each.name ) )
			continue;

		if ( count != each.count ) {
			shader_fail ( in, "wrong number of values in a call" );

			return shader_number ( 0.0f );
		}

		return shader_emit ( in, each.opcode, args, count, each.extra );
	}

	if ( base::equal ( name, "abs" ) && count == 1 ) {
		if ( args [ 0 ].source == shader_source::NUMBER ) {
			for ( float& each : args [ 0 ].number )
				each = each < 0.0f ? -each : each;

			return args [ 0 ];
		}

		args [ 0 ].modifier = 2;

		return shader_emit ( in, op_mov, args, 1 );
	}

	if ( base::equal ( name, "clamp" ) && count == 3 ) {
		shader_value low = shader_emit ( in, op_max, args, 2 );
		shader_value pair [ 2 ] = { low, args [ 2 ] };

		return shader_emit ( in, op_min, pair, 2 );
	}

	if ( base::equal ( name, "mix" ) && count == 3 )
		return shader_mix ( in, args [ 0 ], args [ 1 ], args [ 2 ] );

	if ( base::equal ( name, "step" ) && count == 2 )
		return shader_step ( in, args [ 0 ], args [ 1 ] );

	if ( base::equal ( name, "pow" ) && count == 2 )
		return shader_pow ( in, args [ 0 ], args [ 1 ] );

	if ( ( base::equal ( name, "encode" ) || base::equal ( name, "decode" ) ) && count == 1 )
		return shader_curve ( in, args [ 0 ], base::equal ( name, "encode" ) );

	if ( base::equal ( name, "vec" ) && count == 4 ) {
		shader_value made;

		made.source = shader_source::TEMP;
		made.index = shader_temp ( in );

		for ( int32_t i = 0; i < 4; i++ ) {
			shader_value part = args [ i ];

			part.swizzle = ( part.swizzle & 3u ) * 0x55u;
			words_op ( in.body, op_mov );
			words_add ( in.body, words_operand ( words_mask ( 1u << i ), place_temp, 1 ) );
			words_add ( in.body, static_cast < uint32_t > ( made.index ) );
			shader_operand ( in, part );
			words_done ( in.body );
		}

		return made;
	}

	shader_fail ( in, "unknown function" );

	return shader_number ( 0.0f );
}

draw::shader_value draw::shader_primary ( shader_parser& in ) {
	char name [ 32 ];
	shader_value made;

	shader_blank ( in );

	if ( shader_take ( in, '(' ) ) {
		made = shader_expr ( in );

		if ( !shader_take ( in, ')' ) )
			shader_fail ( in, "expected )" );
	} else if ( ( *in.at >= '0' && *in.at <= '9' ) || *in.at == '.' ) {
		double whole = 0.0;
		double part = 0.1;

		while ( *in.at >= '0' && *in.at <= '9' )
			whole = whole * 10.0 + ( *in.at++ - '0' );

		if ( *in.at == '.' ) {
			in.at++;

			while ( *in.at >= '0' && *in.at <= '9' ) {
				whole += ( *in.at++ - '0' ) * part;
				part *= 0.1;
			}
		}

		made = shader_number ( static_cast < float > ( whole ) );
	} else if ( shader_name ( in, name, 32 ) > 0 ) {
		bool numbered = name [ 1 ] >= '0' && name [ 1 ] <= '9';
		int32_t number = 0;

		for ( int32_t i = 1; numbered && name [ i ]; i++ )
			number = name [ i ] >= '0' && name [ i ] <= '9' ? number * 10 + ( name [ i ] - '0' ) : 1000;

		if ( shader_take ( in, '(' ) ) {
			made = shader_call ( in, name );
		} else if ( base::equal ( name, "under" ) ) {
			made = shader_load ( in, 0, true );
		} else if ( name [ 0 ] == 'p' && numbered && number < shader_params ) {
			made.source = shader_source::PARAM;
			made.index = number;
		} else if ( base::starts ( name, "in" ) && name [ 2 ] >= '0' && name [ 2 ] <= '9' && !name [ 3 ] && name [ 2 ] - '0' < shader_inputs ) {
			made = shader_load ( in, name [ 2 ] - '0', false );
		} else {
			int32_t found = -1;

			for ( int32_t i = 0; i < in.local_count; i++ )
				if ( base::equal ( in.locals [ i ].name, name ) )
					found = i;

			if ( found < 0 ) {
				shader_fail ( in, "unknown name" );

				return shader_number ( 0.0f );
			}

			made.source = shader_source::TEMP;
			made.index = in.locals [ found ].temp;
		}
	} else {
		shader_fail ( in, "expected a value" );

		return shader_number ( 0.0f );
	}

	while ( !in.failed && shader_take ( in, '.' ) ) {
		char parts [ 8 ];
		int32_t count = shader_name ( in, parts, 8 );
		uint32_t picked = 0;

		if ( count < 1 || count > 4 ) {
			shader_fail ( in, "a swizzle has one to four of x, y, z, w" );

			break;
		}

		for ( int32_t i = 0; i < 4; i++ ) {
			char letter = parts [ i < count ? i : count - 1 ];
			int32_t which = letter == 'x' || letter == 'r' ? 0 : letter == 'y' || letter == 'g' ? 1 : letter == 'z' || letter == 'b' ? 2 : letter == 'w' || letter == 'a' ? 3 : -1;

			if ( which < 0 ) {
				shader_fail ( in, "a swizzle has one to four of x, y, z, w" );

				break;
			}

			picked |= ( ( made.swizzle >> ( which * 2 ) ) & 3u ) << ( i * 2 );
		}

		made.swizzle = picked;
	}

	return made;
}

draw::shader_value draw::shader_unary ( shader_parser& in ) {
	if ( !shader_take ( in, '-' ) )
		return shader_primary ( in );

	shader_value made = shader_unary ( in );

	if ( made.source == shader_source::NUMBER ) {
		for ( float& each : made.number )
			each = -each;
	} else {
		made.modifier ^= 1;
	}

	return made;
}

draw::shader_value draw::shader_term ( shader_parser& in ) {
	shader_value made = shader_unary ( in );

	while ( !in.failed ) {
		bool times = shader_take ( in, '*' );

		if ( !times && !shader_take ( in, '/' ) )
			break;

		shader_value pair [ 2 ] = { made, shader_unary ( in ) };

		made = shader_emit ( in, times ? op_mul : op_div, pair, 2 );
	}

	return made;
}

draw::shader_value draw::shader_expr ( shader_parser& in ) {
	shader_value made = shader_term ( in );

	while ( !in.failed ) {
		bool plus = shader_take ( in, '+' );

		if ( !plus && !shader_take ( in, '-' ) )
			break;

		shader_value other = shader_term ( in );

		if ( !plus ) {
			if ( other.source == shader_source::NUMBER ) {
				for ( float& each : other.number )
					each = -each;
			} else {
				other.modifier ^= 1;
			}
		}

		shader_value pair [ 2 ] = { made, other };

		made = shader_emit ( in, op_add, pair, 2 );
	}

	return made;
}

bool draw::shader_statement ( shader_parser& in ) {
	char name [ 32 ];

	if ( shader_name ( in, name, 32 ) < 1 ) {
		shader_fail ( in, "expected a name to set" );

		return false;
	}

	if ( !shader_take ( in, '=' ) ) {
		shader_fail ( in, "expected =" );

		return false;
	}

	shader_value value = shader_expr ( in );

	if ( !shader_take ( in, ';' ) )
		shader_fail ( in, "expected ; at the end of a line" );

	if ( in.failed )
		return false;

	if ( value.source != shader_source::TEMP || value.swizzle != 0xE4u || value.modifier )
		value = shader_emit ( in, op_mov, &value, 1 );

	if ( base::equal ( name, "out" ) ) {
		in.out_temp = value.index;

		return true;
	}

	if ( base::equal ( name, "under" ) || ( name [ 0 ] == 'p' && name [ 1 ] >= '0' && name [ 1 ] <= '9' ) || ( base::starts ( name, "in" ) && name [ 2 ] >= '0' && name [ 2 ] <= '9' ) ) {
		shader_fail ( in, "that name cannot be set" );

		return false;
	}

	for ( int32_t i = 0; i < in.local_count; i++ ) {
		if ( base::equal ( in.locals [ i ].name, name ) ) {
			in.locals [ i ].temp = value.index;

			return true;
		}
	}

	if ( in.local_count >= shader_locals ) {
		shader_fail ( in, "too many names" );

		return false;
	}

	shader_local& made = in.locals [ in.local_count++ ];

	base::copy ( made.name, name, static_cast < size_t > ( base::length ( name ) + 1 ) );
	made.temp = value.index;

	return true;
}

bool draw::shader_compile ( const char* source, base::list < uint8_t >& out, base::writer& error ) {
	shader_parser in;
	shader_words made;

	in.at = source;
	in.error = &error;
	in.temps = 1;

	for ( int32_t& each : in.input_temps )
		each = -1;

	for ( ; ; ) {
		shader_blank ( in );

		if ( !*in.at || in.failed )
			break;

		shader_statement ( in );
	}

	words_done ( in.body );

	if ( !in.failed && in.out_temp < 0 )
		shader_fail ( in, "the program never sets out" );

	if ( in.failed )
		return false;

	words_start ( made, words_compute );
	kernel_declare ( made, in.inputs, in.temps, 1 + shader_params );
	kernel_guard ( made );

	for ( uint32_t token : in.body.tokens )
		made.tokens.push ( token );

	words_op ( made, op_store_structured );
	words_add ( made, words_operand ( words_mask ( 15 ), place_access, 1 ) );
	words_add ( made, 0 );
	words_add ( made, words_operand ( words_select ( 0 ), place_thread, 0 ) );
	words_add ( made, words_operand ( 1, place_immediate, 0 ) );
	words_add ( made, 0 );
	words_add ( made, words_operand ( words_swizzle ( 0, 1, 2, 3 ), place_temp, 1 ) );
	words_add ( made, static_cast < uint32_t > ( in.out_temp ) );
	words_one ( made, op_ret );
	words_finish ( made );
	words_pack ( made, out );

	return true;
}