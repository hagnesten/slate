#include "script/vm/vm.h"
#include "script/builtins/builtins.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool script::vm_fail ( machine& m, const char* message ) {
	if ( m.failed )
		return false;

	m.failed = true;

	for ( int32_t i = m.frames.count ( ) - 1; i >= 0; i-- ) {
		const frame& now = m.frames [ i ];
		const proto& code = m.code->protos [ now.proto ];
		int32_t at = now.at < code.lines.count ( ) ? now.at : code.lines.count ( ) - 1;
		const char* file = at >= 0 ? m.code->files [ code.file_marks [ at ] ].get ( ) : "";

		if ( i == m.frames.count ( ) - 1 ) {
			m.error.add ( file ).add ( ":" ).number ( at >= 0 ? code.lines [ at ] : 0 ).add ( ":" ).number ( at >= 0 ? code.columns [ at ] : 0 ).add ( ": " ).add ( message );
		} else {
			m.error.add ( "\n  called from " ).add ( code.name.get ( ) ).add ( " at " ).add ( file ).add ( ":" ).number ( at >= 0 ? code.lines [ at ] : 0 );
		}
	}

	return false;
}

bool script::vm_fail_with ( machine& m, const char* message, const value& one ) {
	base::writer text;

	text.add ( message ).add ( " " ).add ( type_name ( one ) );

	return vm_fail ( m, text.get ( ) );
}

script::value script::vm_native ( machine& m, const value& name ) {
	int32_t at = map_find ( *m.natives, name );

	if ( at >= 0 )
		return m.natives->items [ at ];

	int32_t made = builtin_find ( name.ref->text.get ( ) );
	value found = made >= 0 ? builtin_value ( *m.memory, made ) : action_value ( *m.memory, name.ref->text.get ( ) );

	if ( found.type != kind::NONE )
		map_put ( *m.natives, name, found );

	return found;
}

script::value script::vm_pop ( machine& m ) {
	value top = m.stack.back ( );

	m.stack.pop ( );

	return top;
}

script::value& script::vm_top ( machine& m, int32_t below ) {
	return m.stack [ m.stack.count ( ) - 1 - below ];
}

script::object* script::vm_capture ( machine& m, int32_t slot ) {
	for ( object* each : m.open_ups )
		if ( each->slot == slot )
			return each;

	object* made = heap_new ( *m.memory, kind::CELL );

	made->slot = slot;
	made->open = true;
	m.open_ups.push ( made );

	return made;
}

void script::vm_close ( machine& m, int32_t from ) {
	for ( int32_t i = m.open_ups.count ( ) - 1; i >= 0; i-- ) {
		object* each = m.open_ups [ i ];

		if ( each->slot < from )
			continue;

		each->held = m.stack [ each->slot ];
		each->open = false;
		m.open_ups.remove_at ( i );
	}
}

bool script::vm_unary ( machine& m, op how, const value& one, value& out ) {
	if ( how == op::NOT ) {
		out = make_bool ( !truthy ( one ) );

		return true;
	}

	if ( how == op::BIT_NOT ) {
		if ( one.type != kind::INT )
			return vm_fail_with ( m, "~ needs an int, not", one );

		out = make_int ( ~one.whole );

		return true;
	}

	if ( !numeric ( one ) )
		return vm_fail_with ( m, how == op::NEGATE ? "cannot negate" : "unary + needs a number, not", one );

	if ( one.type == kind::REAL )
		out = make_real ( how == op::NEGATE ? -one.real : one.real );
	else
		out = make_int ( how == op::NEGATE ? -( one.type == kind::BOOL ? ( one.flag ? 1 : 0 ) : one.whole ) : ( one.type == kind::BOOL ? ( one.flag ? 1 : 0 ) : one.whole ) );

	return true;
}

bool script::vm_int_math ( machine& m, op how, int64_t a, int64_t b, value& out ) {
	int64_t made = 0;

	switch ( how ) {
		case op::ADD:
			if ( __builtin_add_overflow ( a, b, &made ) )
				return vm_fail ( m, "the sum does not fit in a 64-bit int" );

			break;
		case op::SUBTRACT:
			if ( __builtin_sub_overflow ( a, b, &made ) )
				return vm_fail ( m, "the difference does not fit in a 64-bit int" );

			break;
		case op::MULTIPLY:
			if ( __builtin_mul_overflow ( a, b, &made ) )
				return vm_fail ( m, "the product does not fit in a 64-bit int" );

			break;
		case op::DIVIDE:
			if ( b == 0 )
				return vm_fail ( m, "division by zero" );

			if ( a == ( -9223372036854775807ll - 1 ) && b == -1 )
				return vm_fail ( m, "the quotient does not fit in a 64-bit int" );

			made = a / b;
			break;
		case op::REMAINDER:
			if ( b == 0 )
				return vm_fail ( m, "remainder by zero" );

			made = b == -1 ? 0 : a % b;
			break;
		case op::POWER:
			if ( b < 0 ) {
				out = make_real ( base::power_wide ( static_cast < double > ( a ), static_cast < double > ( b ) ) );

				return true;
			}

			made = 1;

			for ( int64_t i = 0; i < b; i++ ) {
				if ( __builtin_mul_overflow ( made, a, &made ) )
					return vm_fail ( m, "the power does not fit in a 64-bit int" );

				if ( made == 0 || made == 1 )
					break;
			}

			break;
		case op::BIT_AND:
			made = a & b;
			break;
		case op::BIT_OR:
			made = a | b;
			break;
		case op::BIT_XOR:
			made = a ^ b;
			break;
		case op::SHIFT_LEFT:
			made = b >= 64 || b < 0 ? 0 : static_cast < int64_t > ( static_cast < uint64_t > ( a ) << b );
			break;
		case op::SHIFT_RIGHT:
			made = b >= 64 || b < 0 ? ( a < 0 ? -1 : 0 ) : a >> b;
			break;
		default:
			return vm_fail ( m, "unknown operator" );
	}

	out = make_int ( made );

	return true;
}

bool script::vm_binary ( machine& m, op how, const value& a, const value& b, value& out ) {
	if ( how == op::EQUAL || how == op::NOT_EQUAL ) {
		out = make_bool ( same ( a, b ) == ( how == op::EQUAL ) );

		return true;
	}

	if ( how == op::LESS || how == op::LESS_EQUAL || how == op::GREATER || how == op::GREATER_EQUAL ) {
		bool numbers = numeric ( a ) && numeric ( b );
		bool texts = a.type == kind::TEXT && b.type == kind::TEXT;

		if ( !numbers && !texts ) {
			base::writer text;

			text.add ( "cannot compare " ).add ( type_name ( a ) ).add ( " with " ).add ( type_name ( b ) );

			return vm_fail ( m, text.get ( ) );
		}

		int32_t order = value_order ( a, b );

		out = make_bool ( how == op::LESS ? order < 0 : how == op::LESS_EQUAL ? order <= 0 : how == op::GREATER ? order > 0 : order >= 0 );

		return true;
	}

	if ( how == op::ADD && ( a.type == kind::TEXT || b.type == kind::TEXT ) ) {
		base::writer text;

		text_of ( a, text );
		text_of ( b, text );
		out = make_text ( *m.memory, text.size ( ) ? text.get ( ) : "", text.size ( ) );

		return true;
	}

	if ( how == op::ADD && a.type == kind::LIST && b.type == kind::LIST ) {
		out = make_list ( *m.memory );

		for ( const value& each : a.ref->items )
			out.ref->items.push ( each );

		for ( const value& each : b.ref->items )
			out.ref->items.push ( each );

		return true;
	}

	if ( how == op::MULTIPLY && ( a.type == kind::TEXT || a.type == kind::LIST ) && b.type == kind::INT ) {
		if ( b.whole < 0 || b.whole > 100000000 )
			return vm_fail ( m, "the repeat count must be from 0 to 100000000" );

		if ( a.type == kind::TEXT ) {
			base::writer text;

			for ( int64_t i = 0; i < b.whole; i++ )
				text.add ( a.ref->text.get ( ), a.ref->text.size );

			out = make_text ( *m.memory, text.size ( ) ? text.get ( ) : "", text.size ( ) );
		} else {
			out = make_list ( *m.memory );

			for ( int64_t i = 0; i < b.whole; i++ )
				for ( const value& each : a.ref->items )
					out.ref->items.push ( each );
		}

		return true;
	}

	if ( !numeric ( a ) || !numeric ( b ) ) {
		const char* names [ 21 ] = { "", "+", "-", "*", "/", "%", "**", "-", "!", "~", "&", "|", "^", "<<", ">>", "==", "!=", "<", "<=", ">", ">=" };
		base::writer text;

		text.add ( "cannot use " ).add ( names [ static_cast < int32_t > ( how ) ] ).add ( " on " ).add ( type_name ( a ) ).add ( " and " ).add ( type_name ( b ) );

		return vm_fail ( m, text.get ( ) );
	}

	bool whole = a.type != kind::REAL && b.type != kind::REAL;

	if ( whole || how == op::BIT_AND || how == op::BIT_OR || how == op::BIT_XOR || how == op::SHIFT_LEFT || how == op::SHIFT_RIGHT ) {
		if ( !whole )
			return vm_fail ( m, "bit operators need ints" );

		int64_t left = a.type == kind::BOOL ? ( a.flag ? 1 : 0 ) : a.whole;
		int64_t right = b.type == kind::BOOL ? ( b.flag ? 1 : 0 ) : b.whole;

		return vm_int_math ( m, how, left, right, out );
	}

	double left = as_real ( a );
	double right = as_real ( b );

	switch ( how ) {
		case op::ADD:
			out = make_real ( left + right );
			break;
		case op::SUBTRACT:
			out = make_real ( left - right );
			break;
		case op::MULTIPLY:
			out = make_real ( left * right );
			break;
		case op::DIVIDE:
			if ( right == 0.0 )
				return vm_fail ( m, "division by zero" );

			out = make_real ( left / right );
			break;
		case op::REMAINDER:
			if ( right == 0.0 )
				return vm_fail ( m, "remainder by zero" );

			out = make_real ( real_mod ( left, right ) );
			break;
		case op::POWER:
			out = make_real ( base::power_wide ( left, right ) );
			break;
		default:
			return vm_fail ( m, "unknown operator" );
	}

	return true;
}

bool script::vm_index ( machine& m, const value& from, const value& key, value& out ) {
	if ( from.type == kind::MAP ) {
		int32_t at = map_find ( *from.ref, key );

		out = at >= 0 ? from.ref->items [ at ] : make_none ( );

		return true;
	}

	if ( from.type != kind::LIST && from.type != kind::TEXT )
		return vm_fail_with ( m, "cannot index", from );

	if ( key.type != kind::INT )
		return vm_fail_with ( m, "a list or text index must be an int, not", key );

	int64_t count = from.type == kind::LIST ? from.ref->items.count ( ) : from.ref->text.size;
	int64_t at = key.whole < 0 ? key.whole + count : key.whole;

	if ( at < 0 || at >= count ) {
		base::writer text;

		text.add ( "index " ).number ( key.whole ).add ( " is outside the " ).add ( type_name ( from ) ).add ( " of " ).number ( count );

		return vm_fail ( m, text.get ( ) );
	}

	if ( from.type == kind::LIST )
		out = from.ref->items [ static_cast < int32_t > ( at ) ];
	else
		out = make_text ( *m.memory, from.ref->text.get ( ) + at, 1 );

	return true;
}

bool script::vm_set_index ( machine& m, value& into, const value& key, const value& item ) {
	if ( into.type == kind::MAP ) {
		if ( key.type != kind::TEXT && key.type != kind::INT && key.type != kind::REAL && key.type != kind::BOOL )
			return vm_fail_with ( m, "a map key must be text, a number or a bool, not", key );

		map_put ( *into.ref, key, item );

		return true;
	}

	if ( into.type != kind::LIST )
		return vm_fail_with ( m, "cannot set an index of", into );

	if ( key.type != kind::INT )
		return vm_fail_with ( m, "a list index must be an int, not", key );

	int64_t count = into.ref->items.count ( );
	int64_t at = key.whole < 0 ? key.whole + count : key.whole;

	if ( at < 0 || at >= count ) {
		base::writer text;

		text.add ( "index " ).number ( key.whole ).add ( " is outside the list of " ).number ( count ).add ( "; use push to add" );

		return vm_fail ( m, text.get ( ) );
	}

	into.ref->items [ static_cast < int32_t > ( at ) ] = item;

	return true;
}

bool script::vm_arrange ( machine& m, const proto& callee, int32_t base, int32_t& count, bool named ) {
	if ( named ) {
		value names = m.stack [ base + count - 1 ];
		base::list < value > placed;
		base::list < bool > given;
		int32_t positional = count - 1;

		for ( int32_t i = 0; i < callee.params; i++ ) {
			placed.push ( i < positional ? m.stack [ base + i ] : make_none ( ) );
			given.push ( i < positional );
		}

		for ( int32_t k = 0; k < names.ref->keys.count ( ); k++ ) {
			const value& key = names.ref->keys [ k ];
			int32_t found = -1;

			for ( int32_t i = 0; i < callee.params; i++ )
				if ( callee.param_names [ i ].is ( key.ref->text.get ( ) ) )
					found = i;

			if ( found < 0 || given [ found ] ) {
				base::writer text;

				text.add ( callee.name.get ( ) ).add ( found < 0 ? " has no parameter named " : " got two values for " ).add ( key.ref->text.get ( ) );

				return vm_fail ( m, text.get ( ) );
			}

			placed [ found ] = names.ref->items [ k ];
			given [ found ] = true;
		}

		if ( positional > callee.params ) {
			base::writer text;

			text.add ( callee.name.get ( ) ).add ( " takes " ).number ( callee.params ).add ( " arguments, not " ).number ( positional );

			return vm_fail ( m, text.get ( ) );
		}

		m.stack.resize ( base );

		for ( const value& each : placed )
			m.stack.push ( each );

		count = callee.params;

		return true;
	}

	if ( count > callee.params ) {
		base::writer text;

		text.add ( callee.name.get ( ) ).add ( " takes " ).number ( callee.params ).add ( callee.params == 1 ? " argument, not " : " arguments, not " ).number ( count );

		return vm_fail ( m, text.get ( ) );
	}

	return true;
}

bool script::vm_call ( machine& m, int32_t count, bool named ) {
	int32_t base = m.stack.count ( ) - count;
	value callee = m.stack [ base - 1 ];

	if ( callee.type == kind::NATIVE ) {
		value result;
		bool done = callee.ref->native >= 0 ? builtin_call ( m, callee.ref->native, m.stack.data ( ) + base, count, result ) : call_action ( m, callee.ref->text.get ( ), m.stack.data ( ) + base, count, result );

		if ( !done )
			return false;

		m.stack.resize ( base - 1 );
		m.stack.push ( result );

		return true;
	}

	if ( callee.type != kind::FUNCTION )
		return vm_fail_with ( m, "cannot call", callee );

	if ( m.frames.count ( ) >= call_limit )
		return vm_fail ( m, "too many nested calls; a function may be calling itself forever" );

	const proto& code = m.code->protos [ callee.ref->proto ];

	if ( !vm_arrange ( m, code, base, count, named ) )
		return false;

	if ( m.stack.count ( ) + code.locals + 64 > stack_limit )
		return vm_fail ( m, "the script used too much stack" );

	while ( m.stack.count ( ) < base + code.locals )
		m.stack.push ( make_none ( ) );

	frame& made = m.frames.emplace ( );

	made.proto = callee.ref->proto;
	made.closure = callee.ref;
	made.pc = 0;
	made.base = base;

	return true;
}

bool script::vm_run ( machine& m ) {
	while ( !m.failed && !m.frames.empty ( ) ) {
		frame& now = m.frames.back ( );
		const proto& code = m.code->protos [ now.proto ];
		const int32_t* stream = code.code.data ( );

		now.at = now.pc;

		if ( ++m.steps > m.step_limit ) {
			base::writer text;

			text.add ( "the script ran more than " ).number ( m.step_limit ).add ( " steps and was stopped; it may be stuck in a loop" );

			return vm_fail ( m, text.get ( ) );
		}

		if ( m.memory->bytes > heap_limit )
			return vm_fail ( m, "the script used more than 1 GB of memory and was stopped" );

		code_op what = static_cast < code_op > ( stream [ now.pc++ ] );

		switch ( what ) {
			case code_op::CONSTANT:
				m.stack.push ( code.constants [ stream [ now.pc++ ] ] );
				break;
			case code_op::NONE_VALUE:
				m.stack.push ( make_none ( ) );
				break;
			case code_op::TRUE_VALUE:
				m.stack.push ( make_bool ( true ) );
				break;
			case code_op::FALSE_VALUE:
				m.stack.push ( make_bool ( false ) );
				break;
			case code_op::POP:
				m.last = vm_pop ( m );
				break;
			case code_op::DUP: {
				int32_t count = stream [ now.pc++ ];

				for ( int32_t i = 0; i < count; i++ ) {
					value copy = vm_top ( m, count - 1 );

					m.stack.push ( copy );
				}

				break;
			}
			case code_op::SWAP: {
				value top = vm_top ( m, 0 );

				vm_top ( m, 0 ) = vm_top ( m, 1 );
				vm_top ( m, 1 ) = top;
				break;
			}
			case code_op::GET_LOCAL: {
				value copy = m.stack [ now.base + stream [ now.pc++ ] ];

				m.stack.push ( copy );
				break;
			}
			case code_op::SET_LOCAL:
				m.stack [ now.base + stream [ now.pc++ ] ] = vm_top ( m, 0 );
				break;
			case code_op::GET_UP: {
				object* up = now.closure->ups [ stream [ now.pc++ ] ];
				value copy = up->open ? m.stack [ up->slot ] : up->held;

				m.stack.push ( copy );
				break;
			}
			case code_op::SET_UP: {
				object* up = now.closure->ups [ stream [ now.pc++ ] ];

				if ( up->open )
					m.stack [ up->slot ] = vm_top ( m, 0 );
				else
					up->held = vm_top ( m, 0 );

				break;
			}
			case code_op::GET_GLOBAL: {
				const value& name = code.constants [ stream [ now.pc++ ] ];
				int32_t at = map_find ( *m.globals, name );

				if ( at >= 0 ) {
					value copy = m.globals->items [ at ];

					m.stack.push ( copy );
					break;
				}

				value action = vm_native ( m, name );

				if ( action.type == kind::NONE ) {
					base::writer text;

					text.add ( name.ref->text.get ( ) ).add ( " is not defined" );

					return vm_fail ( m, text.get ( ) );
				}

				m.stack.push ( action );
				break;
			}
			case code_op::SET_GLOBAL:
				map_put ( *m.globals, code.constants [ stream [ now.pc++ ] ], vm_top ( m, 0 ) );
				break;
			case code_op::UNARY: {
				value result;

				if ( !vm_unary ( m, static_cast < op > ( stream [ now.pc++ ] ), vm_top ( m, 0 ), result ) )
					return false;

				vm_top ( m, 0 ) = result;
				break;
			}
			case code_op::BINARY: {
				value result;
				value right = vm_pop ( m );

				if ( !vm_binary ( m, static_cast < op > ( stream [ now.pc++ ] ), vm_top ( m, 0 ), right, result ) )
					return false;

				vm_top ( m, 0 ) = result;
				break;
			}
			case code_op::JUMP:
				now.pc = stream [ now.pc ];
				break;
			case code_op::JUMP_FALSE: {
				int32_t target = stream [ now.pc++ ];

				if ( !truthy ( vm_pop ( m ) ) )
					now.pc = target;

				break;
			}
			case code_op::JUMP_FALSE_KEEP:
			case code_op::JUMP_TRUE_KEEP: {
				int32_t target = stream [ now.pc++ ];

				if ( truthy ( vm_top ( m, 0 ) ) == ( what == code_op::JUMP_TRUE_KEEP ) )
					now.pc = target;
				else
					m.stack.pop ( );

				break;
			}
			case code_op::CALL: {
				int32_t count = stream [ now.pc++ ];
				bool named = stream [ now.pc++ ] != 0;

				if ( !vm_call ( m, count, named ) )
					return false;

				break;
			}
			case code_op::METHOD: {
				const value& name = code.constants [ stream [ now.pc++ ] ];
				int32_t count = stream [ now.pc++ ];
				bool named = stream [ now.pc++ ] != 0;
				int32_t self = m.stack.count ( ) - count - 1;
				value owner = m.stack [ self ];

				if ( owner.type == kind::MAP ) {
					int32_t at = map_find ( *owner.ref, name );

					if ( at >= 0 ) {
						m.stack [ self ] = owner.ref->items [ at ];

						if ( !vm_call ( m, count, named ) )
							return false;

						break;
					}
				}

				int32_t made = builtin_find ( name.ref->text.get ( ) );

				if ( made < 0 ) {
					base::writer text;

					text.add ( type_name ( owner ) ).add ( " has no method " ).add ( name.ref->text.get ( ) );

					return vm_fail ( m, text.get ( ) );
				}

				m.stack.insert ( self, vm_native ( m, name ) );

				if ( !vm_call ( m, count + 1, named ) )
					return false;

				break;
			}
			case code_op::RETURN: {
				value result = vm_pop ( m );
				int32_t base = now.base;

				vm_close ( m, base );
				m.frames.pop ( );
				m.stack.resize ( base > 0 ? base - 1 : 0 );
				m.stack.push ( result );
				break;
			}
			case code_op::CLOSURE: {
				int32_t index = stream [ now.pc++ ];
				const proto& inner = m.code->protos [ index ];
				value made;

				made.type = kind::FUNCTION;
				made.ref = heap_new ( *m.memory, kind::FUNCTION );
				made.ref->proto = index;

				for ( int32_t i = 0; i < inner.up_local.count ( ); i++ )
					made.ref->ups.push ( inner.up_local [ i ] ? vm_capture ( m, now.base + inner.up_index [ i ] ) : now.closure->ups [ inner.up_index [ i ] ] );

				m.stack.push ( made );
				break;
			}
			case code_op::CLOSE:
				vm_close ( m, now.base + stream [ now.pc++ ] );
				break;
			case code_op::LIST: {
				int32_t count = stream [ now.pc++ ];
				value made = make_list ( *m.memory );

				for ( int32_t i = m.stack.count ( ) - count; i < m.stack.count ( ); i++ )
					made.ref->items.push ( m.stack [ i ] );

				m.stack.resize ( m.stack.count ( ) - count );
				m.stack.push ( made );
				break;
			}
			case code_op::MAP: {
				int32_t count = stream [ now.pc++ ];
				value made = make_map ( *m.memory );

				for ( int32_t i = m.stack.count ( ) - count * 2; i < m.stack.count ( ); i += 2 )
					if ( !vm_set_index ( m, made, m.stack [ i ], m.stack [ i + 1 ] ) )
						return false;

				m.stack.resize ( m.stack.count ( ) - count * 2 );
				m.stack.push ( made );
				break;
			}
			case code_op::INDEX: {
				value key = vm_pop ( m );
				value result;

				if ( !vm_index ( m, vm_top ( m, 0 ), key, result ) )
					return false;

				vm_top ( m, 0 ) = result;
				break;
			}
			case code_op::SET_INDEX: {
				value item = vm_pop ( m );
				value key = vm_pop ( m );
				value into = vm_pop ( m );

				if ( !vm_set_index ( m, into, key, item ) )
					return false;

				m.stack.push ( item );
				break;
			}
			case code_op::MEMBER: {
				const value& name = code.constants [ stream [ now.pc++ ] ];
				value owner = vm_top ( m, 0 );

				if ( owner.type == kind::MAP ) {
					int32_t at = map_find ( *owner.ref, name );

					vm_top ( m, 0 ) = at >= 0 ? owner.ref->items [ at ] : make_none ( );
				} else if ( ( owner.type == kind::LIST || owner.type == kind::TEXT ) && ( name.ref->text.is ( "count" ) || name.ref->text.is ( "length" ) ) ) {
					vm_top ( m, 0 ) = make_int ( owner.type == kind::LIST ? owner.ref->items.count ( ) : owner.ref->text.size );
				} else {
					base::writer text;

					text.add ( type_name ( owner ) ).add ( " has no member " ).add ( name.ref->text.get ( ) );

					return vm_fail ( m, text.get ( ) );
				}

				break;
			}
			case code_op::SET_MEMBER: {
				const value& name = code.constants [ stream [ now.pc++ ] ];
				value item = vm_pop ( m );
				value into = vm_pop ( m );

				if ( into.type != kind::MAP )
					return vm_fail_with ( m, "cannot set a member of", into );

				map_put ( *into.ref, name, item );
				m.stack.push ( item );
				break;
			}
			case code_op::NEXT: {
				int32_t items = stream [ now.pc++ ];
				int32_t place = stream [ now.pc++ ];
				int32_t leave = stream [ now.pc++ ];
				value& from = m.stack [ now.base + items ];
				value& index = m.stack [ now.base + place ];
				int64_t count = 0;

				if ( from.type == kind::LIST )
					count = from.ref->items.count ( );
				else if ( from.type == kind::MAP )
					count = from.ref->keys.count ( );
				else if ( from.type == kind::TEXT )
					count = from.ref->text.size;
				else if ( from.type == kind::INT )
					count = from.whole;
				else
					return vm_fail_with ( m, "cannot loop over", from );

				if ( index.whole >= count ) {
					now.pc = leave;
					break;
				}

				int32_t at = static_cast < int32_t > ( index.whole );

				index.whole++;

				if ( from.type == kind::LIST )
					m.stack.push ( from.ref->items [ at ] );
				else if ( from.type == kind::MAP )
					m.stack.push ( from.ref->keys [ at ] );
				else if ( from.type == kind::TEXT )
					m.stack.push ( make_text ( *m.memory, from.ref->text.get ( ) + at, 1 ) );
				else
					m.stack.push ( make_int ( at ) );

				break;
			}
			default:
				return vm_fail ( m, "the script's code is damaged" );
		}
	}

	return !m.failed;
}

bool script::vm_start ( machine& m, program& code, heap& memory, object* globals ) {
	value main;

	m.code = &code;
	m.memory = &memory;
	m.globals = globals;
	m.natives = heap_new ( memory, kind::MAP );
	main.type = kind::FUNCTION;
	main.ref = heap_new ( memory, kind::FUNCTION );
	main.ref->proto = 0;
	m.stack.push ( main );

	if ( !vm_call ( m, 0, false ) )
		return false;

	return vm_run ( m );
}