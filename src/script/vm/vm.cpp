#include "script/vm/vm.h"
#include "script/builtins/builtins.h"
#include "script/py_builtins/py_builtins.h"
#include "script/js_builtins/js_builtins.h"
#include "script/js_units/js_units.h"
#include "script/js_proxy/js_proxy.h"
#include "script/py_text/py_text.h"
#include "script/py_class/py_class.h"
#include "script/py_generator/py_generator.h"
#include "script/py_set/py_set.h"
#include "script/py_bigint/py_bigint.h"
#include "script/py_bytes/py_bytes.h"
#include "script/py_extras/py_extras.h"
#include "script/jit/jit_run/jit_run.h"
#include "script/py_builtin_base/py_builtin_base.h"
#include "script/py_meta/py_meta.h"
#include "script/collect/collect.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const char* const script::error_types [ error_type_count ] = { "BaseException", "Exception", "Error", "ArithmeticError", "ZeroDivisionError", "OverflowError", "LookupError", "IndexError", "KeyError", "ValueError", "TypeError", "NameError", "UnboundLocalError", "AttributeError", "RuntimeError", "RecursionError", "NotImplementedError", "AssertionError", "StopIteration", "ImportError", "ModuleNotFoundError", "SlateError", "GeneratorExit", "StopAsyncIteration", "OSError", "TimeoutError", "FileNotFoundError", "EOFError", "FileExistsError", "UnicodeError", "UnicodeEncodeError", "UnicodeDecodeError", "MemoryError", "PermissionError", "IsADirectoryError", "NotADirectoryError", "BufferError", "SystemExit", "KeyboardInterrupt", "Warning", "UserWarning", "DeprecationWarning", "RuntimeWarning", "SyntaxError", "IndentationError", "UnicodeTranslateError", "FloatingPointError", "ConnectionError", "PendingDeprecationWarning", "SyntaxWarning", "FutureWarning", "ImportWarning", "UnicodeWarning", "BytesWarning", "ResourceWarning", "EncodingWarning", "TabError", "ChildProcessError", "BrokenPipeError", "ConnectionAbortedError", "ConnectionRefusedError", "ConnectionResetError", "InterruptedError", "ProcessLookupError", "BlockingIOError", "ReferenceError", "SystemError", "PythonFinalizationError" };

const int32_t script::error_parents [ error_type_count ] = { -1, 0, 1, 1, 3, 3, 1, 6, 6, 1, 1, 1, 11, 1, 1, 14, 14, 1, 1, 1, 19, 1, 0, 1, 1, 24, 24, 1, 24, 9, 29, 29, 1, 24, 24, 24, 1, 0, 0, 1, 39, 39, 39, 1, 43, 29, 3, 24, 39, 39, 39, 39, 39, 39, 39, 39, 44, 24, 47, 47, 47, 47, 24, 24, 24, 1, 1, 14 };

bool script::error_matches ( const char* have, const char* wanted ) {
	int32_t at = -1;

	for ( int32_t i = 0; i < error_type_count; i++ )
		if ( base::equal ( error_types [ i ], have ) )
			at = i;

	if ( at < 0 )
		return base::equal ( have, wanted ) || base::equal ( wanted, "Exception" ) || base::equal ( wanted, "BaseException" );

	while ( at >= 0 ) {
		if ( base::equal ( error_types [ at ], wanted ) )
			return true;

		at = error_parents [ at ];
	}

	return false;
}

void script::vm_locate ( machine& m, base::writer& out ) {
	for ( int32_t i = m.frames.count ( ) - 1; i >= 0; i-- ) {
		const frame& now = m.frames [ i ];
		const proto& code = m.code->protos [ now.proto ];
		int32_t at = now.at < code.lines.count ( ) ? now.at : code.lines.count ( ) - 1;
		const char* file = at >= 0 ? m.code->files [ code.file_marks [ at ] ].get ( ) : "";

		int32_t hidden_last = m.frames.count ( ) - 12;

		if ( i == m.frames.count ( ) - 1 )
			out.add ( file ).add ( ":" ).number ( at >= 0 ? code.lines [ at ] : 0 ).add ( ":" ).number ( at >= 0 ? code.columns [ at ] : 0 ).add ( ": " );
		else if ( i >= 2 && i <= hidden_last && i == hidden_last )
			out.add ( "\n  ... " ).number ( hidden_last - 1 ).add ( " more calls" );
		else if ( i >= 2 && i <= hidden_last )
			continue;
		else
			out.add ( "\n  called from " ).add ( code.name.get ( ) ).add ( " at " ).add ( file ).add ( ":" ).number ( at >= 0 ? code.lines [ at ] : 0 );
	}
}

bool script::vm_raise ( machine& m, const char* type, const char* message ) {
	if ( m.failed )
		return false;

	base::writer head;
	base::writer where;

	vm_locate ( m, where );

	int32_t cut = base::find ( where.size ( ) ? where.get ( ) : "", "\n" );

	if ( cut < 0 )
		cut = where.size ( );

	head.add ( where.size ( ) ? where.get ( ) : "", cut );

	if ( m.dialect != style::SSC && !base::equal ( type, "SlateError" ) )
		head.add ( type ).add ( message && message [ 0 ] ? ": " : "" );

	head.add ( message );

	if ( cut < where.size ( ) )
		head.add ( where.get ( ) + cut );

	m.error.clear ( );
	m.error.add ( head.get ( ) );
	m.thrown = make_error ( *m.memory, type, message );
	map_put ( *m.memory, *m.thrown.ref, "\x01#where", make_text ( *m.memory, where.size ( ) ? where.get ( ) : "", where.size ( ) ) );

	if ( m.dialect == style::PYTHON && !base::equal ( type, "StopIteration" ) && !base::equal ( type, "StopAsyncIteration" ) && !base::equal ( type, "GeneratorExit" ) )
		vm_keep_frames ( m, m.thrown );

	m.failed = true;

	return false;
}

void script::vm_keep_frames ( machine& m, const value& error ) {
	value frames = make_list ( *m.memory );
	int32_t first = m.frames.count ( ) > 100 ? m.frames.count ( ) - 100 : 0;

	frames.ref->frozen = true;

	for ( int32_t i = first; i < m.frames.count ( ); i++ ) {
		const frame& now = m.frames [ i ];
		const proto& code = m.code->protos [ now.proto ];
		int32_t at = now.at < code.lines.count ( ) ? now.at : code.lines.count ( ) - 1;
		value entry = make_list ( *m.memory );

		entry.ref->frozen = true;
		entry.ref->items.push ( make_text ( *m.memory, at >= 0 ? m.code->files [ code.file_marks [ at ] ].get ( ) : "" ) );
		entry.ref->items.push ( make_int ( at >= 0 ? code.lines [ at ] : 0 ) );
		entry.ref->items.push ( make_text ( *m.memory, code.name.get ( ) ? code.name.get ( ) : "" ) );
		frames.ref->items.push ( entry );
	}

	map_put ( *m.memory, *error.ref, "\x01#frames", frames );
}

bool script::vm_fatal ( machine& m, const char* message ) {
	vm_raise ( m, "SlateError", message );
	m.fatal = true;

	return false;
}

bool script::vm_throw ( machine& m, const value& error ) {
	if ( m.dialect == style::JAVASCRIPT && error.type != kind::ERROR ) {
		base::writer text;
		base::writer where;

		js_string ( m, error, text );
		vm_locate ( m, where );

		int32_t cut = base::find ( where.size ( ) ? where.get ( ) : "", "\n" );

		if ( cut < 0 )
			cut = where.size ( );

		m.error.clear ( );
		m.error.add ( where.size ( ) ? where.get ( ) : "", cut ).add ( "Uncaught " ).add ( text.size ( ) ? text.get ( ) : "" );

		if ( cut < where.size ( ) )
			m.error.add ( where.get ( ) + cut );

		m.thrown = error;
		m.failed = true;

		return false;
	}

	if ( error.type == kind::ERROR && m.dialect == style::JAVASCRIPT ) {
		vm_raise ( m, error.ref->held.ref->text.get ( ), error.ref->text.get ( ) );

		if ( map_find_text ( *error.ref, "\x01#where" ) < 0 )
			map_put ( *m.memory, *error.ref, "\x01#where", map_get ( *m.thrown.ref, "\x01#where" ) );

		m.thrown = error;

		return false;
	}

	if ( error.type == kind::ERROR && m.dialect == style::PYTHON ) {
		vm_raise ( m, error.ref->held.ref->text.get ( ), error.ref->text.get ( ) );

		if ( m.thrown.type == kind::ERROR && m.thrown.ref != error.ref ) {
			for ( int32_t i = 0; i < m.thrown.ref->keys.count ( ); i++ )
				if ( m.thrown.ref->keys [ i ].type == kind::TEXT && map_find_text ( *error.ref, m.thrown.ref->keys [ i ].ref->text.get ( ) ? m.thrown.ref->keys [ i ].ref->text.get ( ) : "" ) < 0 )
					map_put ( *error.ref, m.thrown.ref->keys [ i ], m.thrown.ref->items [ i ] );

			m.thrown = error;
		}

		return false;
	}

	if ( error.type == kind::ERROR )
		return vm_raise ( m, error.ref->held.ref->text.get ( ), error.ref->text.get ( ) );

	if ( m.dialect == style::PYTHON && error.type == kind::CLASS && py_is_exception ( error ) ) {
		value made;

		if ( !py_call_value ( m, error, nullptr, 0, made ) )
			return false;

		return vm_throw ( m, made );
	}

	if ( m.dialect == style::PYTHON && py_is_exception ( error ) ) {
		base::writer text;

		if ( !py_show ( m, error, text, false ) )
			return false;

		vm_raise ( m, error.ref->held.ref->text.get ( ), text.size ( ) ? text.get ( ) : "" );
		m.thrown = error;

		return false;
	}

	if ( error.type == kind::NATIVE && error.ref->native == py_base + static_cast < int32_t > ( py::EXCEPTION ) && m.dialect == style::PYTHON ) {
		value made;

		if ( !py_call_value ( m, error, nullptr, 0, made ) )
			return false;

		return vm_throw ( m, made );
	}

	if ( error.type == kind::NATIVE && error.ref->native == py_base + static_cast < int32_t > ( py::EXCEPTION ) )
		return vm_raise ( m, error.ref->text.get ( ), "" );

	if ( m.dialect == style::PYTHON )
		return vm_raise ( m, "TypeError", "exceptions must derive from BaseException" );

	base::writer text;

	text_of ( error, text );

	return vm_raise ( m, "Error", text.size ( ) ? text.get ( ) : "" );
}

bool script::vm_recover ( machine& m ) {
	if ( !m.failed || m.fatal || m.handlers.empty ( ) )
		return false;

	handler caught = m.handlers.back ( );

	m.handlers.pop ( );

	while ( m.frames.count ( ) > caught.frames ) {
		vm_close ( m, m.frames.back ( ).base );
		m.frames.pop ( );
	}

	m.stack.resize ( caught.stack );
	m.stack.push ( m.thrown );

	if ( m.dialect == style::PYTHON ) {
		handled_entry entry;

		entry.error = m.thrown;
		entry.frames = m.frames.count ( );
		entry.base = m.frames.back ( ).base;
		entry.proto = m.frames.back ( ).proto;

		if ( m.handled.count ( ) >= 64 )
			m.handled.remove_at ( 0 );

		m.handled.push ( entry );
	}

	m.frames.back ( ).pc = caught.target;
	m.failed = false;
	m.error.clear ( );

	return true;
}

bool script::vm_fail ( machine& m, const char* message ) {
	return vm_raise ( m, m.dialect == style::PYTHON ? "RuntimeError" : "Error", message );
}

bool script::vm_fail_with ( machine& m, const char* message, const value& one ) {
	base::writer text;

	text.add ( message ).add ( " " ).add ( type_name_in ( one, m.dialect ) );

	return vm_raise ( m, "TypeError", text.get ( ) );
}

bool script::vm_type_error ( machine& m, const char* python, const char* ssc ) {
	return vm_raise ( m, "TypeError", m.dialect == style::PYTHON ? python : ssc );
}

script::value script::vm_missing ( ) {
	value made;

	made.flag = true;

	return made;
}

bool script::vm_is_missing ( const value& one ) {
	return one.type == kind::NONE && one.flag;
}

script::value script::vm_native ( machine& m, const value& name ) {
	int32_t at = map_find ( *m.natives, name );

	if ( at >= 0 )
		return m.natives->items [ at ];

	value found;

	if ( m.dialect == style::PYTHON ) {
		found = py_global ( m, name.ref->text.get ( ) );
	} else if ( m.dialect == style::JAVASCRIPT ) {
		found = js_global ( m, name.ref->text.get ( ) );
	} else {
		int32_t made = builtin_find ( name.ref->text.get ( ) );

		found = made >= 0 ? builtin_value ( *m.memory, made ) : action_value ( *m.memory, name.ref->text.get ( ) );
	}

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

bool script::vm_truthy ( const machine& m, const value& one ) {
	return m.dialect == style::JAVASCRIPT ? js_truthy ( one ) : truthy ( one );
}

bool script::vm_unary ( machine& m, op how, const value& one, value& out ) {
	if ( m.dialect == style::JAVASCRIPT )
		return js_unary ( m, how, one, out );

	if ( how == op::NOT && !( m.dialect == style::PYTHON && one.type == kind::INSTANCE ) ) {
		out = make_bool ( !truthy ( one ) );

		return true;
	}

	if ( m.dialect == style::PYTHON && one.type == kind::INSTANCE ) {
		bool found = false;
		const char* name = how == op::NEGATE ? "__neg__" : how == op::BIT_NOT ? "__invert__" : how == op::NOT ? "__bool__" : "__pos__";

		if ( !py_dunder ( m, one, name, nullptr, 0, out, found ) )
			return false;

		if ( found && how == op::NOT ) {
			out = make_bool ( !truthy ( out ) );

			return true;
		}

		if ( found )
			return true;

		if ( how == op::NOT ) {
			value length;

			if ( !py_dunder ( m, one, "__len__", nullptr, 0, length, found ) )
				return false;

			out = make_bool ( found && !truthy ( length ) );

			return true;
		}

		base::writer text;

		text.add ( "bad operand type for unary " ).add ( how == op::NEGATE ? "-" : how == op::BIT_NOT ? "~" : "+" ).add ( ": '" ).add ( type_name_in ( one, m.dialect ) ).add ( "'" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	if ( one.type == kind::BIG )
		return py_big_unary ( m, how, one, out );

	if ( how == op::BIT_NOT ) {
		if ( one.type != kind::INT && one.type != kind::BOOL ) {
			base::writer text;

			text.add ( "bad operand type for unary ~: '" ).add ( type_name_in ( one, m.dialect ) ).add ( "'" );

			return vm_type_error ( m, text.get ( ), "~ needs an int" );
		}

		out = make_int ( ~( one.type == kind::BOOL ? ( one.flag ? 1 : 0 ) : one.whole ) );

		return true;
	}

	if ( !numeric ( one ) ) {
		base::writer text;

		text.add ( "bad operand type for unary " ).add ( how == op::NEGATE ? "-" : "+" ).add ( ": '" ).add ( type_name_in ( one, m.dialect ) ).add ( "'" );

		return vm_type_error ( m, text.get ( ), how == op::NEGATE ? "cannot negate that value" : "unary + needs a number" );
	}

	if ( one.type == kind::REAL ) {
		out = make_real ( how == op::NEGATE ? -one.real : one.real );

		return true;
	}

	int64_t whole = one.type == kind::BOOL ? ( one.flag ? 1 : 0 ) : one.whole;

	if ( how == op::NEGATE && whole == ( -9223372036854775807ll - 1 ) ) {
		if ( m.dialect == style::PYTHON )
			return py_big_unary ( m, how, one, out );

		return vm_raise ( m, "OverflowError", "the negated int does not fit in 64 bits" );
	}

	out = make_int ( how == op::NEGATE ? -whole : whole );

	return true;
}

bool script::vm_int_math ( machine& m, op how, int64_t a, int64_t b, value& out ) {
	int64_t made = 0;
	bool python = m.dialect == style::PYTHON;

	if ( python ) {
		bool spills = false;

		if ( how == op::ADD )
			spills = __builtin_add_overflow ( a, b, &made );
		else if ( how == op::SUBTRACT )
			spills = __builtin_sub_overflow ( a, b, &made );
		else if ( how == op::MULTIPLY )
			spills = __builtin_mul_overflow ( a, b, &made );
		else if ( how == op::FLOOR_DIVIDE )
			spills = a == ( -9223372036854775807ll - 1 ) && b == -1;
		else if ( how == op::SHIFT_LEFT )
			spills = b > 0 && a != 0 && ( b >= 63 || ( static_cast < int64_t > ( static_cast < uint64_t > ( a ) << b ) >> b ) != a );
		else if ( how == op::POWER && b > 1 && a != 0 && a != 1 && a != -1 ) {
			int64_t trial = 1;

			for ( int64_t i = 0; i < b && !spills; i++ )
				spills = __builtin_mul_overflow ( trial, a, &trial );
		}

		if ( spills ) {
			bool handled = false;

			return py_big_math ( m, how, make_int ( a ), make_int ( b ), out, handled );
		}
	}

	switch ( how ) {
		case op::ADD:
			if ( __builtin_add_overflow ( a, b, &made ) )
				return vm_raise ( m, "OverflowError", python ? "int too large for 64 bits" : "the sum does not fit in a 64-bit int" );

			break;
		case op::SUBTRACT:
			if ( __builtin_sub_overflow ( a, b, &made ) )
				return vm_raise ( m, "OverflowError", python ? "int too large for 64 bits" : "the difference does not fit in a 64-bit int" );

			break;
		case op::MULTIPLY:
			if ( __builtin_mul_overflow ( a, b, &made ) )
				return vm_raise ( m, "OverflowError", python ? "int too large for 64 bits" : "the product does not fit in a 64-bit int" );

			break;
		case op::DIVIDE:
			if ( python ) {
				if ( b == 0 )
					return vm_raise ( m, "ZeroDivisionError", "division by zero" );

				out = make_real ( static_cast < double > ( a ) / static_cast < double > ( b ) );

				return true;
			}

			if ( b == 0 )
				return vm_raise ( m, "ZeroDivisionError", "division by zero" );

			if ( a == ( -9223372036854775807ll - 1 ) && b == -1 )
				return vm_raise ( m, "OverflowError", "the quotient does not fit in a 64-bit int" );

			made = a / b;
			break;
		case op::FLOOR_DIVIDE:
			if ( b == 0 )
				return vm_raise ( m, "ZeroDivisionError", "division by zero" );

			if ( a == ( -9223372036854775807ll - 1 ) && b == -1 )
				return vm_raise ( m, "OverflowError", "int too large for 64 bits" );

			made = a / b;

			if ( ( a % b != 0 ) && ( ( a < 0 ) != ( b < 0 ) ) )
				made--;

			break;
		case op::REMAINDER:
			if ( b == 0 )
				return vm_raise ( m, "ZeroDivisionError", python ? "division by zero" : "remainder by zero" );

			made = b == -1 ? 0 : a % b;

			if ( python && made != 0 && ( ( made < 0 ) != ( b < 0 ) ) )
				made += b;

			break;
		case op::POWER:
			if ( b < 0 ) {
				if ( a == 0 )
					return vm_raise ( m, "ZeroDivisionError", "0.0 cannot be raised to a negative power" );

				out = make_real ( base::power_exact ( static_cast < double > ( a ), static_cast < double > ( b ) ) );

				return true;
			}

			made = 1;

			for ( int64_t i = 0; i < b; i++ ) {
				if ( __builtin_mul_overflow ( made, a, &made ) )
					return vm_raise ( m, "OverflowError", python ? "int too large for 64 bits" : "the power does not fit in a 64-bit int" );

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
			if ( b < 0 )
				return vm_raise ( m, "ValueError", "negative shift count" );

			made = b >= 64 ? 0 : static_cast < int64_t > ( static_cast < uint64_t > ( a ) << b );
			break;
		case op::SHIFT_RIGHT:
			if ( b < 0 )
				return vm_raise ( m, "ValueError", "negative shift count" );

			made = b >= 64 ? ( a < 0 ? -1 : 0 ) : a >> b;
			break;
		default:
			return vm_fail ( m, "unknown operator" );
	}

	out = make_int ( made );

	return true;
}

bool script::vm_contains ( machine& m, const value& where, const value& item, bool& out ) {
	out = false;

	if ( where.type == kind::LIST ) {
		for ( const value& each : where.ref->items )
			if ( same ( each, item ) )
				out = true;

		return true;
	}

	if ( where.type == kind::MAP ) {
		int32_t at = map_find ( *where.ref, item );

		if ( m.dialect == style::PYTHON && !py_map_find ( m, *where.ref, item, at ) )
			return false;

		out = at >= 0;

		return true;
	}

	if ( where.type == kind::BYTES )
		return py_bytes_contains ( m, where, item, out );

	if ( where.type == kind::TEXT ) {
		if ( item.type != kind::TEXT ) {
			base::writer text;

			text.add ( "'in <string>' requires string as left operand, not " ).add ( type_name_in ( item, m.dialect ) );

			return vm_raise ( m, "TypeError", text.get ( ) );
		}

		out = base::find ( where.ref->text.get ( ) ? where.ref->text.get ( ) : "", item.ref->text.get ( ) ? item.ref->text.get ( ) : "" ) >= 0;

		return true;
	}

	base::writer text;

	text.add ( "argument of type '" ).add ( type_name_in ( where, m.dialect ) ).add ( "' is not iterable" );

	return vm_raise ( m, "TypeError", text.get ( ) );
}

bool script::vm_binary ( machine& m, op how, const value& a, const value& b, value& out ) {
	const char* names [ 33 ] = { "", "+", "-", "*", "/", "%", "**", "-", "!", "~", "&", "|", "^", "<<", ">>", "==", "!=", "<", "<=", ">", ">=", "//", "in", "not in", "is", "is not", "===", "!==", "instanceof", "in", "typeof", "void", ">>>" };
	bool python = m.dialect == style::PYTHON;

	if ( m.dialect == style::JAVASCRIPT )
		return js_binary ( m, how, a, b, out );

	if ( python && ( a.type == kind::INSTANCE || b.type == kind::INSTANCE || py_meta_ready ( a ) || py_meta_ready ( b ) ) ) {
		bool handled = false;

		if ( !py_binary_dunder ( m, how, a, b, out, handled ) )
			return false;

		if ( handled )
			return true;
	}

	if ( python && ( a.type == kind::BYTES || b.type == kind::BYTES ) ) {
		bool handled = false;

		if ( !py_bytes_binary ( m, how, a, b, out, handled ) )
			return false;

		if ( handled )
			return true;
	}

	if ( python && ( how == op::EQUAL || how == op::NOT_EQUAL ) && a.type == kind::MAP && b.type == kind::MAP && value_is_set ( a ) == value_is_set ( b ) ) {
		bool objects = false;

		for ( const value& each : a.ref->keys )
			objects = objects || py_holds_instance ( each );

		if ( objects ) {
			bool equal = a.ref->keys.count ( ) == b.ref->keys.count ( );

			for ( int32_t i = 0; equal && i < a.ref->keys.count ( ); i++ ) {
				int32_t at = -1;

				if ( !py_map_find ( m, *b.ref, a.ref->keys [ i ], at ) )
					return false;

				equal = at >= 0;

				if ( equal && !value_is_set ( a ) && !py_key_equal ( m, a.ref->items [ i ], b.ref->items [ at ], equal ) )
					return false;
			}

			out = make_bool ( equal == ( how == op::EQUAL ) );

			return true;
		}
	}

	if ( python && how == op::REMAINDER && a.type == kind::TEXT )
		return py_percent ( m, a, b, out );

	bool wide_int = ( a.type == kind::INT && b.type == kind::REAL && ( a.whole > 9007199254740992ll || a.whole < -9007199254740992ll ) ) || ( b.type == kind::INT && a.type == kind::REAL && ( b.whole > 9007199254740992ll || b.whole < -9007199254740992ll ) );
	bool ordering = how == op::EQUAL || how == op::NOT_EQUAL || how == op::LESS || how == op::LESS_EQUAL || how == op::GREATER || how == op::GREATER_EQUAL;

	if ( python && wide_int && ordering ) {
		const value& whole = a.type == kind::INT ? a : b;
		int32_t order = py_big_real_order ( whole, a.type == kind::REAL ? a.real : b.real );

		if ( order != 2 && a.type != kind::INT )
			order = -order;

		out = make_bool ( order == 2 ? how == op::NOT_EQUAL : how == op::EQUAL ? order == 0 : how == op::NOT_EQUAL ? order != 0 : how == op::LESS ? order < 0 : how == op::LESS_EQUAL ? order <= 0 : how == op::GREATER ? order > 0 : order >= 0 );

		return true;
	}

	if ( python && ( a.type == kind::BIG || b.type == kind::BIG ) ) {
		bool handled = false;

		if ( !py_big_binary ( m, how, a, b, out, handled ) )
			return false;

		if ( handled )
			return true;
	}

	if ( python && value_is_set ( a ) && value_is_set ( b ) ) {
		bool handled = false;

		if ( !py_set_binary ( m, how, a, b, out, handled ) )
			return false;

		if ( handled )
			return true;
	}

	bool a_type = ( a.type == kind::NATIVE && a.ref->role == value_role_type ) || ( a.type == kind::CLASS && a.ref->role != value_role_module );
	bool b_type = ( b.type == kind::NATIVE && b.ref->role == value_role_type ) || ( b.type == kind::CLASS && b.ref->role != value_role_module );

	if ( python && how == op::BIT_OR && ( a_type || b_type ) && ( a_type || a.type == kind::NONE ) && ( b_type || b.type == kind::NONE ) ) {
		value given [ 2 ] = { a, b };

		return py_call_value ( m, map_get ( *m.globals, "__union__" ), given, 2, out );
	}

	if ( python && how == op::BIT_OR && a.type == kind::MAP && b.type == kind::MAP && !value_is_set ( a ) && !value_is_set ( b ) ) {
		out = make_map ( *m.memory );
		out.ref->keys = a.ref->keys;
		out.ref->items = a.ref->items;
		out.ref->keyed = a.ref->keyed;

		for ( int32_t i = 0; i < b.ref->keys.count ( ); i++ ) {
			value into = out;

			if ( !vm_set_index ( m, into, b.ref->keys [ i ], b.ref->items [ i ] ) )
				return false;
		}

		return true;
	}

	if ( how == op::EQUAL || how == op::NOT_EQUAL ) {
		out = make_bool ( same ( a, b ) == ( how == op::EQUAL ) );

		return true;
	}

	if ( how == op::IS || how == op::IS_NOT ) {
		bool identical = a.type == b.type && ( a.ref ? a.ref == b.ref || same_native ( a, b ) : same ( a, b ) );

		out = make_bool ( identical == ( how == op::IS ) );

		return true;
	}

	if ( how == op::IN || how == op::NOT_IN ) {
		bool found = false;

		if ( !vm_contains ( m, b, a, found ) )
			return false;

		out = make_bool ( found == ( how == op::IN ) );

		return true;
	}

	if ( how == op::LESS || how == op::LESS_EQUAL || how == op::GREATER || how == op::GREATER_EQUAL ) {
		bool numbers = numeric ( a ) && numeric ( b );
		bool texts = a.type == kind::TEXT && b.type == kind::TEXT;
		bool lists = python && a.type == kind::LIST && b.type == kind::LIST;

		if ( !numbers && !texts && !lists ) {
			base::writer text;

			if ( python )
				text.add ( "'" ).add ( names [ static_cast < int32_t > ( how ) ] ).add ( "' not supported between instances of '" ).add ( type_name_in ( a, m.dialect ) ).add ( "' and '" ).add ( type_name_in ( b, m.dialect ) ).add ( "'" );
			else
				text.add ( "cannot compare " ).add ( type_name ( a ) ).add ( " with " ).add ( type_name ( b ) );

			return vm_raise ( m, "TypeError", text.get ( ) );
		}

		int32_t order = 0;

		if ( lists ) {
			int32_t count = base::least ( a.ref->items.count ( ), b.ref->items.count ( ) );

			for ( int32_t i = 0; i < count && order == 0; i++ ) {
				if ( same ( a.ref->items [ i ], b.ref->items [ i ] ) )
					continue;

				value less;

				if ( !vm_binary ( m, op::LESS, a.ref->items [ i ], b.ref->items [ i ], less ) )
					return false;

				order = less.flag ? -1 : 1;
			}

			if ( order == 0 )
				order = a.ref->items.count ( ) < b.ref->items.count ( ) ? -1 : a.ref->items.count ( ) > b.ref->items.count ( ) ? 1 : 0;
		} else {
			order = value_order ( a, b );
		}

		out = make_bool ( how == op::LESS ? order < 0 : how == op::LESS_EQUAL ? order <= 0 : how == op::GREATER ? order > 0 : order >= 0 );

		return true;
	}

	if ( how == op::ADD && ( a.type == kind::TEXT || b.type == kind::TEXT ) ) {
		if ( python && ( a.type != kind::TEXT || b.type != kind::TEXT ) ) {
			base::writer text;

			if ( a.type == kind::TEXT )
				text.add ( "can only concatenate str (not \"" ).add ( type_name_in ( b, m.dialect ) ).add ( "\") to str" );
			else
				text.add ( "unsupported operand type(s) for +: '" ).add ( type_name_in ( a, m.dialect ) ).add ( "' and 'str'" );

			return vm_raise ( m, "TypeError", text.get ( ) );
		}

		base::writer text;

		text_of ( a, text );
		text_of ( b, text );
		out = make_text ( *m.memory, text.size ( ) ? text.get ( ) : "", text.size ( ) );

		return true;
	}

	if ( how == op::ADD && a.type == kind::LIST && b.type == kind::LIST ) {
		if ( a.ref->frozen != b.ref->frozen )
			return vm_raise ( m, "TypeError", a.ref->frozen ? "can only concatenate tuple (not \"list\") to tuple" : "can only concatenate list (not \"tuple\") to list" );

		out = make_list ( *m.memory );
		out.ref->frozen = a.ref->frozen;

		for ( const value& each : a.ref->items )
			out.ref->items.push ( each );

		for ( const value& each : b.ref->items )
			out.ref->items.push ( each );

		return true;
	}

	if ( how == op::MULTIPLY && ( a.type == kind::TEXT || a.type == kind::LIST || b.type == kind::TEXT || b.type == kind::LIST ) && ( a.type == kind::INT || b.type == kind::INT ) ) {
		const value& item = a.type == kind::INT ? b : a;
		int64_t times = a.type == kind::INT ? a.whole : b.whole;

		if ( times < 0 )
			times = 0;

		if ( times > 100000000 )
			return vm_raise ( m, "MemoryError", "the repeat count is too large" );

		if ( item.type == kind::TEXT ) {
			base::writer text;

			for ( int64_t i = 0; i < times; i++ )
				text.add ( item.ref->text.get ( ), item.ref->text.size );

			out = make_text ( *m.memory, text.size ( ) ? text.get ( ) : "", text.size ( ) );
		} else {
			out = make_list ( *m.memory );
			out.ref->frozen = item.ref->frozen;

			for ( int64_t i = 0; i < times; i++ )
				for ( const value& each : item.ref->items )
					out.ref->items.push ( each );
		}

		return true;
	}

	if ( !numeric ( a ) || !numeric ( b ) ) {
		base::writer text;

		if ( python )
			text.add ( "unsupported operand type(s) for " ).add ( names [ static_cast < int32_t > ( how ) ] ).add ( ": '" ).add ( type_name_in ( a, m.dialect ) ).add ( "' and '" ).add ( type_name_in ( b, m.dialect ) ).add ( "'" );
		else
			text.add ( "cannot use " ).add ( names [ static_cast < int32_t > ( how ) ] ).add ( " on " ).add ( type_name ( a ) ).add ( " and " ).add ( type_name ( b ) );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	bool whole = a.type != kind::REAL && b.type != kind::REAL;

	if ( whole || how == op::BIT_AND || how == op::BIT_OR || how == op::BIT_XOR || how == op::SHIFT_LEFT || how == op::SHIFT_RIGHT ) {
		if ( !whole ) {
			base::writer text;

			text.add ( "unsupported operand type(s) for " ).add ( names [ static_cast < int32_t > ( how ) ] ).add ( ": '" ).add ( type_name_in ( a, m.dialect ) ).add ( "' and '" ).add ( type_name_in ( b, m.dialect ) ).add ( "'" );

			return vm_type_error ( m, text.get ( ), "bit operators need ints" );
		}

		int64_t left = a.type == kind::BOOL ? ( a.flag ? 1 : 0 ) : a.whole;
		int64_t right = b.type == kind::BOOL ? ( b.flag ? 1 : 0 ) : b.whole;

		if ( python && a.type == kind::BOOL && b.type == kind::BOOL && ( how == op::BIT_AND || how == op::BIT_OR || how == op::BIT_XOR ) ) {
			out = make_bool ( how == op::BIT_AND ? ( left & right ) != 0 : how == op::BIT_OR ? ( left | right ) != 0 : ( left ^ right ) != 0 );

			return true;
		}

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
				return vm_raise ( m, "ZeroDivisionError", "division by zero" );

			out = make_real ( left / right );
			break;
		case op::FLOOR_DIVIDE:
			if ( right == 0.0 )
				return vm_raise ( m, "ZeroDivisionError", "division by zero" );

			out = make_real ( base::floor_wide ( left / right ) );
			break;
		case op::REMAINDER: {
			if ( right == 0.0 )
				return vm_raise ( m, "ZeroDivisionError", python ? "division by zero" : "remainder by zero" );

			double rest = real_mod ( left, right );

			if ( python && rest != 0.0 && ( ( rest < 0.0 ) != ( right < 0.0 ) ) )
				rest += right;

			out = make_real ( rest );
			break;
		}
		case op::POWER:
			if ( left == 0.0 && right < 0.0 )
				return vm_raise ( m, "ZeroDivisionError", "0.0 cannot be raised to a negative power" );

			out = make_real ( base::power_exact ( left, right ) );
			break;
		default:
			return vm_fail ( m, "unknown operator" );
	}

	return true;
}

bool script::vm_index ( machine& m, const value& from, const value& key, value& out ) {
	bool python = m.dialect == style::PYTHON;

	if ( m.dialect == style::JAVASCRIPT )
		return js_get ( m, from, key, out );

	if ( python && from.type == kind::CLASS && from.ref->role != value_role_module ) {
		value hook;
		bool found = false;

		if ( py_class_find ( from, "__class_getitem__", hook ) && hook.type == kind::FUNCTION ) {
			value given [ 2 ] = { from, key };

			return py_call_value ( m, hook, given, 2, out );
		}

		if ( !py_dunder ( m, from, "__getitem__", &key, 1, out, found ) )
			return false;

		if ( found )
			return true;

		base::writer text;

		text.add ( "type '" ).add ( from.ref->text.get ( ) ? from.ref->text.get ( ) : "" ).add ( "' is not subscriptable" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	if ( python && from.type == kind::NATIVE && from.ref->role == value_role_type ) {
		value given [ 2 ] = { from, key };

		return py_call_value ( m, map_get ( *m.globals, "__generic_alias__" ), given, 2, out );
	}

	if ( python && from.type == kind::INSTANCE ) {
		bool found = false;

		if ( !py_dunder ( m, from, "__getitem__", &key, 1, out, found ) )
			return false;

		if ( found )
			return true;

		base::writer text;

		text.add ( "'" ).add ( type_name_in ( from, m.dialect ) ).add ( "' object is not subscriptable" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	if ( from.type == kind::MAP ) {
		int32_t at = map_find ( *from.ref, key );

		if ( python && !py_map_find ( m, *from.ref, key, at ) )
			return false;

		if ( at < 0 && python ) {
			base::writer text;

			py_repr ( key, text );

			return vm_raise ( m, "KeyError", text.get ( ) );
		}

		out = at >= 0 ? from.ref->items [ at ] : make_none ( );

		return true;
	}

	if ( python && key.type == kind::INSTANCE && key.ref->held.ref && key.ref->held.ref->text.is ( "slice" ) && ( from.type == kind::LIST || from.type == kind::TEXT || from.type == kind::BYTES ) ) {
		value parts [ 4 ] = { from, make_none ( ), make_none ( ), make_none ( ) };
		const char* names [ 3 ] = { "start", "stop", "step" };
		py_args given;

		for ( int32_t i = 0; i < 3; i++ ) {
			int32_t at = map_find_text ( *key.ref, names [ i ] );

			if ( at >= 0 )
				parts [ i + 1 ] = key.ref->items [ at ];
		}

		given.items = parts;
		given.count = 4;

		return py_slice_value ( m, given, out );
	}

	if ( python && from.type == kind::BYTES )
		return py_bytes_index ( m, from, key, out );

	if ( from.type != kind::LIST && from.type != kind::TEXT ) {
		base::writer text;

		text.add ( "'" ).add ( type_name_in ( from, m.dialect ) ).add ( "' object is not subscriptable" );

		return vm_type_error ( m, text.get ( ), "that value cannot be indexed" );
	}

	if ( key.type != kind::INT && !( python && key.type == kind::BOOL ) ) {
		base::writer text;

		if ( from.type == kind::TEXT )
			text.add ( "string indices must be integers, not '" ).add ( type_name_in ( key, m.dialect ) ).add ( "'" );
		else
			text.add ( from.ref->frozen ? "tuple" : "list" ).add ( " indices must be integers or slices, not " ).add ( type_name_in ( key, m.dialect ) );

		return vm_type_error ( m, text.get ( ), "a list or text index must be an int" );
	}

	const char* bytes = from.type == kind::TEXT && from.ref->text.get ( ) ? from.ref->text.get ( ) : "";
	bool points = python && from.type == kind::TEXT && !py_text_plain ( bytes, from.ref->text.size );
	int64_t count = from.type == kind::LIST ? from.ref->items.count ( ) : points ? py_points ( bytes, from.ref->text.size ) : from.ref->text.size;
	int64_t place = key.type == kind::BOOL ? ( key.flag ? 1 : 0 ) : key.whole;
	int64_t at = place < 0 ? place + count : place;

	if ( at < 0 || at >= count ) {
		base::writer text;

		if ( python )
			text.add ( from.type == kind::TEXT ? "string" : from.ref->frozen ? "tuple" : "list" ).add ( " index out of range" );
		else
			text.add ( "index " ).number ( place ).add ( " is outside the " ).add ( type_name ( from ) ).add ( " of " ).number ( count );

		return vm_raise ( m, "IndexError", text.get ( ) );
	}

	if ( from.type == kind::LIST ) {
		out = from.ref->items [ static_cast < int32_t > ( at ) ];
	} else if ( points ) {
		int32_t byte = py_point_byte ( bytes, from.ref->text.size, at );

		out = make_text ( *m.memory, bytes + byte, py_point_length ( bytes, from.ref->text.size, byte ) );
	} else {
		out = make_text ( *m.memory, bytes + at, 1 );
	}

	return true;
}

bool script::vm_set_index ( machine& m, value& into, const value& key, const value& item ) {
	bool python = m.dialect == style::PYTHON;

	if ( m.dialect == style::JAVASCRIPT )
		return js_set ( m, into, key, item );

	if ( python && into.type == kind::INSTANCE ) {
		value pair [ 2 ] = { key, item };
		value ignored;
		bool found = false;
		value self = into;

		if ( !py_dunder ( m, self, "__setitem__", pair, 2, ignored, found ) )
			return false;

		if ( found )
			return true;

		base::writer text;

		text.add ( "'" ).add ( type_name_in ( self, m.dialect ) ).add ( "' object does not support item assignment" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	if ( python && into.type == kind::BYTES )
		return py_bytes_store ( m, into, key, item );

	if ( into.type == kind::MAP && python && py_holds_instance ( key ) ) {
		int32_t at = -1;

		if ( !py_map_find ( m, *into.ref, key, at ) )
			return false;

		if ( at >= 0 )
			into.ref->items [ at ] = item;
		else
			map_put ( *into.ref, key, item );

		return true;
	}

	if ( into.type == kind::MAP ) {
		bool identity = python && ( key.type == kind::FUNCTION || key.type == kind::NATIVE || key.type == kind::CLASS || key.type == kind::GENERATOR || key.type == kind::ERROR || key.type == kind::ACCESSOR );

		if ( !identity && key.type != kind::TEXT && key.type != kind::INT && key.type != kind::BIG && key.type != kind::REAL && key.type != kind::BOOL && key.type != kind::NONE && !( key.type == kind::LIST && key.ref->frozen ) && !( value_is_set ( key ) && key.ref->frozen ) && !( key.type == kind::BYTES && key.ref->frozen ) ) {
			base::writer text;

			text.add ( "unhashable type: '" ).add ( type_name_in ( key, m.dialect ) ).add ( "'" );

			return vm_type_error ( m, text.get ( ), "a map key must be text, a number or a bool" );
		}

		map_put ( *into.ref, key, item );

		return true;
	}

	if ( into.type != kind::LIST || into.ref->frozen ) {
		base::writer text;

		text.add ( "'" ).add ( type_name_in ( into, m.dialect ) ).add ( "' object does not support item assignment" );

		return vm_type_error ( m, text.get ( ), "cannot set an index of that value" );
	}

	if ( key.type != kind::INT ) {
		base::writer text;

		text.add ( "list indices must be integers or slices, not " ).add ( type_name_in ( key, m.dialect ) );

		return vm_type_error ( m, text.get ( ), "a list index must be an int" );
	}

	int64_t count = into.ref->items.count ( );
	int64_t at = key.whole < 0 ? key.whole + count : key.whole;

	if ( at < 0 || at >= count ) {
		base::writer text;

		if ( python )
			text.add ( "list assignment index out of range" );
		else
			text.add ( "index " ).number ( key.whole ).add ( " is outside the list of " ).number ( count ).add ( "; use push to add" );

		return vm_raise ( m, "IndexError", text.get ( ) );
	}

	into.ref->items [ static_cast < int32_t > ( at ) ] = item;

	return true;
}

bool script::vm_member ( machine& m, const value& owner, const value& name, value& out ) {
	const char* member = name.ref->text.get ( );

	if ( m.dialect == style::JAVASCRIPT )
		return js_get ( m, owner, name, out );

	if ( owner.type == kind::NATIVE && owner.ref->native == -3 ) {
		if ( py_module_member ( m, owner.ref->text.get ( ), member, out ) )
			return true;

		base::writer text;

		text.add ( "module '" ).add ( owner.ref->text.get ( ) ).add ( "' has no attribute '" ).add ( member ).add ( "'" );

		return vm_raise ( m, "AttributeError", text.get ( ) );
	}

	if ( owner.type == kind::MAP && m.dialect != style::PYTHON ) {
		int32_t at = map_find ( *owner.ref, name );

		out = at >= 0 ? owner.ref->items [ at ] : make_none ( );

		return true;
	}

	if ( m.dialect == style::PYTHON && ( owner.type == kind::INSTANCE || owner.type == kind::CLASS || owner.type == kind::NATIVE || owner.type == kind::FUNCTION || owner.type == kind::TEXT || owner.type == kind::LIST || owner.type == kind::MAP || owner.type == kind::GENERATOR || owner.type == kind::INT || owner.type == kind::BIG || owner.type == kind::BOOL || owner.type == kind::REAL || owner.type == kind::BYTES ) ) {
		bool found = false;

		if ( !py_attribute ( m, owner, member, out, found ) )
			return false;

		if ( found )
			return true;

		if ( owner.type != kind::CLASS && base::equal ( member, "__class__" ) )
			return py_call_value ( m, py_native ( *m.memory, py::TYPE, "type" ), &owner, 1, out );

		if ( owner.type == kind::CLASS ) {
			base::writer text;

			text.add ( "type object '" ).add ( owner.ref->text.get ( ) ).add ( "' has no attribute '" ).add ( member ).add ( "'" );

			return vm_raise ( m, "AttributeError", text.get ( ) );
		}
	}

	if ( owner.type == kind::ERROR && m.dialect == style::PYTHON && base::equal ( member, "args" ) ) {
		int32_t kept = map_find_text ( *owner.ref, "\x01#args" );

		if ( kept >= 0 ) {
			out = owner.ref->items [ kept ];

			return true;
		}

		out = make_list ( *m.memory );
		out.ref->frozen = true;
		out.ref->items.push ( make_text ( *m.memory, owner.ref->text.get ( ) ? owner.ref->text.get ( ) : "" ) );

		return true;
	}

	if ( owner.type == kind::ERROR && m.dialect == style::PYTHON && base::equal ( member, "__class__" ) )
		return py_call_value ( m, py_native ( *m.memory, py::TYPE, "type" ), &owner, 1, out );

	if ( owner.type == kind::ERROR && m.dialect == style::PYTHON && ( base::equal ( member, "__cause__" ) || base::equal ( member, "__context__" ) || base::equal ( member, "__suppress_context__" ) ) ) {
		int32_t at = map_find_text ( *owner.ref, member );

		out = at >= 0 ? owner.ref->items [ at ] : base::equal ( member, "__suppress_context__" ) ? make_bool ( false ) : make_none ( );

		return true;
	}

	if ( owner.type == kind::ERROR && m.dialect == style::PYTHON && base::equal ( member, "__traceback__" ) ) {
		int32_t at = map_find_text ( *owner.ref, "\x01#frames" );

		out = at >= 0 ? owner.ref->items [ at ] : make_none ( );

		return true;
	}

	if ( owner.type == kind::ERROR && m.dialect == style::PYTHON && member [ 0 ] != '\x01' ) {
		int32_t at = map_find_text ( *owner.ref, member );

		if ( at >= 0 ) {
			out = owner.ref->items [ at ];

			return true;
		}

		if ( base::equal ( member, "value" ) && owner.ref->held.type == kind::TEXT && owner.ref->held.ref->text.is ( "StopIteration" ) ) {
			out = make_none ( );

			return true;
		}
	}

	if ( m.dialect != style::PYTHON && ( owner.type == kind::LIST || owner.type == kind::TEXT ) && ( base::equal ( member, "count" ) || base::equal ( member, "length" ) ) ) {
		out = make_int ( owner.type == kind::LIST ? owner.ref->items.count ( ) : owner.ref->text.size );

		return true;
	}

	if ( m.dialect != style::PYTHON && owner.type == kind::ERROR ) {
		out = base::equal ( member, "message" ) ? make_text ( *m.memory, owner.ref->text.get ( ) ? owner.ref->text.get ( ) : "" ) : base::equal ( member, "type" ) ? owner.ref->held : make_none ( );

		return true;
	}

	base::writer text;

	if ( m.dialect == style::PYTHON )
		text.add ( "'" ).add ( type_name_in ( owner, m.dialect ) ).add ( "' object has no attribute '" ).add ( member ).add ( "'" );
	else
		text.add ( type_name ( owner ) ).add ( " has no member " ).add ( member );

	return vm_raise ( m, m.dialect == style::PYTHON ? "AttributeError" : "Error", text.get ( ) );
}

bool script::vm_arrange ( machine& m, const proto& callee, int32_t base, int32_t& count, bool named ) {
	bool python = m.dialect == style::PYTHON;

	if ( m.dialect == style::JAVASCRIPT ) {
		base::list < value > placed;
		int32_t fixed = callee.rest ? callee.params - 1 : callee.params;

		for ( int32_t i = 0; i < fixed; i++ )
			placed.push ( i < count ? m.stack [ base + i ] : vm_missing ( ) );

		if ( callee.rest ) {
			value extra = make_list ( *m.memory );

			for ( int32_t i = fixed; i < count; i++ )
				extra.ref->items.push ( m.stack [ base + i ] );

			placed.push ( extra );
		}

		m.stack.resize ( base );

		for ( const value& each : placed )
			m.stack.push ( each );

		count = callee.params;

		return true;
	}
	int32_t positional = named ? count - 1 : count;
	int32_t fixed = callee.keyword_from >= 0 ? callee.keyword_from : callee.params;
	base::list < value > placed;

	for ( int32_t i = 0; i < callee.params; i++ )
		placed.push ( i < positional && i < fixed ? m.stack [ base + i ] : vm_missing ( ) );

	if ( callee.star_at >= 0 ) {
		value extra = make_list ( *m.memory );

		extra.ref->frozen = true;

		for ( int32_t i = fixed; i < positional; i++ )
			extra.ref->items.push ( m.stack [ base + i ] );

		placed [ callee.star_at ] = extra;
	}

	value spare = make_none ( );

	if ( callee.keywords_at >= 0 ) {
		spare = make_map ( *m.memory );
		placed [ callee.keywords_at ] = spare;
	}

	if ( positional > fixed && callee.star_at < 0 ) {
		base::writer text;

		if ( python )
			text.add ( callee.name.get ( ) ).add ( "() takes " ).number ( fixed ).add ( fixed == 1 ? " positional argument but " : " positional arguments but " ).number ( positional ).add ( positional == 1 ? " was given" : " were given" );
		else
			text.add ( callee.name.get ( ) ).add ( " takes " ).number ( fixed ).add ( fixed == 1 ? " argument, not " : " arguments, not " ).number ( positional );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	if ( named ) {
		value names = m.stack [ base + count - 1 ];

		for ( int32_t k = 0; k < names.ref->keys.count ( ); k++ ) {
			const value& key = names.ref->keys [ k ];
			int32_t found = -1;

			for ( int32_t i = 0; i < callee.params; i++ )
				if ( i != callee.star_at && i != callee.keywords_at && callee.param_names [ i ].is ( key.ref->text.get ( ) ) )
					found = i;

			if ( found < 0 && callee.keywords_at >= 0 ) {
				map_put ( *spare.ref, key, names.ref->items [ k ] );
				continue;
			}

			if ( found < 0 || !vm_is_missing ( placed [ found ] ) ) {
				base::writer text;

				if ( python )
					text.add ( callee.name.get ( ) ).add ( found < 0 ? "() got an unexpected keyword argument '" : "() got multiple values for argument '" ).add ( key.ref->text.get ( ) ).add ( "'" );
				else
					text.add ( callee.name.get ( ) ).add ( found < 0 ? " has no parameter named " : " got two values for " ).add ( key.ref->text.get ( ) );

				return vm_raise ( m, "TypeError", text.get ( ) );
			}

			placed [ found ] = names.ref->items [ k ];
		}
	}

	int32_t lacking = 0;
	base::writer which;

	for ( int32_t i = 0; i < callee.required && i < callee.params; i++ ) {
		if ( !vm_is_missing ( placed [ i ] ) )
			continue;

		if ( lacking > 0 )
			which.add ( " and " );

		which.add ( "'" ).add ( callee.param_names [ i ].get ( ) ).add ( "'" );
		lacking++;
	}

	if ( lacking > 0 ) {
		base::writer text;

		text.add ( callee.name.get ( ) ).add ( "() missing " ).number ( lacking ).add ( lacking == 1 ? " required positional argument: " : " required positional arguments: " ).add ( which.get ( ) );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	m.stack.resize ( base );

	for ( const value& each : placed )
		m.stack.push ( each );

	count = callee.params;

	return true;
}

bool script::vm_call ( machine& m, int32_t count, bool named, bool receiver ) {
	int32_t base = m.stack.count ( ) - count;
	value callee = m.stack [ base - 1 ];

	if ( callee.type == kind::NATIVE && callee.ref->native != -3 ) {
		value result;
		bool done = false;

		if ( callee.ref->bound && m.dialect == style::PYTHON ) {
			m.stack.insert ( base, callee.ref->held );
			count++;
		}

		m.named_native = named;

		if ( receiver && callee.ref->native < js_base ) {
			m.stack.remove_at ( base );
			count--;
		}

		if ( callee.ref->native >= js_base )
			done = js_call ( m, callee.ref->native - js_base, callee.ref->text.get ( ), m.stack.data ( ) + base + ( receiver ? 1 : 0 ), count - ( receiver ? 1 : 0 ), result );
		else if ( callee.ref->native >= py_base )
			done = py_call ( m, callee.ref->native - py_base, callee.ref->text.get ( ), m.stack.data ( ) + base, count, result );
		else if ( callee.ref->native >= 0 )
			done = builtin_call ( m, callee.ref->native, m.stack.data ( ) + base, count, result );
		else
			done = call_action ( m, callee.ref->text.get ( ), m.stack.data ( ) + base, count, result );

		m.named_native = false;

		if ( !done )
			return false;

		m.stack.resize ( base - 1 );
		m.stack.push ( result );

		return true;
	}

	if ( callee.type == kind::CLASS && m.dialect == style::PYTHON )
		return py_instantiate ( m, base, count, named );

	if ( callee.type == kind::INSTANCE && m.dialect == style::PYTHON && callee.ref->role != py_role_super ) {
		value method;

		if ( py_class_find ( callee.ref->held, "__call__", method ) && method.type == kind::FUNCTION ) {
			m.stack [ base - 1 ] = method;
			m.stack.insert ( base, callee );

			return vm_call ( m, count + 1, named );
		}
	}

	if ( callee.type == kind::FUNCTION && callee.ref->bound ) {
		if ( m.dialect == style::JAVASCRIPT && receiver ) {
			m.stack [ base ] = callee.ref->held;
		} else {
			m.stack.insert ( base, callee.ref->held );
			count++;
		}

		receiver = receiver || m.dialect == style::JAVASCRIPT;
	}

	if ( m.dialect == style::JAVASCRIPT && js_is_proxy ( callee ) ) {
		if ( !js_proxy_callable ( callee ) ) {
			base::writer text;

			js_string ( m, callee, text );
			text.add ( " is not a function" );

			return vm_raise ( m, "TypeError", text.get ( ) );
		}

		return js_proxy_enter ( m, base, count, receiver, false );
	}

	if ( callee.type != kind::FUNCTION ) {
		base::writer text;

		if ( m.dialect == style::JAVASCRIPT ) {
			js_string ( m, callee, text );
			text.add ( " is not a function" );

			return vm_raise ( m, "TypeError", text.get ( ) );
		}

		text.add ( "'" ).add ( type_name_in ( callee, m.dialect ) ).add ( "' object is not callable" );

		return vm_type_error ( m, text.get ( ), "that value cannot be called" );
	}

	if ( m.frames.count ( ) >= call_limit ) {
		if ( m.dialect == style::JAVASCRIPT )
			return vm_raise ( m, "RangeError", "Maximum call stack size exceeded" );

		return vm_raise ( m, "RecursionError", m.dialect == style::PYTHON ? "maximum recursion depth exceeded" : "too many nested calls; a function may be calling itself forever" );
	}

	const proto& code = m.code->protos [ callee.ref->proto ];

	if ( code.takes_this && !receiver ) {
		m.stack.insert ( base, make_undefined ( ) );
		count++;
	} else if ( !code.takes_this && receiver ) {
		m.stack.remove_at ( base );
		count--;
	}

	value passed;

	if ( code.arguments_slot >= 0 ) {
		passed = make_list ( *m.memory );

		for ( int32_t i = code.takes_this ? 1 : 0; i < count; i++ )
			passed.ref->items.push ( m.stack [ base + i ] );
	}

	if ( !vm_arrange ( m, code, base, count, named ) )
		return false;

	if ( m.stack.count ( ) + code.locals + 64 > stack_limit )
		return vm_fatal ( m, "the script used too much stack" );

	while ( m.stack.count ( ) < base + code.locals )
		m.stack.push ( m.dialect == style::PYTHON ? vm_missing ( ) : make_none ( ) );

	if ( code.arguments_slot >= 0 )
		m.stack [ base + code.arguments_slot ] = passed;

	if ( code.generator ) {
		value made = py_generator_make ( m, callee, base, code.locals );

		m.stack.resize ( base - 1 );

		if ( code.async ) {
			int32_t at = map_find ( *m.globals, make_text ( *m.memory, code.async_generator ? "__async_generator" : "__async_run" ) );

			if ( at < 0 )
				return vm_fatal ( m, "async functions need the JavaScript prelude" );

			m.stack.push ( m.globals->items [ at ] );
			m.stack.push ( made );

			return vm_call ( m, 1, false, false );
		}

		m.stack.push ( made );

		return true;
	}

	frame& made = m.frames.emplace ( );

	made.proto = callee.ref->proto;
	made.closure = callee.ref;
	made.pc = 0;
	made.base = base;
	made.made = nullptr;

	return true;
}

bool script::vm_new ( machine& m, int32_t count ) {
	int32_t base = m.stack.count ( ) - count;
	value callee = m.stack [ base - 1 ];

	if ( callee.type == kind::NATIVE && callee.ref->native >= js_base )
		return vm_call ( m, count, false, false );

	if ( js_proxy_callable ( callee ) )
		return js_proxy_enter ( m, base, count, false, true );

	if ( callee.type != kind::FUNCTION ) {
		base::writer text;

		js_string ( m, callee, text );
		text.add ( " is not a constructor" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	value made = make_map ( *m.memory );
	int32_t depth = m.frames.count ( );

	made.ref->held = js_prototype ( m, callee );
	m.stack.insert ( base, made );

	if ( !vm_call ( m, count + 1, false, true ) )
		return false;

	if ( m.frames.count ( ) > depth )
		m.frames.back ( ).made = made.ref;

	return true;
}

bool script::vm_step ( machine& m ) {
	frame& now = m.frames.back ( );
	const proto& code = m.code->protos [ now.proto ];
	const int32_t* stream = code.code.data ( );

	now.at = now.pc;

	if ( ++m.steps > m.step_limit ) {
		base::writer text;

		text.add ( "the script ran more than " ).number ( m.step_limit ).add ( " steps and was stopped; it may be stuck in a loop" );

		return vm_fatal ( m, text.get ( ) );
	}

	if ( m.memory->bytes > heap_limit )
		return vm_fatal ( m, "the script used more than 1 GB of memory and was stopped" );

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
			int32_t slot = stream [ now.pc++ ];
			value copy = m.stack [ now.base + slot ];

			if ( vm_is_missing ( copy ) && m.dialect == style::PYTHON && slot < code.local_names.count ( ) ) {
				const char* label = code.local_names [ slot ].get ( ) ? code.local_names [ slot ].get ( ) : "";
				bool named = ( label [ 0 ] >= 'a' && label [ 0 ] <= 'z' ) || ( label [ 0 ] >= 'A' && label [ 0 ] <= 'Z' ) || ( label [ 0 ] == '_' && label [ 1 ] != '_' ) || static_cast < uint8_t > ( label [ 0 ] ) >= 0x80;

				if ( named ) {
					base::writer text;

					if ( code.name.is ( "(script)" ) ) {
						text.add ( "name '" ).add ( label ).add ( "' is not defined" );

						return vm_raise ( m, "NameError", text.get ( ) );
					}

					text.add ( "cannot access local variable '" ).add ( label ).add ( "' where it is not associated with a value" );

					return vm_raise ( m, "UnboundLocalError", text.get ( ) );
				}
			}

			if ( vm_is_missing ( copy ) )
				copy = m.dialect == style::JAVASCRIPT ? make_undefined ( ) : make_none ( );

			m.stack.push ( copy );
			break;
		}
		case code_op::SET_LOCAL:
			m.stack [ now.base + stream [ now.pc++ ] ] = vm_top ( m, 0 );
			break;
		case code_op::GET_UP: {
			object* up = now.closure->ups [ stream [ now.pc++ ] ];
			value copy = up->open ? m.stack [ up->slot ] : up->held;

			if ( vm_is_missing ( copy ) )
				copy = m.dialect == style::JAVASCRIPT ? make_undefined ( ) : make_none ( );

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

			if ( at >= 0 && !( m.dialect == style::PYTHON && vm_is_missing ( m.globals->items [ at ] ) ) ) {
				value copy = m.globals->items [ at ];

				m.stack.push ( copy );
				break;
			}

			if ( at >= 0 ) {
				base::writer text;

				text.add ( "name '" ).add ( name.ref->text.get ( ) ).add ( "' is not defined" );

				return vm_raise ( m, "NameError", text.get ( ) );
			}

			value found = vm_native ( m, name );

			if ( found.type == kind::NONE ) {
				base::writer text;

				if ( m.dialect == style::PYTHON ) {
					text.add ( "name '" ).add ( name.ref->text.get ( ) ).add ( "' is not defined" );

					return vm_raise ( m, "NameError", text.get ( ) );
				}

				if ( m.dialect == style::JAVASCRIPT ) {
					text.add ( name.ref->text.get ( ) ).add ( " is not defined" );

					return vm_raise ( m, "ReferenceError", text.get ( ) );
				}

				text.add ( name.ref->text.get ( ) ).add ( " is not defined" );

				return vm_raise ( m, "Error", text.get ( ) );
			}

			m.stack.push ( found );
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
			int32_t operand = stream [ now.pc++ ];
			op how = static_cast < op > ( operand & 0xff );

			if ( operand & code_in_place ) {
				bool handled = false;

				if ( !py_in_place ( m, how, vm_top ( m, 0 ), right, result, handled ) )
					return false;

				if ( handled ) {
					vm_top ( m, 0 ) = result;
					break;
				}
			}

			if ( !vm_binary ( m, how, vm_top ( m, 0 ), right, result ) )
				return false;

			vm_top ( m, 0 ) = result;
			break;
		}
		case code_op::JUMP:
			now.pc = stream [ now.pc ];
			break;
		case code_op::JUMP_FALSE: {
			int32_t target = stream [ now.pc++ ];
			value tested = vm_pop ( m );
			bool held = vm_truthy ( m, tested );

			if ( m.dialect == style::PYTHON && tested.type == kind::INSTANCE ) {
				value flipped;

				if ( !vm_unary ( m, op::NOT, tested, flipped ) )
					return false;

				held = !flipped.flag;
			}

			if ( !held )
				now.pc = target;

			break;
		}
		case code_op::JUMP_FALSE_KEEP:
		case code_op::JUMP_TRUE_KEEP: {
			int32_t target = stream [ now.pc++ ];
			bool held = vm_truthy ( m, vm_top ( m, 0 ) );

			if ( m.dialect == style::PYTHON && vm_top ( m, 0 ).type == kind::INSTANCE ) {
				value flipped;

				if ( !vm_unary ( m, op::NOT, vm_top ( m, 0 ), flipped ) )
					return false;

				held = !flipped.flag;
			}

			if ( held == ( what == code_op::JUMP_TRUE_KEEP ) )
				now.pc = target;
			else
				m.stack.pop ( );

			break;
		}
		case code_op::CALL: {
			int32_t count = stream [ now.pc++ ];
			bool named = stream [ now.pc++ ] != 0;

			return vm_call ( m, count, named );
		}
		case code_op::METHOD: {
			const value& name = code.constants [ stream [ now.pc++ ] ];
			int32_t count = stream [ now.pc++ ];
			bool named = stream [ now.pc++ ] != 0;
			int32_t self = m.stack.count ( ) - count - 1;
			value owner = m.stack [ self ];

			if ( m.dialect == style::JAVASCRIPT )
				return js_method ( m, self, name, count );

			if ( owner.type == kind::NATIVE && owner.ref->native == -3 ) {
				value member;

				if ( !vm_member ( m, owner, name, member ) )
					return false;

				m.stack [ self ] = member;

				return vm_call ( m, count, named );
			}

			if ( owner.type == kind::MAP && m.dialect != style::PYTHON ) {
				int32_t at = map_find ( *owner.ref, name );

				if ( at >= 0 ) {
					m.stack [ self ] = owner.ref->items [ at ];

					return vm_call ( m, count, named );
				}
			}

			if ( m.dialect == style::PYTHON && ( owner.type == kind::INSTANCE || owner.type == kind::CLASS ) )
				return py_method ( m, self, name.ref->text.get ( ), count, named );

			if ( m.dialect == style::PYTHON && owner.type == kind::FUNCTION && owner.ref->role == py_role_property && count == 1 && ( name.ref->text.is ( "setter" ) || name.ref->text.is ( "getter" ) || name.ref->text.is ( "deleter" ) ) ) {
				value made;

				if ( !py_property_with ( m, owner, name.ref->text.get ( ), m.stack [ self + 1 ], made ) )
					return false;

				m.stack.resize ( self );
				m.stack.push ( made );
				break;
			}

			if ( m.dialect == style::PYTHON && ( ( owner.type == kind::NATIVE && owner.ref->native >= py_base ) || owner.type == kind::FUNCTION ) ) {
				value member;
				bool found = false;

				if ( !py_attribute ( m, owner, name.ref->text.get ( ), member, found ) )
					return false;

				if ( found ) {
					m.stack [ self ] = member;

					return vm_call ( m, count, named );
				}
			}

			if ( m.dialect == style::PYTHON ) {
				bool found = false;
				py which = py_method_find ( owner, name.ref->text.get ( ), found );

				if ( !found ) {
					base::writer text;

					text.add ( "'" ).add ( type_name_in ( owner, m.dialect ) ).add ( "' object has no attribute '" ).add ( name.ref->text.get ( ) ).add ( "'" );

					return vm_raise ( m, "AttributeError", text.get ( ) );
				}

				m.stack.insert ( self, py_native ( *m.memory, which, name.ref->text.get ( ) ) );

				return vm_call ( m, count + 1, named );
			}

			int32_t made = builtin_find ( name.ref->text.get ( ) );

			if ( made < 0 ) {
				base::writer text;

				text.add ( type_name ( owner ) ).add ( " has no method " ).add ( name.ref->text.get ( ) );

				return vm_raise ( m, "Error", text.get ( ) );
			}

			m.stack.insert ( self, vm_native ( m, name ) );

			return vm_call ( m, count + 1, named );
		}
		case code_op::RETURN: {
			value result = vm_pop ( m );
			int32_t base = now.base;
			int32_t depth = m.frames.count ( );

			if ( now.made && !js_is_object ( result ) ) {
				result.type = now.made->type;
				result.ref = now.made;
			}

			if ( now.generator )
				now.generator->role = py_generator_done;

			while ( !m.handlers.empty ( ) && m.handlers.back ( ).frames >= depth )
				m.handlers.pop ( );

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
			made.ref->text = inner.name;

			for ( int32_t i = 0; i < inner.up_local.count ( ); i++ )
				made.ref->ups.push ( inner.up_local [ i ] ? vm_capture ( m, now.base + inner.up_index [ i ] ) : now.closure->ups [ inner.up_index [ i ] ] );

			m.stack.push ( made );
			break;
		}
		case code_op::CLOSE:
			vm_close ( m, now.base + stream [ now.pc++ ] );
			break;
		case code_op::LIST:
		case code_op::TUPLE: {
			int32_t count = stream [ now.pc++ ];
			value made = make_list ( *m.memory );

			made.ref->frozen = what == code_op::TUPLE;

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
			value result;

			if ( !vm_member ( m, vm_top ( m, 0 ), name, result ) )
				return false;

			vm_top ( m, 0 ) = result;
			break;
		}
		case code_op::SET_MEMBER: {
			const value& name = code.constants [ stream [ now.pc++ ] ];
			value item = vm_pop ( m );
			value into = vm_pop ( m );

			if ( m.dialect == style::JAVASCRIPT ) {
				if ( !js_set ( m, into, name, item ) )
					return false;

				m.stack.push ( item );
				break;
			}

			if ( m.dialect == style::PYTHON && ( into.type == kind::INSTANCE || into.type == kind::CLASS || into.type == kind::FUNCTION ) ) {
				if ( !py_attribute_set ( m, into, name.ref->text.get ( ), item ) )
					return false;

				m.stack.push ( item );
				break;
			}

			if ( m.dialect == style::PYTHON && into.type == kind::ERROR && name.ref->text.get ( ) && name.ref->text.get ( ) [ 0 ] != '\x01' ) {
				map_put ( *into.ref, name, item );
				m.stack.push ( item );
				break;
			}

			if ( into.type != kind::MAP || m.dialect == style::PYTHON ) {
				base::writer text;

				text.add ( "'" ).add ( type_name_in ( into, m.dialect ) ).add ( "' object has no attribute '" ).add ( name.ref->text.get ( ) ).add ( "'" );

				return vm_raise ( m, m.dialect == style::PYTHON ? "AttributeError" : "Error", m.dialect == style::PYTHON ? text.get ( ) : "cannot set a member of that value" );
			}

			map_put ( *into.ref, name, item );
			m.stack.push ( item );
			break;
		}
		case code_op::NEXT: {
			int32_t items = stream [ now.pc++ ];
			int32_t place = stream [ now.pc++ ];
			int32_t leave = stream [ now.pc++ ];
			if ( ( m.stack [ now.base + items ].type == kind::INSTANCE || py_meta_ready ( m.stack [ now.base + items ] ) ) && m.dialect == style::PYTHON ) {
				value self = m.stack [ now.base + items ];
				value got;
				bool found = false;
				int32_t slot = now.base + items;
				int32_t mark = now.base + place;

				if ( m.stack [ mark ].type == kind::INT && m.stack [ mark ].whole == -1 ) {
					bool done = false;

					if ( !py_iter_step ( m, self, got, done ) )
						return false;

					if ( done )
						m.frames.back ( ).pc = leave;
					else
						m.stack.push ( got );

					break;
				}

				if ( !py_dunder ( m, self, "__iter__", nullptr, 0, got, found ) )
					return false;

				if ( !found && !py_sequence_iter ( m, self, got, found ) )
					return false;

				if ( !found ) {
					base::writer text;

					text.add ( "'" ).add ( type_name_in ( self, m.dialect ) ).add ( "' object is not iterable" );

					return vm_raise ( m, "TypeError", text.get ( ) );
				}

				if ( !py_iter_check ( m, got ) )
					return false;

				m.stack [ slot ] = got;

				if ( got.type == kind::INSTANCE )
					m.stack [ mark ] = make_int ( -1 );

				m.frames.back ( ).pc -= 4;
				break;
			}

			if ( m.stack [ now.base + items ].type == kind::GENERATOR ) {
				value source = m.stack [ now.base + items ];
				value got;
				bool done = false;

				if ( !py_generator_next ( m, source, got, done ) )
					return false;

				if ( done )
					m.frames.back ( ).pc = leave;
				else
					m.stack.push ( got );

				break;
			}

			if ( m.dialect == style::JAVASCRIPT && m.stack [ now.base + items ].type == kind::MAP ) {
				value source = m.stack [ now.base + items ];
				int32_t slot = now.base + items;

				if ( !js_iterator_of ( m, source ) )
					return false;

				if ( source.type == kind::MAP )
					return vm_raise ( m, "TypeError", "object is not iterable" );

				m.stack [ slot ] = source;
				m.frames.back ( ).pc -= 4;
				break;
			}

			value& from = m.stack [ now.base + items ];
			value& index = m.stack [ now.base + place ];
			int64_t count = 0;

			if ( from.type == kind::LIST )
				count = from.ref->items.count ( );
			else if ( from.type == kind::MAP )
				count = from.ref->keys.count ( );
			else if ( from.type == kind::TEXT || from.type == kind::BYTES )
				count = from.ref->text.size;
			else if ( from.type == kind::INT && m.dialect == style::SSC )
				count = from.whole;
			else {
				base::writer text;

				text.add ( "'" ).add ( type_name_in ( from, m.dialect ) ).add ( "' object is not iterable" );

				return vm_type_error ( m, text.get ( ), "cannot loop over that value" );
			}

			if ( index.whole >= count ) {
				now.pc = leave;
				break;
			}

			int32_t at = static_cast < int32_t > ( index.whole );
			int32_t used = from.type == kind::TEXT && m.dialect != style::SSC ? js_code_size ( from.ref->text.get ( ), from.ref->text.size, at ) : 1;

			index.whole += used;

			if ( from.type == kind::LIST )
				m.stack.push ( from.ref->items [ at ] );
			else if ( from.type == kind::MAP )
				m.stack.push ( from.ref->keys [ at ] );
			else if ( from.type == kind::TEXT )
				m.stack.push ( make_text ( *m.memory, from.ref->text.get ( ) + at, used ) );
			else if ( from.type == kind::BYTES )
				m.stack.push ( make_int ( static_cast < uint8_t > ( from.ref->text.chars [ at ] ) ) );
			else
				m.stack.push ( make_int ( at ) );

			break;
		}
		case code_op::TRY: {
			handler& made = m.handlers.emplace ( );

			made.frames = m.frames.count ( );
			made.stack = m.stack.count ( );
			made.target = stream [ now.pc++ ];
			break;
		}
		case code_op::UNTRY:
			if ( !m.handlers.empty ( ) )
				m.handlers.pop ( );

			break;
		case code_op::RAISE:
			return vm_throw ( m, vm_pop ( m ) );
		case code_op::YIELD:
			return py_generator_yield ( m );
		case code_op::MATCH: {
			const value& wanted = code.constants [ stream [ now.pc++ ] ];
			value error = vm_top ( m, 0 );
			bool found = false;

			bool custom = py_is_exception ( error );

			if ( wanted.ref->text.is ( "\x01any" ) ) {
				vm_top ( m, 0 ) = make_bool ( !( error.type == kind::ERROR && error.ref->held.ref->text.is ( "\x01return" ) ) );
				break;
			}

			if ( error.type == kind::ERROR || custom ) {
				const char* have = custom ? nullptr : error.ref->held.ref->text.get ( );
				const char* names = wanted.ref->text.get ( );
				base::writer one;

				for ( int32_t i = 0; ; i++ ) {
					if ( names [ i ] == ',' || names [ i ] == 0 ) {
						if ( one.size ( ) && ( custom ? py_exception_matches ( error, one.get ( ) ) : error_matches ( have, one.get ( ) ) ) )
							found = true;

						one.clear ( );

						if ( names [ i ] == 0 )
							break;
					} else {
						one.letter ( names [ i ] );
					}
				}
			}

			vm_top ( m, 0 ) = make_bool ( found );
			break;
		}
		case code_op::MATCH_TYPES: {
			value types = vm_pop ( m );
			value args [ 2 ] = { vm_pop ( m ), types };
			value result;

			if ( !py_call_value ( m, py_native ( *m.memory, py::ISINSTANCE, "isinstance" ), args, 2, result ) )
				return false;

			m.stack.push ( make_bool ( truthy ( result ) ) );
			break;
		}
		case code_op::DEFAULT: {
			int32_t slot = stream [ now.pc++ ];
			int32_t skip = stream [ now.pc++ ];

			if ( !vm_is_missing ( m.stack [ now.base + slot ] ) && !( m.dialect == style::JAVASCRIPT && m.stack [ now.base + slot ].type == kind::UNDEFINED ) )
				now.pc = skip;

			break;
		}
		case code_op::DELEGATE_START: {
			value from = vm_pop ( m );

			if ( !py_delegate_start ( m, from ) )
				return false;

			m.stack.push ( from );
			break;
		}
		case code_op::DELEGATE_STEP: {
			value sent = vm_pop ( m );
			value holder = vm_pop ( m );
			value got;
			bool done = false;

			if ( !py_delegate_step ( m, holder, sent, got, done ) )
				return false;

			m.stack.push ( got );
			m.stack.push ( make_bool ( done ) );
			break;
		}
		case code_op::KEEP_DEFAULTS: {
			value kept = vm_pop ( m );
			value function = vm_top ( m, 0 );

			if ( function.type == kind::FUNCTION )
				map_put ( *m.memory, *function.ref, "\x01#defaults", kept );

			break;
		}
		case code_op::DEFAULT_KEPT: {
			int32_t slot = stream [ now.pc++ ];
			int32_t index = stream [ now.pc++ ];

			if ( vm_is_missing ( m.stack [ now.base + slot ] ) && now.closure ) {
				value kept = map_get ( *now.closure, "\x01#defaults" );

				if ( kept.type == kind::LIST && index < kept.ref->items.count ( ) )
					m.stack [ now.base + slot ] = kept.ref->items [ index ];
			}

			break;
		}
		case code_op::MODULE: {
			const value& name = code.constants [ stream [ now.pc++ ] ];
			const char* known [ 2 ] = { "slate", "math" };
			bool found = false;

			for ( const char* each : known )
				found = found || name.ref->text.is ( each );

			if ( !found ) {
				base::writer text;
				base::writer loader;
				const char* named = name.ref->text.get ( ) ? name.ref->text.get ( ) : "";

				loader.add ( "__module_" );

				for ( int32_t i = 0; named [ i ]; i++ )
					loader.letter ( named [ i ] == '.' ? '_' : named [ i ] );

				int32_t at = map_find_text ( *m.globals, loader.get ( ) );

				if ( at >= 0 ) {
					m.stack.push ( m.globals->items [ at ] );
					break;
				}

				text.add ( "No module named '" ).add ( named ).add ( "'" );

				return vm_raise ( m, "ModuleNotFoundError", text.get ( ) );
			}

			value made;

			made.type = kind::NATIVE;
			made.ref = heap_new ( *m.memory, kind::NATIVE );
			made.ref->native = -3;
			made.ref->text = name.ref->text;
			m.stack.push ( made );
			break;
		}
		case code_op::APPEND: {
			value item = vm_pop ( m );

			m.stack [ now.base + stream [ now.pc++ ] ].ref->items.push ( item );
			break;
		}
		case code_op::UNPACK: {
			int32_t wanted = stream [ now.pc++ ];

			if ( ( vm_top ( m, 0 ).type == kind::INSTANCE || py_meta_ready ( vm_top ( m, 0 ) ) ) && m.dialect == style::PYTHON ) {
				value self = vm_top ( m, 0 );
				value got;
				bool found = false;

				if ( !py_dunder ( m, self, "__iter__", nullptr, 0, got, found ) )
					return false;

				if ( found && got.type != kind::INSTANCE ) {
					vm_top ( m, 0 ) = got;
				} else if ( found ) {
					value drained = make_list ( *m.memory );

					if ( !py_iterate ( m, self, drained.ref->items ) )
						return false;

					vm_top ( m, 0 ) = drained;
				}
			}

			if ( vm_top ( m, 0 ).type == kind::GENERATOR ) {
				value source = vm_top ( m, 0 );
				value drained = make_list ( *m.memory );

				if ( !py_generator_drain ( m, source, drained.ref->items ) )
					return false;

				vm_top ( m, 0 ) = drained;
			}

			const value& from = vm_top ( m, 0 );

			if ( from.type == kind::MAP || from.type == kind::TEXT ) {
				value made = make_list ( *m.memory );

				if ( from.type == kind::MAP ) {
					for ( const value& key : from.ref->keys )
						made.ref->items.push ( key );
				} else {
					js_code_points ( *m.memory, from, made.ref->items );
				}

				vm_top ( m, 0 ) = made;
			}

			const value& items = vm_top ( m, 0 );

			if ( items.type != kind::LIST ) {
				base::writer text;

				text.add ( "cannot unpack non-iterable " ).add ( type_name_in ( items, m.dialect ) ).add ( " object" );

				return vm_raise ( m, "TypeError", text.get ( ) );
			}

			if ( items.ref->items.count ( ) != wanted ) {
				base::writer text;

				if ( items.ref->items.count ( ) > wanted && m.dialect == style::PYTHON )
					text.add ( "too many values to unpack (expected " ).number ( wanted ).add ( ", got " ).number ( items.ref->items.count ( ) ).add ( ")" );
				else if ( items.ref->items.count ( ) > wanted )
					text.add ( "too many values to unpack (expected " ).number ( wanted ).add ( ")" );
				else
					text.add ( "not enough values to unpack (expected " ).number ( wanted ).add ( ", got " ).number ( items.ref->items.count ( ) ).add ( ")" );

				return vm_raise ( m, "ValueError", text.get ( ) );
			}

			break;
		}
		case code_op::NEW:
			return vm_new ( m, stream [ now.pc++ ] );
		case code_op::JUMP_NULLISH: {
			int32_t target = stream [ now.pc++ ];

			if ( nullish ( vm_top ( m, 0 ) ) ) {
				vm_top ( m, 0 ) = make_undefined ( );
				now.pc = target;
			}

			break;
		}
		case code_op::JUMP_PRESENT_KEEP: {
			int32_t target = stream [ now.pc++ ];

			if ( !nullish ( vm_top ( m, 0 ) ) )
				now.pc = target;
			else
				m.stack.pop ( );

			break;
		}
		case code_op::PUSH_INTO: {
			value item = vm_pop ( m );

			vm_top ( m, 0 ).ref->items.push ( item );
			break;
		}
		case code_op::EXTEND: {
			value from = vm_pop ( m );

			if ( m.dialect == style::JAVASCRIPT && !js_iterable ( m, from ) )
				return false;

			value into = vm_top ( m, 0 );

			if ( from.type == kind::LIST ) {
				for ( const value& each : from.ref->items )
					into.ref->items.push ( each );
			} else if ( from.type == kind::TEXT ) {
				js_code_points ( *m.memory, from, into.ref->items );
			} else {
				base::writer text;

				js_string ( m, from, text );
				text.add ( " is not iterable" );

				return vm_raise ( m, "TypeError", text.get ( ) );
			}

			break;
		}
		case code_op::MERGE: {
			value from = vm_pop ( m );
			value into = vm_top ( m, 0 );

			if ( m.dialect == style::JAVASCRIPT && !js_proxy_plain ( m, from ) )
				return false;

			if ( from.type == kind::MAP ) {
				for ( int32_t i = 0; i < from.ref->keys.count ( ); i++ ) {
					value item;

					if ( m.dialect == style::JAVASCRIPT && ( js_private ( from.ref->keys [ i ] ) || js_listed ( from, "\x01#hidden", from.ref->keys [ i ] ) ) )
						continue;

					if ( m.dialect == style::PYTHON )
						item = from.ref->items [ i ];
					else if ( !js_get ( m, from, from.ref->keys [ i ], item ) )
						return false;

					map_put ( *into.ref, from.ref->keys [ i ], item );
				}
			} else if ( from.type == kind::LIST ) {
				for ( int32_t i = 0; i < from.ref->items.count ( ); i++ )
					map_put ( *into.ref, js_text ( m, make_int ( i ) ), from.ref->items [ i ] );
			}

			break;
		}
		case code_op::APPLY: {
			int32_t mode = stream [ now.pc++ ];

			if ( mode == 2 ) {
				value names = vm_pop ( m );
				value given = vm_pop ( m );
				int32_t count = given.ref->items.count ( );

				for ( const value& each : given.ref->items )
					m.stack.push ( each );

				if ( names.ref->keys.empty ( ) )
					return vm_call ( m, count, false );

				m.stack.push ( names );

				return vm_call ( m, count + 1, true );
			}

			bool receiver = mode != 0;
			value given = vm_pop ( m );
			int32_t count = receiver ? 1 : 0;

			if ( given.type == kind::LIST ) {
				for ( const value& each : given.ref->items )
					m.stack.push ( each );

				count += given.ref->items.count ( );
			}

			return vm_call ( m, count, false, receiver );
		}
		case code_op::DELETE_MEMBER: {
			const value& name = code.constants [ stream [ now.pc++ ] ];
			value owner = vm_top ( m, 0 );
			bool removed = true;

			if ( m.dialect == style::JAVASCRIPT && js_is_proxy ( owner ) ) {
				value key = name;
				value said;

				if ( !js_proxy_run ( m, "deleteProperty", owner, &key, 1, said ) )
					return false;

				vm_top ( m, 0 ) = make_bool ( js_truthy ( said ) );
				break;
			}

			if ( owner.type == kind::MAP || owner.type == kind::FUNCTION ) {
				int32_t at = map_find ( *owner.ref, name );

				removed = at < 0 || ( owner.ref->lock < 2 && ( m.dialect != style::JAVASCRIPT || !js_listed ( owner, "\x01#sealed", name ) ) );

				if ( at >= 0 && removed ) {
					owner.ref->keys.remove_at ( at );
					owner.ref->items.remove_at ( at );
				}
			}

			vm_top ( m, 0 ) = make_bool ( removed );
			break;
		}
		case code_op::DELETE_INDEX: {
			value key = vm_pop ( m );
			value owner = vm_top ( m, 0 );
			bool removed = true;

			if ( m.dialect == style::JAVASCRIPT && js_is_proxy ( owner ) ) {
				value name = js_key ( m, key );
				value said;

				if ( !js_proxy_run ( m, "deleteProperty", owner, &name, 1, said ) )
					return false;

				vm_top ( m, 0 ) = make_bool ( js_truthy ( said ) );
				break;
			}

			if ( owner.type == kind::MAP || owner.type == kind::FUNCTION ) {
				int32_t at = map_find ( *owner.ref, js_key ( m, key ) );

				removed = at < 0 || ( owner.ref->lock < 2 && ( m.dialect != style::JAVASCRIPT || !js_listed ( owner, "\x01#sealed", js_key ( m, key ) ) ) );

				if ( at >= 0 && removed ) {
					owner.ref->keys.remove_at ( at );
					owner.ref->items.remove_at ( at );
				}
			} else if ( owner.type == kind::LIST ) {
				int64_t place = static_cast < int64_t > ( js_number ( key ) );

				removed = owner.ref->lock < 2;

				if ( removed && place >= 0 && place < owner.ref->items.count ( ) )
					owner.ref->items [ static_cast < int32_t > ( place ) ] = make_undefined ( );
			}

			vm_top ( m, 0 ) = make_bool ( removed );
			break;
		}
		case code_op::DEFINE: {
			int32_t setter = stream [ now.pc++ ];
			value function = vm_pop ( m );
			value key = vm_pop ( m );
			value owner = vm_top ( m, 0 );
			value name = js_key ( m, key );
			int32_t at = map_find ( *owner.ref, name );

			if ( at < 0 || owner.ref->items [ at ].type != kind::ACCESSOR ) {
				value made;

				made.type = kind::ACCESSOR;
				made.ref = heap_new ( *m.memory, kind::ACCESSOR );
				made.ref->items.push ( make_undefined ( ) );
				made.ref->items.push ( make_undefined ( ) );
				map_put ( *owner.ref, name, made );
				at = map_find ( *owner.ref, name );
			}

			owner.ref->items [ at ].ref->items [ setter ? 1 : 0 ] = function;
			break;
		}
		case code_op::GET_GLOBAL_SOFT: {
			const value& name = code.constants [ stream [ now.pc++ ] ];
			int32_t at = map_find ( *m.globals, name );
			value found = at >= 0 ? m.globals->items [ at ] : vm_native ( m, name );

			m.stack.push ( found.type == kind::NONE && at < 0 ? make_undefined ( ) : found );
			break;
		}
		default:
			return vm_fatal ( m, "the script's code is damaged" );
	}

	return true;
}

void script::vm_collect ( machine& m ) {
	base::list < value > roots;

	for ( const handled_entry& each : m.handled )
		roots.push ( each.error );

	collect_garbage ( m, roots );
	m.collections++;
	m.collect_at = base::most ( collect_least, m.memory->bytes * 2 );
}

bool script::vm_run ( machine& m ) {
	int32_t floor = m.frames.count ( ) - 1;
	bool fine = true;

	m.runs++;

	while ( !m.frames.empty ( ) && m.frames.count ( ) > floor ) {
		if ( m.collect_inside && m.runs == 1 && m.memory->bytes > base::most ( collect_least, m.collect_at ) )
			vm_collect ( m );

		if ( m.jit )
			jit_fast ( m );

		if ( vm_step ( m ) ) {
			if ( m.waiting )
				break;

			continue;
		}

		if ( !m.failed )
			continue;

		if ( !m.handlers.empty ( ) && m.handlers.back ( ).frames > floor && vm_recover ( m ) )
			continue;

		fine = false;

		break;
	}

	m.runs--;

	return fine && !m.failed;
}

bool script::vm_start ( machine& m, program& code, heap& memory, object* globals ) {
	value main;

	m.code = &code;
	m.memory = &memory;
	m.globals = globals;
	m.dialect = code.dialect;
	m.natives = heap_new ( memory, kind::MAP );

	if ( m.dialect == style::JAVASCRIPT )
		js_globals ( m );

	main.type = kind::FUNCTION;
	main.ref = heap_new ( memory, kind::FUNCTION );
	main.ref->proto = 0;
	m.stack.push ( main );

	if ( !vm_call ( m, 0, false ) )
		return false;

	return vm_run ( m );
}