#include "script/compiler/compiler.h"
#include "script/ssc_parser/ssc_parser.h"
#include "script/js_bigint/js_bigint.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/bigint/bigint.h"

script::function_state& script::compiler_state ( compiler& c ) {
	return c.states.back ( );
}

script::proto& script::compiler_proto ( compiler& c ) {
	return c.out->protos [ compiler_state ( c ).proto ];
}

const script::node& script::compiler_node ( compiler& c, int32_t at ) {
	return c.source->nodes [ at ];
}

bool script::compiler_fail ( compiler& c, int32_t at, const char* message ) {
	if ( !c.failed ) {
		const node& where = compiler_node ( c, at );

		c.error->add ( c.source->file.get ( ) ).add ( ":" ).number ( where.line ).add ( ":" ).number ( where.column ).add ( ": " ).add ( message );
	}

	c.failed = true;

	return false;
}

int32_t script::compiler_emit ( compiler& c, code_op what, int32_t at ) {
	const node& where = compiler_node ( c, at );

	return code_emit ( compiler_proto ( c ), what, where.line, where.column );
}

int32_t script::compiler_jump ( compiler& c, code_op what, int32_t at ) {
	compiler_emit ( c, what, at );
	code_arg ( compiler_proto ( c ), -1 );

	return compiler_proto ( c ).code.count ( ) - 1;
}

void script::compiler_patch ( compiler& c, int32_t operand ) {
	compiler_proto ( c ).code [ operand ] = compiler_proto ( c ).code.count ( );
}

void script::compiler_patch_to ( compiler& c, int32_t operand, int32_t target ) {
	compiler_proto ( c ).code [ operand ] = target;
}

int32_t script::compiler_here ( compiler& c ) {
	return compiler_proto ( c ).code.count ( );
}

int32_t script::compiler_text ( compiler& c, const char* text ) {
	return code_constant ( compiler_proto ( c ), make_text ( c.out->constants, text ) );
}

int32_t script::local_declare ( compiler& c, const char* name, int32_t at ) {
	function_state& state = compiler_state ( c );

	if ( state.locals.count ( ) >= local_limit ) {
		compiler_fail ( c, at, "too many local variables in one function" );

		return 0;
	}

	local_slot& made = state.locals.emplace ( );

	made.name = base::text ( name );
	made.depth = state.depth;

	if ( state.locals.count ( ) > compiler_proto ( c ).locals )
		compiler_proto ( c ).locals = state.locals.count ( );

	local_span& span = compiler_proto ( c ).spans.emplace ( );

	span.name = base::text ( name );
	span.slot = state.locals.count ( ) - 1;
	span.from = compiler_proto ( c ).code.count ( );

	proto& owner = compiler_proto ( c );

	while ( owner.local_names.count ( ) < state.locals.count ( ) )
		owner.local_names.push ( base::text ( "" ) );

	owner.local_names [ state.locals.count ( ) - 1 ] = base::text ( state.class_scope ? "" : name );

	return state.locals.count ( ) - 1;
}

void script::local_span_close ( proto& owner, int32_t slot ) {
	for ( int32_t i = owner.spans.count ( ) - 1; i >= 0; i-- ) {
		if ( owner.spans [ i ].slot == slot && owner.spans [ i ].to < 0 ) {
			owner.spans [ i ].to = owner.code.count ( );

			return;
		}
	}
}

int32_t script::local_find ( const function_state& state, const char* name ) {
	for ( int32_t i = state.locals.count ( ) - 1; i >= 0; i-- )
		if ( state.locals [ i ].name.is ( name ) )
			return i;

	return -1;
}

int32_t script::up_find ( compiler& c, int32_t state, const char* name ) {
	function_state& here = c.states [ state ];

	for ( int32_t i = 0; i < here.up_names.count ( ); i++ )
		if ( here.up_names [ i ].is ( name ) )
			return i;

	if ( here.parent < 0 )
		return -1;

	function_state& outer = c.states [ here.parent ];
	int32_t slot = outer.class_scope ? -1 : local_find ( outer, name );
	int32_t from_local = 1;
	int32_t index = slot;

	if ( slot >= 0 && outer.top && outer.locals [ slot ].depth == 0 )
		slot = -1;

	if ( slot >= 0 ) {
		outer.locals [ slot ].captured = true;
		index = slot;
	} else {
		index = up_find ( c, here.parent, name );
		from_local = 0;

		if ( index < 0 )
			return -1;
	}

	proto& owner = c.out->protos [ here.proto ];

	here.up_names.push ( base::text ( name ) );
	owner.up_local.push ( from_local );
	owner.up_index.push ( index );
	owner.up_names.push ( base::text ( name ) );

	return here.up_names.count ( ) - 1;
}

void script::scope_begin ( compiler& c ) {
	compiler_state ( c ).depth++;
}

void script::scope_end ( compiler& c ) {
	function_state& state = compiler_state ( c );
	int32_t lowest = -1;

	while ( !state.locals.empty ( ) && state.locals.back ( ).depth >= state.depth ) {
		if ( state.locals.back ( ).captured )
			lowest = state.locals.count ( ) - 1;

		local_span_close ( compiler_proto ( c ), state.locals.count ( ) - 1 );
		state.locals.pop ( );
	}

	state.depth--;

	if ( lowest >= 0 ) {
		code_emit ( compiler_proto ( c ), code_op::CLOSE, compiler_proto ( c ).lines.empty ( ) ? 0 : compiler_proto ( c ).lines.back ( ), 0 );
		code_arg ( compiler_proto ( c ), lowest );
	}
}

void script::compile_name_get ( compiler& c, int32_t at, const char* name ) {
	function_state& state = compiler_state ( c );
	int32_t slot = local_find ( state, name );

	if ( slot >= 0 && !( state.top && state.locals [ slot ].depth == 0 ) ) {
		compiler_emit ( c, code_op::GET_LOCAL, at );
		code_arg ( compiler_proto ( c ), slot );

		return;
	}

	int32_t up = up_find ( c, c.states.count ( ) - 1, name );

	if ( up >= 0 ) {
		compiler_emit ( c, code_op::GET_UP, at );
		code_arg ( compiler_proto ( c ), up );

		return;
	}

	compiler_emit ( c, code_op::GET_GLOBAL, at );
	code_arg ( compiler_proto ( c ), compiler_text ( c, name ) );
}

bool script::name_fixed ( compiler& c, const char* name ) {
	for ( int32_t i = c.states.count ( ) - 1; i >= 0; i = c.states [ i ].parent ) {
		const function_state& state = c.states [ i ];
		int32_t slot = local_find ( state, name );

		if ( slot >= 0 && !( state.top && state.locals [ slot ].depth == 0 ) )
			return state.locals [ slot ].fixed;
	}

	for ( const base::text& each : c.fixed_globals )
		if ( each.is ( name ) )
			return true;

	return false;
}

void script::compile_name_set ( compiler& c, int32_t at, const char* name ) {
	function_state& state = compiler_state ( c );
	int32_t slot = local_find ( state, name );

	if ( name_fixed ( c, name ) ) {
		compiler_fail ( c, at, "TypeError: Assignment to constant variable." );

		return;
	}

	if ( slot >= 0 && !( state.top && state.locals [ slot ].depth == 0 ) ) {
		compiler_emit ( c, code_op::SET_LOCAL, at );
		code_arg ( compiler_proto ( c ), slot );

		return;
	}

	int32_t up = up_find ( c, c.states.count ( ) - 1, name );

	if ( up >= 0 ) {
		compiler_emit ( c, code_op::SET_UP, at );
		code_arg ( compiler_proto ( c ), up );

		return;
	}

	compiler_emit ( c, code_op::SET_GLOBAL, at );
	code_arg ( compiler_proto ( c ), compiler_text ( c, name ) );
}

void script::compile_args ( compiler& c, int32_t call, int32_t first, int32_t& count, bool& named ) {
	const node& made = compiler_node ( c, call );
	int32_t names = 0;

	count = 0;
	named = false;

	for ( int32_t i = first; i < made.kids.count ( ); i++ ) {
		int32_t kid = made.kids [ i ];

		if ( compiler_node ( c, kid ).kind == node_kind::NAMED ) {
			names++;
			continue;
		}

		if ( names > 0 ) {
			compiler_fail ( c, kid, "positional arguments must come before named ones" );

			return;
		}

		compile_expression ( c, kid );
		count++;
	}

	if ( names == 0 )
		return;

	for ( int32_t i = first; i < made.kids.count ( ); i++ ) {
		int32_t kid = made.kids [ i ];
		const node& one = compiler_node ( c, kid );

		if ( one.kind != node_kind::NAMED )
			continue;

		compiler_emit ( c, code_op::CONSTANT, kid );
		code_arg ( compiler_proto ( c ), compiler_text ( c, one.text.get ( ) ) );
		compile_expression ( c, one.kids [ 0 ] );
	}

	compiler_emit ( c, code_op::MAP, call );
	code_arg ( compiler_proto ( c ), names );
	count++;
	named = true;
}

void script::compile_assign ( compiler& c, int32_t at ) {
	const node& made = compiler_node ( c, at );
	int32_t target = made.kids [ 0 ];
	const node& goal = compiler_node ( c, target );
	op how = made.how;

	if ( goal.kind == node_kind::LIST || goal.kind == node_kind::TUPLE || goal.kind == node_kind::MAP ) {
		compile_expression ( c, made.kids [ 1 ] );
		compiler_emit ( c, code_op::DUP, at );
		code_arg ( compiler_proto ( c ), 1 );
		compile_store ( c, target );

		return;
	}

	if ( goal.kind == node_kind::NAME ) {
		if ( how != op::NONE )
			compile_name_get ( c, target, goal.text.get ( ) );

		compile_expression ( c, made.kids [ 1 ] );

		if ( how != op::NONE ) {
			compiler_emit ( c, code_op::BINARY, at );
			code_arg ( compiler_proto ( c ), static_cast < int32_t > ( how ) | ( c.out->dialect == style::PYTHON ? code_in_place : 0 ) );
		}

		compile_name_set ( c, at, goal.text.get ( ) );

		return;
	}

	if ( goal.kind == node_kind::MEMBER ) {
		compile_expression ( c, goal.kids [ 0 ] );

		if ( how != op::NONE ) {
			compiler_emit ( c, code_op::DUP, target );
			code_arg ( compiler_proto ( c ), 1 );
			compiler_emit ( c, code_op::MEMBER, target );
			code_arg ( compiler_proto ( c ), compiler_text ( c, goal.text.get ( ) ) );
		}

		compile_expression ( c, made.kids [ 1 ] );

		if ( how != op::NONE ) {
			compiler_emit ( c, code_op::BINARY, at );
			code_arg ( compiler_proto ( c ), static_cast < int32_t > ( how ) | ( c.out->dialect == style::PYTHON ? code_in_place : 0 ) );
		}

		compiler_emit ( c, code_op::SET_MEMBER, at );
		code_arg ( compiler_proto ( c ), compiler_text ( c, goal.text.get ( ) ) );

		return;
	}

	compile_expression ( c, goal.kids [ 0 ] );
	compile_expression ( c, goal.kids [ 1 ] );

	if ( how != op::NONE ) {
		compiler_emit ( c, code_op::DUP, target );
		code_arg ( compiler_proto ( c ), 2 );
		compiler_emit ( c, code_op::INDEX, target );
	}

	compile_expression ( c, made.kids [ 1 ] );

	if ( how != op::NONE ) {
		compiler_emit ( c, code_op::BINARY, at );
		code_arg ( compiler_proto ( c ), static_cast < int32_t > ( how ) | ( c.out->dialect == style::PYTHON ? code_in_place : 0 ) );
	}

	compiler_emit ( c, code_op::SET_INDEX, at );
}

void script::compile_expression ( compiler& c, int32_t at ) {
	if ( c.failed || at < 0 )
		return;

	const node& made = compiler_node ( c, at );

	switch ( made.kind ) {
		case node_kind::INT: {
			value constant = make_int ( made.whole );

			if ( c.out->dialect == style::JAVASCRIPT && made.text.is ( "\x01inc" ) ) {
				constant.flag = true;
			} else if ( c.out->dialect == style::JAVASCRIPT && !made.text.empty ( ) ) {
				bool negative = false;
				limbs digits;

				base::big_parse ( made.text.get ( ), 10, negative, digits );
				constant = js_big_make ( c.out->constants, negative, digits );
			}

			compiler_emit ( c, code_op::CONSTANT, at );
			code_arg ( compiler_proto ( c ), code_constant ( compiler_proto ( c ), constant ) );
			break;
		}
		case node_kind::REAL:
			compiler_emit ( c, code_op::CONSTANT, at );
			code_arg ( compiler_proto ( c ), code_constant ( compiler_proto ( c ), make_real ( made.real ) ) );
			break;
		case node_kind::TEXT:
			compiler_emit ( c, code_op::CONSTANT, at );

			if ( made.whole == text_bytes_mark )
				code_arg ( compiler_proto ( c ), code_constant ( compiler_proto ( c ), make_bytes ( c.out->constants, made.text.chars, made.text.size, true ) ) );
			else
				code_arg ( compiler_proto ( c ), code_constant ( compiler_proto ( c ), make_text ( c.out->constants, made.text.get ( ) ? made.text.get ( ) : "", made.text.size ) ) );

			break;
		case node_kind::TRUE_VALUE:
			compiler_emit ( c, code_op::TRUE_VALUE, at );
			break;
		case node_kind::FALSE_VALUE:
			compiler_emit ( c, code_op::FALSE_VALUE, at );
			break;
		case node_kind::NONE_VALUE:
			compiler_emit ( c, code_op::NONE_VALUE, at );
			break;
		case node_kind::NAME:
			compile_name_get ( c, at, made.text.get ( ) );
			break;
		case node_kind::LIST:
		case node_kind::TUPLE:
			if ( compile_spreads ( c, at ) ) {
				bool frozen = made.kind == node_kind::TUPLE && c.out->dialect == style::PYTHON;

				if ( frozen )
					compile_name_get ( c, at, "tuple" );

				compile_spread_list ( c, at, 0 );

				if ( frozen ) {
					compiler_emit ( c, code_op::CALL, at );
					code_arg ( compiler_proto ( c ), 1 );
					code_arg ( compiler_proto ( c ), 0 );
				}

				break;
			}

			for ( int32_t kid : made.kids )
				compile_expression ( c, kid );

			compiler_emit ( c, made.kind == node_kind::TUPLE ? code_op::TUPLE : code_op::LIST, at );
			code_arg ( compiler_proto ( c ), made.kids.count ( ) );
			break;
		case node_kind::COMPREHENSION:
			compile_comprehension ( c, at );
			break;
		case node_kind::MAP:
			if ( c.out->dialect == style::JAVASCRIPT ) {
				compile_object ( c, at );
				break;
			}

			if ( compile_spreads ( c, at ) ) {
				compiler_emit ( c, code_op::MAP, at );
				code_arg ( compiler_proto ( c ), 0 );

				for ( int32_t i = 0; i + 1 < made.kids.count ( ); i += 2 ) {
					int32_t key = made.kids [ i ];
					const node& head = compiler_node ( c, key );

					if ( head.kind == node_kind::SPREAD ) {
						compile_expression ( c, head.kids [ 0 ] );
						compiler_emit ( c, code_op::MERGE, key );
						continue;
					}

					compiler_emit ( c, code_op::DUP, key );
					code_arg ( compiler_proto ( c ), 1 );
					compile_expression ( c, key );
					compile_expression ( c, made.kids [ i + 1 ] );
					compiler_emit ( c, code_op::SET_INDEX, key );
					compiler_emit ( c, code_op::POP, key );
				}

				break;
			}

			for ( int32_t kid : made.kids )
				compile_expression ( c, kid );

			compiler_emit ( c, code_op::MAP, at );
			code_arg ( compiler_proto ( c ), made.kids.count ( ) / 2 );
			break;
		case node_kind::YIELD:
			if ( !compiler_proto ( c ).generator ) {
				compiler_fail ( c, at, made.whole == 2 ? "SyntaxError: await is only valid in async functions and the top level bodies of modules" : "SyntaxError: 'yield' outside function" );
				break;
			}

			if ( c.out->dialect == style::JAVASCRIPT && made.whole == 2 && !compiler_proto ( c ).async ) {
				compiler_fail ( c, at, "SyntaxError: await is only valid in async functions and the top level bodies of modules" );
				break;
			}

			if ( c.out->dialect == style::JAVASCRIPT && made.whole != 2 && compiler_proto ( c ).async && !compiler_proto ( c ).async_generator ) {
				compiler_fail ( c, at, "SyntaxError: 'yield' is not allowed in an async function" );
				break;
			}

			if ( compiler_proto ( c ).async_generator && ( made.whole == 1 || made.whole == 2 ) ) {
				compile_name_get ( c, at, made.whole == 1 ? "__delegate_box" : "__await_box" );

				if ( made.kids.empty ( ) )
					compile_nothing ( c, at );
				else
					compile_expression ( c, made.kids [ 0 ] );

				compiler_emit ( c, code_op::CALL, at );
				code_arg ( compiler_proto ( c ), 1 );
				code_arg ( compiler_proto ( c ), 0 );
				compiler_emit ( c, code_op::YIELD, at );
				break;
			}

			if ( made.whole == 1 && !made.kids.empty ( ) ) {
				scope_begin ( c );
				compile_expression ( c, made.kids [ 0 ] );
				compiler_emit ( c, code_op::DELEGATE_START, at );

				int32_t holder = local_declare ( c, "(delegate)", at );

				compiler_emit ( c, code_op::SET_LOCAL, at );
				code_arg ( compiler_proto ( c ), holder );
				compiler_emit ( c, code_op::POP, at );
				compile_nothing ( c, at );

				int32_t sent = local_declare ( c, "(delegate sent)", at );

				compiler_emit ( c, code_op::SET_LOCAL, at );
				code_arg ( compiler_proto ( c ), sent );
				compiler_emit ( c, code_op::POP, at );

				int32_t start = compiler_here ( c );

				compiler_emit ( c, code_op::GET_LOCAL, at );
				code_arg ( compiler_proto ( c ), holder );
				compiler_emit ( c, code_op::GET_LOCAL, at );
				code_arg ( compiler_proto ( c ), sent );
				compiler_emit ( c, code_op::DELEGATE_STEP, at );

				int32_t more = compiler_jump ( c, code_op::JUMP_FALSE, at );
				int32_t finish = compiler_jump ( c, code_op::JUMP, at );

				compiler_patch ( c, more );
				compiler_emit ( c, code_op::YIELD, at );
				compiler_emit ( c, code_op::SET_LOCAL, at );
				code_arg ( compiler_proto ( c ), sent );
				compiler_emit ( c, code_op::POP, at );
				compiler_patch_to ( c, compiler_jump ( c, code_op::JUMP, at ), start );
				compiler_patch ( c, finish );
				scope_end ( c );
				break;
			}

			if ( made.kids.empty ( ) )
				compile_nothing ( c, at );
			else
				compile_expression ( c, made.kids [ 0 ] );

			compiler_emit ( c, code_op::YIELD, at );
			break;
		case node_kind::NEW: {
			compile_expression ( c, made.kids [ 0 ] );

			for ( int32_t i = 1; i < made.kids.count ( ); i++ )
				compile_expression ( c, made.kids [ i ] );

			compiler_emit ( c, code_op::NEW, at );
			code_arg ( compiler_proto ( c ), made.kids.count ( ) - 1 );
			break;
		}
		case node_kind::DELETE: {
			const node& goal = compiler_node ( c, made.kids [ 0 ] );

			if ( goal.kind == node_kind::MEMBER ) {
				compile_expression ( c, goal.kids [ 0 ] );
				compiler_emit ( c, code_op::DELETE_MEMBER, at );
				code_arg ( compiler_proto ( c ), compiler_text ( c, goal.text.get ( ) ) );
			} else if ( goal.kind == node_kind::INDEX ) {
				compile_expression ( c, goal.kids [ 0 ] );
				compile_expression ( c, goal.kids [ 1 ] );
				compiler_emit ( c, code_op::DELETE_INDEX, at );
			} else {
				compiler_emit ( c, code_op::TRUE_VALUE, at );
			}

			break;
		}
		case node_kind::UNARY:
			if ( made.how == op::TYPE_OF && compiler_node ( c, made.kids [ 0 ] ).kind == node_kind::NAME ) {
				const char* name = compiler_node ( c, made.kids [ 0 ] ).text.get ( );
				function_state& state = compiler_state ( c );
				int32_t slot = local_find ( state, name );
				bool local = slot >= 0 && !( state.top && state.locals [ slot ].depth == 0 );

				if ( !local && up_find ( c, c.states.count ( ) - 1, name ) < 0 ) {
					compiler_emit ( c, code_op::GET_GLOBAL_SOFT, at );
					code_arg ( compiler_proto ( c ), compiler_text ( c, name ) );
					compiler_emit ( c, code_op::UNARY, at );
					code_arg ( compiler_proto ( c ), static_cast < int32_t > ( made.how ) );
					break;
				}
			}

			compile_expression ( c, made.kids [ 0 ] );
			compiler_emit ( c, code_op::UNARY, at );
			code_arg ( compiler_proto ( c ), static_cast < int32_t > ( made.how ) );
			break;
		case node_kind::BINARY:
			compile_expression ( c, made.kids [ 0 ] );
			compile_expression ( c, made.kids [ 1 ] );
			compiler_emit ( c, code_op::BINARY, at );
			code_arg ( compiler_proto ( c ), static_cast < int32_t > ( made.how ) );
			break;
		case node_kind::AND:
		case node_kind::OR: {
			compile_expression ( c, made.kids [ 0 ] );

			int32_t skip = compiler_jump ( c, made.whole == 1 ? code_op::JUMP_PRESENT_KEEP : made.kind == node_kind::AND ? code_op::JUMP_FALSE_KEEP : code_op::JUMP_TRUE_KEEP, at );

			compile_expression ( c, made.kids [ 1 ] );
			compiler_patch ( c, skip );
			break;
		}
		case node_kind::PICK: {
			compile_expression ( c, made.kids [ 0 ] );

			int32_t other = compiler_jump ( c, code_op::JUMP_FALSE, at );

			compile_expression ( c, made.kids [ 1 ] );

			int32_t done = compiler_jump ( c, code_op::JUMP, at );

			compiler_patch ( c, other );
			compile_expression ( c, made.kids [ 2 ] );
			compiler_patch ( c, done );
			break;
		}
		case node_kind::ASSIGN:
			compile_assign ( c, at );
			break;
		case node_kind::SEQUENCE:
			for ( int32_t i = 0; i < made.kids.count ( ); i++ ) {
				compile_expression ( c, made.kids [ i ] );

				if ( i + 1 < made.kids.count ( ) )
					compiler_emit ( c, code_op::POP, at );
			}

			break;
		case node_kind::CHAIN: {
			compiler_state ( c ).chains.emplace ( );
			compile_expression ( c, made.kids [ 0 ] );

			base::list < int32_t > jumps = compiler_state ( c ).chains.back ( );

			compiler_state ( c ).chains.pop ( );

			for ( int32_t jump : jumps )
				compiler_patch ( c, jump );

			break;
		}
		case node_kind::INDEX: {
			compile_expression ( c, made.kids [ 0 ] );

			int32_t skip = made.whole == 1 ? compile_chain_skip ( c, at, code_op::JUMP_NULLISH ) : -1;

			compile_expression ( c, made.kids [ 1 ] );
			compiler_emit ( c, code_op::INDEX, at );

			if ( skip >= 0 )
				compiler_patch ( c, skip );

			break;
		}
		case node_kind::MEMBER: {
			compile_expression ( c, made.kids [ 0 ] );

			int32_t skip = made.whole == 1 ? compile_chain_skip ( c, at, code_op::JUMP_NULLISH ) : -1;

			compiler_emit ( c, code_op::MEMBER, at );
			code_arg ( compiler_proto ( c ), compiler_text ( c, made.text.get ( ) ) );

			if ( skip >= 0 )
				compiler_patch ( c, skip );

			break;
		}
		case node_kind::CALL: {
			int32_t callee = made.kids [ 0 ];
			const node& target = compiler_node ( c, callee );
			int32_t count = 0;
			bool named = false;
			bool spread = compile_spreads ( c, at );

			if ( spread && c.out->dialect == style::PYTHON ) {
				compile_expression ( c, callee );
				compile_python_spread_call ( c, at );
				break;
			}

			if ( target.kind == node_kind::MEMBER ) {
				compile_expression ( c, target.kids [ 0 ] );

				int32_t skip = target.whole == 1 ? compile_chain_skip ( c, at, code_op::JUMP_NULLISH ) : -1;

				if ( spread || made.whole == 1 ) {
					int32_t missing = -1;

					compiler_emit ( c, code_op::DUP, at );
					code_arg ( compiler_proto ( c ), 1 );
					compiler_emit ( c, code_op::MEMBER, callee );
					code_arg ( compiler_proto ( c ), compiler_text ( c, target.text.get ( ) ) );

					if ( made.whole == 1 ) {
						int32_t present = compiler_jump ( c, code_op::JUMP_PRESENT_KEEP, at );

						compiler_emit ( c, code_op::POP, at );
						compile_nothing ( c, at );
						missing = compile_chain_skip ( c, at, code_op::JUMP );
						compiler_patch ( c, present );
					}

					compiler_emit ( c, code_op::SWAP, at );
					compile_spread_list ( c, at, 1 );
					compiler_emit ( c, code_op::APPLY, at );
					code_arg ( compiler_proto ( c ), 1 );

					if ( missing >= 0 )
						compiler_patch ( c, missing );
				} else {
					compile_args ( c, at, 1, count, named );
					compiler_emit ( c, code_op::METHOD, at );
					code_arg ( compiler_proto ( c ), compiler_text ( c, target.text.get ( ) ) );
					code_arg ( compiler_proto ( c ), count );
					code_arg ( compiler_proto ( c ), named ? 1 : 0 );
				}

				if ( skip >= 0 )
					compiler_patch ( c, skip );
			} else if ( target.kind == node_kind::INDEX && c.out->dialect == style::JAVASCRIPT ) {
				compile_expression ( c, target.kids [ 0 ] );

				int32_t skip = target.whole == 1 ? compile_chain_skip ( c, at, code_op::JUMP_NULLISH ) : -1;
				int32_t missing = -1;

				compiler_emit ( c, code_op::DUP, at );
				code_arg ( compiler_proto ( c ), 1 );
				compile_expression ( c, target.kids [ 1 ] );
				compiler_emit ( c, code_op::INDEX, callee );

				if ( made.whole == 1 ) {
					int32_t present = compiler_jump ( c, code_op::JUMP_PRESENT_KEEP, at );

					compiler_emit ( c, code_op::POP, at );
					compile_nothing ( c, at );
					missing = compile_chain_skip ( c, at, code_op::JUMP );
					compiler_patch ( c, present );
				}

				compiler_emit ( c, code_op::SWAP, at );
				compile_spread_list ( c, at, 1 );
				compiler_emit ( c, code_op::APPLY, at );
				code_arg ( compiler_proto ( c ), 1 );

				if ( missing >= 0 )
					compiler_patch ( c, missing );

				if ( skip >= 0 )
					compiler_patch ( c, skip );
			} else {
				compile_expression ( c, callee );

				int32_t skip = made.whole == 1 ? compile_chain_skip ( c, at, code_op::JUMP_NULLISH ) : -1;

				if ( spread ) {
					compile_spread_list ( c, at, 1 );
					compiler_emit ( c, code_op::APPLY, at );
					code_arg ( compiler_proto ( c ), 0 );
				} else {
					compile_args ( c, at, 1, count, named );
					compiler_emit ( c, code_op::CALL, at );
					code_arg ( compiler_proto ( c ), count );
					code_arg ( compiler_proto ( c ), named ? 1 : 0 );
				}

				if ( skip >= 0 )
					compiler_patch ( c, skip );
			}

			break;
		}
		case node_kind::FUNCTION:
			compile_function ( c, at );
			break;
		default:
			compiler_fail ( c, at, "this cannot be used as a value" );
			break;
	}
}

bool script::compile_spreads ( compiler& c, int32_t at ) {
	const node& made = compiler_node ( c, at );

	for ( int32_t kid : made.kids )
		if ( kid >= 0 && compiler_node ( c, kid ).kind == node_kind::SPREAD )
			return true;

	return false;
}

void script::compile_spread_list ( compiler& c, int32_t at, int32_t first ) {
	const node& made = compiler_node ( c, at );

	compiler_emit ( c, code_op::LIST, at );
	code_arg ( compiler_proto ( c ), 0 );

	for ( int32_t i = first; i < made.kids.count ( ); i++ ) {
		int32_t kid = made.kids [ i ];
		const node& one = compiler_node ( c, kid );

		if ( one.kind == node_kind::SPREAD && c.out->dialect == style::PYTHON ) {
			compile_name_get ( c, kid, "list" );
			compile_expression ( c, one.kids [ 0 ] );
			compiler_emit ( c, code_op::CALL, kid );
			code_arg ( compiler_proto ( c ), 1 );
			code_arg ( compiler_proto ( c ), 0 );
			compiler_emit ( c, code_op::EXTEND, kid );
		} else if ( one.kind == node_kind::SPREAD ) {
			compile_expression ( c, one.kids [ 0 ] );
			compiler_emit ( c, code_op::EXTEND, kid );
		} else {
			compile_expression ( c, kid );
			compiler_emit ( c, code_op::PUSH_INTO, kid );
		}
	}
}

void script::compile_python_spread_call ( compiler& c, int32_t at ) {
	const node& made = compiler_node ( c, at );
	int32_t names = 0;

	compiler_emit ( c, code_op::LIST, at );
	code_arg ( compiler_proto ( c ), 0 );

	for ( int32_t i = 1; i < made.kids.count ( ); i++ ) {
		int32_t kid = made.kids [ i ];
		const node& one = compiler_node ( c, kid );

		if ( one.kind == node_kind::NAMED || ( one.kind == node_kind::SPREAD && one.whole == 2 ) ) {
			names++;
			continue;
		}

		if ( names > 0 ) {
			compiler_fail ( c, kid, "positional argument follows keyword argument" );

			return;
		}

		if ( one.kind == node_kind::SPREAD ) {
			compile_name_get ( c, kid, "list" );
			compile_expression ( c, one.kids [ 0 ] );
			compiler_emit ( c, code_op::CALL, kid );
			code_arg ( compiler_proto ( c ), 1 );
			code_arg ( compiler_proto ( c ), 0 );
			compiler_emit ( c, code_op::EXTEND, kid );
		} else {
			compile_expression ( c, kid );
			compiler_emit ( c, code_op::PUSH_INTO, kid );
		}
	}

	compiler_emit ( c, code_op::MAP, at );
	code_arg ( compiler_proto ( c ), 0 );

	for ( int32_t i = 1; i < made.kids.count ( ); i++ ) {
		int32_t kid = made.kids [ i ];
		const node& one = compiler_node ( c, kid );

		if ( one.kind == node_kind::SPREAD && one.whole == 2 ) {
			compile_expression ( c, one.kids [ 0 ] );
			compiler_emit ( c, code_op::MERGE, kid );
		} else if ( one.kind == node_kind::NAMED ) {
			compiler_emit ( c, code_op::DUP, kid );
			code_arg ( compiler_proto ( c ), 1 );
			compiler_emit ( c, code_op::CONSTANT, kid );
			code_arg ( compiler_proto ( c ), compiler_text ( c, one.text.get ( ) ) );
			compile_expression ( c, one.kids [ 0 ] );
			compiler_emit ( c, code_op::SET_INDEX, kid );
			compiler_emit ( c, code_op::POP, kid );
		}
	}

	compiler_emit ( c, code_op::APPLY, at );
	code_arg ( compiler_proto ( c ), 2 );
}

void script::compile_object ( compiler& c, int32_t at ) {
	const node& made = compiler_node ( c, at );

	compiler_emit ( c, code_op::MAP, at );
	code_arg ( compiler_proto ( c ), 0 );

	for ( int32_t i = 0; i + 1 < made.kids.count ( ); i += 2 ) {
		int32_t key = made.kids [ i ];
		int32_t item = made.kids [ i + 1 ];
		const node& head = compiler_node ( c, key );

		if ( head.kind == node_kind::SPREAD ) {
			compile_expression ( c, head.kids [ 0 ] );
			compiler_emit ( c, code_op::MERGE, key );
			continue;
		}

		if ( head.kind == node_kind::TEXT && ( head.whole == 1 || head.whole == 2 ) ) {
			compile_expression ( c, key );
			compile_expression ( c, item );
			compiler_emit ( c, code_op::DEFINE, key );
			code_arg ( compiler_proto ( c ), head.whole == 2 ? 1 : 0 );
			continue;
		}

		compiler_emit ( c, code_op::DUP, key );
		code_arg ( compiler_proto ( c ), 1 );
		compile_expression ( c, key );
		compile_expression ( c, item );
		compiler_emit ( c, code_op::SET_INDEX, key );
		compiler_emit ( c, code_op::POP, key );
	}
}

void script::compile_function ( compiler& c, int32_t at ) {
	const node& made = compiler_node ( c, at );
	int32_t index = c.out->protos.count ( );
	int32_t file = compiler_proto ( c ).file;
	proto& child = c.out->protos.emplace ( );

	child.name = made.text.empty ( ) ? base::text ( "function" ) : made.text;
	child.params = made.kids.count ( ) - 1;
	child.file = file;

	function_state& state = c.states.emplace ( );
	bool takes_this = ( made.whole & 1 ) != 0;
	int32_t shift = takes_this ? 1 : 0;

	state.proto = index;
	state.parent = c.states.count ( ) - 2;
	state.depth = 1;
	state.class_scope = ( made.whole & 32 ) != 0 && c.out->dialect == style::PYTHON;

	if ( takes_this ) {
		c.out->protos [ index ].param_names.push ( base::text ( "this" ) );
		c.out->protos [ index ].params++;
		c.out->protos [ index ].takes_this = true;
		local_declare ( c, "this", at );
	}

	c.out->protos [ index ].rest = ( made.whole & 2 ) != 0;
	c.out->protos [ index ].generator = ( made.whole & 4 ) != 0 && c.out->dialect != style::SSC;
	c.out->protos [ index ].async = ( made.whole & 8 ) != 0 && c.out->dialect == style::JAVASCRIPT;
	c.out->protos [ index ].async_generator = ( made.whole & 16 ) != 0 && c.out->dialect == style::JAVASCRIPT;

	for ( int32_t i = 0; i + 1 < made.kids.count ( ); i++ ) {
		const char* name = compiler_node ( c, made.kids [ i ] ).text.get ( );

		c.out->protos [ index ].param_names.push ( base::text ( name ) );
		local_declare ( c, name, made.kids [ i ] );
	}

	int32_t required = 0;

	while ( required + 1 < made.kids.count ( ) && compiler_node ( c, made.kids [ required ] ).kids.empty ( ) && compiler_node ( c, made.kids [ required ] ).whole == 0 )
		required++;

	if ( c.out->dialect == style::PYTHON ) {
		for ( int32_t i = 0; i + 1 < made.kids.count ( ); i++ ) {
			int64_t mark = compiler_node ( c, made.kids [ i ] ).whole;

			if ( mark == 1 )
				c.out->protos [ index ].star_at = i + shift;

			if ( mark == 2 )
				c.out->protos [ index ].keywords_at = i + shift;

			if ( mark != 0 && c.out->protos [ index ].keyword_from < 0 )
				c.out->protos [ index ].keyword_from = i + shift;
		}
	}

	c.out->protos [ index ].required = c.out->dialect == style::PYTHON ? required : 0;

	int32_t kept = 0;

	for ( int32_t i = 0; i + 1 < made.kids.count ( ); i++ ) {
		const node& param = compiler_node ( c, made.kids [ i ] );

		if ( param.kids.empty ( ) )
			continue;

		if ( c.out->dialect == style::PYTHON ) {
			compiler_emit ( c, code_op::DEFAULT_KEPT, made.kids [ i ] );
			code_arg ( compiler_proto ( c ), i + shift );
			code_arg ( compiler_proto ( c ), kept++ );
			continue;
		}

		compiler_emit ( c, code_op::DEFAULT, made.kids [ i ] );
		code_arg ( compiler_proto ( c ), i + shift );
		code_arg ( compiler_proto ( c ), -1 );

		int32_t skip = compiler_here ( c ) - 1;

		compile_expression ( c, param.kids [ 0 ] );
		compiler_emit ( c, code_op::SET_LOCAL, made.kids [ i ] );
		code_arg ( compiler_proto ( c ), i + shift );
		compiler_emit ( c, code_op::POP, made.kids [ i ] );
		compiler_patch ( c, skip );
	}

	if ( c.out->dialect == style::JAVASCRIPT ) {
		base::list < base::text > hoisted;

		if ( takes_this && local_find ( compiler_state ( c ), "arguments" ) < 0 && compile_mentions ( c, made.kids.back ( ), "arguments" ) )
			c.out->protos [ index ].arguments_slot = local_declare ( c, "arguments", at );

		compile_hoist ( c, made.kids.back ( ), hoisted );

		for ( const base::text& one : hoisted ) {
			if ( local_find ( compiler_state ( c ), one.get ( ) ) >= 0 )
				continue;

			int32_t slot = local_declare ( c, one.get ( ), at );

			compile_nothing ( c, at );
			compiler_emit ( c, code_op::SET_LOCAL, at );
			code_arg ( compiler_proto ( c ), slot );
			compiler_emit ( c, code_op::POP, at );
		}
	}

	compile_block ( c, made.kids.back ( ) );
	compile_nothing ( c, at );
	compiler_emit ( c, code_op::RETURN, at );
	c.states.pop ( );
	compiler_emit ( c, code_op::CLOSURE, at );
	code_arg ( compiler_proto ( c ), index );

	if ( kept == 0 )
		return;

	for ( int32_t i = 0; i + 1 < made.kids.count ( ); i++ ) {
		const node& param = compiler_node ( c, made.kids [ i ] );

		if ( !param.kids.empty ( ) )
			compile_expression ( c, param.kids [ 0 ] );
	}

	compiler_emit ( c, code_op::LIST, at );
	code_arg ( compiler_proto ( c ), kept );
	compiler_emit ( c, code_op::KEEP_DEFAULTS, at );
}

void script::compile_block ( compiler& c, int32_t at ) {
	const node& made = compiler_node ( c, at );

	if ( made.kind != node_kind::BLOCK ) {
		scope_begin ( c );
		compile_statement ( c, at );
		scope_end ( c );

		return;
	}

	scope_begin ( c );

	if ( c.out->dialect == style::JAVASCRIPT && !( compiler_state ( c ).top && compiler_state ( c ).depth == 0 ) ) {
		for ( int32_t kid : made.kids ) {
			const node& one = compiler_node ( c, kid );

			if ( one.kind != node_kind::LET || one.whole == 2 || one.text.empty ( ) )
				continue;

			int32_t slot = local_declare ( c, one.text.get ( ), kid );

			compiler_state ( c ).locals [ slot ].early = true;
			compile_nothing ( c, kid );
			compiler_emit ( c, code_op::SET_LOCAL, kid );
			code_arg ( compiler_proto ( c ), slot );
			compiler_emit ( c, code_op::POP, kid );
		}
	}

	for ( int32_t kid : made.kids )
		compile_statement ( c, kid );

	scope_end ( c );
}

int32_t script::compile_finals ( compiler& c, int32_t at, int32_t floor ) {
	int32_t kept_tries = compiler_state ( c ).tries;
	base::list < final_mark > kept = compiler_state ( c ).finals;

	while ( !compiler_state ( c ).finals.empty ( ) && compiler_state ( c ).finals.back ( ).tries >= floor ) {
		final_mark mark = compiler_state ( c ).finals.back ( );

		compiler_state ( c ).finals.pop ( );

		for ( int32_t i = mark.tries; i < compiler_state ( c ).tries; i++ )
			compiler_emit ( c, code_op::UNTRY, at );

		compiler_state ( c ).tries = mark.tries;
		compile_block ( c, mark.block );
	}

	int32_t level = compiler_state ( c ).tries;

	compiler_state ( c ).tries = kept_tries;
	compiler_state ( c ).finals = kept;

	return level;
}

int32_t script::compile_chain_skip ( compiler& c, int32_t at, code_op what ) {
	int32_t jump = compiler_jump ( c, what, at );
	function_state& state = compiler_state ( c );

	if ( state.chains.empty ( ) )
		return jump;

	state.chains.back ( ).push ( jump );

	return -1;
}

void script::compile_hoist ( compiler& c, int32_t at, base::list < base::text >& names ) {
	if ( at < 0 )
		return;

	const node& made = compiler_node ( c, at );

	if ( made.kind == node_kind::FUNCTION )
		return;

	if ( made.kind == node_kind::LET && made.whole == 2 ) {
		bool known = false;

		for ( const base::text& one : names )
			known = known || one.is ( made.text.get ( ) );

		if ( !known )
			names.push ( made.text );
	}

	for ( int32_t kid : made.kids )
		compile_hoist ( c, kid, names );
}

bool script::compile_mentions ( compiler& c, int32_t at, const char* name ) {
	if ( at < 0 )
		return false;

	const node& made = compiler_node ( c, at );

	if ( made.kind == node_kind::NAME && made.text.is ( name ) )
		return true;

	if ( made.kind == node_kind::FUNCTION && ( made.whole & 1 ) != 0 )
		return false;

	for ( int32_t kid : made.kids )
		if ( compile_mentions ( c, kid, name ) )
			return true;

	return false;
}

void script::compile_close_loops ( compiler& c, int32_t at, int32_t down_to, bool including ) {
	if ( c.out->dialect != style::JAVASCRIPT )
		return;

	for ( int32_t i = compiler_state ( c ).loops.count ( ) - 1; i >= down_to; i-- ) {
		int32_t slot = compiler_state ( c ).loops [ i ].closer;

		if ( ( i == down_to && !including ) || slot < 0 )
			continue;

		compile_name_get ( c, at, "__close_iterator__" );
		compiler_emit ( c, code_op::GET_LOCAL, at );
		code_arg ( compiler_proto ( c ), slot );
		compiler_emit ( c, code_op::CALL, at );
		code_arg ( compiler_proto ( c ), 1 );
		code_arg ( compiler_proto ( c ), 0 );
		compiler_emit ( c, code_op::POP, at );
	}
}

void script::compiler_loop_open ( compiler& c, bool choice ) {
	function_state& state = compiler_state ( c );
	loop_mark& mark = state.loops.emplace ( );

	mark.choice = choice;
	mark.slot_base = state.locals.count ( );
	mark.tries = state.tries;
	mark.label = state.pending_label;
	state.pending_label = base::text ( );
}

void script::compile_label ( compiler& c, int32_t at ) {
	const node& made = compiler_node ( c, at );
	const node& inner = compiler_node ( c, made.kids [ 0 ] );
	node_kind last = inner.kids.empty ( ) ? node_kind::BLOCK : compiler_node ( c, inner.kids.back ( ) ).kind;

	if ( last == node_kind::FOR || last == node_kind::WHILE || last == node_kind::FOR_IN ) {
		compiler_state ( c ).pending_label = made.text;
		compile_block ( c, made.kids [ 0 ] );
		compiler_state ( c ).pending_label = base::text ( );

		return;
	}

	compiler_state ( c ).pending_label = made.text;
	compiler_loop_open ( c, true );
	compiler_state ( c ).loops.back ( ).labeled_block = true;
	compile_block ( c, made.kids [ 0 ] );

	loop_mark done = compiler_state ( c ).loops.back ( );

	compiler_state ( c ).loops.pop ( );

	for ( int32_t jump : done.breaks )
		compiler_patch ( c, jump );
}

void script::compile_loop_exit ( compiler& c, int32_t at, bool leave ) {
	const char* label = compiler_node ( c, at ).text.get ( );
	bool named = label && label [ 0 ];
	int32_t found = -1;

	for ( int32_t i = compiler_state ( c ).loops.count ( ) - 1; i >= 0 && found < 0; i-- ) {
		const loop_mark& one = compiler_state ( c ).loops [ i ];

		if ( named && one.label.is ( label ) && ( leave || !one.choice ) )
			found = i;
		else if ( !named && !one.labeled_block && ( leave || !one.choice ) )
			found = i;
	}

	if ( found < 0 && named ) {
		base::writer text;

		text.add ( "SyntaxError: Undefined label '" ).add ( label ).add ( "'" );
		compiler_fail ( c, at, text.get ( ) );

		return;
	}

	if ( found < 0 ) {
		compiler_fail ( c, at, leave ? "break outside a loop or switch" : "continue outside a loop" );

		return;
	}

	int32_t level = compile_finals ( c, at, compiler_state ( c ).loops [ found ].tries );

	compile_close_loops ( c, at, found, leave );

	function_state& state = compiler_state ( c );

	for ( int32_t i = state.loops [ found ].tries; i < level; i++ )
		compiler_emit ( c, code_op::UNTRY, at );

	compiler_emit ( c, code_op::CLOSE, at );
	code_arg ( compiler_proto ( c ), state.loops [ found ].slot_base );

	int32_t jump = compiler_jump ( c, code_op::JUMP, at );

	if ( leave )
		compiler_state ( c ).loops [ found ].breaks.push ( jump );
	else
		compiler_state ( c ).loops [ found ].continues.push ( jump );
}

void script::compile_for ( compiler& c, int32_t at ) {
	const node& made = compiler_node ( c, at );
	int32_t init = made.kids [ 0 ];
	int32_t test = made.kids [ 1 ];
	int32_t step = made.kids [ 2 ];
	int32_t body = made.kids [ 3 ];
	int32_t fresh = -1;

	scope_begin ( c );

	if ( init >= 0 && c.out->dialect == style::JAVASCRIPT && compiler_node ( c, init ).kind == node_kind::BLOCK )
		fresh = compiler_state ( c ).locals.count ( );

	if ( init >= 0 ) {
		if ( compiler_node ( c, init ).kind == node_kind::BLOCK ) {
			base::list < int32_t > parts = compiler_node ( c, init ).kids;

			for ( int32_t part : parts )
				compile_statement ( c, part );
		} else if ( compiler_node ( c, init ).kind == node_kind::LET ) {
			compile_statement ( c, init );
		} else {
			compile_expression ( c, init );
			compiler_emit ( c, code_op::POP, init );
		}
	}

	int32_t start = compiler_here ( c );
	int32_t leave = -1;

	if ( test >= 0 ) {
		compile_expression ( c, test );
		leave = compiler_jump ( c, code_op::JUMP_FALSE, test );
	}

	compiler_loop_open ( c, false );
	compile_block ( c, body );

	int32_t next = compiler_here ( c );

	if ( fresh >= 0 ) {
		compiler_emit ( c, code_op::CLOSE, at );
		code_arg ( compiler_proto ( c ), fresh );
	}

	if ( step >= 0 ) {
		compile_expression ( c, step );
		compiler_emit ( c, code_op::POP, step );
	}

	compiler_patch_to ( c, compiler_jump ( c, code_op::JUMP, at ), start );

	if ( leave >= 0 )
		compiler_patch ( c, leave );

	loop_mark done = compiler_state ( c ).loops.back ( );

	compiler_state ( c ).loops.pop ( );

	for ( int32_t jump : done.breaks )
		compiler_patch ( c, jump );

	for ( int32_t jump : done.continues )
		compiler_patch_to ( c, jump, next );

	scope_end ( c );
}

void script::compile_for_await ( compiler& c, int32_t at ) {
	const node& made = compiler_node ( c, at );
	bool boxed = compiler_proto ( c ).async_generator;

	if ( !compiler_proto ( c ).async ) {
		compiler_fail ( c, at, "SyntaxError: for await is only valid in async functions and the top level bodies of modules" );

		return;
	}

	scope_begin ( c );
	compile_name_get ( c, at, "__async_iterator" );
	compile_expression ( c, made.kids [ 0 ] );
	compiler_emit ( c, code_op::CALL, at );
	code_arg ( compiler_proto ( c ), 1 );
	code_arg ( compiler_proto ( c ), 0 );

	int32_t source = local_declare ( c, "(async items)", at );

	compiler_emit ( c, code_op::SET_LOCAL, at );
	code_arg ( compiler_proto ( c ), source );
	compiler_emit ( c, code_op::POP, at );
	compile_nothing ( c, at );

	int32_t step = local_declare ( c, "(async step)", at );

	compiler_emit ( c, code_op::SET_LOCAL, at );
	code_arg ( compiler_proto ( c ), step );
	compiler_emit ( c, code_op::POP, at );

	int32_t start = compiler_here ( c );

	if ( boxed )
		compile_name_get ( c, at, "__await_box" );

	compiler_emit ( c, code_op::GET_LOCAL, at );
	code_arg ( compiler_proto ( c ), source );
	compiler_emit ( c, code_op::METHOD, at );
	code_arg ( compiler_proto ( c ), compiler_text ( c, "next" ) );
	code_arg ( compiler_proto ( c ), 0 );
	code_arg ( compiler_proto ( c ), 0 );

	if ( boxed ) {
		compiler_emit ( c, code_op::CALL, at );
		code_arg ( compiler_proto ( c ), 1 );
		code_arg ( compiler_proto ( c ), 0 );
	}

	compiler_emit ( c, code_op::YIELD, at );
	compiler_emit ( c, code_op::SET_LOCAL, at );
	code_arg ( compiler_proto ( c ), step );
	compiler_emit ( c, code_op::POP, at );
	compiler_emit ( c, code_op::GET_LOCAL, at );
	code_arg ( compiler_proto ( c ), step );
	compiler_emit ( c, code_op::MEMBER, at );
	code_arg ( compiler_proto ( c ), compiler_text ( c, "done" ) );

	int32_t going = compiler_jump ( c, code_op::JUMP_FALSE, at );
	int32_t leave = compiler_jump ( c, code_op::JUMP, at );

	compiler_patch ( c, going );
	compiler_emit ( c, code_op::GET_LOCAL, at );
	code_arg ( compiler_proto ( c ), step );
	compiler_emit ( c, code_op::MEMBER, at );
	code_arg ( compiler_proto ( c ), compiler_text ( c, "value" ) );
	compiler_loop_open ( c, false );
	scope_begin ( c );

	if ( made.kids.count ( ) > 2 ) {
		if ( ( made.whole & 15 ) == 5 )
			compile_declare_targets ( c, made.kids [ 2 ] );

		compile_store ( c, made.kids [ 2 ] );
	} else {
		int32_t name = local_declare ( c, made.text.get ( ), at );

		compiler_emit ( c, code_op::SET_LOCAL, at );
		code_arg ( compiler_proto ( c ), name );
		compiler_emit ( c, code_op::POP, at );
	}

	compile_block ( c, made.kids [ 1 ] );
	scope_end ( c );

	compiler_patch_to ( c, compiler_jump ( c, code_op::JUMP, at ), start );
	compiler_patch ( c, leave );

	loop_mark done = compiler_state ( c ).loops.back ( );

	compiler_state ( c ).loops.pop ( );

	for ( int32_t jump : done.breaks )
		compiler_patch ( c, jump );

	for ( int32_t jump : done.continues )
		compiler_patch_to ( c, jump, start );

	scope_end ( c );
}

void script::compile_for_in ( compiler& c, int32_t at ) {
	const node& made = compiler_node ( c, at );

	if ( c.out->dialect == style::JAVASCRIPT && ( made.whole & 16 ) != 0 ) {
		compile_for_await ( c, at );

		return;
	}

	scope_begin ( c );
	compile_expression ( c, made.kids [ 0 ] );

	int32_t items = local_declare ( c, "(items)", at );

	compiler_emit ( c, code_op::SET_LOCAL, at );
	code_arg ( compiler_proto ( c ), items );
	compiler_emit ( c, code_op::POP, at );
	compiler_emit ( c, code_op::CONSTANT, at );
	code_arg ( compiler_proto ( c ), code_constant ( compiler_proto ( c ), make_int ( 0 ) ) );

	int32_t place = local_declare ( c, "(place)", at );

	compiler_emit ( c, code_op::SET_LOCAL, at );
	code_arg ( compiler_proto ( c ), place );
	compiler_emit ( c, code_op::POP, at );

	int32_t start = compiler_here ( c );

	compiler_emit ( c, code_op::NEXT, at );
	code_arg ( compiler_proto ( c ), items );
	code_arg ( compiler_proto ( c ), place );
	code_arg ( compiler_proto ( c ), -1 );

	int32_t leave = compiler_here ( c ) - 1;

	compiler_loop_open ( c, false );

	if ( c.out->dialect == style::JAVASCRIPT )
		compiler_state ( c ).loops.back ( ).closer = items;

	scope_begin ( c );

	if ( made.kids.count ( ) > 2 ) {
		if ( ( made.whole & 15 ) == 5 )
			compile_declare_targets ( c, made.kids [ 2 ] );

		compile_store ( c, made.kids [ 2 ] );
	} else {
		int32_t name = local_declare ( c, made.text.get ( ), at );

		compiler_emit ( c, code_op::SET_LOCAL, at );
		code_arg ( compiler_proto ( c ), name );
		compiler_emit ( c, code_op::POP, at );
	}

	compile_block ( c, made.kids [ 1 ] );
	scope_end ( c );

	compiler_patch_to ( c, compiler_jump ( c, code_op::JUMP, at ), start );
	compiler_patch ( c, leave );

	loop_mark done = compiler_state ( c ).loops.back ( );

	compiler_state ( c ).loops.pop ( );

	if ( c.out->dialect == style::PYTHON && made.kids.count ( ) > 3 )
		compile_block ( c, made.kids [ 3 ] );

	for ( int32_t jump : done.breaks )
		compiler_patch ( c, jump );

	for ( int32_t jump : done.continues )
		compiler_patch_to ( c, jump, start );

	scope_end ( c );
}

void script::compile_switch ( compiler& c, int32_t at ) {
	const node& made = compiler_node ( c, at );
	base::list < int32_t > entries;
	int32_t fallback = -1;

	scope_begin ( c );
	compile_expression ( c, made.kids [ 0 ] );

	int32_t subject = local_declare ( c, "(subject)", at );

	compiler_emit ( c, code_op::SET_LOCAL, at );
	code_arg ( compiler_proto ( c ), subject );
	compiler_emit ( c, code_op::POP, at );

	for ( int32_t i = 1; i < made.kids.count ( ); i++ ) {
		const node& one = compiler_node ( c, made.kids [ i ] );

		if ( one.kids [ 0 ] < 0 ) {
			fallback = i;
			entries.push ( -1 );
			continue;
		}

		compiler_emit ( c, code_op::GET_LOCAL, made.kids [ i ] );
		code_arg ( compiler_proto ( c ), subject );
		compile_expression ( c, one.kids [ 0 ] );
		compiler_emit ( c, code_op::BINARY, made.kids [ i ] );
		code_arg ( compiler_proto ( c ), static_cast < int32_t > ( op::EQUAL ) );

		int32_t skip = compiler_jump ( c, code_op::JUMP_FALSE, made.kids [ i ] );

		entries.push ( compiler_jump ( c, code_op::JUMP, made.kids [ i ] ) );
		compiler_patch ( c, skip );
	}

	int32_t otherwise = compiler_jump ( c, code_op::JUMP, at );

	compiler_loop_open ( c, true );

	for ( int32_t i = 1; i < made.kids.count ( ); i++ ) {
		const node& one = compiler_node ( c, made.kids [ i ] );

		if ( entries [ i - 1 ] >= 0 )
			compiler_patch ( c, entries [ i - 1 ] );

		if ( i == fallback )
			compiler_patch ( c, otherwise );

		scope_begin ( c );

		for ( int32_t k = 1; k < one.kids.count ( ); k++ )
			compile_statement ( c, one.kids [ k ] );

		scope_end ( c );
	}

	if ( fallback < 0 )
		compiler_patch ( c, otherwise );

	loop_mark done = compiler_state ( c ).loops.back ( );

	compiler_state ( c ).loops.pop ( );

	for ( int32_t jump : done.breaks )
		compiler_patch ( c, jump );

	scope_end ( c );
}

void script::compile_include ( compiler& c, int32_t at ) {
	const node& made = compiler_node ( c, at );
	base::writer path;
	base::list < uint8_t > bytes;

	if ( c.include_depth >= include_limit ) {
		compiler_fail ( c, at, "includes are nested too deeply" );

		return;
	}

	if ( made.text.get ( ) [ 0 ] == '/' || made.text.get ( ) [ 0 ] == '\\' || ( made.text.get ( ) [ 0 ] && made.text.get ( ) [ 1 ] == ':' ) )
		path.add ( made.text.get ( ) );
	else
		path.add ( c.folder.get ( ) ).add ( c.folder.empty ( ) ? "" : "/" ).add ( made.text.get ( ) );

	for ( const base::text& done : c.included )
		if ( done.is ( path.get ( ) ) )
			return;

	if ( !host::read_file ( path.get ( ), bytes ) ) {
		base::writer message;

		message.add ( "cannot read included file " ).add ( path.get ( ) );
		compiler_fail ( c, at, message.get ( ) );

		return;
	}

	bytes.push ( 0 );
	c.included.push ( base::text ( path.get ( ) ) );

	tree inner;
	base::writer problem;

	inner.file = base::text ( path.get ( ) );

	if ( !ssc_parse ( reinterpret_cast < const char* > ( bytes.data ( ) ), inner, problem ) ) {
		c.error->add ( path.get ( ) ).add ( ":" ).add ( problem.get ( ) );
		c.failed = true;

		return;
	}

	tree* kept = c.source;
	int32_t kept_file = compiler_proto ( c ).file;

	c.out->files.push ( base::text ( path.get ( ) ) );
	compiler_proto ( c ).file = c.out->files.count ( ) - 1;
	c.source = &inner;
	c.include_depth++;

	for ( int32_t kid : inner.nodes [ inner.root ].kids )
		compile_statement ( c, kid );

	c.include_depth--;
	c.source = kept;
	compiler_proto ( c ).file = kept_file;
}

int32_t script::compile_temp ( compiler& c, int32_t at, const char* name ) {
	function_state& state = compiler_state ( c );

	for ( int32_t i = state.locals.count ( ) - 1; i >= 0; i-- )
		if ( state.locals [ i ].name.is ( name ) && state.locals [ i ].depth == state.depth )
			return i;

	return local_declare ( c, name, at );
}

void script::compile_store ( compiler& c, int32_t target ) {
	const node& goal = compiler_node ( c, target );
	base::writer name;

	name.add ( "(store " ).number ( compiler_state ( c ).depth ).add ( " " ).number ( target ).add ( ")" );

	if ( goal.kind == node_kind::NAME ) {
		compile_name_set ( c, target, goal.text.get ( ) );
		compiler_emit ( c, code_op::POP, target );

		return;
	}

	if ( goal.kind == node_kind::INDEX || goal.kind == node_kind::MEMBER ) {
		int32_t held = compile_temp ( c, target, name.get ( ) );

		compiler_emit ( c, code_op::SET_LOCAL, target );
		code_arg ( compiler_proto ( c ), held );
		compiler_emit ( c, code_op::POP, target );
		compile_expression ( c, goal.kids [ 0 ] );

		if ( goal.kind == node_kind::INDEX )
			compile_expression ( c, goal.kids [ 1 ] );

		compiler_emit ( c, code_op::GET_LOCAL, target );
		code_arg ( compiler_proto ( c ), held );

		if ( goal.kind == node_kind::INDEX ) {
			compiler_emit ( c, code_op::SET_INDEX, target );
		} else {
			compiler_emit ( c, code_op::SET_MEMBER, target );
			code_arg ( compiler_proto ( c ), compiler_text ( c, goal.text.get ( ) ) );
		}

		compiler_emit ( c, code_op::POP, target );

		return;
	}

	if ( goal.kind == node_kind::ASSIGN && goal.how == op::NONE && c.out->dialect == style::JAVASCRIPT && goal.kids.count ( ) == 2 ) {
		compiler_emit ( c, code_op::DUP, target );
		code_arg ( compiler_proto ( c ), 1 );
		compile_nothing ( c, target );
		compiler_emit ( c, code_op::BINARY, target );
		code_arg ( compiler_proto ( c ), static_cast < int32_t > ( op::STRICT_EQUAL ) );

		int32_t keep = compiler_jump ( c, code_op::JUMP_FALSE, target );

		compiler_emit ( c, code_op::POP, target );
		compile_expression ( c, goal.kids [ 1 ] );
		compiler_patch ( c, keep );
		compile_store ( c, goal.kids [ 0 ] );

		return;
	}

	if ( goal.kind == node_kind::MAP ) {
		int32_t held = compile_temp ( c, target, name.get ( ) );

		compiler_emit ( c, code_op::SET_LOCAL, target );
		code_arg ( compiler_proto ( c ), held );
		compiler_emit ( c, code_op::POP, target );

		for ( int32_t i = 0; i + 1 < goal.kids.count ( ); i += 2 ) {
			const node& key = compiler_node ( c, goal.kids [ i ] );

			if ( key.kind == node_kind::SPREAD ) {
				compile_name_get ( c, target, "__object_rest__" );
				compiler_emit ( c, code_op::GET_LOCAL, target );
				code_arg ( compiler_proto ( c ), held );

				for ( int32_t k = 0; k < i; k += 2 )
					compile_expression ( c, goal.kids [ k ] );

				compiler_emit ( c, code_op::LIST, target );
				code_arg ( compiler_proto ( c ), i / 2 );
				compiler_emit ( c, code_op::CALL, target );
				code_arg ( compiler_proto ( c ), 2 );
				code_arg ( compiler_proto ( c ), 0 );
				compile_store ( c, key.kids [ 0 ] );

				continue;
			}

			compiler_emit ( c, code_op::GET_LOCAL, target );
			code_arg ( compiler_proto ( c ), held );
			compile_expression ( c, goal.kids [ i ] );
			compiler_emit ( c, code_op::INDEX, target );
			compile_store ( c, goal.kids [ i + 1 ] );
		}

		return;
	}

	if ( goal.kind == node_kind::LIST || goal.kind == node_kind::TUPLE ) {
		int32_t starred = -1;

		for ( int32_t i = 0; i < goal.kids.count ( ) && c.out->dialect == style::PYTHON; i++ ) {
			if ( compiler_node ( c, goal.kids [ i ] ).kind != node_kind::SPREAD )
				continue;

			if ( starred >= 0 ) {
				compiler_fail ( c, goal.kids [ i ], "SyntaxError: multiple starred expressions in assignment" );

				return;
			}

			starred = i;
		}

		if ( starred >= 0 ) {
			compile_name_get ( c, target, "__unpack_star__" );
			compiler_emit ( c, code_op::SWAP, target );
			compiler_emit ( c, code_op::CONSTANT, target );
			code_arg ( compiler_proto ( c ), code_constant ( compiler_proto ( c ), make_int ( starred ) ) );
			compiler_emit ( c, code_op::CONSTANT, target );
			code_arg ( compiler_proto ( c ), code_constant ( compiler_proto ( c ), make_int ( goal.kids.count ( ) - starred - 1 ) ) );
			compiler_emit ( c, code_op::CALL, target );
			code_arg ( compiler_proto ( c ), 3 );
			code_arg ( compiler_proto ( c ), 0 );
		} else if ( c.out->dialect != style::JAVASCRIPT ) {
			compiler_emit ( c, code_op::UNPACK, target );
			code_arg ( compiler_proto ( c ), goal.kids.count ( ) );
		} else {
			bool rest = !goal.kids.empty ( ) && compiler_node ( c, goal.kids.back ( ) ).kind == node_kind::SPREAD;

			compile_name_get ( c, target, "__take__" );
			compiler_emit ( c, code_op::SWAP, target );
			compiler_emit ( c, code_op::CONSTANT, target );
			code_arg ( compiler_proto ( c ), code_constant ( compiler_proto ( c ), make_int ( goal.kids.count ( ) - ( rest ? 1 : 0 ) ) ) );
			compiler_emit ( c, rest ? code_op::TRUE_VALUE : code_op::FALSE_VALUE, target );
			compiler_emit ( c, code_op::CALL, target );
			code_arg ( compiler_proto ( c ), 3 );
			code_arg ( compiler_proto ( c ), 0 );
		}

		int32_t held = compile_temp ( c, target, name.get ( ) );

		compiler_emit ( c, code_op::SET_LOCAL, target );
		code_arg ( compiler_proto ( c ), held );
		compiler_emit ( c, code_op::POP, target );

		for ( int32_t i = 0; i < goal.kids.count ( ); i++ ) {
			const node& one = compiler_node ( c, goal.kids [ i ] );

			compiler_emit ( c, code_op::GET_LOCAL, target );
			code_arg ( compiler_proto ( c ), held );
			compiler_emit ( c, code_op::CONSTANT, target );
			code_arg ( compiler_proto ( c ), code_constant ( compiler_proto ( c ), make_int ( i ) ) );

			if ( one.kind == node_kind::SPREAD && c.out->dialect == style::JAVASCRIPT ) {
				compiler_emit ( c, code_op::METHOD, target );
				code_arg ( compiler_proto ( c ), compiler_text ( c, "slice" ) );
				code_arg ( compiler_proto ( c ), 1 );
				code_arg ( compiler_proto ( c ), 0 );
				compile_store ( c, one.kids [ 0 ] );

				break;
			}

			compiler_emit ( c, code_op::INDEX, target );
			compile_store ( c, one.kind == node_kind::SPREAD ? one.kids [ 0 ] : goal.kids [ i ] );
		}

		return;
	}

	compiler_fail ( c, target, "cannot assign to this" );
}

void script::compile_declare_targets ( compiler& c, int32_t target ) {
	const node& goal = compiler_node ( c, target );

	if ( goal.kind == node_kind::NAME ) {
		local_declare ( c, goal.text.get ( ), target );

		return;
	}

	if ( ( goal.kind == node_kind::ASSIGN || goal.kind == node_kind::SPREAD ) && !goal.kids.empty ( ) )
		compile_declare_targets ( c, goal.kids [ 0 ] );

	if ( goal.kind == node_kind::LIST || goal.kind == node_kind::TUPLE )
		for ( int32_t kid : goal.kids )
			compile_declare_targets ( c, kid );

	if ( goal.kind == node_kind::MAP )
		for ( int32_t i = 1; i < goal.kids.count ( ); i += 2 )
			compile_declare_targets ( c, goal.kids [ i ] >= 0 ? goal.kids [ i ] : goal.kids [ i - 1 ] );
}

void script::compile_try ( compiler& c, int32_t at ) {
	const node& made = compiler_node ( c, at );
	bool finishing = made.whole == 1;
	int32_t final_block = finishing ? made.kids.back ( ) : -1;
	int32_t last_handler = made.kids.count ( ) - ( finishing ? 1 : 0 );
	base::writer name;

	name.add ( "(error " ).number ( at ).add ( ")" );

	final_mark mark;

	mark.block = final_block;
	mark.tries = compiler_state ( c ).tries;

	int32_t caught = compiler_jump ( c, code_op::TRY, at );

	if ( finishing )
		compiler_state ( c ).finals.push ( mark );

	compiler_state ( c ).tries++;
	compile_block ( c, made.kids [ 0 ] );
	compiler_state ( c ).tries--;

	if ( finishing )
		compiler_state ( c ).finals.pop ( );

	compiler_emit ( c, code_op::UNTRY, at );

	if ( finishing )
		compile_block ( c, final_block );

	int32_t done = compiler_jump ( c, code_op::JUMP, at );

	compiler_patch ( c, caught );
	scope_begin ( c );

	int32_t error = compile_temp ( c, at, name.get ( ) );

	compiler_emit ( c, code_op::SET_LOCAL, at );
	code_arg ( compiler_proto ( c ), error );
	compiler_emit ( c, code_op::POP, at );
	compiler_state ( c ).errors.push ( error );

	int32_t outer = -1;

	if ( finishing ) {
		outer = compiler_jump ( c, code_op::TRY, at );
		compiler_state ( c ).finals.push ( mark );
		compiler_state ( c ).tries++;
	}

	base::list < int32_t > ends;

	for ( int32_t i = 1; i < last_handler; i++ ) {
		int32_t kid = made.kids [ i ];
		const node& one = compiler_node ( c, kid );
		int32_t skip = -1;

		if ( c.out->dialect == style::PYTHON && !one.text.empty ( ) && one.kids.count ( ) > 2 && one.kids [ 2 ] >= 0 ) {
			compiler_emit ( c, code_op::GET_LOCAL, kid );
			code_arg ( compiler_proto ( c ), error );
			compile_expression ( c, one.kids [ 2 ] );
			compiler_emit ( c, code_op::MATCH_TYPES, kid );
			skip = compiler_jump ( c, code_op::JUMP_FALSE, kid );
		} else if ( !one.text.empty ( ) || ( c.out->dialect == style::JAVASCRIPT && compiler_proto ( c ).generator ) ) {
			compiler_emit ( c, code_op::GET_LOCAL, kid );
			code_arg ( compiler_proto ( c ), error );
			compiler_emit ( c, code_op::MATCH, kid );
			code_arg ( compiler_proto ( c ), compiler_text ( c, one.text.empty ( ) ? "\x01any" : one.text.get ( ) ) );
			skip = compiler_jump ( c, code_op::JUMP_FALSE, kid );
		}

		if ( one.kids [ 0 ] >= 0 ) {
			compiler_emit ( c, code_op::GET_LOCAL, kid );
			code_arg ( compiler_proto ( c ), error );
			compile_store ( c, one.kids [ 0 ] );
		}

		compile_block ( c, one.kids [ 1 ] );
		ends.push ( compiler_jump ( c, code_op::JUMP, kid ) );

		if ( skip >= 0 )
			compiler_patch ( c, skip );
	}

	compiler_emit ( c, code_op::GET_LOCAL, at );
	code_arg ( compiler_proto ( c ), error );
	compiler_emit ( c, code_op::RAISE, at );

	for ( int32_t jump : ends )
		compiler_patch ( c, jump );

	if ( finishing ) {
		compiler_state ( c ).tries--;
		compiler_state ( c ).finals.pop ( );
		compiler_emit ( c, code_op::UNTRY, at );
		compile_block ( c, final_block );

		int32_t past = compiler_jump ( c, code_op::JUMP, at );
		base::writer again;

		again.add ( "(again " ).number ( at ).add ( ")" );
		compiler_patch ( c, outer );

		int32_t second = compile_temp ( c, at, again.get ( ) );

		compiler_emit ( c, code_op::SET_LOCAL, at );
		code_arg ( compiler_proto ( c ), second );
		compiler_emit ( c, code_op::POP, at );
		compile_block ( c, final_block );
		compiler_emit ( c, code_op::GET_LOCAL, at );
		code_arg ( compiler_proto ( c ), second );
		compiler_emit ( c, code_op::RAISE, at );
		compiler_patch ( c, past );
	}

	compiler_state ( c ).errors.pop ( );
	scope_end ( c );
	compiler_patch ( c, done );
}

void script::compile_raise ( compiler& c, int32_t at ) {
	const node& made = compiler_node ( c, at );

	if ( made.kids.empty ( ) ) {
		if ( compiler_state ( c ).errors.empty ( ) ) {
			compiler_fail ( c, at, c.out->dialect == style::PYTHON ? "RuntimeError: No active exception to reraise" : "throw needs a value outside a catch block" );

			return;
		}

		compiler_emit ( c, code_op::GET_LOCAL, at );
		code_arg ( compiler_proto ( c ), compiler_state ( c ).errors.back ( ) );
	} else {
		compile_expression ( c, made.kids [ 0 ] );
	}

	compiler_emit ( c, code_op::RAISE, at );
}

void script::compile_clause ( compiler& c, int32_t at, int32_t clause, int32_t result ) {
	const node& made = compiler_node ( c, at );

	if ( clause >= made.kids.count ( ) ) {
		if ( made.whole == 3 ) {
			compile_expression ( c, made.kids [ 0 ] );
			compiler_emit ( c, code_op::YIELD, at );
			compiler_emit ( c, code_op::POP, at );
		} else if ( made.whole == 2 ) {
			compiler_emit ( c, code_op::GET_LOCAL, at );
			code_arg ( compiler_proto ( c ), result );
			compile_expression ( c, made.kids [ 0 ] );
			compile_expression ( c, made.kids [ 1 ] );
			compiler_emit ( c, code_op::SET_INDEX, at );
			compiler_emit ( c, code_op::POP, at );
		} else {
			compile_expression ( c, made.kids [ 0 ] );
			compiler_emit ( c, code_op::APPEND, at );
			code_arg ( compiler_proto ( c ), result );
		}

		return;
	}

	int32_t kid = made.kids [ clause ];
	const node& one = compiler_node ( c, kid );

	if ( one.kind == node_kind::IF ) {
		compile_expression ( c, one.kids [ 0 ] );

		int32_t skip = compiler_jump ( c, code_op::JUMP_FALSE, kid );

		compile_clause ( c, at, clause + 1, result );
		compiler_patch ( c, skip );

		return;
	}

	base::writer items_name;
	base::writer place_name;

	items_name.add ( "(items " ).number ( kid ).add ( ")" );
	place_name.add ( "(place " ).number ( kid ).add ( ")" );
	compile_expression ( c, one.kids [ 0 ] );

	int32_t items = compile_temp ( c, kid, items_name.get ( ) );

	compiler_emit ( c, code_op::SET_LOCAL, kid );
	code_arg ( compiler_proto ( c ), items );
	compiler_emit ( c, code_op::POP, kid );
	compiler_emit ( c, code_op::CONSTANT, kid );
	code_arg ( compiler_proto ( c ), code_constant ( compiler_proto ( c ), make_int ( 0 ) ) );

	int32_t place = compile_temp ( c, kid, place_name.get ( ) );

	compiler_emit ( c, code_op::SET_LOCAL, kid );
	code_arg ( compiler_proto ( c ), place );
	compiler_emit ( c, code_op::POP, kid );

	int32_t start = compiler_here ( c );

	compiler_emit ( c, code_op::NEXT, kid );
	code_arg ( compiler_proto ( c ), items );
	code_arg ( compiler_proto ( c ), place );
	code_arg ( compiler_proto ( c ), -1 );

	int32_t leave = compiler_here ( c ) - 1;

	compile_declare_targets ( c, one.kids [ 1 ] );
	compile_store ( c, one.kids [ 1 ] );
	compile_clause ( c, at, clause + 1, result );
	compiler_patch_to ( c, compiler_jump ( c, code_op::JUMP, kid ), start );
	compiler_patch ( c, leave );
}

void script::compile_comprehension ( compiler& c, int32_t at ) {
	const node& made = compiler_node ( c, at );
	base::writer name;

	name.add ( "(result " ).number ( at ).add ( ")" );

	if ( made.whole == 3 ) {
		scope_begin ( c );
		compile_clause ( c, at, 1, -1 );
		scope_end ( c );
		compile_nothing ( c, at );

		return;
	}

	scope_begin ( c );
	compiler_emit ( c, made.whole == 2 ? code_op::MAP : code_op::LIST, at );
	code_arg ( compiler_proto ( c ), 0 );

	int32_t result = compile_temp ( c, at, name.get ( ) );

	compiler_emit ( c, code_op::SET_LOCAL, at );
	code_arg ( compiler_proto ( c ), result );
	compiler_emit ( c, code_op::POP, at );
	compile_clause ( c, at, made.whole == 2 ? 2 : 1, result );
	compiler_emit ( c, code_op::GET_LOCAL, at );
	code_arg ( compiler_proto ( c ), result );
	scope_end ( c );
}

void script::compile_import ( compiler& c, int32_t at ) {
	const node& made = compiler_node ( c, at );
	const char* module = made.text.get ( ) ? made.text.get ( ) : "";
	base::writer top;

	for ( int32_t i = 0; module [ i ] && module [ i ] != '.'; i++ )
		top.letter ( module [ i ] );

	bool package = made.whole == 0 && made.real == 0.0 && c.out->dialect == style::PYTHON && top.size ( ) > 0 && module [ top.size ( ) ] == '.';

	compiler_emit ( c, code_op::MODULE, at );
	code_arg ( compiler_proto ( c ), compiler_text ( c, package ? top.get ( ) : module ) );

	if ( made.whole == 0 ) {
		compile_name_set ( c, at, compiler_node ( c, made.kids [ 0 ] ).text.get ( ) );
		compiler_emit ( c, code_op::POP, at );

		return;
	}

	for ( int32_t i = 0; i + 1 < made.kids.count ( ); i += 2 ) {
		compiler_emit ( c, code_op::DUP, at );
		code_arg ( compiler_proto ( c ), 1 );
		compiler_emit ( c, code_op::MEMBER, at );
		code_arg ( compiler_proto ( c ), compiler_text ( c, compiler_node ( c, made.kids [ i ] ).text.get ( ) ) );
		compile_name_set ( c, at, compiler_node ( c, made.kids [ i + 1 ] ).text.get ( ) );
		compiler_emit ( c, code_op::POP, at );
	}

	compiler_emit ( c, code_op::POP, at );
}

void script::compile_statement ( compiler& c, int32_t at ) {
	if ( c.failed || at < 0 )
		return;

	const node& made = compiler_node ( c, at );

	switch ( made.kind ) {
		case node_kind::EXPRESSION:
			compile_expression ( c, made.kids [ 0 ] );
			compiler_emit ( c, code_op::POP, at );
			break;
		case node_kind::LET: {
			function_state& state = compiler_state ( c );
			bool hoisted = made.whole == 2 && c.out->dialect == style::JAVASCRIPT;
			bool global = state.top && ( state.depth == 0 || ( hoisted && local_find ( state, made.text.get ( ) ) < 0 ) );
			bool early = !global && c.out->dialect == style::JAVASCRIPT;
			int32_t slot = hoisted && !global ? local_find ( state, made.text.get ( ) ) : -1;

			if ( early && slot < 0 ) {
				int32_t ready = local_find ( state, made.text.get ( ) );

				if ( ready >= 0 && state.locals [ ready ].early && state.locals [ ready ].depth == state.depth ) {
					slot = ready;
					state.locals [ ready ].early = false;

					for ( local_span& span : compiler_proto ( c ).spans )
						if ( span.slot == slot && span.to < 0 )
							span.from = compiler_here ( c );
				} else {
					slot = local_declare ( c, made.text.get ( ), at );
				}
			} else {
				early = early && slot >= 0;
			}

			if ( hoisted && !global && made.kids.empty ( ) )
				break;

			if ( made.kids.count ( ) > 0 ) {
				compile_expression ( c, made.kids [ 0 ] );
			} else if ( c.out->dialect == style::PYTHON && !global ) {
				value unbound;

				unbound.flag = true;
				compiler_emit ( c, code_op::CONSTANT, at );
				code_arg ( compiler_proto ( c ), code_constant ( compiler_proto ( c ), unbound ) );
			} else {
				compile_nothing ( c, at );
			}

			if ( global ) {
				compiler_emit ( c, code_op::SET_GLOBAL, at );
				code_arg ( compiler_proto ( c ), compiler_text ( c, made.text.get ( ) ) );

				if ( made.whole == 1 )
					c.fixed_globals.push ( made.text );
			} else {
				if ( !early )
					slot = local_declare ( c, made.text.get ( ), at );

				compiler_state ( c ).locals [ slot ].fixed = made.whole == 1;
				compiler_emit ( c, code_op::SET_LOCAL, at );
				code_arg ( compiler_proto ( c ), slot );
			}

			compiler_emit ( c, code_op::POP, at );
			break;
		}
		case node_kind::FUNCTION: {
			function_state& state = compiler_state ( c );

			if ( state.top && state.depth == 0 ) {
				compile_function ( c, at );
				compiler_emit ( c, code_op::SET_GLOBAL, at );
				code_arg ( compiler_proto ( c ), compiler_text ( c, made.text.get ( ) ) );
			} else {
				int32_t slot = local_declare ( c, made.text.get ( ), at );

				compile_function ( c, at );
				compiler_emit ( c, code_op::SET_LOCAL, at );
				code_arg ( compiler_proto ( c ), slot );
			}

			compiler_emit ( c, code_op::POP, at );
			break;
		}
		case node_kind::BLOCK:
			compile_block ( c, at );
			break;
		case node_kind::LABEL:
			compile_label ( c, at );
			break;
		case node_kind::IF: {
			compile_expression ( c, made.kids [ 0 ] );

			int32_t other = compiler_jump ( c, code_op::JUMP_FALSE, at );

			compile_block ( c, made.kids [ 1 ] );

			if ( made.kids.count ( ) > 2 ) {
				int32_t done = compiler_jump ( c, code_op::JUMP, at );

				compiler_patch ( c, other );
				compile_block ( c, made.kids [ 2 ] );
				compiler_patch ( c, done );
			} else {
				compiler_patch ( c, other );
			}

			break;
		}
		case node_kind::WHILE: {
			int32_t start = compiler_here ( c );

			compile_expression ( c, made.kids [ 0 ] );

			int32_t leave = compiler_jump ( c, code_op::JUMP_FALSE, at );

			compiler_loop_open ( c, false );
			compile_block ( c, made.kids [ 1 ] );
			compiler_patch_to ( c, compiler_jump ( c, code_op::JUMP, at ), start );
			compiler_patch ( c, leave );

			loop_mark done = compiler_state ( c ).loops.back ( );

			compiler_state ( c ).loops.pop ( );

			if ( c.out->dialect == style::PYTHON && made.kids.count ( ) > 2 )
				compile_block ( c, made.kids [ 2 ] );

			for ( int32_t jump : done.breaks )
				compiler_patch ( c, jump );

			for ( int32_t jump : done.continues )
				compiler_patch_to ( c, jump, start );

			break;
		}
		case node_kind::FOR:
			compile_for ( c, at );
			break;
		case node_kind::FOR_IN:
			compile_for_in ( c, at );
			break;
		case node_kind::SWITCH:
			compile_switch ( c, at );
			break;
		case node_kind::BREAK:
			compile_loop_exit ( c, at, true );
			break;
		case node_kind::CONTINUE:
			compile_loop_exit ( c, at, false );
			break;
		case node_kind::RETURN:
			if ( made.kids.count ( ) > 0 )
				compile_expression ( c, made.kids [ 0 ] );
			else
				compile_nothing ( c, at );

			compile_finals ( c, at, 0 );
			compile_close_loops ( c, at, 0, true );
			compiler_emit ( c, code_op::RETURN, at );
			break;
		case node_kind::INCLUDE:
			compile_include ( c, at );
			break;
		case node_kind::TRY:
			compile_try ( c, at );
			break;
		case node_kind::RAISE:
			compile_raise ( c, at );
			break;
		case node_kind::IMPORT:
			compile_import ( c, at );
			break;
		default:
			compiler_fail ( c, at, "this is not a statement" );
			break;
	}
}

void script::compile_nothing ( compiler& c, int32_t at ) {
	if ( c.out->dialect != style::JAVASCRIPT ) {
		compiler_emit ( c, code_op::NONE_VALUE, at );

		return;
	}

	compiler_emit ( c, code_op::CONSTANT, at );
	code_arg ( compiler_proto ( c ), code_constant ( compiler_proto ( c ), make_undefined ( ) ) );
}

void script::compile_tree ( compiler& c, tree& source ) {
	const node& root = source.nodes [ source.root ];

	for ( int32_t kid : root.kids )
		if ( !c.failed && kid >= 0 && source.nodes [ kid ].kind == node_kind::FUNCTION )
			compile_statement ( c, kid );

	for ( int32_t kid : root.kids )
		if ( !c.failed && kid >= 0 && source.nodes [ kid ].kind != node_kind::FUNCTION )
			compile_statement ( c, kid );
}

bool script::compile_program ( tree& source, program& out, const char* file, const char* folder, base::writer& error, tree* prelude ) {
	compiler c;

	c.out = &out;
	c.source = &source;
	c.error = &error;
	c.folder = base::text ( folder ? folder : "" );
	source.file = base::text ( file );
	out.files.push ( base::text ( file ) );

	proto& main = out.protos.emplace ( );
	function_state& state = c.states.emplace ( );

	main.name = base::text ( "(script)" );
	main.file = out.files.count ( ) - 1;
	state.proto = 0;
	state.top = true;

	if ( prelude ) {
		out.files.push ( prelude->file.empty ( ) ? base::text ( "(prelude)" ) : prelude->file );
		out.protos [ 0 ].file = out.files.count ( ) - 1;
		c.source = prelude;
		compile_tree ( c, *prelude );
		c.source = &source;
		out.protos [ 0 ].file = 0;
	}

	compile_tree ( c, source );
	code_emit ( out.protos [ 0 ], code_op::NONE_VALUE, 0, 0 );
	code_emit ( out.protos [ 0 ], code_op::RETURN, 0, 0 );

	return !c.failed;
}

bool script::compile_more ( tree& source, int32_t function, program& out, base::writer& error, int32_t& made ) {
	compiler c;
	int32_t loader = out.protos.count ( );

	c.out = &out;
	c.source = &source;
	c.error = &error;
	out.files.push ( source.file );
	out.protos.emplace ( );
	out.protos [ loader ].name = base::text ( "(loader)" );
	out.protos [ loader ].file = out.files.count ( ) - 1;

	function_state& state = c.states.emplace ( );

	state.proto = loader;
	state.top = true;
	made = loader + 1;
	compile_function ( c, function );
	code_emit ( out.protos [ loader ], code_op::RETURN, 0, 0 );

	return !c.failed;
}