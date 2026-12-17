#include "script/py_builtins/py_builtins.h"
#include "script/py_class/py_class.h"
#include "script/py_generator/py_generator.h"
#include "script/py_set/py_set.h"
#include "script/py_bigint/py_bigint.h"
#include "script/js_bigint/js_bigint.h"
#include "script/py_text/py_text.h"
#include "script/py_extras/py_extras.h"
#include "script/py_numbers/py_numbers.h"
#include "script/py_number_methods/py_number_methods.h"
#include "script/py_twister/py_twister.h"
#include "script/py_bytes/py_bytes.h"
#include "script/py_digest/py_digest.h"
#include "script/py_struct/py_struct.h"
#include "script/py_binascii/py_binascii.h"
#include "script/py_unicodedata/py_unicodedata.h"
#include "script/py_system/py_system.h"
#include "script/py_regex_calls/py_regex_calls.h"
#include "script/py_builtin_base/py_builtin_base.h"
#include "script/py_meta/py_meta.h"
#include "script/py_codecs/py_codecs.h"
#include "base/unicode/unicode.h"
#include "script/builtins/builtins.h"
#include "actions/registry/registry.h"
#include "comp/project/project.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const char* const script::py_names [ static_cast < int32_t > ( py::COUNT ) ] = { "print", "len", "range", "str", "int", "float", "bool", "list", "dict", "tuple", "abs", "min", "max", "sum", "sorted", "reversed", "enumerate", "zip", "any", "all", "round", "repr", "map", "filter", "chr", "ord", "isinstance", "pow", "divmod", "Exception", "append", "extend", "insert", "pop", "remove", "index", "count", "sort", "reverse", "clear", "copy", "upper", "lower", "strip", "lstrip", "rstrip", "split", "join", "replace", "startswith", "endswith", "find", "count", "format", "title", "capitalize", "isdigit", "isalpha", "zfill", "center", "ljust", "rjust", "partition", "rpartition", "splitlines", "rsplit", "rfind", "index", "rindex", "swapcase", "casefold", "expandtabs", "removeprefix", "removesuffix", "isupper", "islower", "isspace", "isalnum", "isnumeric", "isdecimal", "isidentifier", "isprintable", "istitle", "isascii", "format_map", "translate", "maketrans", "keys", "values", "items", "get", "update", "pop", "setdefault", "clear", "copy", "popitem", "fromkeys", "sqrt", "floor", "ceil", "sin", "cos", "tan", "atan2", "log", "exp", "pow", "fabs", "radians", "degrees", "hypot", "isclose", "asin", "acos", "atan", "sinh", "cosh", "tanh", "asinh", "acosh", "atanh", "log2", "log10", "log1p", "expm1", "exp2", "cbrt", "trunc", "factorial", "gcd", "lcm", "comb", "perm", "prod", "isqrt", "copysign", "fmod", "modf", "frexp", "ldexp", "fsum", "isfinite", "isinf", "isnan", "dist", "erf", "erfc", "gamma", "lgamma", "remainder", "nextafter", "ulp", "sumprod", "fma", "dumps", "loads", "project", "format", "__slice__", "__delete__", "type", "hasattr", "getattr", "setattr", "staticmethod", "classmethod", "property", "__pyclass__", "__pysuper__", "__pyunbound__", "__pynamespace__", "issubclass", "__pymodule__", "ascii", "bin", "hex", "oct", "callable", "delattr", "hash", "id", "vars", "dir", "globals", "input", "__setslice__", "__delslice__", "__blank_instance__", "__file_read__", "__file_write__", "__frames__", "__handled__", "__unpack_star__", "__file_exists__", "__mt_seed__", "__mt_bits__", "__mt_random__", "__entropy_bits__", "bytes", "bytearray", "__digest__", "__pbkdf2__", "__struct__", "__binascii__", "__system__", "__regex__", "__unicodedata__", "NotImplemented", "Ellipsis", "__pyannotate__", "__pyannotated__", "next", "__new__", "__dunder__", "set", "frozenset", "add", "remove", "discard", "pop", "clear", "copy", "update", "intersection_update", "difference_update", "symmetric_difference_update", "union", "intersection", "difference", "symmetric_difference", "issubset", "issuperset", "isdisjoint", "send", "throw", "close", "to_bytes", "from_bytes", "bit_length", "bit_count", "as_integer_ratio", "is_integer", "conjugate", "hex", "fromhex", "encode", "decode", "hex", "fromhex", "count", "find", "rfind", "index", "rindex", "startswith", "endswith", "replace", "split", "rsplit", "join", "strip", "lstrip", "rstrip", "partition", "rpartition", "upper", "lower", "swapcase", "title", "capitalize", "center", "ljust", "rjust", "zfill", "expandtabs", "splitlines", "removeprefix", "removesuffix", "isalnum", "isalpha", "isascii", "isdigit", "islower", "isspace", "istitle", "isupper", "translate", "maketrans", "append", "extend", "insert", "pop", "remove", "reverse", "clear", "copy" };

script::value script::py_native ( heap& memory, py which, const char* text ) {
	value made;

	made.type = kind::NATIVE;
	made.ref = heap_new ( memory, kind::NATIVE );
	made.ref->native = py_base + static_cast < int32_t > ( which );
	made.ref->text = base::text ( text );

	if ( py_type_code ( which ) && text && base::find ( text, "." ) < 0 )
		made.ref->role = value_role_type;

	if ( which == py::NOT_IMPLEMENTED || which == py::ELLIPSIS )
		made.ref->role = value_role_constant;

	return made;
}

bool script::py_type_code ( py which ) {
	switch ( which ) {
		case py::STR:
		case py::INT:
		case py::FLOAT:
		case py::BOOL:
		case py::LIST:
		case py::DICT:
		case py::TUPLE:
		case py::RANGE:
		case py::REVERSED:
		case py::ENUMERATE:
		case py::ZIP:
		case py::MAP:
		case py::FILTER:
		case py::EXCEPTION:
		case py::TYPE:
		case py::SET:
		case py::FROZENSET:
		case py::SLICE:
		case py::STATICMETHOD:
		case py::CLASSMETHOD:
		case py::PROPERTY:
		case py::BYTES_TYPE:
		case py::BYTEARRAY_TYPE:
			return true;
		default:
			return false;
	}
}

script::value script::py_global ( machine& m, const char* name ) {
	for ( int32_t i = 0; i < py_global_count; i++ )
		if ( base::equal ( py_names [ i ], name ) )
			return py_native ( *m.memory, static_cast < py > ( i ), name );

	if ( base::equal ( name, "format" ) )
		return py_native ( *m.memory, py::FORMAT_VALUE, name );

	if ( base::equal ( name, "__slice__" ) )
		return py_native ( *m.memory, py::SLICE, name );

	if ( base::equal ( name, "__delete__" ) )
		return py_native ( *m.memory, py::DELETE, name );

	for ( int32_t i = static_cast < int32_t > ( py::TYPE ); i <= static_cast < int32_t > ( py::NEXT_ITEM ); i++ )
		if ( base::equal ( py_names [ i ], name ) )
			return py_native ( *m.memory, static_cast < py > ( i ), name );

	if ( base::equal ( name, "set" ) || base::equal ( name, "frozenset" ) )
		return py_native ( *m.memory, base::equal ( name, "set" ) ? py::SET : py::FROZENSET, name );

	if ( base::equal ( name, "__name__" ) )
		return make_text ( *m.memory, "__main__" );

	for ( int32_t i = 0; i < error_type_count; i++ )
		if ( base::equal ( error_types [ i ], name ) && !base::equal ( name, "Error" ) && !base::equal ( name, "SlateError" ) )
			return py_native ( *m.memory, py::EXCEPTION, name );

	if ( base::equal ( name, "MemoryError" ) )
		return py_native ( *m.memory, py::EXCEPTION, name );

	return make_none ( );
}

script::py script::py_method_find ( const value& self, const char* name, bool& found ) {
	int32_t first = -1;
	int32_t last = -1;

	found = false;

	if ( self.type == kind::GENERATOR ) {
		for ( int32_t i = static_cast < int32_t > ( py::GEN_SEND ); i <= static_cast < int32_t > ( py::GEN_CLOSE ); i++ ) {
			if ( base::equal ( py_names [ i ], name ) ) {
				found = true;

				return static_cast < py > ( i );
			}
		}

		return py::COUNT;
	}

	if ( self.type == kind::LIST && self.ref->frozen ) {
		if ( base::equal ( name, "index" ) || base::equal ( name, "count" ) ) {
			found = true;

			return base::equal ( name, "index" ) ? py::LIST_INDEX : py::LIST_COUNT;
		}

		return py::COUNT;
	}

	if ( value_is_set ( self ) ) {
		first = static_cast < int32_t > ( self.ref->frozen ? py::SET_COPY : py::SET_ADD );
		last = static_cast < int32_t > ( py::SET_ISDISJOINT );

		for ( int32_t i = first; i <= last; i++ ) {
			bool changes = i >= static_cast < int32_t > ( py::SET_UPDATE ) && i <= static_cast < int32_t > ( py::SET_SYMMETRIC_DIFFERENCE_UPDATE );

			if ( base::equal ( py_names [ i ], name ) && !( self.ref->frozen && changes ) ) {
				found = true;

				return static_cast < py > ( i );
			}
		}

		return py::COUNT;
	}

	if ( self.type == kind::LIST ) {
		first = static_cast < int32_t > ( py::LIST_APPEND );
		last = static_cast < int32_t > ( py::LIST_COPY );
	} else if ( self.type == kind::TEXT ) {
		first = static_cast < int32_t > ( py::STR_UPPER );
		last = static_cast < int32_t > ( py::STR_MAKETRANS );
	} else if ( self.type == kind::MAP ) {
		first = static_cast < int32_t > ( py::DICT_KEYS );
		last = static_cast < int32_t > ( py::DICT_FROMKEYS );
	} else if ( self.type == kind::INT || self.type == kind::BIG || self.type == kind::BOOL ) {
		first = static_cast < int32_t > ( py::NUM_TO_BYTES );
		last = static_cast < int32_t > ( py::NUM_CONJUGATE );
	} else if ( self.type == kind::REAL ) {
		first = static_cast < int32_t > ( py::NUM_AS_INTEGER_RATIO );
		last = static_cast < int32_t > ( py::NUM_FROMHEX );
	} else if ( self.type == kind::BYTES ) {
		first = static_cast < int32_t > ( py::BYTES_DECODE );
		last = static_cast < int32_t > ( self.ref->frozen ? py::BYTES_MAKETRANS : py::BYTES_COPY );
	}

	if ( self.type == kind::TEXT && base::equal ( name, "encode" ) ) {
		found = true;

		return py::STR_ENCODE;
	}

	for ( int32_t i = first; i >= 0 && i <= last; i++ ) {
		if ( base::equal ( py_names [ i ], name ) ) {
			found = true;

			return static_cast < py > ( i );
		}
	}

	return py::COUNT;
}

bool script::py_module_member ( machine& m, const char* module, const char* member, value& out ) {
	if ( base::equal ( module, "slate" ) ) {
		if ( base::equal ( member, "project" ) ) {
			out = py_native ( *m.memory, py::SLATE_PROJECT, member );

			return true;
		}

		out = action_value ( *m.memory, member );

		return out.type != kind::NONE;
	}

	if ( base::equal ( module, "math" ) ) {
		const char* constants [ 5 ] = { "pi", "e", "tau", "inf", "nan" };
		const double values [ 5 ] = { 3.141592653589793, 2.718281828459045, 6.283185307179586, 1.0e308 * 10.0, 0.0 };

		for ( int32_t i = 0; i < 5; i++ ) {
			if ( base::equal ( member, constants [ i ] ) ) {
				double zero = 0.0;

				out = make_real ( i == 4 ? zero / zero : values [ i ] );

				return true;
			}
		}

		for ( int32_t i = static_cast < int32_t > ( py::MATH_SQRT ); i <= static_cast < int32_t > ( py::MATH_FMA ); i++ ) {
			if ( base::equal ( py_names [ i ], member ) ) {
				out = py_native ( *m.memory, static_cast < py > ( i ), member );

				return true;
			}
		}

		return false;
	}

	if ( base::equal ( module, "json" ) ) {
		if ( base::equal ( member, "dumps" ) || base::equal ( member, "loads" ) ) {
			out = py_native ( *m.memory, base::equal ( member, "dumps" ) ? py::JSON_DUMPS : py::JSON_LOADS, member );

			return true;
		}
	}

	return false;
}

void script::py_str ( const value& one, base::writer& out ) {
	write_value_in ( one, out, false, style::PYTHON );
}

void script::py_repr ( const value& one, base::writer& out ) {
	write_value_in ( one, out, true, style::PYTHON );
}

void script::py_json ( const value& one, base::writer& out ) {
	switch ( one.type ) {
		case kind::NONE:
			out.add ( "null" );
			break;
		case kind::BOOL:
			out.add ( one.flag ? "true" : "false" );
			break;
		case kind::INT:
			out.number ( one.whole );
			break;
		case kind::REAL:
			if ( one.real != one.real )
				out.add ( "NaN" );
			else if ( one.real > 1.7976931348623157e308 )
				out.add ( "Infinity" );
			else if ( one.real < -1.7976931348623157e308 )
				out.add ( "-Infinity" );
			else
				base::write_shortest ( out, one.real );

			break;
		case kind::TEXT: {
			const char* text = one.ref->text.get ( ) ? one.ref->text.get ( ) : "";

			out.letter ( '"' );

			for ( int32_t i = 0; text [ i ]; ) {
				uint32_t code = 0;
				int32_t size = base::next_code ( text + i, code );
				char one_letter = text [ i ];

				if ( size <= 0 )
					size = 1;

				if ( one_letter == '"' || one_letter == '\\' )
					out.letter ( '\\' ).letter ( one_letter );
				else if ( one_letter == '\n' )
					out.add ( "\\n" );
				else if ( one_letter == '\t' )
					out.add ( "\\t" );
				else if ( one_letter == '\r' )
					out.add ( "\\r" );
				else if ( code < 0x20 || code >= 0x7f ) {
					if ( code > 0xffff ) {
						uint32_t rest = code - 0x10000;

						out.add ( "\\u" ).hex ( 0xd800 + ( rest >> 10 ), 4 ).add ( "\\u" ).hex ( 0xdc00 + ( rest & 0x3ff ), 4 );
					} else {
						out.add ( "\\u" ).hex ( code, 4 );
					}
				} else {
					out.letter ( one_letter );
				}

				i += size;
			}

			out.letter ( '"' );
			break;
		}
		case kind::LIST:
			out.add ( "[" );

			for ( int32_t i = 0; i < one.ref->items.count ( ); i++ ) {
				if ( i > 0 )
					out.add ( ", " );

				py_json ( one.ref->items [ i ], out );
			}

			out.add ( "]" );
			break;
		case kind::MAP:
			out.add ( "{" );

			for ( int32_t i = 0; i < one.ref->keys.count ( ); i++ ) {
				if ( i > 0 )
					out.add ( ", " );

				if ( one.ref->keys [ i ].type == kind::TEXT ) {
					py_json ( one.ref->keys [ i ], out );
				} else {
					base::writer key;

					py_json ( one.ref->keys [ i ], key );
					out.letter ( '"' ).add ( key.get ( ) ).letter ( '"' );
				}

				out.add ( ": " );
				py_json ( one.ref->items [ i ], out );
			}

			out.add ( "}" );
			break;
		case kind::BIG:
			big_write ( one.flag, one.ref->digits, out );
			break;
		default:
			out.add ( "null" );
			break;
	}
}

bool script::py_iterate ( machine& m, const value& from, base::list < value >& out ) {
	out.clear ( );

	if ( from.type == kind::LIST ) {
		for ( const value& each : from.ref->items )
			out.push ( each );

		return true;
	}

	if ( from.type == kind::MAP ) {
		for ( const value& each : from.ref->keys )
			out.push ( each );

		return true;
	}

	if ( from.type == kind::TEXT ) {
		py_points_of ( *m.memory, from.ref->text.get ( ) ? from.ref->text.get ( ) : "", from.ref->text.size, out );

		return true;
	}

	if ( from.type == kind::BYTES ) {
		for ( int32_t i = 0; i < from.ref->text.size; i++ )
			out.push ( make_int ( static_cast < uint8_t > ( from.ref->text.chars [ i ] ) ) );

		return true;
	}

	if ( from.type == kind::GENERATOR ) {
		value source = from;

		return py_generator_drain ( m, source, out );
	}

	if ( from.type == kind::INSTANCE || py_meta_ready ( from ) ) {
		value got;
		bool found = false;

		if ( !py_dunder ( m, from, "__iter__", nullptr, 0, got, found ) )
			return false;

		if ( !found && !py_sequence_iter ( m, from, got, found ) )
			return false;

		if ( found && got.type != kind::INSTANCE )
			return py_iterate ( m, got, out );

		if ( found && !py_iter_check ( m, got ) )
			return false;

		if ( found ) {
			for ( int32_t guard = 0; guard < 50000000; guard++ ) {
				value item;
				bool done = false;

				if ( !py_iter_step ( m, got, item, done ) )
					return false;

				if ( done )
					return true;

				out.push ( item );
			}

			return vm_raise ( m, "MemoryError", "" );
		}
	}

	base::writer text;

	text.add ( "'" ).add ( type_name_in ( from, style::PYTHON ) ).add ( "' object is not iterable" );

	return vm_raise ( m, "TypeError", text.get ( ) );
}

bool script::py_sequence_iter ( machine& m, const value& self, value& out, bool& found ) {
	value method;

	found = false;

	if ( self.type != kind::INSTANCE || self.ref->role == py_role_super || !py_class_find ( self.ref->held, "__getitem__", method ) )
		return true;

	int32_t at = m.globals ? map_find_text ( *m.globals, "__iter_sequence" ) : -1;

	if ( at < 0 )
		return true;

	found = true;

	return py_call_value ( m, m.globals->items [ at ], &self, 1, out );
}

bool script::py_call_value ( machine& m, const value& callee, const value* args, int32_t count, value& out ) {
	int32_t depth = m.frames.count ( );

	m.stack.push ( callee );

	for ( int32_t i = 0; i < count; i++ )
		m.stack.push ( args [ i ] );

	if ( !vm_call ( m, count, false ) )
		return false;

	if ( m.frames.count ( ) > depth && !vm_run ( m ) )
		return false;

	out = vm_pop ( m );

	return true;
}

bool script::py_less ( machine& m, const value& a, const value& b, bool& out ) {
	value result;

	if ( !vm_binary ( m, op::LESS, a, b, result ) )
		return false;

	out = result.flag;

	return true;
}

bool script::py_sort ( machine& m, base::list < value >& items, base::list < value >& keys, bool reverse ) {
	int32_t count = items.count ( );
	base::list < value > held_items;
	base::list < value > held_keys;

	held_items.resize ( count );
	held_keys.resize ( count );

	for ( int32_t width = 1; width < count; width *= 2 ) {
		for ( int32_t low = 0; low < count; low += width * 2 ) {
			int32_t middle = base::least ( low + width, count );
			int32_t high = base::least ( low + width * 2, count );
			int32_t left = low;
			int32_t right = middle;
			int32_t place = low;

			while ( left < middle || right < high ) {
				bool take_right = false;

				if ( left >= middle ) {
					take_right = true;
				} else if ( right < high ) {
					bool less = false;

					if ( !py_less ( m, reverse ? keys [ left ] : keys [ right ], reverse ? keys [ right ] : keys [ left ], less ) )
						return false;

					take_right = less;
				}

				if ( take_right ) {
					held_items [ place ] = items [ right ];
					held_keys [ place++ ] = keys [ right++ ];
				} else {
					held_items [ place ] = items [ left ];
					held_keys [ place++ ] = keys [ left++ ];
				}
			}
		}

		for ( int32_t i = 0; i < count; i++ ) {
			items [ i ] = held_items [ i ];
			keys [ i ] = held_keys [ i ];
		}
	}

	return true;
}

uint64_t script::py_multiply_mod ( uint64_t a, uint64_t b, uint64_t modulus ) {
	uint64_t result = 0;

	a %= modulus;

	while ( b > 0 ) {
		if ( b & 1 )
			result = result >= modulus - a ? result - ( modulus - a ) : result + a;

		a = a >= modulus - a ? a - ( modulus - a ) : a + a;
		b >>= 1;
	}

	return result;
}

double script::py_round_even ( double value, int64_t places ) {
	return base::round_decimal ( value, places );
}

script::value script::py_keyword ( const py_args& given, const char* name ) {
	if ( !given.named )
		return vm_missing ( );

	for ( int32_t i = 0; i < given.named->ref->keys.count ( ); i++ )
		if ( given.named->ref->keys [ i ].ref->text.is ( name ) )
			return given.named->ref->items [ i ];

	return vm_missing ( );
}

bool script::py_need ( machine& m, const char* name, const py_args& given, int32_t least, int32_t most ) {
	if ( given.count >= least && given.count <= most )
		return true;

	base::writer text;

	if ( least == most )
		text.add ( name ).add ( "() takes exactly " ).number ( least ).add ( least == 1 ? " argument (" : " arguments (" ).number ( given.count ).add ( " given)" );
	else if ( given.count < least )
		text.add ( name ).add ( " expected at least " ).number ( least ).add ( least == 1 ? " argument, got " : " arguments, got " ).number ( given.count );
	else
		text.add ( name ).add ( " expected at most " ).number ( most ).add ( most == 1 ? " argument, got " : " arguments, got " ).number ( given.count );

	return vm_raise ( m, "TypeError", text.get ( ) );
}

script::value script::py_new_text ( machine& m, base::writer& text ) {
	return make_text ( *m.memory, text.size ( ) ? text.get ( ) : "", text.size ( ) );
}

bool script::py_format_spec ( machine& m, const value& one, const char* spec, base::writer& out ) {
	const char* fill = " ";
	int32_t fill_size = 1;
	int32_t lead = spec [ 0 ] ? py_point_length ( spec, base::length ( spec ), 0 ) : 0;
	char align = 0;
	char sign = '-';
	bool zero = false;
	bool grouping = false;
	int64_t width = 0;
	int64_t precision = -1;
	char type = 0;
	int32_t at = 0;

	if ( one.type == kind::INSTANCE ) {
		value given = make_text ( *m.memory, spec );
		value made;
		bool found = false;

		if ( !py_dunder ( m, one, "__format__", &given, 1, made, found ) )
			return false;

		if ( found ) {
			if ( made.type != kind::TEXT ) {
				base::writer text;

				text.add ( "__format__ must return a str, not " ).add ( type_name_in ( made, style::PYTHON ) );

				return vm_raise ( m, "TypeError", text.get ( ) );
			}

			out.add ( made.ref->text.get ( ), made.ref->text.size );

			return true;
		}
	}

	if ( !spec [ 0 ] && py_has_objects ( one, 0 ) )
		return py_show ( m, one, out, false );

	if ( spec [ 0 ] && one.type == kind::INSTANCE ) {
		base::writer text;

		text.add ( "unsupported format string passed to " ).add ( type_name_in ( one, style::PYTHON ) ).add ( ".__format__" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	if ( spec [ 0 ] && ( spec [ lead ] == '<' || spec [ lead ] == '>' || spec [ lead ] == '^' || spec [ lead ] == '=' ) ) {
		fill = spec;
		fill_size = lead;
		align = spec [ lead ];
		at = lead + 1;
	} else if ( spec [ 0 ] == '<' || spec [ 0 ] == '>' || spec [ 0 ] == '^' || spec [ 0 ] == '=' ) {
		align = spec [ 0 ];
		at = 1;
	}

	if ( spec [ at ] == '+' || spec [ at ] == '-' || spec [ at ] == ' ' )
		sign = spec [ at++ ];

	bool alternate = false;
	const char* prefix = "";

	if ( spec [ at ] == '#' ) {
		alternate = true;
		at++;
	}

	if ( spec [ at ] == '0' ) {
		zero = true;
		at++;
	}

	while ( spec [ at ] >= '0' && spec [ at ] <= '9' )
		width = width * 10 + ( spec [ at++ ] - '0' );

	char separator = ',';

	if ( spec [ at ] == ',' || spec [ at ] == '_' ) {
		grouping = true;
		separator = spec [ at++ ];
	}

	if ( spec [ at ] == '.' ) {
		precision = 0;
		at++;

		while ( spec [ at ] >= '0' && spec [ at ] <= '9' )
			precision = precision * 10 + ( spec [ at++ ] - '0' );
	}

	if ( spec [ at ] )
		type = spec [ at++ ];

	if ( spec [ at ] ) {
		base::writer text;

		text.add ( "Invalid format specifier '" ).add ( spec ).add ( "'" );

		return vm_raise ( m, "ValueError", text.get ( ) );
	}

	base::writer body;
	bool negative = false;
	bool number = one.type == kind::INT || one.type == kind::BIG || one.type == kind::REAL || one.type == kind::BOOL;

	if ( one.type == kind::TEXT || ( !number && type == 0 ) ) {
		if ( type != 0 && type != 's' )
			return vm_raise ( m, "ValueError", "Unknown format code for object of type 'str'" );

		py_str ( one, body );

		if ( precision >= 0 && py_points ( body.size ( ) ? body.get ( ) : "", body.size ( ) ) > precision ) {
			base::writer cut;

			cut.add ( body.get ( ), py_point_byte ( body.get ( ), body.size ( ), precision ) );
			body.clear ( );
			body.add ( cut.size ( ) ? cut.get ( ) : "" );
		}

		if ( !align )
			align = '<';
	} else if ( number ) {
		double real = one.type == kind::BIG ? 0.0 : as_real ( one );
		bool whole = one.type != kind::REAL;

		if ( type == 0 && whole )
			type = 'd';

		if ( grouping && ( type == 'n' || ( separator == ',' && ( type == 'x' || type == 'X' || type == 'b' || type == 'o' ) ) ) ) {
			base::writer text;

			text.add ( "Cannot specify '" ).letter ( separator ).add ( "' with '" ).letter ( type ).add ( "'." );

			return vm_raise ( m, "ValueError", text.get ( ) );
		}

		if ( type == 'n' )
			type = whole ? 'd' : 'g';

		if ( one.type == kind::BIG && base::find ( "eEfFgGn%", base::text ( &type, 1 ).get ( ) ) >= 0 && !py_big_real ( m, one, real ) )
			return false;

		if ( ( type == 'd' || type == 'x' || type == 'X' || type == 'b' || type == 'o' || type == 'c' ) && !whole ) {
			base::writer text;

			text.add ( "Unknown format code '" ).letter ( type ).add ( "' for object of type 'float'" );

			return vm_raise ( m, "ValueError", text.get ( ) );
		}

		negative = real < 0.0 || ( whole && one.type == kind::INT && one.whole < 0 ) || ( one.type == kind::BIG && one.flag );

		if ( negative )
			real = -real;

		if ( type == 'd' ) {
			uint64_t value = one.type == kind::BOOL ? ( one.flag ? 1 : 0 ) : static_cast < uint64_t > ( one.whole < 0 ? -( one.whole + 1 ) : one.whole ) + ( one.whole < 0 ? 1u : 0u );
			base::writer digits;

			if ( one.type == kind::BIG )
				base::big_write ( false, one.ref->digits, digits );
			else
				digits.number ( static_cast < int64_t > ( value ) );

			for ( int32_t i = 0; i < digits.size ( ); i++ ) {
				if ( grouping && i > 0 && ( digits.size ( ) - i ) % 3 == 0 )
					body.letter ( separator );

				body.letter ( digits.get ( ) [ i ] );
			}
		} else if ( type == 'x' || type == 'X' || type == 'b' || type == 'o' ) {
			uint64_t value = one.type == kind::BOOL ? ( one.flag ? 1u : 0u ) : static_cast < uint64_t > ( one.whole < 0 ? -one.whole : one.whole );
			int32_t radix = type == 'b' ? 2 : type == 'o' ? 8 : 16;
			base::writer digits;

			if ( one.type == kind::BIG ) {
				base::writer raw;

				js_big_text ( one, radix, raw );

				for ( int32_t i = one.flag ? 1 : 0; i < raw.size ( ); i++ )
					digits.letter ( type == 'X' && raw.get ( ) [ i ] >= 'a' ? static_cast < char > ( raw.get ( ) [ i ] - 32 ) : raw.get ( ) [ i ] );
			} else {
				char reversed [ 70 ];
				int32_t count = 0;

				do {
					uint64_t digit = value % static_cast < uint64_t > ( radix );

					reversed [ count++ ] = static_cast < char > ( digit < 10 ? '0' + digit : ( type == 'X' ? 'A' : 'a' ) + digit - 10 );
					value /= static_cast < uint64_t > ( radix );
				} while ( value > 0 );

				while ( count > 0 )
					digits.letter ( reversed [ --count ] );
			}

			for ( int32_t i = 0; i < digits.size ( ); i++ ) {
				if ( grouping && i > 0 && ( digits.size ( ) - i ) % 4 == 0 )
					body.letter ( separator );

				body.letter ( digits.get ( ) [ i ] );
			}

			if ( alternate )
				prefix = type == 'x' ? "0x" : type == 'X' ? "0X" : type == 'o' ? "0o" : "0b";
		} else if ( type == 'f' || type == 'F' || type == '%' ) {
			double shown = type == '%' ? real * 100.0 : real;
			base::writer digits;

			if ( shown != shown || shown > 1.7976931348623157e308 )
				digits.add ( shown != shown ? ( type == 'F' ? "NAN" : "nan" ) : ( type == 'F' ? "INF" : "inf" ) );
			else
				base::write_fixed_exact ( digits, shown, static_cast < int32_t > ( precision < 0 ? 6 : precision ), true );

			if ( alternate && precision == 0 )
				digits.letter ( '.' );

			const char* text = digits.get ( );
			int32_t point = base::find ( text, "." );
			int32_t whole_size = point < 0 ? digits.size ( ) : point;

			for ( int32_t i = 0; i < digits.size ( ); i++ ) {
				if ( grouping && i > 0 && i < whole_size && ( whole_size - i ) % 3 == 0 )
					body.letter ( separator );

				body.letter ( text [ i ] );
			}

			if ( type == '%' )
				body.letter ( '%' );
		} else if ( type == 'e' || type == 'E' ) {
			int64_t places = precision < 0 ? 6 : precision;

			if ( real != real || real > 1.7976931348623157e308 )
				body.add ( real != real ? ( type == 'E' ? "NAN" : "nan" ) : ( type == 'E' ? "INF" : "inf" ) );
			else
				base::write_scientific_exact ( body, real, static_cast < int32_t > ( places ), true, type );
		} else if ( type == 'g' || type == 'G' || type == 0 ) {
			if ( real != real || real > 1.7976931348623157e308 ) {
				body.add ( real != real ? ( type == 'G' ? "NAN" : "nan" ) : ( type == 'G' ? "INF" : "inf" ) );
			} else if ( precision < 0 && type == 0 ) {
				base::write_shortest ( body, real );
			} else {
				int64_t digits = precision < 0 ? 6 : precision == 0 ? 1 : precision;
				base::writer science;

				base::write_scientific_exact ( science, real, static_cast < int32_t > ( digits - 1 ), true, type == 'G' ? 'E' : 'e' );

				const char* shown = science.get ( );
				int32_t mark = base::find ( shown, type == 'G' ? "E" : "e" );
				int64_t exponent = 0;

				base::parse_whole ( shown + mark + 1, exponent );

				base::writer fixed;
				int32_t keep = 0;

				if ( exponent < -4 || exponent >= digits ) {
					fixed.add ( shown, mark );
					keep = mark;
				} else {
					base::write_fixed_exact ( fixed, real, static_cast < int32_t > ( digits - 1 - exponent < 0 ? 0 : digits - 1 - exponent ), true );
					keep = fixed.size ( );
				}

				const char* text = fixed.get ( );

				if ( !alternate && base::find ( text, "." ) >= 0 ) {
					while ( keep > 0 && text [ keep - 1 ] == '0' )
						keep--;

					if ( keep > 0 && text [ keep - 1 ] == '.' )
						keep--;
				}

				body.add ( text, keep );

				if ( type == 0 && !( exponent < -4 || exponent >= digits ) && base::find ( body.get ( ), "." ) < 0 )
					body.add ( ".0" );

				if ( exponent < -4 || exponent >= digits )
					body.add ( shown + mark );
			}
		} else {
			base::writer text;

			text.add ( "Unknown format code '" ).letter ( type ).add ( "' for object of type '" ).add ( type_name_in ( one, style::PYTHON ) ).add ( "'" );

			return vm_raise ( m, "ValueError", text.get ( ) );
		}

		if ( !align )
			align = zero ? '=' : '>';

		if ( zero ) {
			fill = "0";
			fill_size = 1;
		}
	} else {
		py_str ( one, body );
	}

	base::writer head;

	if ( number ) {
		if ( negative )
			head.letter ( '-' );
		else if ( sign == '+' )
			head.letter ( '+' );
		else if ( sign == ' ' )
			head.letter ( ' ' );

		head.add ( prefix );
	}

	int64_t size = py_points ( head.size ( ) ? head.get ( ) : "", head.size ( ) ) + py_points ( body.size ( ) ? body.get ( ) : "", body.size ( ) );
	int64_t pad = width > size ? width - size : 0;
	int64_t left = align == '<' ? 0 : align == '^' ? pad / 2 : pad;
	int64_t right = pad - left;

	if ( align == '=' ) {
		out.add ( head.size ( ) ? head.get ( ) : "" );

		for ( int64_t i = 0; i < pad; i++ )
			out.add ( fill, fill_size );

		out.add ( body.size ( ) ? body.get ( ) : "" );

		return true;
	}

	for ( int64_t i = 0; i < left; i++ )
		out.add ( fill, fill_size );

	out.add ( head.size ( ) ? head.get ( ) : "" ).add ( body.size ( ) ? body.get ( ) : "" );

	for ( int64_t i = 0; i < right; i++ )
		out.add ( fill, fill_size );

	return true;
}

bool script::py_format_method ( machine& m, py_args& given, value& out ) {
	const char* pattern = given.items [ 0 ].ref->text.get ( ) ? given.items [ 0 ].ref->text.get ( ) : "";
	base::writer text;
	py_format_state state;

	if ( !py_format_render ( m, given, pattern, given.items [ 0 ].ref->text.size, state, 0, text ) )
		return false;

	out = py_new_text ( m, text );

	return true;
}

bool script::py_format_field ( machine& m, py_args& given, const char* field, int32_t size, py_format_state& state, value& out ) {
	int32_t cut = 0;

	while ( cut < size && field [ cut ] != '.' && field [ cut ] != '[' )
		cut++;

	base::writer head;
	int64_t index = 0;

	head.add ( field, cut );

	bool digits = cut > 0;

	for ( int32_t i = 0; i < cut; i++ )
		digits = digits && field [ i ] >= '0' && field [ i ] <= '9';

	if ( cut == 0 ) {
		if ( state.mode == 2 )
			return vm_raise ( m, "ValueError", "cannot switch from manual field specification to automatic field numbering" );

		state.mode = 1;

		if ( state.next + 1 >= given.count ) {
			base::writer message;

			message.add ( "Replacement index " ).number ( state.next ).add ( " out of range for positional args tuple" );

			return vm_raise ( m, "IndexError", message.get ( ) );
		}

		out = given.items [ ++state.next ];
	} else if ( digits && base::parse_whole ( head.get ( ), index ) ) {
		if ( state.mode == 1 )
			return vm_raise ( m, "ValueError", "cannot switch from automatic field numbering to manual field specification" );

		state.mode = 2;

		if ( index + 1 >= given.count ) {
			base::writer message;

			message.add ( "Replacement index " ).number ( index ).add ( " out of range for positional args tuple" );

			return vm_raise ( m, "IndexError", message.get ( ) );
		}

		out = given.items [ index + 1 ];
	} else {
		out = py_keyword ( given, head.get ( ) );

		if ( vm_is_missing ( out ) ) {
			base::writer message;

			message.add ( "'" ).add ( head.get ( ) ).add ( "'" );

			return vm_raise ( m, "KeyError", message.get ( ) );
		}
	}

	int32_t at = cut;

	while ( at < size ) {
		if ( field [ at ] == '.' ) {
			int32_t start = ++at;

			while ( at < size && field [ at ] != '.' && field [ at ] != '[' )
				at++;

			if ( at == start )
				return vm_raise ( m, "ValueError", "Empty attribute in format string" );

			value name = make_text ( *m.memory, field + start, at - start );
			value got;

			if ( !vm_member ( m, out, name, got ) )
				return false;

			out = got;
		} else if ( field [ at ] == '[' ) {
			int32_t start = ++at;

			while ( at < size && field [ at ] != ']' )
				at++;

			if ( at >= size )
				return vm_raise ( m, "ValueError", "Missing ']' in format string" );

			if ( at == start )
				return vm_raise ( m, "ValueError", "Empty attribute in format string" );

			bool number = true;
			int64_t key_number = 0;

			for ( int32_t i = start; i < at; i++ )
				number = number && field [ i ] >= '0' && field [ i ] <= '9';

			base::writer key_text;

			key_text.add ( field + start, at - start );

			value key = number && base::parse_whole ( key_text.get ( ), key_number ) ? make_int ( key_number ) : make_text ( *m.memory, field + start, at - start );
			value got;

			if ( !vm_index ( m, out, key, got ) )
				return false;

			out = got;
			at++;

			if ( at < size && field [ at ] != '.' && field [ at ] != '[' )
				return vm_raise ( m, "ValueError", "Only '.' or '[' may follow ']' in format field specifier" );
		} else {
			return vm_raise ( m, "ValueError", "Only '.' or '[' may follow ']' in format field specifier" );
		}
	}

	return true;
}

bool script::py_format_render ( machine& m, py_args& given, const char* pattern, int32_t size, py_format_state& state, int32_t depth, base::writer& text ) {
	if ( depth > 1 )
		return vm_raise ( m, "ValueError", "Max string recursion exceeded" );

	for ( int32_t i = 0; i < size; i++ ) {
		char letter = pattern [ i ];

		if ( letter == '{' && i + 1 < size && pattern [ i + 1 ] == '{' ) {
			text.letter ( '{' );
			i++;
			continue;
		}

		if ( letter == '}' ) {
			if ( i + 1 < size && pattern [ i + 1 ] == '}' ) {
				text.letter ( '}' );
				i++;
				continue;
			}

			return vm_raise ( m, "ValueError", "Single '}' encountered in format string" );
		}

		if ( letter != '{' ) {
			text.letter ( letter );
			continue;
		}

		if ( i + 1 >= size )
			return vm_raise ( m, "ValueError", "Single '{' encountered in format string" );

		int32_t end = i + 1;
		int32_t level = 1;
		bool bracket = false;
		bool spec_started = false;

		while ( end < size ) {
			char each = pattern [ end ];

			if ( !spec_started && each == '[' )
				bracket = true;
			else if ( !spec_started && each == ']' )
				bracket = false;
			else if ( !bracket && ( each == ':' || each == '!' ) )
				spec_started = true;
			else if ( !bracket && each == '{' )
				level++;
			else if ( !bracket && each == '}' && --level == 0 )
				break;

			end++;
		}

		if ( end >= size )
			return vm_raise ( m, "ValueError", "expected '}' before end of string" );

		int32_t field_end = i + 1;
		bracket = false;

		while ( field_end < end && ( bracket || ( pattern [ field_end ] != ':' && pattern [ field_end ] != '!' ) ) ) {
			if ( pattern [ field_end ] == '[' )
				bracket = true;
			else if ( pattern [ field_end ] == ']' )
				bracket = false;

			field_end++;
		}

		char conversion = 0;
		int32_t spec_start = field_end;

		if ( field_end < end && pattern [ field_end ] == '!' ) {
			if ( field_end + 1 >= end )
				return vm_raise ( m, "ValueError", "end of string while looking for conversion specifier" );

			conversion = pattern [ field_end + 1 ];
			spec_start = field_end + 2;

			if ( spec_start < end && pattern [ spec_start ] != ':' )
				return vm_raise ( m, "ValueError", "expected ':' after conversion specifier" );
		}

		value item;

		if ( !py_format_field ( m, given, pattern + i + 1, field_end - i - 1, state, item ) )
			return false;

		if ( conversion != 0 ) {
			base::writer shown;

			if ( conversion == 'r' || conversion == 'a' ) {
				if ( !py_show ( m, item, shown, true ) )
					return false;

				if ( conversion == 'a' ) {
					base::writer escaped;

					py_ascii_text ( shown.size ( ) ? shown.get ( ) : "", shown.size ( ), escaped );
					shown.clear ( );
					shown.add ( escaped.size ( ) ? escaped.get ( ) : "" );
				}
			} else if ( conversion == 's' ) {
				if ( !py_show ( m, item, shown, false ) )
					return false;
			} else {
				base::writer message;

				message.add ( "Unknown conversion specifier " ).letter ( conversion );

				return vm_raise ( m, "ValueError", message.get ( ) );
			}

			item = py_new_text ( m, shown );
		}

		base::writer spec;

		if ( spec_start < end && pattern [ spec_start ] == ':' ) {
			if ( !py_format_render ( m, given, pattern + spec_start + 1, end - spec_start - 1, state, depth + 1, spec ) )
				return false;
		}

		if ( !py_format_spec ( m, item, spec.size ( ) ? spec.get ( ) : "", text ) )
			return false;

		i = end;
	}

	return true;
}

bool script::py_slice_value ( machine& m, py_args& given, value& out ) {
	const value& from = given.items [ 0 ];

	if ( from.type == kind::INSTANCE ) {
		int32_t at = map_find_text ( *m.globals, "slice" );
		value made;
		bool found = false;

		if ( at < 0 || !py_call_value ( m, m.globals->items [ at ], given.items + 1, 3, made ) )
			return m.failed ? false : vm_raise ( m, "TypeError", "slices are not available" );

		if ( !py_dunder ( m, from, "__getitem__", &made, 1, out, found ) )
			return false;

		if ( found )
			return true;
	}

	if ( from.type != kind::LIST && from.type != kind::TEXT && from.type != kind::BYTES ) {
		base::writer text;

		text.add ( "'" ).add ( type_name_in ( from, style::PYTHON ) ).add ( "' object is not subscriptable" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	for ( int32_t i = 1; i < 4; i++ ) {
		if ( given.items [ i ].type != kind::NONE && given.items [ i ].type != kind::INT )
			return vm_raise ( m, "TypeError", "slice indices must be integers or None or have an __index__ method" );
	}

	const char* bytes = ( from.type == kind::TEXT || from.type == kind::BYTES ) && from.ref->text.chars ? from.ref->text.chars : "";
	bool plain = from.type != kind::TEXT || py_text_plain ( bytes, from.ref->text.size );
	int64_t size = from.type == kind::LIST ? from.ref->items.count ( ) : plain ? from.ref->text.size : py_points ( bytes, from.ref->text.size );
	int64_t step = given.items [ 3 ].type == kind::INT ? given.items [ 3 ].whole : 1;

	if ( step == 0 )
		return vm_raise ( m, "ValueError", "slice step cannot be zero" );

	int64_t start = 0;
	int64_t stop = 0;

	if ( given.items [ 1 ].type == kind::INT ) {
		start = given.items [ 1 ].whole < 0 ? given.items [ 1 ].whole + size : given.items [ 1 ].whole;
		start = step > 0 ? base::clamp ( start, 0ll, size ) : base::clamp ( start, -1ll, size - 1 );
	} else {
		start = step > 0 ? 0 : size - 1;
	}

	if ( given.items [ 2 ].type == kind::INT ) {
		stop = given.items [ 2 ].whole < 0 ? given.items [ 2 ].whole + size : given.items [ 2 ].whole;
		stop = step > 0 ? base::clamp ( stop, 0ll, size ) : base::clamp ( stop, -1ll, size - 1 );
	} else {
		stop = step > 0 ? size : -1;
	}

	if ( ( from.type == kind::TEXT && plain ) || from.type == kind::BYTES ) {
		base::list < char > text;

		for ( int64_t i = start; step > 0 ? i < stop : i > stop; i += step )
			text.push ( bytes [ i ] );

		out = from.type == kind::BYTES ? make_bytes ( *m.memory, text.data ( ), text.count ( ), from.ref->frozen ) : make_text ( *m.memory, text.data ( ), text.count ( ) );

		return true;
	}

	if ( from.type == kind::TEXT ) {
		base::writer text;
		base::list < int32_t > starts;

		for ( int32_t i = 0; i < from.ref->text.size; i += py_point_length ( bytes, from.ref->text.size, i ) )
			starts.push ( i );

		for ( int64_t i = start; step > 0 ? i < stop : i > stop; i += step ) {
			int32_t at = starts [ static_cast < int32_t > ( i ) ];

			text.add ( bytes + at, py_point_length ( bytes, from.ref->text.size, at ) );
		}

		out = py_new_text ( m, text );

		return true;
	}

	out = make_list ( *m.memory );
	out.ref->frozen = from.ref->frozen;

	for ( int64_t i = start; step > 0 ? i < stop : i > stop; i += step )
		out.ref->items.push ( from.ref->items [ static_cast < int32_t > ( i ) ] );

	return true;
}

bool script::py_percent ( machine& m, const value& pattern, const value& given, value& out ) {
	const char* text = pattern.ref->text.get ( ) ? pattern.ref->text.get ( ) : "";
	int32_t size = pattern.ref->text.size;
	bool mapping = given.type == kind::MAP && !value_is_set ( given );
	base::list < value > args;
	int32_t next = 0;
	base::writer made;

	if ( given.type == kind::LIST && given.ref->frozen )
		args = given.ref->items;
	else if ( !mapping )
		args.push ( given );

	for ( int32_t i = 0; i < size; ) {
		if ( text [ i ] != '%' ) {
			made.letter ( text [ i++ ] );
			continue;
		}

		i++;

		if ( i >= size )
			return vm_raise ( m, "ValueError", "incomplete format" );

		if ( text [ i ] == '%' ) {
			made.letter ( '%' );
			i++;
			continue;
		}

		value item;
		bool have = false;

		if ( text [ i ] == '(' ) {
			if ( !mapping )
				return vm_raise ( m, "TypeError", "format requires a mapping" );

			int32_t start = ++i;
			int32_t depth = 1;

			while ( i < size ) {
				depth += text [ i ] == '(' ? 1 : text [ i ] == ')' ? -1 : 0;

				if ( depth == 0 )
					break;

				i++;
			}

			if ( i >= size )
				return vm_raise ( m, "ValueError", "incomplete format key" );

			value key = make_text ( *m.memory, text + start, i - start );
			int32_t at = map_find ( *given.ref, key );

			i++;

			if ( at < 0 ) {
				base::writer message;

				py_repr ( key, message );

				return vm_raise ( m, "KeyError", message.get ( ) );
			}

			item = given.ref->items [ at ];
			have = true;
		}

		bool left = false;
		bool zero = false;
		bool alternate = false;
		char sign = 0;

		while ( i < size && ( text [ i ] == '-' || text [ i ] == '+' || text [ i ] == ' ' || text [ i ] == '#' || text [ i ] == '0' ) ) {
			left = left || text [ i ] == '-';
			zero = zero || text [ i ] == '0';
			alternate = alternate || text [ i ] == '#';
			sign = text [ i ] == '+' ? '+' : text [ i ] == ' ' && sign != '+' ? ' ' : sign;
			i++;
		}

		int64_t width = -1;
		int64_t precision = -1;

		if ( i < size && text [ i ] == '*' ) {
			if ( next >= args.count ( ) || args [ next ].type != kind::INT )
				return vm_raise ( m, "TypeError", "* wants int" );

			width = args [ next++ ].whole;
			i++;

			if ( width < 0 ) {
				left = true;
				width = -width;
			}
		} else {
			while ( i < size && text [ i ] >= '0' && text [ i ] <= '9' )
				width = ( width < 0 ? 0 : width ) * 10 + ( text [ i++ ] - '0' );
		}

		if ( i < size && text [ i ] == '.' ) {
			i++;
			precision = 0;

			if ( i < size && text [ i ] == '*' ) {
				if ( next >= args.count ( ) || args [ next ].type != kind::INT )
					return vm_raise ( m, "TypeError", "* wants int" );

				precision = args [ next++ ].whole;
				i++;
			} else {
				while ( i < size && text [ i ] >= '0' && text [ i ] <= '9' )
					precision = precision * 10 + ( text [ i++ ] - '0' );
			}
		}

		while ( i < size && ( text [ i ] == 'h' || text [ i ] == 'l' || text [ i ] == 'L' ) )
			i++;

		if ( i >= size )
			return vm_raise ( m, "ValueError", "incomplete format" );

		char conversion = text [ i++ ];

		if ( !have ) {
			if ( next >= args.count ( ) )
				return vm_raise ( m, "TypeError", "not enough arguments for format string" );

			item = args [ next++ ];
		}

		base::writer spec;

		if ( conversion == 's' || conversion == 'r' || conversion == 'a' ) {
			base::writer body;

			if ( !py_show ( m, item, body, conversion != 's' ) )
				return false;

			if ( conversion == 'a' ) {
				base::writer escaped;

				py_ascii_text ( body.size ( ) ? body.get ( ) : "", body.size ( ), escaped );
				body.clear ( );
				body.add ( escaped.size ( ) ? escaped.get ( ) : "" );
			}

			value shown = py_new_text ( m, body );

			spec.add ( left ? "<" : ">" );

			if ( width >= 0 )
				spec.number ( width );

			if ( precision >= 0 )
				spec.letter ( '.' ).number ( precision );

			if ( !py_format_spec ( m, shown, spec.size ( ) ? spec.get ( ) : "", made ) )
				return false;

			continue;
		}

		if ( item.type == kind::INSTANCE ) {
			bool real = base::find ( "eEfFgG", base::text ( &conversion, 1 ).get ( ) ) >= 0;
			const char* hooks [ 2 ] = { real ? "__float__" : "__index__", real ? "__index__" : "__int__" };

			for ( int32_t h = 0; h < ( conversion == 'x' || conversion == 'X' || conversion == 'o' || conversion == 'c' ? 1 : 2 ); h++ ) {
				bool found = false;
				value turned;

				if ( !py_dunder ( m, item, hooks [ h ], nullptr, 0, turned, found ) )
					return false;

				if ( found && ( turned.type == kind::INT || turned.type == kind::BIG || turned.type == kind::REAL || turned.type == kind::BOOL ) ) {
					item = turned;
					break;
				}
			}
		}

		bool number = item.type == kind::INT || item.type == kind::BIG || item.type == kind::REAL || item.type == kind::BOOL;

		if ( conversion == 'c' ) {
			if ( item.type == kind::INT ) {
				char bytes [ 4 ];

				item = make_text ( *m.memory, bytes, base::put_code ( static_cast < uint32_t > ( item.whole ), bytes ) );
			} else if ( item.type != kind::TEXT || py_points ( item.ref->text.get ( ) ? item.ref->text.get ( ) : "", item.ref->text.size ) != 1 ) {
				return vm_raise ( m, "TypeError", "%c requires int or char" );
			}

			spec.add ( left ? "<" : ">" );

			if ( width >= 0 )
				spec.number ( width );

			if ( !py_format_spec ( m, item, spec.size ( ) ? spec.get ( ) : "", made ) )
				return false;

			continue;
		}

		if ( base::find ( "diuxXoeEfFgG", base::text ( &conversion, 1 ).get ( ) ) < 0 ) {
			base::writer message;

			message.add ( "unsupported format character '" ).letter ( conversion ).add ( "' (0x" ).hex ( static_cast < uint8_t > ( conversion ), 0 ).add ( ") at index " ).number ( i - 1 );

			return vm_raise ( m, "ValueError", message.get ( ) );
		}

		if ( !number ) {
			base::writer message;

			message.add ( "%" ).letter ( conversion ).add ( conversion == 'x' || conversion == 'X' || conversion == 'o' ? " format: an integer is required, not " : " format: a real number is required, not " ).add ( type_name_in ( item, style::PYTHON ) );

			return vm_raise ( m, "TypeError", message.get ( ) );
		}

		if ( ( conversion == 'x' || conversion == 'X' || conversion == 'o' ) && item.type == kind::REAL ) {
			base::writer message;

			message.add ( "%" ).letter ( conversion ).add ( " format: an integer is required, not float" );

			return vm_raise ( m, "TypeError", message.get ( ) );
		}

		if ( conversion == 'd' || conversion == 'i' || conversion == 'u' ) {
			if ( item.type == kind::REAL )
				item = make_int ( static_cast < int64_t > ( item.real ) );

			conversion = 'd';
		}

		if ( left )
			spec.letter ( '<' );

		if ( sign )
			spec.letter ( sign );

		if ( alternate )
			spec.letter ( '#' );

		if ( zero && !left )
			spec.letter ( '0' );

		if ( width >= 0 )
			spec.number ( width );

		if ( precision >= 0 && conversion != 'd' && conversion != 'x' && conversion != 'X' && conversion != 'o' )
			spec.letter ( '.' ).number ( precision );

		spec.letter ( conversion );

		if ( !py_format_spec ( m, item.type == kind::BOOL ? make_int ( item.flag ? 1 : 0 ) : item, spec.get ( ), made ) )
			return false;
	}

	if ( !mapping && next < args.count ( ) )
		return vm_raise ( m, "TypeError", "not all arguments converted during string formatting" );

	out = py_new_text ( m, made );

	return true;
}

void script::py_ascii_text ( const char* text, int32_t size, base::writer& out ) {
	const char* digits = "0123456789abcdef";

	for ( int32_t i = 0; i < size; ) {
		int32_t used = py_point_length ( text, size, i );
		uint32_t code = py_point_at ( text, size, i );

		if ( code < 0x80 ) {
			out.letter ( text [ i ] );
		} else if ( code < 0x100 ) {
			out.add ( "\\x" ).letter ( digits [ code >> 4 ] ).letter ( digits [ code & 15 ] );
		} else if ( code < 0x10000 ) {
			out.add ( "\\u" );

			for ( int32_t shift = 12; shift >= 0; shift -= 4 )
				out.letter ( digits [ ( code >> shift ) & 15 ] );
		} else {
			out.add ( "\\U" );

			for ( int32_t shift = 28; shift >= 0; shift -= 4 )
				out.letter ( digits [ ( code >> shift ) & 15 ] );
		}

		i += used;
	}
}

void script::py_text_span ( const py_args& given, int32_t first, const char* text, int32_t size, int32_t& from, int32_t& to ) {
	int64_t points = py_points ( text, size );
	int64_t start = 0;
	int64_t end = points;

	if ( given.count > first && given.items [ first ].type == kind::INT )
		start = given.items [ first ].whole;

	if ( given.count > first + 1 && given.items [ first + 1 ].type == kind::INT )
		end = given.items [ first + 1 ].whole;

	if ( start < 0 )
		start = start + points < 0 ? 0 : start + points;

	if ( end < 0 )
		end = end + points < 0 ? 0 : end + points;

	if ( end > points )
		end = points;

	from = start > points ? size + 1 : py_point_byte ( text, size, start );
	to = py_point_byte ( text, size, end );
}

bool script::py_text_is ( py which, const char* text, int32_t size ) {
	if ( which == py::STR_ISASCII )
		return py_text_plain ( text, size );

	if ( size == 0 )
		return which == py::STR_ISPRINTABLE;

	bool cased = false;
	bool previous = false;

	for ( int32_t i = 0; i < size; i += py_point_length ( text, size, i ) ) {
		uint32_t code = py_point_at ( text, size, i );
		bool lower = base::unicode_is ( base::unicode_property::LOWERCASE, code );
		bool upper = base::unicode_is ( base::unicode_property::UPPERCASE, code );
		bool title = code >= 0x80 && py_category ( code, "Lt" );
		bool good = true;

		switch ( which ) {
			case py::STR_ISALPHA:
				good = py_category ( code, "L" );
				break;
			case py::STR_ISDECIMAL:
				good = py_category ( code, "Nd" );
				break;
			case py::STR_ISDIGIT:
				good = base::unicode_is ( base::unicode_property::DIGIT, code );
				break;
			case py::STR_ISNUMERIC:
				good = base::unicode_is ( base::unicode_property::NUMERIC, code );
				break;
			case py::STR_ISALNUM:
				good = py_category ( code, "L" ) || base::unicode_is ( base::unicode_property::NUMERIC, code );
				break;
			case py::STR_ISSPACE:
				good = py_space ( code );
				break;
			case py::STR_ISPRINTABLE:
				good = py_printable ( code );
				break;
			case py::STR_ISIDENTIFIER:
				good = base::unicode_is ( i == 0 ? base::unicode_property::ID_START : base::unicode_property::ID_CONTINUE, code );
				break;
			case py::STR_ISUPPER:
				good = !lower && !title;
				cased = cased || upper;
				break;
			case py::STR_ISLOWER:
				good = !upper && !title;
				cased = cased || lower;
				break;
			case py::STR_ISTITLE:
				if ( upper || title ) {
					if ( previous )
						return false;

					previous = true;
					cased = true;
				} else if ( lower ) {
					if ( !previous )
						return false;

					previous = true;
					cased = true;
				} else {
					previous = false;
				}

				break;
			default:
				return false;
		}

		if ( !good )
			return false;
	}

	if ( which == py::STR_ISUPPER || which == py::STR_ISLOWER || which == py::STR_ISTITLE )
		return cased;

	return true;
}

bool script::py_text_method ( machine& m, py which, py_args& given, value& out ) {
	const value& self = given.items [ 0 ];
	const char* text = self.ref->text.get ( ) ? self.ref->text.get ( ) : "";
	int32_t size = self.ref->text.size;
	const char* name = py_names [ static_cast < int32_t > ( which ) ];
	base::writer made;

	switch ( which ) {
		case py::STR_UPPER:
		case py::STR_LOWER:
		case py::STR_TITLE:
		case py::STR_CAPITALIZE: {
			if ( !py_need ( m, name, given, 1, 1 ) )
				return false;

			py_case ( text, size, which == py::STR_LOWER ? 0 : which == py::STR_UPPER ? 1 : which == py::STR_TITLE ? 2 : 3, made );
			out = py_new_text ( m, made );

			return true;
		}
		case py::STR_SWAPCASE:
		case py::STR_CASEFOLD:
			if ( !py_need ( m, name, given, 1, 1 ) )
				return false;

			py_case ( text, size, which == py::STR_SWAPCASE ? 4 : 5, made );
			out = py_new_text ( m, made );

			return true;
		case py::STR_STRIP:
		case py::STR_LSTRIP:
		case py::STR_RSTRIP: {
			if ( !py_need ( m, name, given, 1, 2 ) )
				return false;

			bool listed = given.count == 2 && given.items [ 1 ].type == kind::TEXT;
			const char* chars = listed ? ( given.items [ 1 ].ref->text.get ( ) ? given.items [ 1 ].ref->text.get ( ) : "" ) : "";
			int32_t chars_size = listed ? given.items [ 1 ].ref->text.size : 0;
			int32_t first = 0;
			int32_t last = size;

			if ( given.count == 2 && !listed && given.items [ 1 ].type != kind::NONE ) {
				base::writer message;

				message.add ( name ).add ( " arg must be None or str" );

				return vm_raise ( m, "TypeError", message.get ( ) );
			}

			if ( which != py::STR_RSTRIP ) {
				while ( first < last ) {
					int32_t used = py_point_length ( text, size, first );
					bool strip = listed ? py_text_holds ( chars, chars_size, text + first, used ) : py_space ( py_point_at ( text, size, first ) );

					if ( !strip )
						break;

					first += used;
				}
			}

			if ( which != py::STR_LSTRIP ) {
				while ( last > first ) {
					int32_t start = last - 1;

					while ( start > first && ( static_cast < uint8_t > ( text [ start ] ) & 0xc0 ) == 0x80 )
						start--;

					bool strip = listed ? py_text_holds ( chars, chars_size, text + start, last - start ) : py_space ( py_point_at ( text, size, start ) );

					if ( !strip )
						break;

					last = start;
				}
			}

			out = make_text ( *m.memory, text + first, last - first );

			return true;
		}
		case py::STR_SPLIT:
		case py::STR_RSPLIT: {
			if ( !py_need ( m, name, given, 1, 3 ) )
				return false;

			value sep = given.count >= 2 ? given.items [ 1 ] : py_keyword ( given, "sep" );
			value limit = given.count >= 3 ? given.items [ 2 ] : py_keyword ( given, "maxsplit" );
			int64_t most = limit.type == kind::INT ? limit.whole : -1;
			bool backward = which == py::STR_RSPLIT;
			base::list < value > found;

			out = make_list ( *m.memory );

			if ( sep.type != kind::TEXT && sep.type != kind::NONE ) {
				base::writer message;

				message.add ( "must be str or None, not " ).add ( type_name_in ( sep, style::PYTHON ) );

				return vm_raise ( m, "TypeError", message.get ( ) );
			}

			if ( sep.type != kind::TEXT && !backward ) {
				int32_t i = 0;

				while ( i < size ) {
					while ( i < size && py_space ( py_point_at ( text, size, i ) ) )
						i += py_point_length ( text, size, i );

					if ( i >= size )
						break;

					if ( most >= 0 && found.count ( ) >= most ) {
						found.push ( make_text ( *m.memory, text + i, size - i ) );
						break;
					}

					int32_t start = i;

					while ( i < size && !py_space ( py_point_at ( text, size, i ) ) )
						i += py_point_length ( text, size, i );

					found.push ( make_text ( *m.memory, text + start, i - start ) );
				}
			} else if ( sep.type != kind::TEXT ) {
				int32_t i = size;

				while ( i > 0 ) {
					while ( i > 0 && py_space ( py_point_at ( text, size, py_point_back ( text, i ) ) ) )
						i = py_point_back ( text, i );

					if ( i <= 0 )
						break;

					if ( most >= 0 && found.count ( ) >= most ) {
						found.push ( make_text ( *m.memory, text, i ) );
						break;
					}

					int32_t end = i;

					while ( i > 0 && !py_space ( py_point_at ( text, size, py_point_back ( text, i ) ) ) )
						i = py_point_back ( text, i );

					found.push ( make_text ( *m.memory, text + i, end - i ) );
				}
			} else {
				const char* cut = sep.ref->text.get ( ) ? sep.ref->text.get ( ) : "";
				int32_t cut_size = sep.ref->text.size;

				if ( cut_size == 0 )
					return vm_raise ( m, "ValueError", "empty separator" );

				if ( !backward ) {
					int32_t start = 0;

					for ( int32_t i = 0; i + cut_size <= size; ) {
						if ( ( most < 0 || found.count ( ) < most ) && base::same ( text + i, cut, cut_size ) ) {
							found.push ( make_text ( *m.memory, text + start, i - start ) );
							i += cut_size;
							start = i;
						} else {
							i++;
						}
					}

					found.push ( make_text ( *m.memory, text + start, size - start ) );
				} else {
					int32_t end = size;

					for ( int32_t i = size - cut_size; i >= 0; ) {
						if ( ( most < 0 || found.count ( ) < most ) && base::same ( text + i, cut, cut_size ) ) {
							found.push ( make_text ( *m.memory, text + i + cut_size, end - i - cut_size ) );
							end = i;
							i -= cut_size;
						} else {
							i--;
						}
					}

					found.push ( make_text ( *m.memory, text, end ) );
				}
			}

			if ( backward ) {
				for ( int32_t i = found.count ( ) - 1; i >= 0; i-- )
					out.ref->items.push ( found [ i ] );
			} else {
				out.ref->items = found;
			}

			return true;
		}
		case py::STR_JOIN: {
			if ( !py_need ( m, name, given, 2, 2 ) )
				return false;

			base::list < value > items;

			if ( !py_iterate ( m, given.items [ 1 ], items ) )
				return false;

			py_unwrap_all ( items.data ( ), items.count ( ) );

			for ( int32_t i = 0; i < items.count ( ); i++ ) {
				if ( items [ i ].type != kind::TEXT ) {
					base::writer message;

					message.add ( "sequence item " ).number ( i ).add ( ": expected str instance, " ).add ( type_name_in ( items [ i ], style::PYTHON ) ).add ( " found" );

					return vm_raise ( m, "TypeError", message.get ( ) );
				}

				if ( i > 0 )
					made.add ( text, size );

				made.add ( items [ i ].ref->text.get ( ) ? items [ i ].ref->text.get ( ) : "", items [ i ].ref->text.size );
			}

			out = py_new_text ( m, made );

			return true;
		}
		case py::STR_REPLACE: {
			if ( !py_need ( m, name, given, 3, 4 ) || given.items [ 1 ].type != kind::TEXT || given.items [ 2 ].type != kind::TEXT )
				return m.failed ? false : vm_raise ( m, "TypeError", "replace() arguments must be str" );

			const char* find = given.items [ 1 ].ref->text.get ( ) ? given.items [ 1 ].ref->text.get ( ) : "";
			int32_t find_size = given.items [ 1 ].ref->text.size;
			int64_t most = given.count == 4 && given.items [ 3 ].type == kind::INT ? given.items [ 3 ].whole : -1;
			int64_t done = 0;

			for ( int32_t i = 0; i <= size; i++ ) {
				if ( ( most < 0 || done < most ) && ( find_size == 0 || ( i + find_size <= size && base::same ( text + i, find, find_size ) ) ) ) {
					made.add ( given.items [ 2 ].ref->text.get ( ) ? given.items [ 2 ].ref->text.get ( ) : "", given.items [ 2 ].ref->text.size );
					done++;

					if ( find_size > 0 ) {
						i += find_size - 1;
						continue;
					}
				}

				if ( i < size )
					made.letter ( text [ i ] );
			}

			out = py_new_text ( m, made );

			return true;
		}
		case py::STR_STARTSWITH:
		case py::STR_ENDSWITH: {
			if ( !py_need ( m, name, given, 2, 4 ) )
				return false;

			int32_t from = 0;
			int32_t to = size;

			py_text_span ( given, 2, text, size, from, to );

			base::list < value > options;

			if ( given.items [ 1 ].type == kind::LIST )
				options = given.items [ 1 ].ref->items;
			else
				options.push ( given.items [ 1 ] );

			bool found = false;

			for ( const value& each : options ) {
				if ( each.type != kind::TEXT ) {
					base::writer message;

					message.add ( name ).add ( " first arg must be str or a tuple of str, not " ).add ( type_name_in ( each, style::PYTHON ) );

					return vm_raise ( m, "TypeError", message.get ( ) );
				}

				const char* part = each.ref->text.get ( ) ? each.ref->text.get ( ) : "";
				int32_t part_size = each.ref->text.size;
				bool fits = part_size <= to - from;
				int32_t at = which == py::STR_STARTSWITH ? from : to - part_size;

				for ( int32_t k = 0; k < part_size && fits; k++ )
					fits = text [ at + k ] == part [ k ];

				found = found || fits;
			}

			out = make_bool ( found );

			return true;
		}
		case py::STR_FIND:
		case py::STR_RFIND:
		case py::STR_INDEX:
		case py::STR_RINDEX:
		case py::STR_COUNT: {
			if ( !py_need ( m, name, given, 2, 4 ) )
				return false;

			if ( given.items [ 1 ].type != kind::TEXT ) {
				base::writer message;

				message.add ( "must be str, not " ).add ( type_name_in ( given.items [ 1 ], style::PYTHON ) );

				return vm_raise ( m, "TypeError", message.get ( ) );
			}

			const char* part = given.items [ 1 ].ref->text.get ( ) ? given.items [ 1 ].ref->text.get ( ) : "";
			int32_t part_size = given.items [ 1 ].ref->text.size;
			int32_t from = 0;
			int32_t to = size;
			bool backward = which == py::STR_RFIND || which == py::STR_RINDEX;
			int32_t hit = -1;
			int64_t count = 0;

			py_text_span ( given, 2, text, size, from, to );

			if ( part_size == 0 ) {
				if ( which == py::STR_COUNT ) {
					out = make_int ( from > to ? 0 : py_points ( text + from, to - from ) + 1 );

					return true;
				}

				hit = from > to ? -1 : backward ? to : from;
			}

			for ( int32_t i = backward ? to - part_size : from; part_size > 0 && ( backward ? i >= from : i + part_size <= to ); ) {
				bool same = true;

				for ( int32_t k = 0; k < part_size && same; k++ )
					same = text [ i + k ] == part [ k ];

				if ( same && which == py::STR_COUNT ) {
					count++;
					i += part_size;
					continue;
				}

				if ( same ) {
					hit = i;
					break;
				}

				i += backward ? -1 : 1;
			}

			if ( which == py::STR_COUNT ) {
				out = make_int ( count );

				return true;
			}

			if ( hit < 0 && ( which == py::STR_INDEX || which == py::STR_RINDEX ) )
				return vm_raise ( m, "ValueError", "substring not found" );

			out = make_int ( hit < 0 ? -1 : py_byte_point ( text, size, hit ) );

			return true;
		}
		case py::STR_FORMAT:
			return py_format_method ( m, given, out );
		case py::STR_ISDIGIT:
		case py::STR_ISALPHA:
		case py::STR_ISSPACE:
		case py::STR_ISALNUM:
		case py::STR_ISNUMERIC:
		case py::STR_ISDECIMAL:
		case py::STR_ISPRINTABLE:
		case py::STR_ISASCII:
		case py::STR_ISIDENTIFIER:
		case py::STR_ISUPPER:
		case py::STR_ISLOWER:
		case py::STR_ISTITLE: {
			if ( !py_need ( m, name, given, 1, 1 ) )
				return false;

			out = make_bool ( py_text_is ( which, text, size ) );

			return true;
		}
		case py::STR_CENTER:
		case py::STR_LJUST:
		case py::STR_RJUST: {
			if ( !py_need ( m, name, given, 2, 3 ) )
				return false;

			if ( given.items [ 1 ].type != kind::INT )
				return vm_raise ( m, "TypeError", "'str' object cannot be interpreted as an integer" );

			const char* fill = " ";
			int32_t fill_size = 1;

			if ( given.count == 3 ) {
				if ( given.items [ 2 ].type != kind::TEXT || py_points ( given.items [ 2 ].ref->text.get ( ) ? given.items [ 2 ].ref->text.get ( ) : "", given.items [ 2 ].ref->text.size ) != 1 )
					return vm_raise ( m, "TypeError", "The fill character must be exactly one character long" );

				fill = given.items [ 2 ].ref->text.get ( );
				fill_size = given.items [ 2 ].ref->text.size;
			}

			int64_t margin = given.items [ 1 ].whole - py_points ( text, size );
			int64_t left = which == py::STR_LJUST ? 0 : which == py::STR_RJUST ? margin : margin / 2 + ( margin & given.items [ 1 ].whole & 1 );

			if ( margin <= 0 ) {
				out = self;

				return true;
			}

			for ( int64_t i = 0; i < left; i++ )
				made.add ( fill, fill_size );

			made.add ( text, size );

			for ( int64_t i = left; i < margin; i++ )
				made.add ( fill, fill_size );

			out = py_new_text ( m, made );

			return true;
		}
		case py::STR_PARTITION:
		case py::STR_RPARTITION: {
			if ( !py_need ( m, name, given, 2, 2 ) )
				return false;

			if ( given.items [ 1 ].type != kind::TEXT ) {
				base::writer message;

				message.add ( "must be str, not " ).add ( type_name_in ( given.items [ 1 ], style::PYTHON ) );

				return vm_raise ( m, "TypeError", message.get ( ) );
			}

			const char* part = given.items [ 1 ].ref->text.get ( ) ? given.items [ 1 ].ref->text.get ( ) : "";
			int32_t part_size = given.items [ 1 ].ref->text.size;
			int32_t hit = -1;

			if ( part_size == 0 )
				return vm_raise ( m, "ValueError", "empty separator" );

			for ( int32_t i = which == py::STR_PARTITION ? 0 : size - part_size; i >= 0 && i + part_size <= size && hit < 0; i += which == py::STR_PARTITION ? 1 : -1 )
				if ( base::same ( text + i, part, part_size ) )
					hit = i;

			out = make_list ( *m.memory );
			out.ref->frozen = true;

			if ( hit < 0 ) {
				out.ref->items.push ( which == py::STR_PARTITION ? self : make_text ( *m.memory, "" ) );
				out.ref->items.push ( make_text ( *m.memory, "" ) );
				out.ref->items.push ( which == py::STR_PARTITION ? make_text ( *m.memory, "" ) : self );

				return true;
			}

			out.ref->items.push ( make_text ( *m.memory, text, hit ) );
			out.ref->items.push ( given.items [ 1 ] );
			out.ref->items.push ( make_text ( *m.memory, text + hit + part_size, size - hit - part_size ) );

			return true;
		}
		case py::STR_SPLITLINES: {
			if ( !py_need ( m, name, given, 1, 2 ) )
				return false;

			value keep_value = given.count == 2 ? given.items [ 1 ] : py_keyword ( given, "keepends" );
			bool keep = !vm_is_missing ( keep_value ) && truthy ( keep_value );
			int32_t start = 0;

			out = make_list ( *m.memory );

			for ( int32_t i = 0; i < size; ) {
				int32_t used = py_point_length ( text, size, i );
				uint32_t code = py_point_at ( text, size, i );

				if ( !py_line_break ( code ) ) {
					i += used;
					continue;
				}

				int32_t end = i;

				i += used;

				if ( code == '\r' && i < size && text [ i ] == '\n' )
					i++;

				out.ref->items.push ( make_text ( *m.memory, text + start, ( keep ? i : end ) - start ) );
				start = i;
			}

			if ( start < size )
				out.ref->items.push ( make_text ( *m.memory, text + start, size - start ) );

			return true;
		}
		case py::STR_EXPANDTABS: {
			if ( !py_need ( m, name, given, 1, 2 ) )
				return false;

			value width = given.count == 2 ? given.items [ 1 ] : py_keyword ( given, "tabsize" );
			int64_t tab = width.type == kind::INT ? width.whole : 8;
			int64_t column = 0;

			for ( int32_t i = 0; i < size; ) {
				int32_t used = py_point_length ( text, size, i );

				if ( text [ i ] == '\t' ) {
					int64_t spaces = tab > 0 ? tab - column % tab : 0;

					for ( int64_t k = 0; k < spaces; k++ )
						made.letter ( ' ' );

					column += spaces;
				} else {
					made.add ( text + i, used );
					column = text [ i ] == '\n' || text [ i ] == '\r' ? 0 : column + 1;
				}

				i += used;
			}

			out = py_new_text ( m, made );

			return true;
		}
		case py::STR_REMOVEPREFIX:
		case py::STR_REMOVESUFFIX: {
			if ( !py_need ( m, name, given, 2, 2 ) )
				return false;

			if ( given.items [ 1 ].type != kind::TEXT ) {
				base::writer message;

				message.add ( name ).add ( "() argument must be str, not " ).add ( type_name_in ( given.items [ 1 ], style::PYTHON ) );

				return vm_raise ( m, "TypeError", message.get ( ) );
			}

			int32_t part_size = given.items [ 1 ].ref->text.size;
			const char* part = given.items [ 1 ].ref->text.get ( ) ? given.items [ 1 ].ref->text.get ( ) : "";
			bool front = which == py::STR_REMOVEPREFIX;
			bool fits = part_size <= size;

			for ( int32_t k = 0; k < part_size && fits; k++ )
				fits = text [ front ? k : size - part_size + k ] == part [ k ];

			out = fits && part_size > 0 ? make_text ( *m.memory, front ? text + part_size : text, size - part_size ) : self;

			return true;
		}
		case py::STR_FORMAT_MAP: {
			if ( !py_need ( m, name, given, 2, 2 ) )
				return false;

			if ( given.items [ 1 ].type != kind::MAP ) {
				base::writer message;

				message.add ( "'" ).add ( type_name_in ( given.items [ 1 ], style::PYTHON ) ).add ( "' object is not a mapping" );

				return vm_raise ( m, "TypeError", message.get ( ) );
			}

			py_args mapped;

			mapped.items = given.items;
			mapped.count = 1;
			mapped.named = &given.items [ 1 ];

			return py_format_method ( m, mapped, out );
		}
		case py::STR_TRANSLATE: {
			if ( !py_need ( m, name, given, 2, 2 ) )
				return false;

			const value& table = given.items [ 1 ];

			for ( int32_t i = 0; i < size; ) {
				int32_t used = py_point_length ( text, size, i );
				int32_t at = table.type == kind::MAP ? map_find ( *table.ref, make_int ( py_point_at ( text, size, i ) ) ) : -1;

				if ( at < 0 ) {
					made.add ( text + i, used );
				} else {
					const value& with = table.ref->items [ at ];

					if ( with.type == kind::INT )
						py_point_put ( static_cast < uint32_t > ( with.whole ), made );
					else if ( with.type == kind::TEXT )
						made.add ( with.ref->text.get ( ) ? with.ref->text.get ( ) : "", with.ref->text.size );
					else if ( with.type != kind::NONE )
						return vm_raise ( m, "TypeError", "character mapping must return integer, None or str" );
				}

				i += used;
			}

			out = py_new_text ( m, made );

			return true;
		}
		case py::STR_MAKETRANS: {
			int32_t first = given.unbound ? 0 : 1;
			int32_t count = given.count - first;

			if ( count < 1 || count > 3 )
				return vm_raise ( m, "TypeError", "maketrans() takes at most 3 arguments" );

			const value& x = given.items [ first ];

			out = make_map ( *m.memory );

			if ( count == 1 ) {
				if ( x.type != kind::MAP )
					return vm_raise ( m, "TypeError", "if you give only one argument to maketrans it must be a dict" );

				for ( int32_t i = 0; i < x.ref->keys.count ( ); i++ ) {
					const value& key = x.ref->keys [ i ];

					if ( key.type == kind::TEXT && py_points ( key.ref->text.get ( ) ? key.ref->text.get ( ) : "", key.ref->text.size ) == 1 )
						map_put ( *out.ref, make_int ( py_point_at ( key.ref->text.get ( ), key.ref->text.size, 0 ) ), x.ref->items [ i ] );
					else if ( key.type == kind::INT )
						map_put ( *out.ref, key, x.ref->items [ i ] );
					else
						return vm_raise ( m, "ValueError", "string keys in translate table must be of length 1" );
				}

				return true;
			}

			const value& y = given.items [ first + 1 ];

			if ( x.type != kind::TEXT || y.type != kind::TEXT )
				return vm_raise ( m, "TypeError", "maketrans() arguments must be str" );

			const char* from = x.ref->text.get ( ) ? x.ref->text.get ( ) : "";
			const char* to = y.ref->text.get ( ) ? y.ref->text.get ( ) : "";

			if ( py_points ( from, x.ref->text.size ) != py_points ( to, y.ref->text.size ) )
				return vm_raise ( m, "ValueError", "the first two maketrans arguments must have equal length" );

			for ( int32_t i = 0, k = 0; i < x.ref->text.size; ) {
				map_put ( *out.ref, make_int ( py_point_at ( from, x.ref->text.size, i ) ), make_int ( py_point_at ( to, y.ref->text.size, k ) ) );
				i += py_point_length ( from, x.ref->text.size, i );
				k += py_point_length ( to, y.ref->text.size, k );
			}

			if ( count == 3 && given.items [ first + 2 ].type == kind::TEXT ) {
				const value& z = given.items [ first + 2 ];

				for ( int32_t i = 0; i < z.ref->text.size; i += py_point_length ( z.ref->text.get ( ), z.ref->text.size, i ) )
					map_put ( *out.ref, make_int ( py_point_at ( z.ref->text.get ( ), z.ref->text.size, i ) ), make_none ( ) );
			}

			return true;
		}
		case py::STR_ZFILL: {
			if ( !py_need ( m, name, given, 2, 2 ) )
				return false;

			if ( given.items [ 1 ].type != kind::INT ) {
				base::writer text;

				text.add ( "'" ).add ( type_name_in ( given.items [ 1 ], style::PYTHON ) ).add ( "' object cannot be interpreted as an integer" );

				return vm_raise ( m, "TypeError", text.get ( ) );
			}

			int64_t pad = given.items [ 1 ].whole - py_points ( text, size );
			int32_t start = size > 0 && ( text [ 0 ] == '-' || text [ 0 ] == '+' ) ? 1 : 0;

			made.add ( text, start );

			for ( int64_t i = 0; i < pad; i++ )
				made.letter ( '0' );

			made.add ( text + start, size - start );
			out = py_new_text ( m, made );

			return true;
		}
		default:
			return vm_fail ( m, "unknown str method" );
	}
}

bool script::py_list_method ( machine& m, py which, py_args& given, value& out ) {
	value& self = given.items [ 0 ];
	base::list < value >& items = self.ref->items;
	const char* name = py_names [ static_cast < int32_t > ( which ) ];

	switch ( which ) {
		case py::LIST_APPEND:
			if ( !py_need ( m, name, given, 2, 2 ) )
				return false;

			items.push ( given.items [ 1 ] );

			return true;
		case py::LIST_EXTEND: {
			base::list < value > more;

			if ( !py_need ( m, name, given, 2, 2 ) || !py_iterate ( m, given.items [ 1 ], more ) )
				return false;

			for ( const value& each : more )
				items.push ( each );

			return true;
		}
		case py::LIST_INSERT: {
			if ( !py_need ( m, name, given, 3, 3 ) )
				return false;

			if ( given.items [ 1 ].type != kind::INT )
				return vm_raise ( m, "TypeError", "'list' indices must be integers" );

			int64_t at = given.items [ 1 ].whole < 0 ? given.items [ 1 ].whole + items.count ( ) : given.items [ 1 ].whole;

			items.insert ( static_cast < int32_t > ( base::clamp ( at, 0ll, static_cast < int64_t > ( items.count ( ) ) ) ), given.items [ 2 ] );

			return true;
		}
		case py::LIST_POP: {
			if ( !py_need ( m, name, given, 1, 2 ) )
				return false;

			if ( items.empty ( ) )
				return vm_raise ( m, "IndexError", "pop from empty list" );

			int64_t at = given.count == 2 && given.items [ 1 ].type == kind::INT ? given.items [ 1 ].whole : -1;

			if ( at < 0 )
				at += items.count ( );

			if ( at < 0 || at >= items.count ( ) )
				return vm_raise ( m, "IndexError", "pop index out of range" );

			out = items [ static_cast < int32_t > ( at ) ];
			items.remove_at ( static_cast < int32_t > ( at ) );

			return true;
		}
		case py::LIST_REMOVE:
		case py::LIST_INDEX:
		case py::LIST_COUNT: {
			if ( !py_need ( m, name, given, 2, 2 ) )
				return false;

			int64_t count = 0;
			int32_t found = -1;

			for ( int32_t i = 0; i < items.count ( ); i++ ) {
				if ( same ( items [ i ], given.items [ 1 ] ) ) {
					count++;

					if ( found < 0 )
						found = i;
				}
			}

			if ( which == py::LIST_COUNT ) {
				out = make_int ( count );

				return true;
			}

			if ( found < 0 ) {
				base::writer message;

				if ( which == py::LIST_REMOVE ) {
					message.add ( "list.remove(x): x not in list" );
				} else {
					py_repr ( given.items [ 1 ], message );
					message.add ( " is not in " ).add ( self.ref->frozen ? "tuple" : "list" );
				}

				return vm_raise ( m, "ValueError", message.get ( ) );
			}

			if ( which == py::LIST_INDEX )
				out = make_int ( found );
			else
				items.remove_at ( found );

			return true;
		}
		case py::LIST_SORT: {
			if ( !py_need ( m, name, given, 1, 1 ) )
				return false;

			value key = py_keyword ( given, "key" );
			value reverse = py_keyword ( given, "reverse" );
			base::list < value > keys;

			for ( const value& each : items ) {
				value made = each;

				if ( !vm_is_missing ( key ) && key.type != kind::NONE && !py_call_value ( m, key, &each, 1, made ) )
					return false;

				keys.push ( made );
			}

			return py_sort ( m, self.ref->items, keys, !vm_is_missing ( reverse ) && truthy ( reverse ) );
		}
		case py::LIST_REVERSE:
			for ( int32_t i = 0, k = items.count ( ) - 1; i < k; i++, k-- ) {
				value held = items [ i ];

				items [ i ] = items [ k ];
				items [ k ] = held;
			}

			return true;
		case py::LIST_CLEAR:
			items.clear ( );

			return true;
		case py::LIST_COPY:
			out = make_list ( *m.memory );
			out.ref->items = items;

			return true;
		default:
			return vm_fail ( m, "unknown list method" );
	}
}

bool script::py_dict_method ( machine& m, py which, py_args& given, value& out ) {
	const char* name = py_names [ static_cast < int32_t > ( which ) ];

	if ( which == py::DICT_FROMKEYS ) {
		int32_t first = given.unbound ? 0 : 1;
		base::list < value > keys;

		if ( given.count - first < 1 || given.count - first > 2 ) {
			base::writer text;

			text.add ( "fromkeys expected at least 1 argument, got " ).number ( given.count - first );

			return vm_raise ( m, "TypeError", text.get ( ) );
		}

		if ( !py_iterate ( m, given.items [ first ], keys ) )
			return false;

		out = make_map ( *m.memory );

		for ( const value& key : keys )
			map_put ( *out.ref, key, given.count - first == 2 ? given.items [ first + 1 ] : make_none ( ) );

		return true;
	}

	value& self = given.items [ 0 ];

	switch ( which ) {
		case py::DICT_KEYS:
		case py::DICT_VALUES:
		case py::DICT_ITEMS:
			out = make_list ( *m.memory );

			for ( int32_t i = 0; i < self.ref->keys.count ( ); i++ ) {
				if ( which == py::DICT_ITEMS ) {
					value pair = make_list ( *m.memory );

					pair.ref->frozen = true;
					pair.ref->items.push ( self.ref->keys [ i ] );
					pair.ref->items.push ( self.ref->items [ i ] );
					out.ref->items.push ( pair );
				} else {
					out.ref->items.push ( which == py::DICT_KEYS ? self.ref->keys [ i ] : self.ref->items [ i ] );
				}
			}

			return true;
		case py::DICT_GET: {
			if ( !py_need ( m, name, given, 2, 3 ) )
				return false;

			int32_t at = -1;

			if ( !py_map_find ( m, *self.ref, given.items [ 1 ], at ) )
				return false;

			out = at >= 0 ? self.ref->items [ at ] : given.count == 3 ? given.items [ 2 ] : make_none ( );

			return true;
		}
		case py::DICT_UPDATE:
			if ( given.count == 2 && given.items [ 1 ].type == kind::MAP ) {
				for ( int32_t i = 0; i < given.items [ 1 ].ref->keys.count ( ); i++ )
					map_put ( *self.ref, given.items [ 1 ].ref->keys [ i ], given.items [ 1 ].ref->items [ i ] );
			} else if ( given.count == 2 ) {
				base::list < value > pairs;

				if ( !py_iterate ( m, given.items [ 1 ], pairs ) )
					return false;

				for ( int32_t i = 0; i < pairs.count ( ); i++ ) {
					base::list < value > pair;

					if ( !py_iterate ( m, pairs [ i ], pair ) )
						return false;

					if ( pair.count ( ) != 2 ) {
						base::writer text;

						text.add ( "dictionary update sequence element #" ).number ( i ).add ( " has length " ).number ( pair.count ( ) ).add ( "; 2 is required" );

						return vm_raise ( m, "ValueError", text.get ( ) );
					}

					map_put ( *self.ref, pair [ 0 ], pair [ 1 ] );
				}
			}

			if ( given.named )
				for ( int32_t i = 0; i < given.named->ref->keys.count ( ); i++ )
					map_put ( *self.ref, given.named->ref->keys [ i ], given.named->ref->items [ i ] );

			return true;
		case py::DICT_POP: {
			if ( !py_need ( m, name, given, 2, 3 ) )
				return false;

			int32_t at = -1;

			if ( !py_map_find ( m, *self.ref, given.items [ 1 ], at ) )
				return false;

			if ( at < 0 ) {
				if ( given.count == 3 ) {
					out = given.items [ 2 ];

					return true;
				}

				base::writer message;

				py_repr ( given.items [ 1 ], message );

				return vm_raise ( m, "KeyError", message.get ( ) );
			}

			out = self.ref->items [ at ];
			self.ref->keys.remove_at ( at );
			self.ref->items.remove_at ( at );

			return true;
		}
		case py::DICT_SETDEFAULT: {
			if ( !py_need ( m, name, given, 2, 3 ) )
				return false;

			int32_t at = -1;

			if ( !py_map_find ( m, *self.ref, given.items [ 1 ], at ) )
				return false;

			if ( at < 0 ) {
				out = given.count == 3 ? given.items [ 2 ] : make_none ( );
				map_put ( *self.ref, given.items [ 1 ], out );
			} else {
				out = self.ref->items [ at ];
			}

			return true;
		}
		case py::DICT_CLEAR:
			self.ref->keys.clear ( );
			self.ref->items.clear ( );

			return true;
		case py::DICT_COPY:
			out = make_map ( *m.memory );
			out.ref->keys = self.ref->keys;
			out.ref->items = self.ref->items;

			return true;
		case py::DICT_POPITEM: {
			if ( !py_need ( m, name, given, 1, 1 ) )
				return false;

			int32_t at = self.ref->keys.count ( ) - 1;

			if ( at < 0 )
				return vm_raise ( m, "KeyError", "'popitem(): dictionary is empty'" );

			out = make_list ( *m.memory );
			out.ref->frozen = true;
			out.ref->items.push ( self.ref->keys [ at ] );
			out.ref->items.push ( self.ref->items [ at ] );
			self.ref->keys.remove_at ( at );
			self.ref->items.remove_at ( at );

			return true;
		}
		default:
			return vm_fail ( m, "unknown dict method" );
	}
}

bool script::py_object_call ( machine& m, py which, py_args& given, value& out ) {
	switch ( which ) {
		case py::PYCLASS:
			return py_class_build ( m, given.items, given.count, out );
		case py::PYSUPER:
			return py_super_make ( m, given.items, given.count, out );
		case py::PYUNBOUND:
			out = make_none ( );
			out.flag = true;
			return true;
		case py::PYMODULE:
			out.type = kind::CLASS;
			out.ref = heap_new ( *m.memory, kind::CLASS );
			out.ref->text = given.count > 0 && given.items [ 0 ].type == kind::TEXT ? given.items [ 0 ].ref->text : base::text ( "module" );
			out.ref->role = value_role_module;

			if ( given.named ) {
				out.ref->keys = given.named->ref->keys;
				out.ref->items = given.named->ref->items;
			}

			for ( const value& each : out.ref->items )
				if ( each.type == kind::CLASS && each.ref->role != value_role_module && base::equal ( class_module ( each ), "__main__" ) )
					map_put ( *m.memory, *each.ref, "__module__", make_text ( *m.memory, out.ref->text.get ( ) ) );

			return true;
		case py::ISSUBCLASS: {
			if ( !py_need ( m, "issubclass", given, 2, 2 ) )
				return false;

			const value& one = given.items [ 0 ];
			base::list < value > kinds;
			bool found = false;

			if ( one.type != kind::CLASS && !( one.type == kind::NATIVE && one.ref->native >= py_base ) )
				return vm_raise ( m, "TypeError", "issubclass() arg 1 must be a class" );

			if ( given.items [ 1 ].type == kind::LIST )
				kinds = given.items [ 1 ].ref->items;
			else
				kinds.push ( given.items [ 1 ] );

			for ( const value& each : kinds ) {
				value hook;

				if ( py_meta_ready ( each ) && py_class_find ( py_meta_of ( each ), "__subclasscheck__", hook ) && hook.type == kind::FUNCTION ) {
					value pair [ 2 ] = { each, one };
					value got;

					if ( !py_call_value ( m, hook, pair, 2, got ) )
						return false;

					found = found || truthy ( got );
					continue;
				}

				if ( each.type == kind::CLASS && each.ref->text.is ( "object" ) && each.ref->held.type != kind::CLASS && each.ref->ups.count ( ) <= 1 ) {
					found = true;
					continue;
				}

				if ( each.type == kind::CLASS ) {
					found = found || ( one.type == kind::CLASS && py_is_subclass ( one, each ) );
					continue;
				}

				if ( each.type != kind::NATIVE || each.ref->native < py_base )
					return vm_raise ( m, "TypeError", "issubclass() arg 2 must be a class, a tuple of classes, or a union" );

				if ( one.type == kind::NATIVE ) {
					found = found || ( one.ref->native == each.ref->native && ( one.ref->native != py_base + static_cast < int32_t > ( py::EXCEPTION ) || error_matches ( one.ref->text.get ( ), each.ref->text.get ( ) ) ) );
					found = found || ( one.ref->native == py_base + static_cast < int32_t > ( py::BOOL ) && each.ref->native == py_base + static_cast < int32_t > ( py::INT ) );
					continue;
				}

				int32_t layout = py_builtin_kind ( one );

				if ( layout >= 0 && ( py_base + layout == each.ref->native || ( layout == static_cast < int32_t > ( py::BOOL ) && each.ref->native == py_base + static_cast < int32_t > ( py::INT ) ) ) ) {
					found = true;
					continue;
				}

				if ( each.ref->native != py_base + static_cast < int32_t > ( py::EXCEPTION ) || one.ref->native < 0 )
					continue;

				for ( object* step : one.ref->ups )
					found = found || step->text.is ( each.ref->text.get ( ) );

				found = found || py_exception_class_matches ( one, each.ref->text.get ( ), 0 );
			}

			out = make_bool ( found );

			return true;
		}
		case py::PYNAMESPACE: {
			out = make_map ( *m.memory );

			if ( given.count < 1 || given.items [ 0 ].type != kind::LIST )
				return true;

			const value& names = given.items [ 0 ];

			for ( int32_t i = 0; i < names.ref->items.count ( ) && i + 1 < given.count; i++ )
				if ( !vm_is_missing ( given.items [ i + 1 ] ) )
					map_put ( *out.ref, names.ref->items [ i ], given.items [ i + 1 ] );

			return true;
		}
		case py::NEXT_ITEM: {
			if ( !py_need ( m, "next", given, 1, 2 ) )
				return false;

			if ( given.items [ 0 ].type == kind::INSTANCE ) {
				value source = given.items [ 0 ];
				value fallback = given.count > 1 ? given.items [ 1 ] : make_none ( );
				bool found = false;
				bool done = false;

				if ( given.count < 2 ) {
					if ( !py_dunder ( m, source, "__next__", nullptr, 0, out, found ) )
						return false;

					if ( found )
						return true;
				} else {
					if ( !py_iter_step ( m, source, out, done ) )
						return false;

					if ( done )
						out = fallback;

					return true;
				}
			}

			if ( given.items [ 0 ].type != kind::GENERATOR ) {
				base::writer text;

				text.add ( "'" ).add ( type_name_in ( given.items [ 0 ], style::PYTHON ) ).add ( "' object is not an iterator" );

				return vm_raise ( m, "TypeError", text.get ( ) );
			}

			value source = given.items [ 0 ];
			value fallback = given.count > 1 ? given.items [ 1 ] : make_none ( );
			bool has_fallback = given.count > 1;
			bool done = false;

			if ( !py_generator_next ( m, source, out, done ) )
				return false;

			if ( !done )
				return true;

			if ( has_fallback ) {
				out = fallback;

				return true;
			}

			return vm_raise ( m, "StopIteration", "" );
		}
		case py::STATICMETHOD:
		case py::CLASSMETHOD:
		case py::PROPERTY:
			if ( !py_need ( m, py_names [ static_cast < int32_t > ( which ) ], given, 1, which == py::PROPERTY ? 4 : 1 ) )
				return false;

			if ( !py_role_make ( m, given.items [ 0 ], which == py::STATICMETHOD ? py_role_static : which == py::CLASSMETHOD ? py_role_class : py_role_property, out ) )
				return false;

			if ( which == py::PROPERTY && given.count > 1 && given.items [ 1 ].type == kind::FUNCTION )
				out.ref->held = given.items [ 1 ];

			return true;
		case py::TYPE: {
			if ( given.label && base::equal ( given.label, "NoneType" ) ) {
				if ( given.count > 0 )
					return vm_raise ( m, "TypeError", "NoneType takes no arguments" );

				out = make_none ( );

				return true;
			}

			if ( given.label && !base::equal ( given.label, "type" ) ) {
				base::writer text;

				text.add ( "cannot create '" ).add ( given.label ).add ( "' instances" );

				return vm_raise ( m, "TypeError", text.get ( ) );
			}

			if ( given.count == 3 ) {
				if ( given.items [ 0 ].type != kind::TEXT )
					return vm_raise ( m, "TypeError", "type.__new__() argument 1 must be str, not " );

				if ( given.items [ 1 ].type != kind::LIST || !given.items [ 1 ].ref->frozen ) {
					base::writer text;

					text.add ( "type.__new__() argument 2 must be tuple, not " ).add ( type_name_in ( given.items [ 1 ], style::PYTHON ) );

					return vm_raise ( m, "TypeError", text.get ( ) );
				}

				if ( given.items [ 2 ].type != kind::MAP || value_is_set ( given.items [ 2 ] ) ) {
					base::writer text;

					text.add ( "type.__new__() argument 3 must be dict, not " ).add ( type_name_in ( given.items [ 2 ], style::PYTHON ) );

					return vm_raise ( m, "TypeError", text.get ( ) );
				}

				return py_type_new_class ( m, make_none ( ), given.items, 3, false, out );
			}

			if ( given.count != 1 )
				return vm_raise ( m, "TypeError", "type() takes 1 or 3 arguments" );

			const value& one = given.items [ 0 ];

			if ( one.type == kind::INSTANCE ) {
				out = one.ref->role == py_role_super ? py_native ( *m.memory, py::TYPE, "super" ) : one.ref->held;

				return true;
			}

			if ( py_meta_ready ( one ) ) {
				out = py_meta_of ( one );

				return true;
			}

			if ( one.type == kind::ERROR && one.ref->held.ref && one.ref->held.ref->text.get ( ) ) {
				out = py_native ( *m.memory, py::EXCEPTION, one.ref->held.ref->text.get ( ) );

				return true;
			}

			py found = one.type == kind::INT || one.type == kind::BIG ? py::INT : one.type == kind::BOOL ? py::BOOL : one.type == kind::REAL ? py::FLOAT : one.type == kind::TEXT ? py::STR : value_is_set ( one ) ? ( one.ref->frozen ? py::FROZENSET : py::SET ) : one.type == kind::MAP ? py::DICT : one.type == kind::LIST ? ( one.ref->frozen ? py::TUPLE : py::LIST ) : one.type == kind::BYTES ? ( one.ref->frozen ? py::BYTES_TYPE : py::BYTEARRAY_TYPE ) : py::TYPE;
			const char* label = found == py::TYPE ? type_name_in ( one, style::PYTHON ) : py_names [ static_cast < int32_t > ( found ) ];

			if ( one.type == kind::NATIVE )
				label = one.ref->role == value_role_type ? "type" : one.ref->role == value_role_constant ? ( one.ref->text.is ( "Ellipsis" ) ? "ellipsis" : "NotImplementedType" ) : !one.ref->bound && one.ref->text.get ( ) && base::find ( one.ref->text.get ( ), "." ) > 0 ? "method_descriptor" : "builtin_function_or_method";
			else if ( one.type == kind::FUNCTION && one.ref->bound )
				label = "method";

			out = py_native ( *m.memory, found, label );

			return true;
		}
		case py::HASATTR:
		case py::GETATTR: {
			if ( !py_need ( m, py_names [ static_cast < int32_t > ( which ) ], given, 2, which == py::GETATTR ? 3 : 2 ) )
				return false;

			if ( given.items [ 1 ].type != kind::TEXT ) {
				base::writer text;

				text.add ( "attribute name must be string, not '" ).add ( type_name_in ( given.items [ 1 ], style::PYTHON ) ).add ( "'" );

				return vm_raise ( m, "TypeError", text.get ( ) );
			}

			bool found = false;
			value got;
			int32_t depth = m.frames.count ( );
			int32_t height = m.stack.count ( );
			int32_t guards = m.handlers.count ( );

			if ( !py_attribute ( m, given.items [ 0 ], given.items [ 1 ].ref->text.get ( ), got, found ) ) {
				bool missing = !m.fatal && ( ( m.thrown.type == kind::ERROR && error_matches ( m.thrown.ref->held.ref->text.get ( ), "AttributeError" ) ) || ( m.thrown.type == kind::INSTANCE && py_is_exception ( m.thrown ) && py_exception_matches ( m.thrown, "AttributeError" ) ) );

				if ( !missing || ( which == py::GETATTR && given.count < 3 ) )
					return false;

				py_absorb ( m, depth, height, guards );
				found = false;
			}

			if ( !found && given.items [ 0 ].type == kind::ERROR ) {
				value tried;

				if ( vm_member ( m, given.items [ 0 ], given.items [ 1 ], tried ) ) {
					found = true;
					got = tried;
				} else if ( m.thrown.type == kind::ERROR && error_matches ( m.thrown.ref->held.ref->text.get ( ), "AttributeError" ) ) {
					m.failed = false;
					m.error.clear ( );
				} else {
					return false;
				}
			}

			if ( which == py::HASATTR ) {
				out = make_bool ( found );

				return true;
			}

			if ( found ) {
				out = got;

				return true;
			}

			if ( given.count == 3 ) {
				out = given.items [ 2 ];

				return true;
			}

			base::writer text;

			text.add ( "'" ).add ( type_name_in ( given.items [ 0 ], style::PYTHON ) ).add ( "' object has no attribute '" ).add ( given.items [ 1 ].ref->text.get ( ) ).add ( "'" );

			return vm_raise ( m, "AttributeError", text.get ( ) );
		}
		case py::SETATTR: {
			if ( !py_need ( m, "setattr", given, 3, 3 ) )
				return false;

			if ( given.items [ 1 ].type != kind::TEXT )
				return vm_raise ( m, "TypeError", "attribute name must be string" );

			if ( given.items [ 0 ].type == kind::ERROR && given.items [ 1 ].ref->text.get ( ) && given.items [ 1 ].ref->text.get ( ) [ 0 ] != '\x01' ) {
				map_put ( *given.items [ 0 ].ref, given.items [ 1 ], given.items [ 2 ] );
				out = make_none ( );

				return true;
			}

			if ( given.items [ 0 ].type != kind::INSTANCE && given.items [ 0 ].type != kind::CLASS ) {
				base::writer text;

				text.add ( "'" ).add ( type_name_in ( given.items [ 0 ], style::PYTHON ) ).add ( "' object has no attribute '" ).add ( given.items [ 1 ].ref->text.get ( ) ).add ( "'" );

				return vm_raise ( m, "AttributeError", text.get ( ) );
			}

			return py_attribute_set ( m, given.items [ 0 ], given.items [ 1 ].ref->text.get ( ), given.items [ 2 ] );
		}
		default:
			return vm_raise ( m, "TypeError", "unknown object function" );
	}
}

bool script::py_call ( machine& m, int32_t code, const char* text, value* args, int32_t count, value& out ) {
	py which = static_cast < py > ( code );
	py_args given;
	const char* name = py_names [ code ];

	given.items = args;
	given.count = count;
	given.unbound = text && base::find ( text, "." ) >= 0;
	given.label = text;

	if ( m.named_native && count > 0 && args [ count - 1 ].type == kind::MAP ) {
		given.named = &args [ count - 1 ];
		given.count--;
	}

	out = make_none ( );

	if ( py_unwraps ( which ) )
		py_unwrap_all ( args, given.count );

	if ( which == py::TYPE_NEW )
		return py_type_new ( m, given, out );

	if ( which == py::PYANNOTATE || which == py::PYANNOTATED )
		return py_annotate ( m, which == py::PYANNOTATED, given, out );

	if ( which == py::TYPE_DUNDER )
		return py_type_dunder ( m, given, out );

	if ( which >= py::LIST_APPEND && which <= py::LIST_COPY )
		return py_list_method ( m, which, given, out );

	if ( which >= py::STR_UPPER && which <= py::STR_MAKETRANS )
		return py_text_method ( m, which, given, out );

	if ( which >= py::DICT_KEYS && which <= py::DICT_FROMKEYS )
		return py_dict_method ( m, which, given, out );

	if ( which >= py::MATH_SQRT && which <= py::MATH_FMA )
		return py_math ( m, which, given, out );

	if ( which >= py::NUM_TO_BYTES && which <= py::NUM_FROMHEX )
		return py_number_method ( m, which, given, out );

	if ( which >= py::STR_ENCODE && which <= py::BYTES_COPY )
		return py_bytes_method ( m, which, given, out );

	if ( which == py::STRUCT_CALL )
		return py_struct_call ( m, given, out );

	if ( which == py::BINASCII_CALL )
		return py_binascii_call ( m, given, out );

	if ( which == py::SYSTEM_CALL )
		return py_system_call ( m, given, out );

	if ( which == py::REGEX_CALL )
		return py_regex_call ( m, given, out );

	if ( which == py::UNICODEDATA_CALL )
		return py_unicodedata_call ( m, given, out );

	if ( which == py::NOT_IMPLEMENTED || which == py::ELLIPSIS )
		return vm_raise ( m, "TypeError", which == py::ELLIPSIS ? "'ellipsis' object is not callable" : "'NotImplementedType' object is not callable" );

	if ( which == py::HASH_DIGEST || which == py::HASH_PBKDF2 )
		return py_digest_call ( m, which, given, out );

	if ( which == py::BYTES_TYPE || which == py::BYTEARRAY_TYPE )
		return py_bytes_make ( m, which, given, out );

	if ( which >= py::ASCII && which <= py::FILE_EXISTS )
		return py_extra_call ( m, which, given, out );

	if ( which >= py::MT_SEED && which <= py::MT_ENTROPY )
		return py_twister_call ( m, which, given, out );

	if ( which >= py::TYPE && which <= py::NEXT_ITEM )
		return py_object_call ( m, which, given, out );

	if ( which >= py::SET && which <= py::SET_ISDISJOINT )
		return py_set_call ( m, which, given, out );

	if ( which >= py::GEN_SEND && which <= py::GEN_CLOSE )
		return py_generator_call ( m, which, given, out );

	switch ( which ) {
		case py::PRINT: {
			value sep = py_keyword ( given, "sep" );
			value end = py_keyword ( given, "end" );
			base::writer line;

			for ( int32_t i = 0; i < given.count; i++ ) {
				if ( i > 0 && !vm_is_missing ( sep ) && sep.type == kind::TEXT )
					line.add ( sep.ref->text.get ( ), sep.ref->text.size );
				else if ( i > 0 )
					line.letter ( ' ' );

				if ( !py_show ( m, given.items [ i ], line, false ) )
					return false;
			}

			if ( !vm_is_missing ( end ) && end.type == kind::TEXT )
				line.add ( end.ref->text.get ( ), end.ref->text.size );
			else if ( vm_is_missing ( end ) || end.type == kind::NONE )
				line.letter ( '\n' );

			value target = py_keyword ( given, "file" );

			if ( vm_is_missing ( target ) || target.type == kind::NONE ) {
				value system = map_get ( *m.globals, "__module_sys" );

				target = system.type == kind::CLASS ? map_get ( *system.ref, "stdout" ) : make_none ( );
			}

			if ( target.type == kind::INSTANCE && !( target.ref->held.ref && target.ref->held.ref->text.is ( "_Stream" ) ) ) {
				value write;
				value text = make_text ( *m.memory, line.size ( ) ? line.get ( ) : "", line.size ( ) );
				value ignored;
				bool found = false;

				if ( !py_attribute ( m, target, "write", write, found ) )
					return false;

				if ( !found ) {
					base::writer message;

					message.add ( "'" ).add ( type_name_in ( target, style::PYTHON ) ).add ( "' object has no attribute 'write'" );

					return vm_raise ( m, "AttributeError", message.get ( ) );
				}

				return py_call_value ( m, write, &text, 1, ignored );
			}

			if ( m.output )
				m.output->add ( line.size ( ) ? line.get ( ) : "", line.size ( ) );

			return true;
		}
		case py::LEN: {
			if ( !py_need ( m, "len", given, 1, 1 ) )
				return false;

			const value& one = given.items [ 0 ];

			if ( one.type == kind::INSTANCE || py_meta_ready ( one ) ) {
				bool found = false;

				if ( !py_dunder ( m, one, "__len__", nullptr, 0, out, found ) )
					return false;

				if ( found && out.type == kind::INT && out.whole >= 0 )
					return true;

				if ( found )
					return vm_raise ( m, "TypeError", "__len__() should return an int of zero or more" );
			}

			if ( one.type == kind::TEXT )
				out = make_int ( py_points ( one.ref->text.get ( ) ? one.ref->text.get ( ) : "", one.ref->text.size ) );
			else if ( one.type == kind::BYTES )
				out = make_int ( one.ref->text.size );
			else if ( one.type == kind::LIST )
				out = make_int ( one.ref->items.count ( ) );
			else if ( one.type == kind::MAP )
				out = make_int ( one.ref->keys.count ( ) );
			else {
				base::writer message;

				message.add ( "object of type '" ).add ( type_name_in ( one, style::PYTHON ) ).add ( "' has no len()" );

				return vm_raise ( m, "TypeError", message.get ( ) );
			}

			return true;
		}
		case py::RANGE: {
			if ( !py_need ( m, "range", given, 1, 3 ) )
				return false;

			for ( int32_t i = 0; i < given.count; i++ ) {
				if ( given.items [ i ].type != kind::INT && given.items [ i ].type != kind::BOOL ) {
					base::writer message;

					message.add ( "'" ).add ( type_name_in ( given.items [ i ], style::PYTHON ) ).add ( "' object cannot be interpreted as an integer" );

					return vm_raise ( m, "TypeError", message.get ( ) );
				}
			}

			int64_t start = given.count >= 2 ? given.items [ 0 ].whole : 0;
			int64_t stop = given.count >= 2 ? given.items [ 1 ].whole : given.items [ 0 ].whole;
			int64_t step = given.count == 3 ? given.items [ 2 ].whole : 1;

			if ( step == 0 )
				return vm_raise ( m, "ValueError", "range() arg 3 must not be zero" );

			int64_t size = step > 0 ? ( stop > start ? ( stop - start + step - 1 ) / step : 0 ) : ( start > stop ? ( start - stop - step - 1 ) / -step : 0 );

			if ( size > 50000000 )
				return vm_raise ( m, "MemoryError", "range is too large to list" );

			out = make_list ( *m.memory );

			for ( int64_t i = start; step > 0 ? i < stop : i > stop; i += step )
				out.ref->items.push ( make_int ( i ) );

			return true;
		}
		case py::STR:
		case py::REPR: {
			base::writer made;

			if ( given.count == 0 ) {
				out = make_text ( *m.memory, "" );

				return true;
			}

			value encoding = given.count > 1 ? given.items [ 1 ] : py_keyword ( given, "encoding" );
			value errors = given.count > 2 ? given.items [ 2 ] : py_keyword ( given, "errors" );

			if ( which == py::STR && ( !vm_is_missing ( encoding ) || !vm_is_missing ( errors ) ) ) {
				const value& source = given.items [ 0 ];
				base::list < char > data;

				if ( source.type == kind::TEXT )
					return vm_raise ( m, "TypeError", "decoding str is not supported" );

				if ( source.type != kind::BYTES ) {
					base::writer text;

					text.add ( "decoding to str: need a bytes-like object, " ).add ( type_name_in ( source, style::PYTHON ) ).add ( " found" );

					return vm_raise ( m, "TypeError", text.get ( ) );
				}

				if ( !py_decode ( m, source.ref->text.chars, source.ref->text.size, !vm_is_missing ( encoding ) && encoding.type == kind::TEXT ? encoding.ref->text.get ( ) : "utf-8", !vm_is_missing ( errors ) && errors.type == kind::TEXT ? errors.ref->text.get ( ) : "strict", data ) )
					return false;

				out = make_text ( *m.memory, data.data ( ), data.count ( ) );

				return true;
			}

			if ( !py_show ( m, given.items [ 0 ], made, which == py::REPR ) )
				return false;

			out = py_new_text ( m, made );

			return true;
		}
		case py::INT: {
			if ( given.count == 0 ) {
				out = make_int ( 0 );

				return true;
			}

			const value& one = given.items [ 0 ];

			if ( one.type == kind::TEXT || one.type == kind::BYTES ) {
				int64_t whole = 0;
				base::writer trimmed;

				py_ascii_number ( one.ref->text.get ( ) ? one.ref->text.get ( ) : "", one.ref->text.size, trimmed );

				value named_base = py_keyword ( given, "base" );
				int64_t radix = given.count > 1 && given.items [ 1 ].type == kind::INT ? given.items [ 1 ].whole : named_base.type == kind::INT ? named_base.whole : 10;
				const char* digits = trimmed.size ( ) ? trimmed.get ( ) : "";
				bool negative = false;
				limbs parts;
				base::writer bare;

				if ( radix != 0 && ( radix < 2 || radix > 36 ) )
					return vm_raise ( m, "ValueError", "int() base must be >= 2 and <= 36, or 0" );

				if ( digits [ 0 ] == '-' || digits [ 0 ] == '+' ) {
					bare.letter ( digits [ 0 ] );
					digits++;
				}

				char mark = digits [ 0 ] == '0' ? digits [ 1 ] : 0;
				int64_t marked = mark == 'x' || mark == 'X' ? 16 : mark == 'o' || mark == 'O' ? 8 : mark == 'b' || mark == 'B' ? 2 : 0;

				if ( marked != 0 && ( radix == 0 || radix == marked ) ) {
					radix = marked;
					digits += 2;
				}

				if ( radix == 0 )
					radix = 10;

				bare.add ( digits );

				bool small = radix == 10 && trimmed.size ( ) && base::parse_whole_checked ( trimmed.get ( ), whole );

				if ( !small && ( !bare.size ( ) || !big_parse ( bare.get ( ), static_cast < int32_t > ( radix ), negative, parts ) ) ) {
					base::writer message;

					message.add ( "invalid literal for int() with base " ).number ( given.count > 1 && given.items [ 1 ].type == kind::INT ? given.items [ 1 ].whole : 10 ).add ( ": " );
					py_repr ( one, message );

					return vm_raise ( m, "ValueError", message.get ( ) );
				}

				out = small ? make_int ( whole ) : make_big ( *m.memory, negative, parts );

				return true;
			}

			if ( one.type == kind::REAL ) {
				if ( one.real != one.real )
					return vm_raise ( m, "ValueError", "cannot convert float NaN to integer" );

				if ( one.real - one.real != 0.0 )
					return vm_raise ( m, "OverflowError", "cannot convert float infinity to integer" );

				if ( one.real > -9.2e18 && one.real < 9.2e18 ) {
					out = make_int ( static_cast < int64_t > ( one.real ) );

					return true;
				}

				bool negative = false;
				limbs parts;

				big_from_real ( one.real, negative, parts );
				out = make_big ( *m.memory, negative, parts );

				return true;
			}

			if ( one.type == kind::BIG ) {
				out = one;

				return true;
			}

			if ( one.type == kind::INT || one.type == kind::BOOL ) {
				out = make_int ( one.type == kind::BOOL ? ( one.flag ? 1 : 0 ) : one.whole );

				return true;
			}

			if ( one.type == kind::INSTANCE ) {
				const char* hooks [ 3 ] = { "__int__", "__index__", "__trunc__" };

				for ( const char* hook : hooks ) {
					bool found = false;

					if ( !py_dunder ( m, one, hook, nullptr, 0, out, found ) )
						return false;

					if ( !found )
						continue;

					if ( out.type == kind::INT || out.type == kind::BIG || out.type == kind::BOOL ) {
						if ( out.type == kind::BOOL )
							out = make_int ( out.flag ? 1 : 0 );

						return true;
					}

					base::writer message;

					message.add ( hook ).add ( " returned non-int (type " ).add ( type_name_in ( out, style::PYTHON ) ).add ( ")" );

					return vm_raise ( m, "TypeError", message.get ( ) );
				}
			}

			base::writer message;

			message.add ( "int() argument must be a string, a bytes-like object or a real number, not '" ).add ( type_name_in ( one, style::PYTHON ) ).add ( "'" );

			return vm_raise ( m, "TypeError", message.get ( ) );
		}
		case py::FLOAT: {
			if ( given.count == 0 ) {
				out = make_real ( 0.0 );

				return true;
			}

			const value& one = given.items [ 0 ];

			if ( one.type == kind::TEXT ) {
				double real = 0.0;
				base::writer plain;

				py_ascii_number ( one.ref->text.get ( ) ? one.ref->text.get ( ) : "", one.ref->text.size, plain );

				const char* text = plain.size ( ) ? plain.get ( ) : "";
				const char* word = text [ 0 ] == '-' || text [ 0 ] == '+' ? text + 1 : text;
				double sign = text [ 0 ] == '-' ? -1.0 : 1.0;

				if ( base::equal_loose ( word, "inf" ) || base::equal_loose ( word, "infinity" ) ) {
					out = make_real ( sign * 1.0e308 * 10.0 );

					return true;
				}

				if ( base::equal_loose ( word, "nan" ) ) {
					double zero = 0.0;

					out = make_real ( sign * ( zero / zero ) );

					return true;
				}

				if ( !text [ 0 ] || !base::parse_number ( text, real ) ) {
					base::writer message;

					message.add ( "could not convert string to float: " );
					py_repr ( one, message );

					return vm_raise ( m, "ValueError", message.get ( ) );
				}

				out = make_real ( real );

				return true;
			}

			if ( one.type == kind::BIG ) {
				double real = 0.0;

				if ( !py_big_real ( m, one, real ) )
					return false;

				out = make_real ( real );

				return true;
			}

			if ( one.type == kind::INSTANCE ) {
				const char* hooks [ 2 ] = { "__float__", "__index__" };

				for ( const char* hook : hooks ) {
					bool found = false;

					if ( !py_dunder ( m, one, hook, nullptr, 0, out, found ) )
						return false;

					if ( !found )
						continue;

					if ( out.type == kind::REAL )
						return true;

					if ( out.type == kind::INT || out.type == kind::BOOL ) {
						out = make_real ( as_real ( out ) );

						return true;
					}

					base::writer message;

					message.add ( hook ).add ( " returned non-" ).add ( hook [ 2 ] == 'f' ? "float" : "int" ).add ( " (type " ).add ( type_name_in ( out, style::PYTHON ) ).add ( ")" );

					return vm_raise ( m, "TypeError", message.get ( ) );
				}
			}

			if ( !numeric ( one ) ) {
				base::writer message;

				message.add ( "float() argument must be a string or a real number, not '" ).add ( type_name_in ( one, style::PYTHON ) ).add ( "'" );

				return vm_raise ( m, "TypeError", message.get ( ) );
			}

			out = make_real ( as_real ( one ) );

			return true;
		}
		case py::BOOL:
			if ( given.count > 0 && given.items [ 0 ].type == kind::INSTANCE ) {
				value flipped;

				if ( !vm_unary ( m, op::NOT, given.items [ 0 ], flipped ) )
					return false;

				out = make_bool ( !flipped.flag );

				return true;
			}

			out = make_bool ( given.count > 0 && truthy ( given.items [ 0 ] ) );

			return true;
		case py::LIST:
		case py::TUPLE: {
			out = make_list ( *m.memory );
			out.ref->frozen = which == py::TUPLE;

			if ( given.count > 0 && !py_iterate ( m, given.items [ 0 ], out.ref->items ) )
				return false;

			return true;
		}
		case py::DICT: {
			out = make_map ( *m.memory );

			if ( given.count > 0 ) {
				if ( given.items [ 0 ].type == kind::MAP ) {
					out.ref->keys = given.items [ 0 ].ref->keys;
					out.ref->items = given.items [ 0 ].ref->items;
				} else {
					base::list < value > pairs;

					if ( !py_iterate ( m, given.items [ 0 ], pairs ) )
						return false;

					for ( const value& pair : pairs ) {
						if ( pair.type != kind::LIST || pair.ref->items.count ( ) != 2 )
							return vm_raise ( m, "ValueError", "dictionary update sequence element has the wrong length; 2 is required" );

						map_put ( *out.ref, pair.ref->items [ 0 ], pair.ref->items [ 1 ] );
					}
				}
			}

			if ( given.named )
				for ( int32_t i = 0; i < given.named->ref->keys.count ( ); i++ )
					map_put ( *out.ref, given.named->ref->keys [ i ], given.named->ref->items [ i ] );

			return true;
		}
		case py::ABS:
			if ( !py_need ( m, "abs", given, 1, 1 ) )
				return false;

			if ( given.items [ 0 ].type == kind::INSTANCE ) {
				bool found = false;

				if ( !py_dunder ( m, given.items [ 0 ], "__abs__", nullptr, 0, out, found ) )
					return false;

				if ( found )
					return true;
			}

			if ( given.items [ 0 ].type == kind::BIG || ( given.items [ 0 ].type == kind::INT && given.items [ 0 ].whole == ( -9223372036854775807ll - 1 ) ) ) {
				bool negative = false;
				limbs parts;

				whole_parts ( given.items [ 0 ], negative, parts );
				out = make_big ( *m.memory, false, parts );
			} else if ( given.items [ 0 ].type == kind::INT )
				out = make_int ( given.items [ 0 ].whole < 0 ? -given.items [ 0 ].whole : given.items [ 0 ].whole );
			else if ( numeric ( given.items [ 0 ] ) )
				out = make_real ( as_real ( given.items [ 0 ] ) < 0.0 ? -as_real ( given.items [ 0 ] ) : as_real ( given.items [ 0 ] ) );
			else {
				base::writer message;

				message.add ( "bad operand type for abs(): '" ).add ( type_name_in ( given.items [ 0 ], style::PYTHON ) ).add ( "'" );

				return vm_raise ( m, "TypeError", message.get ( ) );
			}

			return true;
		case py::MIN:
		case py::MAX:
		case py::SORTED: {
			base::list < value > items;

			if ( which == py::SORTED || given.count == 1 ) {
				if ( !py_need ( m, name, given, 1, 1 ) || !py_iterate ( m, given.items [ 0 ], items ) )
					return false;
			} else {
				for ( int32_t i = 0; i < given.count; i++ )
					items.push ( given.items [ i ] );
			}

			value key = py_keyword ( given, "key" );
			base::list < value > keys;

			for ( const value& each : items ) {
				value made = each;

				if ( !vm_is_missing ( key ) && key.type != kind::NONE && !py_call_value ( m, key, &each, 1, made ) )
					return false;

				keys.push ( made );
			}

			if ( which == py::SORTED ) {
				value reverse = py_keyword ( given, "reverse" );

				if ( !py_sort ( m, items, keys, !vm_is_missing ( reverse ) && truthy ( reverse ) ) )
					return false;

				out = make_list ( *m.memory );
				out.ref->items = items;

				return true;
			}

			if ( items.empty ( ) ) {
				value fallback = py_keyword ( given, "default" );

				if ( !vm_is_missing ( fallback ) ) {
					out = fallback;

					return true;
				}

				base::writer message;

				message.add ( name ).add ( "() arg is an empty sequence" );

				return vm_raise ( m, "ValueError", message.get ( ) );
			}

			int32_t best = 0;

			for ( int32_t i = 1; i < items.count ( ); i++ ) {
				bool less = false;

				if ( !py_less ( m, which == py::MIN ? keys [ i ] : keys [ best ], which == py::MIN ? keys [ best ] : keys [ i ], less ) )
					return false;

				if ( less )
					best = i;
			}

			out = items [ best ];

			return true;
		}
		case py::SUM: {
			base::list < value > items;

			if ( !py_need ( m, "sum", given, 1, 2 ) || !py_iterate ( m, given.items [ 0 ], items ) )
				return false;

			value named = py_keyword ( given, "start" );
			value total = given.count == 2 ? given.items [ 1 ] : vm_is_missing ( named ) ? make_int ( 0 ) : named;
			int32_t at = 0;

			if ( total.type == kind::TEXT )
				return vm_raise ( m, "TypeError", "sum() can't sum strings [use ''.join(seq) instead]" );

			while ( at < items.count ( ) && ( total.type == kind::INT || total.type == kind::BIG || total.type == kind::BOOL ) && ( items [ at ].type == kind::INT || items [ at ].type == kind::BIG || items [ at ].type == kind::BOOL || items [ at ].type == kind::REAL ) ) {
				value made;

				if ( !vm_binary ( m, op::ADD, total, items [ at ], made ) )
					return false;

				total = made;
				at++;
			}

			if ( total.type == kind::REAL ) {
				double running = total.real;
				double lost = 0.0;

				while ( at < items.count ( ) && ( items [ at ].type == kind::REAL || items [ at ].type == kind::INT || items [ at ].type == kind::BOOL ) ) {
					double x = as_real ( items [ at ] );

					if ( items [ at ].type == kind::REAL ) {
						double next = running + x;

						lost += ( running < 0.0 ? -running : running ) >= ( x < 0.0 ? -x : x ) ? ( running - next ) + x : ( x - next ) + running;
						running = next;
					} else {
						running += x;
					}

					at++;
				}

				if ( lost != 0.0 && py_finite ( lost ) )
					running += lost;

				total = make_real ( running );
			}

			for ( ; at < items.count ( ); at++ ) {
				value made;

				if ( !vm_binary ( m, op::ADD, total, items [ at ], made ) )
					return false;

				total = made;
			}

			out = total;

			return true;
		}
		case py::REVERSED: {
			base::list < value > items;

			if ( !py_need ( m, "reversed", given, 1, 1 ) || !py_iterate ( m, given.items [ 0 ], items ) )
				return false;

			out = make_list ( *m.memory );

			for ( int32_t i = items.count ( ) - 1; i >= 0; i-- )
				out.ref->items.push ( items [ i ] );

			return true;
		}
		case py::ENUMERATE: {
			base::list < value > items;

			if ( !py_need ( m, "enumerate", given, 1, 2 ) || !py_iterate ( m, given.items [ 0 ], items ) )
				return false;

			value start = given.count == 2 ? given.items [ 1 ] : py_keyword ( given, "start" );
			int64_t first = start.type == kind::INT ? start.whole : 0;

			out = make_list ( *m.memory );

			for ( int32_t i = 0; i < items.count ( ); i++ ) {
				value pair = make_list ( *m.memory );

				pair.ref->frozen = true;
				pair.ref->items.push ( make_int ( first + i ) );
				pair.ref->items.push ( items [ i ] );
				out.ref->items.push ( pair );
			}

			return true;
		}
		case py::ZIP: {
			base::list < base::list < value > > columns;
			int32_t shortest = given.count > 0 ? 2147483647 : 0;

			for ( int32_t i = 0; i < given.count; i++ ) {
				base::list < value >& column = columns.emplace ( );

				if ( !py_iterate ( m, given.items [ i ], column ) )
					return false;

				shortest = base::least ( shortest, column.count ( ) );
			}

			out = make_list ( *m.memory );

			for ( int32_t k = 0; k < shortest; k++ ) {
				value row = make_list ( *m.memory );

				row.ref->frozen = true;

				for ( const base::list < value >& column : columns )
					row.ref->items.push ( column [ k ] );

				out.ref->items.push ( row );
			}

			return true;
		}
		case py::ANY:
		case py::ALL: {
			if ( !py_need ( m, name, given, 1, 1 ) )
				return false;

			value source = given.items [ 0 ];
			value step;
			bool wanted = which == py::ANY;
			bool stepped = source.type == kind::GENERATOR || ( source.type == kind::INSTANCE && py_class_find ( source.ref->held, "__next__", step ) );
			base::list < value > items;

			out = make_bool ( !wanted );

			if ( !stepped && !py_iterate ( m, source, items ) )
				return false;

			for ( int32_t i = 0; ; i++ ) {
				value got;
				bool done = false;

				if ( stepped && !( source.type == kind::GENERATOR ? py_generator_next ( m, source, got, done ) : py_iter_step ( m, source, got, done ) ) )
					return false;

				if ( !stepped ) {
					done = i >= items.count ( );
					got = done ? make_none ( ) : items [ i ];
				}

				if ( done )
					return true;

				bool truth = truthy ( got );

				if ( got.type == kind::INSTANCE ) {
					value flipped;

					if ( !vm_unary ( m, op::NOT, got, flipped ) )
						return false;

					truth = !flipped.flag;
				}

				if ( truth == wanted ) {
					out = make_bool ( wanted );

					return true;
				}
			}
		}
		case py::ROUND: {
			if ( !py_need ( m, "round", given, 1, 2 ) )
				return false;

			const value& one = given.items [ 0 ];

			if ( one.type == kind::INSTANCE ) {
				bool found = false;

				if ( !py_dunder ( m, one, "__round__", given.items + 1, given.count - 1, out, found ) )
					return false;

				if ( found )
					return true;
			}

			if ( !numeric ( one ) ) {
				base::writer message;

				message.add ( "type " ).add ( type_name_in ( one, style::PYTHON ) ).add ( " doesn't define __round__ method" );

				return vm_raise ( m, "TypeError", message.get ( ) );
			}

			bool places = given.count == 2 && given.items [ 1 ].type == kind::INT;

			if ( one.type != kind::REAL && !places ) {
				out = make_int ( one.type == kind::BOOL ? ( one.flag ? 1 : 0 ) : one.whole );

				return true;
			}

			double made = py_round_even ( as_real ( one ), places ? given.items [ 1 ].whole : 0 );

			if ( places ) {
				out = one.type == kind::REAL ? make_real ( made ) : make_int ( static_cast < int64_t > ( made ) );

				return true;
			}

			if ( !( made > -9.2e18 && made < 9.2e18 ) )
				return vm_raise ( m, "OverflowError", "cannot convert float infinity to integer" );

			out = make_int ( static_cast < int64_t > ( made ) );

			return true;
		}
		case py::MAP:
		case py::FILTER: {
			base::list < value > items;

			if ( which == py::MAP && given.count > 2 ) {
				base::list < base::list < value > > columns;
				int32_t shortest = -1;

				for ( int32_t i = 1; i < given.count; i++ ) {
					base::list < value > column;

					if ( !py_iterate ( m, given.items [ i ], column ) )
						return false;

					if ( shortest < 0 || column.count ( ) < shortest )
						shortest = column.count ( );

					columns.push ( column );
				}

				out = make_list ( *m.memory );

				for ( int32_t row = 0; row < shortest; row++ ) {
					base::list < value > args;
					value made;

					for ( const base::list < value >& column : columns )
						args.push ( column [ row ] );

					if ( !py_call_value ( m, given.items [ 0 ], args.data ( ), args.count ( ), made ) )
						return false;

					out.ref->items.push ( made );
				}

				return true;
			}

			if ( which == py::MAP && given.count < 2 )
				return vm_raise ( m, "TypeError", "map() must have at least two arguments." );

			if ( !py_need ( m, name, given, 2, 2 ) || !py_iterate ( m, given.items [ 1 ], items ) )
				return false;

			out = make_list ( *m.memory );

			for ( const value& each : items ) {
				value made = each;

				if ( given.items [ 0 ].type != kind::NONE && !py_call_value ( m, given.items [ 0 ], &each, 1, made ) )
					return false;

				if ( which == py::MAP )
					out.ref->items.push ( made );
				else if ( truthy ( made ) )
					out.ref->items.push ( each );
			}

			return true;
		}
		case py::CHR: {
			if ( !py_need ( m, "chr", given, 1, 1 ) || given.items [ 0 ].type != kind::INT )
				return m.failed ? false : vm_raise ( m, "TypeError", "an integer is required" );

			if ( given.items [ 0 ].whole < 0 || given.items [ 0 ].whole > 0x10ffff )
				return vm_raise ( m, "ValueError", "chr() arg not in range(0x110000)" );

			char bytes [ 4 ];
			int32_t size = base::put_code ( static_cast < uint32_t > ( given.items [ 0 ].whole ), bytes );

			out = make_text ( *m.memory, bytes, size );

			return true;
		}
		case py::ORD: {
			if ( !py_need ( m, "ord", given, 1, 1 ) || given.items [ 0 ].type != kind::TEXT )
				return m.failed ? false : vm_raise ( m, "TypeError", "ord() expected string of length 1" );

			uint32_t code = 0;
			int32_t size = base::next_code ( given.items [ 0 ].ref->text.get ( ) ? given.items [ 0 ].ref->text.get ( ) : "", code );

			if ( size <= 0 || size != given.items [ 0 ].ref->text.size ) {
				base::writer message;

				message.add ( "ord() expected a character, but string of length " ).number ( py_points ( given.items [ 0 ].ref->text.get ( ) ? given.items [ 0 ].ref->text.get ( ) : "", given.items [ 0 ].ref->text.size ) ).add ( " found" );

				return vm_raise ( m, "TypeError", message.get ( ) );
			}

			out = make_int ( code );

			return true;
		}
		case py::ISINSTANCE: {
			if ( !py_need ( m, "isinstance", given, 2, 2 ) )
				return false;

			base::list < value > kinds;

			if ( given.items [ 1 ].type == kind::LIST )
				kinds = given.items [ 1 ].ref->items;
			else
				kinds.push ( given.items [ 1 ] );

			for ( int32_t i = 0; i < kinds.count ( ); i++ ) {
				value parts = kinds [ i ].type == kind::INSTANCE && kinds [ i ].ref->held.ref && kinds [ i ].ref->held.ref->text.is ( "Union" ) ? map_get ( *kinds [ i ].ref, "__args__" ) : make_none ( );

				if ( parts.type != kind::LIST )
					continue;

				kinds.remove_at ( i );

				for ( const value& each : parts.ref->items )
					kinds.push ( each );

				i--;
			}

			bool found = false;
			const value& one = given.items [ 0 ];

			for ( const value& each : kinds ) {
				value hook;

				if ( py_meta_ready ( each ) && py_class_find ( py_meta_of ( each ), "__instancecheck__", hook ) && hook.type == kind::FUNCTION ) {
					value pair [ 2 ] = { each, one };
					value got;

					if ( !py_call_value ( m, hook, pair, 2, got ) )
						return false;

					found = found || truthy ( got );
					continue;
				}

				if ( each.type == kind::CLASS && each.ref->text.is ( "object" ) && each.ref->held.type != kind::CLASS && each.ref->ups.count ( ) <= 1 ) {
					found = true;
					continue;
				}

				if ( each.type == kind::CLASS ) {
					found = found || ( one.type == kind::INSTANCE && one.ref->role == py_role_plain && py_is_subclass ( one.ref->held, each ) ) || ( py_meta_ready ( one ) && py_is_subclass ( py_meta_of ( one ), each ) );
					continue;
				}

				if ( each.type != kind::NATIVE || each.ref->native < py_base )
					return vm_raise ( m, "TypeError", "isinstance() arg 2 must be a type, a tuple of types, or a union" );

				py wanted = static_cast < py > ( each.ref->native - py_base );
				value plain = one;

				py_payload ( one, plain );

				if ( wanted == py::EXCEPTION )
					found = found || ( one.type == kind::ERROR && error_matches ( one.ref->held.ref->text.get ( ), each.ref->text.get ( ) ) ) || ( py_is_exception ( one ) && py_exception_matches ( one, each.ref->text.get ( ) ) );
				else if ( wanted == py::INT )
					found = found || plain.type == kind::INT || plain.type == kind::BOOL || plain.type == kind::BIG;
				else if ( wanted == py::FLOAT )
					found = found || plain.type == kind::REAL;
				else if ( wanted == py::STR )
					found = found || plain.type == kind::TEXT;
				else if ( wanted == py::BOOL )
					found = found || plain.type == kind::BOOL;
				else if ( wanted == py::LIST )
					found = found || ( plain.type == kind::LIST && !plain.ref->frozen );
				else if ( wanted == py::TUPLE )
					found = found || ( plain.type == kind::LIST && plain.ref->frozen );
				else if ( wanted == py::DICT )
					found = found || ( plain.type == kind::MAP && !value_is_set ( plain ) );
				else if ( wanted == py::SET || wanted == py::FROZENSET )
					found = found || ( value_is_set ( plain ) && plain.ref->frozen == ( wanted == py::FROZENSET ) );
				else if ( wanted == py::BYTES_TYPE || wanted == py::BYTEARRAY_TYPE )
					found = found || ( plain.type == kind::BYTES && plain.ref->frozen == ( wanted == py::BYTES_TYPE ) );
				else if ( wanted == py::TYPE ) {
					const char* label = each.ref->text.get ( ) ? each.ref->text.get ( ) : "";

					if ( base::equal ( label, "type" ) )
						found = found || one.type == kind::CLASS || ( one.type == kind::NATIVE && one.ref->role == value_role_type );
					else if ( base::equal ( label, "builtin_function_or_method" ) )
						found = found || ( one.type == kind::NATIVE && one.ref->role != value_role_type );
					else if ( base::equal ( label, "function" ) || base::equal ( label, "method" ) )
						found = found || ( one.type == kind::FUNCTION && one.ref->bound == base::equal ( label, "method" ) );
					else
						found = found || ( one.type != kind::INSTANCE && base::equal ( type_name_in ( one, style::PYTHON ), label ) );
				}
			}

			out = make_bool ( found );

			return true;
		}
		case py::POW:
			if ( !py_need ( m, "pow", given, 2, 3 ) )
				return false;

			if ( given.count == 3 ) {
				if ( given.items [ 0 ].type != kind::INT || given.items [ 1 ].type != kind::INT || given.items [ 2 ].type != kind::INT || given.items [ 2 ].whole == 0 || given.items [ 1 ].whole < 0 )
					return vm_raise ( m, "ValueError", "pow() 3rd argument needs ints, a positive exponent and a non-zero modulus" );

				int64_t base_value = given.items [ 0 ].whole;
				int64_t power = given.items [ 1 ].whole;
				int64_t signed_modulus = given.items [ 2 ].whole;
				uint64_t modulus = static_cast < uint64_t > ( signed_modulus < 0 ? -signed_modulus : signed_modulus );
				uint64_t result = 1 % modulus;
				uint64_t factor = static_cast < uint64_t > ( ( ( base_value % static_cast < int64_t > ( modulus ) ) + static_cast < int64_t > ( modulus ) ) % static_cast < int64_t > ( modulus ) );

				while ( power > 0 ) {
					if ( power & 1 )
						result = py_multiply_mod ( result, factor, modulus );

					factor = py_multiply_mod ( factor, factor, modulus );
					power >>= 1;
				}

				int64_t made = static_cast < int64_t > ( result );

				if ( signed_modulus < 0 && made != 0 )
					made += signed_modulus;

				out = make_int ( made );

				return true;
			}

			return vm_binary ( m, op::POWER, given.items [ 0 ], given.items [ 1 ], out );
		case py::DIVMOD: {
			if ( !py_need ( m, "divmod", given, 2, 2 ) )
				return false;

			value quotient;
			value rest;

			if ( given.items [ 0 ].type == kind::INSTANCE || given.items [ 1 ].type == kind::INSTANCE ) {
				bool found = false;

				if ( given.items [ 0 ].type == kind::INSTANCE && !py_dunder ( m, given.items [ 0 ], "__divmod__", &given.items [ 1 ], 1, out, found ) )
					return false;

				if ( !found && given.items [ 1 ].type == kind::INSTANCE && !py_dunder ( m, given.items [ 1 ], "__rdivmod__", &given.items [ 0 ], 1, out, found ) )
					return false;

				if ( found )
					return true;
			}

			if ( !vm_binary ( m, op::FLOOR_DIVIDE, given.items [ 0 ], given.items [ 1 ], quotient ) || !vm_binary ( m, op::REMAINDER, given.items [ 0 ], given.items [ 1 ], rest ) )
				return false;

			out = make_list ( *m.memory );
			out.ref->frozen = true;
			out.ref->items.push ( quotient );
			out.ref->items.push ( rest );

			return true;
		}
		case py::EXCEPTION: {
			base::writer message;
			bool system = given.count >= 2 && given.count <= 5 && given.items [ 0 ].type == kind::INT && error_matches ( text, "OSError" );

			if ( system ) {
				message.add ( "[Errno " ).number ( given.items [ 0 ].whole ).add ( "] " );
				py_str ( given.items [ 1 ], message );

				if ( given.count >= 3 && given.items [ 2 ].type != kind::NONE ) {
					message.add ( ": " );
					py_repr ( given.items [ 2 ], message );
				}

				if ( given.count >= 5 && given.items [ 4 ].type != kind::NONE ) {
					message.add ( " -> " );
					py_repr ( given.items [ 4 ], message );
				}

				out = make_error ( *m.memory, text, message.get ( ) );

				value kept = make_list ( *m.memory );

				kept.ref->frozen = true;
				kept.ref->items.push ( given.items [ 0 ] );
				kept.ref->items.push ( given.items [ 1 ] );
				map_put ( *m.memory, *out.ref, "\x01#args", kept );
				map_put ( *m.memory, *out.ref, "errno", given.items [ 0 ] );
				map_put ( *m.memory, *out.ref, "strerror", given.items [ 1 ] );
				map_put ( *m.memory, *out.ref, "filename", given.count >= 3 ? given.items [ 2 ] : make_none ( ) );
				map_put ( *m.memory, *out.ref, "filename2", given.count >= 5 ? given.items [ 4 ] : make_none ( ) );

				return true;
			}

			if ( given.count == 1 && base::equal ( text, "KeyError" ) ) {
				py_repr ( given.items [ 0 ], message );
			} else if ( given.count == 1 ) {
				py_str ( given.items [ 0 ], message );
			} else if ( given.count > 1 ) {
				value whole = make_list ( *m.memory );

				whole.ref->frozen = true;

				for ( int32_t i = 0; i < given.count; i++ )
					whole.ref->items.push ( given.items [ i ] );

				py_repr ( whole, message );
			}

			out = make_error ( *m.memory, text, message.size ( ) ? message.get ( ) : "" );

			if ( given.count == 0 )
				map_put ( *m.memory, *out.ref, "\x01#bare", make_bool ( true ) );

			value kept = make_list ( *m.memory );

			kept.ref->frozen = true;

			for ( int32_t i = 0; i < given.count; i++ )
				kept.ref->items.push ( given.items [ i ] );

			map_put ( *m.memory, *out.ref, "\x01#args", kept );

			return true;
		}
		case py::JSON_DUMPS: {
			if ( !py_need ( m, "dumps", given, 1, 1 ) )
				return false;

			base::writer made;

			py_json ( given.items [ 0 ], made );
			out = py_new_text ( m, made );

			return true;
		}
		case py::JSON_LOADS: {
			base::json made;

			if ( !py_need ( m, "loads", given, 1, 1 ) )
				return false;

			if ( given.items [ 0 ].type != kind::TEXT || !base::json_parse ( given.items [ 0 ].ref->text.get ( ) ? given.items [ 0 ].ref->text.get ( ) : "", given.items [ 0 ].ref->text.size, made ) )
				return vm_raise ( m, "ValueError", "Expecting value: the text is not valid JSON" );

			out = value_from_json ( *m.memory, made );

			return true;
		}
		case py::SLATE_PROJECT: {
			base::json whole;

			comp::project_write ( whole );
			out = value_from_json ( *m.memory, whole );

			return true;
		}
		case py::FORMAT_VALUE: {
			if ( !py_need ( m, "format", given, 1, 2 ) )
				return false;

			base::writer made;

			if ( !py_format_spec ( m, given.items [ 0 ], given.count == 2 && given.items [ 1 ].type == kind::TEXT && given.items [ 1 ].ref->text.get ( ) ? given.items [ 1 ].ref->text.get ( ) : "", made ) )
				return false;

			out = py_new_text ( m, made );

			return true;
		}
		case py::SLICE:
			return py_slice_value ( m, given, out );
		case py::DELETE: {
			value& owner = given.items [ 0 ];

			if ( owner.type == kind::INSTANCE ) {
				bool found = false;

				if ( !py_dunder ( m, owner, "__delitem__", given.items + 1, 1, out, found ) )
					return false;

				out = make_none ( );

				if ( found )
					return true;
			}

			if ( owner.type == kind::MAP ) {
				int32_t at = -1;

				if ( !py_map_find ( m, *owner.ref, given.items [ 1 ], at ) )
					return false;

				if ( at < 0 ) {
					base::writer message;

					py_repr ( given.items [ 1 ], message );

					return vm_raise ( m, "KeyError", message.get ( ) );
				}

				owner.ref->keys.remove_at ( at );
				owner.ref->items.remove_at ( at );

				return true;
			}

			if ( owner.type == kind::LIST && !owner.ref->frozen && given.items [ 1 ].type == kind::INT ) {
				int64_t at = given.items [ 1 ].whole < 0 ? given.items [ 1 ].whole + owner.ref->items.count ( ) : given.items [ 1 ].whole;

				if ( at < 0 || at >= owner.ref->items.count ( ) )
					return vm_raise ( m, "IndexError", "list assignment index out of range" );

				owner.ref->items.remove_at ( static_cast < int32_t > ( at ) );

				return true;
			}

			if ( owner.type == kind::BYTES && !owner.ref->frozen && ( given.items [ 1 ].type == kind::INT || given.items [ 1 ].type == kind::BOOL ) ) {
				int64_t size = owner.ref->text.size;
				int64_t place = given.items [ 1 ].type == kind::BOOL ? ( given.items [ 1 ].flag ? 1 : 0 ) : given.items [ 1 ].whole;
				int64_t at = place < 0 ? place + size : place;
				base::list < char > data;

				if ( at < 0 || at >= size )
					return vm_raise ( m, "IndexError", "bytearray index out of range" );

				for ( int64_t i = 0; i < size; i++ )
					if ( i != at )
						data.push ( owner.ref->text.chars [ i ] );

				owner.ref->text.set ( data.data ( ), data.count ( ) );

				return true;
			}

			base::writer message;

			message.add ( "'" ).add ( type_name_in ( owner, style::PYTHON ) ).add ( "' object doesn't support item deletion" );

			return vm_raise ( m, "TypeError", message.get ( ) );
		}
		default:
			return vm_fail ( m, "unknown built-in" );
	}
}