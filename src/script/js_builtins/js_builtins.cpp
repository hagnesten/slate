#include "script/js_builtins/js_builtins.h"
#include "script/builtins/builtins.h"
#include "script/py_builtins/py_builtins.h"
#include "script/js_regex/js_regex.h"
#include "script/js_units/js_units.h"
#include "script/js_typed/js_typed.h"
#include "script/js_bigint/js_bigint.h"
#include "script/js_proxy/js_proxy.h"
#include "script/js_files/js_files.h"
#include "script/py_generator/py_generator.h"
#include "host/clock/clock.h"
#include "base/strings/strings.h"
#include "base/math/math.h"
#include "base/unicode/unicode.h"

const char* const script::js_names [ static_cast < int32_t > ( js::COUNT ) ] = { "log", "String", "Number", "Boolean", "parseInt", "parseFloat", "isNaN", "isFinite", "Error", "alert", "__keys__", "__class__", "__super__", "__super_get__", "abs", "floor", "ceil", "round", "trunc", "sign", "sqrt", "pow", "min", "max", "sin", "cos", "tan", "asin", "acos", "atan", "atan2", "log", "exp", "hypot", "cbrt", "log2", "log10", "log1p", "expm1", "sinh", "cosh", "tanh", "asinh", "acosh", "atanh", "clz32", "imul", "fround", "random", "stringify", "parse", "keys", "values", "entries", "assign", "freeze", "isArray", "from", "isInteger", "push", "pop", "shift", "unshift", "slice", "splice", "concat", "join", "indexOf", "lastIndexOf", "includes", "reverse", "sort", "map", "filter", "forEach", "reduce", "find", "findIndex", "some", "every", "fill", "flat", "toUpperCase", "toLowerCase", "trim", "trimStart", "trimEnd", "split", "indexOf", "lastIndexOf", "includes", "startsWith", "endsWith", "slice", "substring", "charAt", "charCodeAt", "replace", "replaceAll", "padStart", "padEnd", "repeat", "toFixed", "toPrecision", "toExponential", "toString", "call", "apply", "hasOwnProperty", "RegExp", "test", "exec", "match", "matchAll", "search", "__date_now", "__date_zone", "next", "return", "throw", "__new_target__", "__symbol_make__", "__invoke__", "__proto_of__", "__set_proto__", "__make_object__", "__define__", "__own__", "__lock__", "__locked__", "__from_codes__", "__code_point__", "__uri__", "__base64__", "__close_iterator__", "__normalize__", "__collate__", "__buffer_make__", "__buffer_size__", "__buffer_copy__", "__view_make__", "__view_info__", "__typed_read__", "__typed_write__", "__text_buffer__", "__bytes_text__", "__to_big__", "__big_text__", "__proxy_make__", "__proxy_parts__", "__proxy_revoke__", "__construct__", "__file_read__", "__file_write__", "__file_info__", "__file_list__", "__file_remove__", "__folder_make__" };

script::js_host_table script::js_host_now;

script::js_host_table script::js_ui_now;

script::value script::js_native ( heap& memory, js which, const char* text ) {
	value made;

	made.type = kind::NATIVE;
	made.ref = heap_new ( memory, kind::NATIVE );
	made.ref->native = js_base + static_cast < int32_t > ( which );
	made.ref->text = base::text ( text );

	return made;
}

script::value script::js_number_value ( double number ) {
	if ( number == base::floor_wide ( number ) && number > -9007199254740992.0 && number < 9007199254740992.0 && !( number == 0.0 && 1.0 / number < 0.0 ) )
		return make_int ( static_cast < int64_t > ( number ) );

	return make_real ( number );
}

double script::js_number ( const value& one ) {
	double zero = 0.0;

	switch ( one.type ) {
		case kind::INT:
			return static_cast < double > ( one.whole );
		case kind::REAL:
			return one.real;
		case kind::BIG:
			return base::big_to_real ( one.flag, one.ref->digits );
		case kind::BOOL:
			return one.flag ? 1.0 : 0.0;
		case kind::NONE:
			return 0.0;
		case kind::TEXT: {
			const char* text = one.ref->text.get ( ) ? one.ref->text.get ( ) : "";
			int32_t first = 0;
			int32_t last = one.ref->text.size;

			while ( first < last && ( text [ first ] == ' ' || text [ first ] == '\t' || text [ first ] == '\n' || text [ first ] == '\r' ) )
				first++;

			while ( last > first && ( text [ last - 1 ] == ' ' || text [ last - 1 ] == '\t' || text [ last - 1 ] == '\n' || text [ last - 1 ] == '\r' ) )
				last--;

			if ( first == last )
				return 0.0;

			base::text trimmed ( text + first, last - first );
			const char* body = trimmed.get ( );

			if ( body [ 0 ] == '0' && ( body [ 1 ] == 'x' || body [ 1 ] == 'X' ) ) {
				double made = 0.0;

				for ( int32_t i = 2; body [ i ]; i++ ) {
					char c = body [ i ];
					int32_t digit = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;

					if ( digit < 0 )
						return zero / zero;

					made = made * 16.0 + digit;
				}

				return made;
			}

			if ( base::equal ( body, "Infinity" ) || base::equal ( body, "+Infinity" ) )
				return 1.0e308 * 10.0;

			if ( base::equal ( body, "-Infinity" ) )
				return -1.0e308 * 10.0;

			for ( int32_t i = 0; body [ i ]; i++ ) {
				char c = body [ i ];

				if ( !( ( c >= '0' && c <= '9' ) || c == '.' || c == 'e' || c == 'E' || c == '+' || c == '-' ) )
					return zero / zero;
			}

			double made = 0.0;

			if ( !base::parse_number ( body, made ) )
				return zero / zero;

			return made;
		}
		case kind::LIST:
			if ( one.ref->items.empty ( ) )
				return 0.0;

			if ( one.ref->items.count ( ) == 1 )
				return js_number ( one.ref->items [ 0 ] );

			return zero / zero;
		default:
			return zero / zero;
	}
}

bool script::js_truthy ( const value& one ) {
	switch ( one.type ) {
		case kind::LIST:
		case kind::MAP:
		case kind::FUNCTION:
		case kind::NATIVE:
		case kind::ERROR:
			return true;
		case kind::BIG:
			for ( uint32_t limb : one.ref->digits )
				if ( limb != 0 )
					return true;

			return false;
		default:
			return truthy ( one );
	}
}

bool script::js_is_object ( const value& one ) {
	return one.type == kind::LIST || one.type == kind::MAP || one.type == kind::FUNCTION || one.type == kind::NATIVE || one.type == kind::ERROR;
}

int32_t script::js_int32 ( const value& one ) {
	double number = js_number ( one );

	if ( number != number || number > 1.7976931348623157e308 || number < -1.7976931348623157e308 )
		return 0;

	double whole = number < 0.0 ? -base::floor_wide ( -number ) : base::floor_wide ( number );
	double wrapped = real_mod ( whole, 4294967296.0 );

	if ( wrapped < 0.0 )
		wrapped += 4294967296.0;

	return static_cast < int32_t > ( static_cast < uint32_t > ( wrapped ) );
}

void script::js_string ( machine& m, const value& one, base::writer& out ) {
	switch ( one.type ) {
		case kind::INT:
			out.number ( one.whole );
			break;
		case kind::REAL:
			base::write_number_script ( out, one.real );
			break;
		case kind::BIG:
			js_big_text ( one, 10, out );
			break;
		case kind::BOOL:
			out.add ( one.flag ? "true" : "false" );
			break;
		case kind::NONE:
			out.add ( "null" );
			break;
		case kind::UNDEFINED:
			out.add ( "undefined" );
			break;
		case kind::TEXT:
			if ( js_symbol ( one ) )
				js_symbol_write ( one, out );
			else
				out.add ( one.ref->text.get ( ) ? one.ref->text.get ( ) : "", one.ref->text.size );

			break;
		case kind::LIST:
			for ( int32_t i = 0; i < one.ref->items.count ( ); i++ ) {
				if ( i > 0 )
					out.letter ( ',' );

				if ( !nullish ( one.ref->items [ i ] ) )
					js_string ( m, one.ref->items [ i ], out );
			}

			break;
		case kind::ERROR:
			out.add ( one.ref->held.ref->text.get ( ) );

			if ( one.ref->text.size > 0 )
				out.add ( ": " ).add ( one.ref->text.get ( ) );

			break;
		case kind::FUNCTION:
		case kind::NATIVE:
			out.add ( "function " ).add ( one.ref->text.get ( ) ? one.ref->text.get ( ) : "" ).add ( "() { [native code] }" );
			break;
		default:
			if ( js_is_regexp ( one ) )
				js_regexp_write ( one, out );
			else if ( js_error_kind ( one ) )
				js_error_write ( m, one, out );
			else
				out.add ( one.type == kind::GENERATOR ? "[object Generator]" : "[object Object]" );

			break;
	}
}

script::value script::js_text ( machine& m, const value& one ) {
	if ( one.type == kind::TEXT )
		return one;

	base::writer made;
	value shown = one;

	if ( one.type == kind::MAP && !js_is_regexp ( one ) && !m.failed && !js_primitive ( m, one, true, shown ) )
		shown = one;

	js_string ( m, shown, made );

	return make_text ( *m.memory, made.size ( ) ? made.get ( ) : "", made.size ( ) );
}

void script::js_quote ( const char* text, base::writer& out ) {
	base::write_quoted_single ( out, text );
}

void script::js_inspect ( machine& m, const value& one, base::writer& out, int32_t depth ) {
	int32_t current = depth;

	js_inspect_at ( m, one, out, depth, current );
}

const char* script::js_class_name ( const value& one ) {
	if ( one.type != kind::MAP || !one.ref->held.ref || one.ref->held.type != kind::MAP )
		return nullptr;

	int32_t at = map_find_text ( *one.ref->held.ref, "constructor" );

	if ( at < 0 )
		return nullptr;

	const value& maker = one.ref->held.ref->items [ at ];
	const char* name = maker.ref && maker.ref->text.get ( ) ? maker.ref->text.get ( ) : nullptr;

	return name && name [ 0 ] && !base::equal ( name, "Object" ) && !base::equal ( name, "function" ) ? name : nullptr;
}

const char* script::js_error_kind ( const value& one ) {
	value walk = one.type == kind::MAP ? one.ref->held : make_none ( );

	for ( int32_t depth = 0; depth < 1000 && walk.type == kind::MAP; depth++ ) {
		if ( walk.ref->native == js_base + static_cast < int32_t > ( js::ERROR ) )
			return walk.ref->text.get ( ) ? walk.ref->text.get ( ) : "Error";

		walk = walk.ref->held;
	}

	return nullptr;
}

script::value script::js_error_base ( machine& m, const value& parent ) {
	value made = make_map ( *m.memory );
	const char* name = parent.ref->text.get ( ) ? parent.ref->text.get ( ) : "Error";

	made.ref->native = js_base + static_cast < int32_t > ( js::ERROR );
	made.ref->text = base::text ( name );
	map_put ( *m.memory, *made.ref, "name", make_text ( *m.memory, name ) );
	map_put ( *m.memory, *made.ref, "message", make_text ( *m.memory, "" ) );

	return made;
}

script::value script::js_inherited ( const value& one, const char* key ) {
	value walk = one;

	for ( int32_t depth = 0; depth < 1000 && walk.type == kind::MAP; depth++ ) {
		int32_t at = map_find_text ( *walk.ref, key );

		if ( at >= 0 )
			return walk.ref->items [ at ].type == kind::ACCESSOR ? make_undefined ( ) : walk.ref->items [ at ];

		walk = walk.ref->held;
	}

	return make_undefined ( );
}

script::value script::js_shared_prototype ( machine& m, const value& owner ) {
	const char* holder = "Object";

	if ( owner.type == kind::LIST )
		holder = "Array";
	else if ( js_symbol ( owner ) )
		holder = "Symbol";
	else if ( owner.type == kind::TEXT )
		holder = "String";
	else if ( owner.type == kind::BIG )
		holder = "BigInt";
	else if ( owner.type == kind::INT || owner.type == kind::REAL )
		holder = "Number";
	else if ( owner.type == kind::BOOL )
		holder = "Boolean";
	else if ( owner.type == kind::FUNCTION || owner.type == kind::NATIVE )
		holder = "Function";

	value maker = js_global_value ( m, holder );

	if ( maker.type != kind::MAP && maker.type != kind::FUNCTION )
		return make_undefined ( );

	int32_t at = map_find_text ( *maker.ref, "prototype" );

	return at >= 0 ? maker.ref->items [ at ] : make_undefined ( );
}

bool script::js_listed ( const value& owner, const char* list, const value& key ) {
	if ( ( owner.type != kind::MAP && owner.type != kind::FUNCTION && owner.type != kind::ERROR ) || key.type != kind::TEXT )
		return false;

	int32_t at = map_find_text ( *owner.ref, list );

	if ( at < 0 || owner.ref->items [ at ].type != kind::LIST )
		return false;

	for ( const value& one : owner.ref->items [ at ].ref->items )
		if ( one.type == kind::TEXT && one.ref->text.is ( key.ref->text.get ( ) ? key.ref->text.get ( ) : "" ) )
			return true;

	return false;
}

void script::js_list_add ( machine& m, const value& owner, const char* list, const value& key ) {
	if ( js_listed ( owner, list, key ) )
		return;

	int32_t at = map_find_text ( *owner.ref, list );

	if ( at < 0 ) {
		map_put ( *m.memory, *owner.ref, list, make_list ( *m.memory ) );
		at = map_find_text ( *owner.ref, list );
	}

	owner.ref->items [ at ].ref->items.push ( key );
}

bool script::js_enumerable ( const value& owner, const value& key ) {
	return !js_symbol ( key ) && !js_listed ( owner, "\x01#hidden", key );
}

bool script::js_object_call ( machine& m, js which, value* args, int32_t count, value& out ) {
	value first = count > 0 ? args [ 0 ] : make_undefined ( );
	value second = count > 1 ? args [ 1 ] : make_undefined ( );
	value third = count > 2 ? args [ 2 ] : make_undefined ( );
	value fourth = count > 3 ? args [ 3 ] : make_undefined ( );
	int64_t flags = count > 5 ? static_cast < int64_t > ( js_number ( args [ 5 ] ) ) : 0;
	value stored = count > 4 ? args [ 4 ] : make_undefined ( );
	bool shaped = first.type == kind::MAP || first.type == kind::FUNCTION;

	out = make_undefined ( );

	switch ( which ) {
		case js::INVOKE: {
			int32_t depth = m.frames.count ( );
			int32_t self = m.stack.count ( );
			int32_t given = 0;

			m.stack.push ( first );

			if ( third.type == kind::LIST ) {
				for ( const value& one : third.ref->items )
					m.stack.push ( one );

				given = third.ref->items.count ( );
			}

			if ( !js_method ( m, self, js_key ( m, second ), given ) )
				return false;

			if ( m.frames.count ( ) > depth && !vm_run ( m ) )
				return false;

			out = vm_pop ( m );

			return true;
		}
		case js::PROTO_OF:
			out = first.type == kind::MAP && first.ref->held.type == kind::MAP ? first.ref->held : make_none ( );
			return true;
		case js::SET_PROTO:
			if ( first.type == kind::MAP )
				first.ref->held = second.type == kind::MAP ? second : make_none ( );

			out = first;
			return true;
		case js::MAKE_OBJECT:
			out = make_map ( *m.memory );

			if ( first.type == kind::MAP )
				out.ref->held = first;

			return true;
		case js::DEFINE: {
			if ( !shaped )
				return vm_raise ( m, "TypeError", "Object.defineProperty called on non-object" );

			value name = js_key ( m, second );

			if ( ( flags & 2 ) != 0 ) {
				value made;

				made.type = kind::ACCESSOR;
				made.ref = heap_new ( *m.memory, kind::ACCESSOR );
				made.ref->items.push ( third );
				made.ref->items.push ( fourth );
				map_put ( *first.ref, name, made );
			} else if ( ( flags & 1 ) != 0 || map_find ( *first.ref, name ) < 0 ) {
				map_put ( *first.ref, name, stored );
			}

			if ( ( flags & 4 ) != 0 )
				js_list_add ( m, first, "\x01#hidden", name );

			if ( ( flags & 8 ) != 0 )
				js_list_add ( m, first, "\x01#fixed", name );

			if ( ( flags & 16 ) != 0 )
				js_list_add ( m, first, "\x01#sealed", name );

			out = first;
			return true;
		}
		case js::OWN: {
			if ( second.type == kind::BOOL ) {
				out = make_list ( *m.memory );

				if ( first.type == kind::LIST && !second.flag ) {
					for ( int32_t i = 0; i < first.ref->items.count ( ); i++ )
						out.ref->items.push ( js_text ( m, make_int ( i ) ) );

					out.ref->items.push ( make_text ( *m.memory, "length" ) );
				}

				for ( int32_t i = 0; shaped && i < first.ref->keys.count ( ); i++ ) {
					const value& key = first.ref->keys [ i ];

					if ( key.type == kind::TEXT && !js_private ( key ) && js_symbol ( key ) == second.flag )
						out.ref->items.push ( key );
				}

				return true;
			}

			value name = js_key ( m, second );
			int32_t at = shaped ? map_find ( *first.ref, name ) : -1;

			if ( first.type == kind::LIST ) {
				int64_t place = -1;

				if ( name.ref->text.is ( "length" ) ) {
					out = make_map ( *m.memory );
					map_put ( *m.memory, *out.ref, "value", make_int ( first.ref->items.count ( ) ) );
					map_put ( *m.memory, *out.ref, "writable", make_bool ( first.ref->lock < 3 ) );
					map_put ( *m.memory, *out.ref, "enumerable", make_bool ( false ) );
					map_put ( *m.memory, *out.ref, "configurable", make_bool ( false ) );
				} else if ( base::parse_whole ( name.ref->text.get ( ) ? name.ref->text.get ( ) : "", place ) && place >= 0 && place < first.ref->items.count ( ) ) {
					out = make_map ( *m.memory );
					map_put ( *m.memory, *out.ref, "value", first.ref->items [ static_cast < int32_t > ( place ) ] );
					map_put ( *m.memory, *out.ref, "writable", make_bool ( first.ref->lock < 3 ) );
					map_put ( *m.memory, *out.ref, "enumerable", make_bool ( true ) );
					map_put ( *m.memory, *out.ref, "configurable", make_bool ( first.ref->lock < 2 ) );
				}

				return true;
			}

			if ( at < 0 )
				return true;

			const value& item = first.ref->items [ at ];

			out = make_map ( *m.memory );

			if ( item.type == kind::ACCESSOR ) {
				map_put ( *m.memory, *out.ref, "get", item.ref->items [ 0 ] );
				map_put ( *m.memory, *out.ref, "set", item.ref->items [ 1 ] );
			} else {
				map_put ( *m.memory, *out.ref, "value", item );
				map_put ( *m.memory, *out.ref, "writable", make_bool ( first.ref->lock < 3 && !js_listed ( first, "\x01#fixed", name ) ) );
			}

			map_put ( *m.memory, *out.ref, "enumerable", make_bool ( js_enumerable ( first, name ) ) );
			map_put ( *m.memory, *out.ref, "configurable", make_bool ( first.ref->lock < 2 && !js_listed ( first, "\x01#sealed", name ) ) );
			return true;
		}
		case js::LOCK:
			if ( shaped || first.type == kind::LIST ) {
				int32_t level = static_cast < int32_t > ( js_number ( second ) );

				if ( level > first.ref->lock )
					first.ref->lock = level;
			}

			out = first;
			return true;
		case js::LOCKED:
			out = make_int ( shaped || first.type == kind::LIST ? first.ref->lock : 3 );
			return true;
		case js::FROM_CODES: {
			base::writer made;
			bool strict = js_truthy ( second );
			base::list < value > codes;

			if ( first.type == kind::LIST )
				codes = first.ref->items;

			for ( int32_t i = 0; i < codes.count ( ); i++ ) {
				double number = js_number ( codes [ i ] );
				uint32_t code = 0;

				if ( strict ) {
					if ( number != number || number < 0.0 || number > 1114111.0 || number != base::floor_wide ( number ) ) {
						base::writer text;

						text.add ( "Invalid code point " );
						js_string ( m, codes [ i ], text );

						return vm_raise ( m, "RangeError", text.get ( ) );
					}

					code = static_cast < uint32_t > ( number );
				} else {
					code = static_cast < uint32_t > ( js_int32 ( codes [ i ] ) ) & 0xffffu;
				}

				if ( code >= 0xd800u && code <= 0xdbffu && i + 1 < codes.count ( ) ) {
					uint32_t low = static_cast < uint32_t > ( js_number ( codes [ i + 1 ] ) ) & 0xffffu;

					if ( low >= 0xdc00u && low <= 0xdfffu ) {
						code = 0x10000u + ( ( code - 0xd800u ) << 10 ) + ( low - 0xdc00u );
						i++;
					}
				}

				char bytes [ 4 ];

				made.add ( bytes, base::put_code ( code, bytes ) );
			}

			out = make_text ( *m.memory, made.size ( ) ? made.get ( ) : "", made.size ( ) );
			return true;
		}
		case js::CODE_POINT: {
			int64_t place = static_cast < int64_t > ( js_number ( second ) );

			if ( first.type != kind::TEXT || place < 0 || place >= js_unit_count ( first ) )
				return true;

			const char* bytes = first.ref->text.get ( );
			int32_t size = first.ref->text.size;
			int64_t high = js_unit_value ( bytes, size, place );
			int64_t low = high >= 0xd800 && high <= 0xdbff ? js_unit_value ( bytes, size, place + 1 ) : -1;

			out = make_int ( low >= 0xdc00 && low <= 0xdfff ? 0x10000 + ( ( high - 0xd800 ) << 10 ) + ( low - 0xdc00 ) : high );
			return true;
		}
		default:
			return true;
	}
}

int32_t script::js_hex_digit ( char one ) {
	if ( one >= '0' && one <= '9' )
		return one - '0';

	if ( one >= 'a' && one <= 'f' )
		return one - 'a' + 10;

	if ( one >= 'A' && one <= 'F' )
		return one - 'A' + 10;

	return -1;
}

bool script::js_in_set ( char one, const char* set ) {
	for ( int32_t i = 0; set [ i ]; i++ )
		if ( set [ i ] == one )
			return true;

	return false;
}

bool script::js_utf8_valid ( const char* text, int32_t size ) {
	for ( int32_t i = 0; i < size; ) {
		uint8_t lead = static_cast < uint8_t > ( text [ i ] );
		int32_t more = lead < 0x80 ? 0 : ( lead & 0xe0 ) == 0xc0 ? 1 : ( lead & 0xf0 ) == 0xe0 ? 2 : ( lead & 0xf8 ) == 0xf0 ? 3 : -1;

		if ( more < 0 || i + more >= size + ( more == 0 ? 1 : 0 ) )
			return false;

		for ( int32_t k = 1; k <= more; k++ )
			if ( ( static_cast < uint8_t > ( text [ i + k ] ) & 0xc0 ) != 0x80 )
				return false;

		if ( lead == 0xed && more == 2 && static_cast < uint8_t > ( text [ i + 1 ] ) >= 0xa0 )
			return false;

		i += more + 1;
	}

	return true;
}

bool script::js_codec_call ( machine& m, js which, value* args, int32_t count, value& out ) {
	value text = js_text ( m, count > 0 ? args [ 0 ] : make_undefined ( ) );
	int32_t mode = count > 1 ? js_int32 ( args [ 1 ] ) : 0;
	const char* from = text.ref->text.get ( ) ? text.ref->text.get ( ) : "";
	int32_t size = text.ref->text.size;
	const char* digits = "0123456789ABCDEF";
	base::writer made;

	out = make_none ( );

	if ( which == js::BASE64 ) {
		const char* table = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
		base::list < uint8_t > bytes;

		if ( mode == 0 ) {
			for ( int32_t i = 0; i < size; ) {
				uint32_t code = 0;
				int32_t used = base::next_code ( from + i, code );

				if ( code > 255 || used <= 0 )
					return true;

				bytes.push ( static_cast < uint8_t > ( code ) );
				i += used;
			}

			for ( int32_t i = 0; i < bytes.count ( ); i += 3 ) {
				uint32_t group = static_cast < uint32_t > ( bytes [ i ] ) << 16;
				int32_t have = bytes.count ( ) - i;

				group |= have > 1 ? static_cast < uint32_t > ( bytes [ i + 1 ] ) << 8 : 0;
				group |= have > 2 ? static_cast < uint32_t > ( bytes [ i + 2 ] ) : 0;
				made.letter ( table [ ( group >> 18 ) & 63 ] ).letter ( table [ ( group >> 12 ) & 63 ] );
				made.letter ( have > 1 ? table [ ( group >> 6 ) & 63 ] : '=' ).letter ( have > 2 ? table [ group & 63 ] : '=' );
			}

			out = make_text ( *m.memory, made.size ( ) ? made.get ( ) : "", made.size ( ) );

			return true;
		}

		base::writer clean;

		for ( int32_t i = 0; i < size; i++ )
			if ( !js_in_set ( from [ i ], " \t\n\f\r" ) )
				clean.letter ( from [ i ] );

		const char* code = clean.size ( ) ? clean.get ( ) : "";
		int32_t length = clean.size ( );

		if ( length % 4 == 0 && length > 0 && code [ length - 1 ] == '=' )
			length -= length > 1 && code [ length - 2 ] == '=' ? 2 : 1;

		if ( length % 4 == 1 )
			return true;

		uint32_t gathered = 0;
		int32_t bits = 0;

		for ( int32_t i = 0; i < length; i++ ) {
			int32_t place = -1;

			for ( int32_t k = 0; k < 64 && place < 0; k++ )
				if ( table [ k ] == code [ i ] )
					place = k;

			if ( place < 0 )
				return true;

			gathered = ( gathered << 6 ) | static_cast < uint32_t > ( place );
			bits += 6;

			if ( bits >= 8 ) {
				bits -= 8;

				char letters [ 4 ];

				made.add ( letters, base::put_code ( ( gathered >> bits ) & 0xffu, letters ) );
			}
		}

		out = make_text ( *m.memory, made.size ( ) ? made.get ( ) : "", made.size ( ) );

		return true;
	}

	if ( mode == 0 || mode == 1 ) {
		const char* keep = mode == 0 ? "-_.!~*'()" : "-_.!~*'();/?:@&=+$,#";

		if ( !js_utf8_valid ( from, size ) )
			return vm_raise ( m, "URIError", "URI malformed" );

		for ( int32_t i = 0; i < size; i++ ) {
			char one = from [ i ];
			bool plain = ( one >= 'a' && one <= 'z' ) || ( one >= 'A' && one <= 'Z' ) || ( one >= '0' && one <= '9' ) || ( one != 0 && js_in_set ( one, keep ) );
			uint8_t byte = static_cast < uint8_t > ( one );

			if ( plain )
				made.letter ( one );
			else
				made.letter ( '%' ).letter ( digits [ byte >> 4 ] ).letter ( digits [ byte & 15 ] );
		}
	} else if ( mode == 2 || mode == 3 ) {
		for ( int32_t i = 0; i < size; i++ ) {
			if ( from [ i ] != '%' ) {
				made.letter ( from [ i ] );
				continue;
			}

			int32_t high = i + 1 < size ? js_hex_digit ( from [ i + 1 ] ) : -1;
			int32_t low = i + 2 < size ? js_hex_digit ( from [ i + 2 ] ) : -1;

			if ( high < 0 || low < 0 )
				return vm_raise ( m, "URIError", "URI malformed" );

			char byte = static_cast < char > ( high * 16 + low );

			if ( mode == 3 && static_cast < uint8_t > ( byte ) < 0x80 && js_in_set ( byte, ";/?:@&=+$,#" ) )
				made.add ( from + i, 3 );
			else
				made.letter ( byte );

			i += 2;
		}

		if ( !js_utf8_valid ( made.size ( ) ? made.get ( ) : "", made.size ( ) ) )
			return vm_raise ( m, "URIError", "URI malformed" );
	} else if ( mode == 4 ) {
		for ( int32_t i = 0; i < size; ) {
			uint32_t code = 0;
			int32_t used = base::next_code ( from + i, code );
			char one = static_cast < char > ( code );

			i += used > 0 ? used : 1;

			if ( code < 128 && ( ( one >= 'a' && one <= 'z' ) || ( one >= 'A' && one <= 'Z' ) || ( one >= '0' && one <= '9' ) || ( one != 0 && js_in_set ( one, "@*_+-./" ) ) ) ) {
				made.letter ( one );
			} else if ( code < 256 ) {
				made.letter ( '%' ).letter ( digits [ code >> 4 ] ).letter ( digits [ code & 15 ] );
			} else {
				uint32_t units [ 2 ] = { code, 0 };
				int32_t pieces = 1;

				if ( code >= 0x10000u ) {
					units [ 0 ] = 0xd800u + ( ( code - 0x10000u ) >> 10 );
					units [ 1 ] = 0xdc00u + ( ( code - 0x10000u ) & 0x3ffu );
					pieces = 2;
				}

				for ( int32_t k = 0; k < pieces; k++ )
					made.add ( "%u" ).letter ( digits [ ( units [ k ] >> 12 ) & 15 ] ).letter ( digits [ ( units [ k ] >> 8 ) & 15 ] ).letter ( digits [ ( units [ k ] >> 4 ) & 15 ] ).letter ( digits [ units [ k ] & 15 ] );
			}
		}
	} else {
		uint32_t waiting = 0;

		for ( int32_t i = 0; i < size; i++ ) {
			uint32_t code = static_cast < uint8_t > ( from [ i ] );
			int32_t span = 0;

			if ( from [ i ] == '%' && i + 5 < size && from [ i + 1 ] == 'u' ) {
				span = 6;

				for ( int32_t k = 2; k < 6 && span > 0; k++ )
					span = js_hex_digit ( from [ i + k ] ) >= 0 ? span : 0;
			} else if ( from [ i ] == '%' && i + 2 < size ) {
				span = js_hex_digit ( from [ i + 1 ] ) >= 0 && js_hex_digit ( from [ i + 2 ] ) >= 0 ? 3 : 0;
			}

			if ( span > 0 ) {
				code = 0;

				for ( int32_t k = span == 6 ? 2 : 1; k < span; k++ )
					code = code * 16 + static_cast < uint32_t > ( js_hex_digit ( from [ i + k ] ) );

				i += span - 1;
			} else if ( code >= 0x80 ) {
				made.letter ( from [ i ] );
				continue;
			}

			if ( code >= 0xd800u && code <= 0xdbffu ) {
				waiting = code;
				continue;
			}

			if ( waiting && code >= 0xdc00u && code <= 0xdfffu )
				code = 0x10000u + ( ( waiting - 0xd800u ) << 10 ) + ( code - 0xdc00u );

			waiting = 0;

			char letters [ 4 ];

			made.add ( letters, base::put_code ( code, letters ) );
		}
	}

	out = make_text ( *m.memory, made.size ( ) ? made.get ( ) : "", made.size ( ) );

	return true;
}

bool script::js_generator_step ( machine& m, js which, const value& generator, const value& given, value& item, bool& done ) {
	bool ran = true;

	item = make_undefined ( );
	done = true;

	if ( which == js::GENERATOR_THROW ) {
		ran = py_generator_throw ( m, generator, given, item, done );
	} else if ( which == js::GENERATOR_RETURN && generator.ref->role == py_generator_paused ) {
		value signal = make_error ( *m.memory, "\x01return", "" );

		map_put ( *m.memory, *signal.ref, "value", given );
		ran = py_generator_throw ( m, generator, signal, item, done );
	} else if ( which == js::GENERATOR_RETURN ) {
		generator.ref->role = py_generator_done;
		item = given;
	} else {
		ran = py_generator_resume ( m, generator, given, item, done );
	}

	if ( ran )
		return true;

	if ( !( m.thrown.type == kind::ERROR && m.thrown.ref->held.ref->text.is ( "\x01return" ) ) )
		return false;

	item = map_get ( *m.thrown.ref, "value" );
	m.failed = false;
	m.error.clear ( );
	done = true;
	generator.ref->role = py_generator_done;

	return true;
}

bool script::js_symbol ( const value& one ) {
	return one.type == kind::TEXT && one.ref->text.size > 0 && one.ref->text.get ( ) [ 0 ] == '\x01';
}

bool script::js_private ( const value& one ) {
	return js_symbol ( one ) && one.ref->text.size > 1 && one.ref->text.get ( ) [ 1 ] == '#';
}

void script::js_symbol_write ( const value& one, base::writer& out ) {
	const char* text = one.ref->text.get ( ) + 1;
	int32_t cut = base::find ( text, "\x02" );

	if ( text [ 0 ] == '#' ) {
		out.add ( text );

		return;
	}

	if ( cut < 0 && base::find ( text, "\x03" ) >= 0 ) {
		out.add ( "Symbol()" );

		return;
	}

	out.add ( "Symbol(" ).add ( cut >= 0 ? text + cut + 1 : text ).add ( ")" );
}

script::value script::js_bind ( machine& m, const value& function, const value& self ) {
	value made;

	made.type = kind::FUNCTION;
	made.ref = heap_new ( *m.memory, kind::FUNCTION );
	made.ref->proto = function.ref->proto;
	made.ref->ups = function.ref->ups;
	made.ref->text = function.ref->text;
	made.ref->bound = true;
	made.ref->held = self;

	return made;
}

script::value script::js_global_value ( machine& m, const char* name ) {
	int32_t at = map_find_text ( *m.globals, name );

	return at >= 0 ? m.globals->items [ at ] : make_undefined ( );
}

bool script::js_unhandled ( machine& m, const value& reason ) {
	base::writer shown;
	int32_t stored = reason.type == kind::ERROR ? map_find_text ( *reason.ref, "\x01#where" ) : -1;
	const char* where = stored >= 0 && reason.ref->items [ stored ].type == kind::TEXT && reason.ref->items [ stored ].ref->text.get ( ) ? reason.ref->items [ stored ].ref->text.get ( ) : "";
	int32_t cut = base::find ( where, "\n" );

	if ( cut < 0 )
		cut = base::length ( where );

	if ( reason.type == kind::TEXT )
		js_quote ( reason.ref->text.get ( ) ? reason.ref->text.get ( ) : "", shown );
	else
		js_string ( m, reason, shown );

	m.error.clear ( );
	m.error.add ( where, cut ).add ( "Uncaught (in promise) " ).add ( shown.size ( ) ? shown.get ( ) : "" );

	for ( int32_t at = cut; where [ at ]; ) {
		int32_t next = base::find ( where + at + 1, "\n" );
		int32_t size = next < 0 ? base::length ( where + at ) : next + 1;
		base::text line ( where + at, size );

		if ( base::find ( line.get ( ) ? line.get ( ) : "", " at (ae):" ) < 0 )
			m.error.add ( where + at, size );

		at += size;
	}

	m.thrown = reason;
	m.failed = true;

	return false;
}

void script::js_error_write ( machine& m, const value& one, base::writer& out ) {
	value name = js_inherited ( one, "name" );
	value message = js_inherited ( one, "message" );
	base::writer name_text;
	base::writer message_text;

	if ( name.type == kind::UNDEFINED )
		name_text.add ( "Error" );
	else if ( name.type != kind::MAP && name.type != kind::LIST )
		js_string ( m, name, name_text );

	if ( message.type != kind::UNDEFINED && message.type != kind::MAP && message.type != kind::LIST )
		js_string ( m, message, message_text );

	if ( name_text.size ( ) > 0 )
		out.add ( name_text.get ( ), name_text.size ( ) );

	if ( name_text.size ( ) > 0 && message_text.size ( ) > 0 )
		out.add ( ": " );

	if ( message_text.size ( ) > 0 )
		out.add ( message_text.get ( ), message_text.size ( ) );
}

void script::js_inspect_group ( const value& one, base::list < base::text >& parts, int32_t indent ) {
	int32_t count = parts.count ( );
	int32_t shown = one.ref->items.count ( ) > js_array_shown ? count - 1 : count;
	int32_t total = 0;
	int32_t widest = 0;

	for ( int32_t i = 0; i < shown; i++ ) {
		total += parts [ i ].size + 2;

		if ( parts [ i ].size > widest )
			widest = parts [ i ].size;
	}

	int32_t step = widest + 2;

	if ( !( step * 3 + indent < 80 && ( static_cast < double > ( total ) / step > 5.0 || widest <= 6 ) ) )
		return;

	double bias = base::root_wide ( step - static_cast < double > ( total ) / count );
	double biased = step - 3 - bias > 1.0 ? step - 3 - bias : 1.0;
	int32_t columns = static_cast < int32_t > ( base::floor_wide ( base::root_wide ( 2.5 * biased * shown ) / biased + 0.5 ) );

	if ( columns > ( 80 - indent ) / step )
		columns = ( 80 - indent ) / step;

	if ( columns > 12 )
		columns = 12;

	if ( columns <= 1 )
		return;

	base::list < int32_t > widths;
	bool numbers = true;

	for ( int32_t i = 0; i < one.ref->items.count ( ) && i < shown; i++ )
		numbers = numbers && ( one.ref->items [ i ].type == kind::INT || one.ref->items [ i ].type == kind::REAL );

	for ( int32_t i = 0; i < columns; i++ ) {
		int32_t line = 0;

		for ( int32_t j = i; j < shown; j += columns )
			if ( parts [ j ].size > line )
				line = parts [ j ].size;

		widths.push ( line + 2 );
	}

	base::list < base::text > grouped;

	for ( int32_t i = 0; i < shown; i += columns ) {
		int32_t last = i + columns < shown ? i + columns : shown;
		base::writer row;

		for ( int32_t j = i; j < last; j++ ) {
			int32_t room = widths [ j - i ] - ( j == last - 1 ? 2 : 0 );
			int32_t used = parts [ j ].size + ( j == last - 1 ? 0 : 2 );

			if ( numbers )
				for ( int32_t k = used; k < room; k++ )
					row.letter ( ' ' );

			row.add ( parts [ j ].get ( ), parts [ j ].size );

			if ( j < last - 1 )
				row.add ( ", " );

			if ( !numbers && j < last - 1 )
				for ( int32_t k = used; k < room; k++ )
					row.letter ( ' ' );
		}

		grouped.push ( base::text ( row.get ( ), row.size ( ) ) );
	}

	if ( shown < count )
		grouped.push ( parts [ count - 1 ] );

	parts = grouped;
}

void script::js_inspect_at ( machine& m, const value& one, base::writer& out, int32_t level, int32_t& current ) {
	if ( js_is_proxy ( one ) ) {
		value target = js_proxy_target ( one );

		if ( target.type == kind::NONE )
			out.add ( "<Revoked Proxy>" );
		else
			js_inspect_at ( m, target, out, level, current );

		return;
	}

	if ( one.type == kind::BIG ) {
		js_big_text ( one, 10, out );
		out.letter ( 'n' );

		return;
	}

	switch ( one.type ) {
		case kind::GENERATOR:
			out.add ( "Object [Generator] {}" );
			break;
		case kind::TEXT: {
			if ( js_symbol ( one ) ) {
				js_symbol_write ( one, out );
				break;
			}

			if ( level == 0 ) {
				out.add ( one.ref->text.get ( ) ? one.ref->text.get ( ) : "", one.ref->text.size );
				break;
			}

			base::writer quoted;
			const char* digits = "0123456789abcdef";

			js_quote ( one.ref->text.get ( ) ? one.ref->text.get ( ) : "", quoted );

			const char* shown = quoted.size ( ) ? quoted.get ( ) : "";

			for ( int32_t i = 0; i < quoted.size ( ); i++ ) {
				uint8_t lead = static_cast < uint8_t > ( shown [ i ] );

				if ( lead == 0xed && i + 2 < quoted.size ( ) && static_cast < uint8_t > ( shown [ i + 1 ] ) >= 0xa0 ) {
					uint32_t code = 0xd000u | ( ( static_cast < uint32_t > ( shown [ i + 1 ] ) & 0x3fu ) << 6 ) | ( static_cast < uint32_t > ( shown [ i + 2 ] ) & 0x3fu );

					out.add ( "\\u" ).letter ( digits [ ( code >> 12 ) & 15 ] ).letter ( digits [ ( code >> 8 ) & 15 ] ).letter ( digits [ ( code >> 4 ) & 15 ] ).letter ( digits [ code & 15 ] );
					i += 2;
				} else {
					out.letter ( shown [ i ] );
				}
			}

			break;
		}
		case kind::LIST:
		case kind::MAP: {
			if ( js_is_regexp ( one ) ) {
				js_regexp_write ( one, out );
				break;
			}

			bool list = one.type == kind::LIST;
			const char* name = list ? nullptr : js_class_name ( one );

			if ( !list && js_error_kind ( one ) ) {
				value called = js_inherited ( one, "name" );

				if ( level > 0 )
					out.letter ( '[' );

				if ( name && called.type == kind::TEXT && !called.ref->text.is ( name ) ) {
					value message = js_text ( m, js_inherited ( one, "message" ) );

					out.add ( name ).add ( " [" ).add ( called.ref->text.get ( ) ? called.ref->text.get ( ) : "" ).add ( "]" );

					if ( message.ref->text.size > 0 )
						out.add ( ": " ).add ( message.ref->text.get ( ) );
				} else {
					js_error_write ( m, one, out );
				}

				if ( level > 0 )
					out.letter ( ']' );

				break;
			}

			if ( name && base::equal ( name, "__Iterator" ) && map_find_text ( *one.ref, "__kind" ) >= 0 && map_find_text ( *one.ref, "__items" ) >= 0 && map_find_text ( *one.ref, "__at" ) >= 0 ) {
				const value& kind_of = one.ref->items [ map_find_text ( *one.ref, "__kind" ) ];
				const value& items = one.ref->items [ map_find_text ( *one.ref, "__items" ) ];
				int64_t at = static_cast < int64_t > ( js_number ( one.ref->items [ map_find_text ( *one.ref, "__at" ) ] ) );
				const char* called = kind_of.type == kind::TEXT && kind_of.ref->text.get ( ) ? kind_of.ref->text.get ( ) : "Iterator";

				if ( items.type != kind::LIST || !( base::starts ( called, "Map" ) || base::starts ( called, "Set" ) ) ) {
					out.add ( "Object [" ).add ( called ).add ( "] {}" );
					break;
				}

				out.add ( "[" ).add ( called ).add ( "] {" );

				for ( int64_t i = at; i < items.ref->items.count ( ); i++ ) {
					out.add ( i == at ? " " : ", " );
					js_inspect_at ( m, items.ref->items [ static_cast < int32_t > ( i ) ], out, level + 1, current );
				}

				out.add ( at < items.ref->items.count ( ) ? " }" : "}" );
				break;
			}

			if ( js_is_buffer ( one ) ) {
				out.add ( "ArrayBuffer { [Uint8Contents]: " );
				js_buffer_write_contents ( one, out );
				out.add ( ", byteLength: " ).number ( one.ref->text.size ).add ( " }" );
				break;
			}

			if ( js_is_view ( one ) ) {
				value buffer;
				int64_t offset = 0;
				int64_t length = 0;
				int32_t kind_of = 0;

				js_view_fields ( one, buffer, offset, length, kind_of );

				if ( kind_of == js_data_view ) {
					out.add ( "DataView { byteLength: " ).number ( length ).add ( ", byteOffset: " ).number ( offset ).add ( ", buffer: " );
					js_inspect_at ( m, buffer, out, level + 1, current );
					out.add ( " }" );
					break;
				}

				out.add ( name ? name : "TypedArray" ).letter ( '(' ).number ( length ).add ( length > 0 ? ") [" : ") []" );

				for ( int64_t i = 0; i < length && i < js_array_shown; i++ ) {
					value item;

					js_view_get ( m, one, i, item );
					out.add ( i == 0 ? " " : ", " );
					js_inspect_at ( m, item, out, level + 1, current );
				}

				if ( length > js_array_shown )
					out.add ( ", ... " ).number ( length - js_array_shown ).add ( " more items" );

				if ( length > 0 )
					out.add ( " ]" );

				break;
			}

			if ( name && ( base::equal ( name, "WeakMap" ) || base::equal ( name, "WeakSet" ) ) && map_find_text ( *one.ref, "\x01#items" ) >= 0 ) {
				out.add ( name ).add ( " { <items unknown> }" );
				break;
			}

			if ( name && base::equal ( name, "AsyncGenerator" ) && map_find_text ( *one.ref, "__gen" ) >= 0 ) {
				out.add ( "Object [AsyncGenerator] {}" );
				break;
			}

			if ( name && base::equal ( name, "Promise" ) && map_find_text ( *one.ref, "__state" ) >= 0 && map_find_text ( *one.ref, "__value" ) >= 0 ) {
				const value& state = one.ref->items [ map_find_text ( *one.ref, "__state" ) ];
				bool pending = state.type == kind::TEXT && state.ref->text.is ( "pending" );
				bool rejected = state.type == kind::TEXT && state.ref->text.is ( "rejected" );

				out.add ( "Promise { " );

				if ( pending ) {
					out.add ( "<pending>" );
				} else {
					if ( rejected )
						out.add ( "<rejected> " );

					js_inspect_at ( m, one.ref->items [ map_find_text ( *one.ref, "__value" ) ], out, level + 1, current );
				}

				out.add ( " }" );
				break;
			}

			if ( name && base::equal ( name, "Date" ) && map_find_text ( *one.ref, "__t" ) >= 0 ) {
				value moment = one.ref->items [ map_find_text ( *one.ref, "__t" ) ];
				double time = js_number ( moment );
				value method;
				value shown;
				value self = one;
				bool present = false;

				if ( time != time ) {
					out.add ( "Invalid Date" );
					break;
				}

				if ( js_lookup ( m, one, make_text ( *m.memory, "toISOString" ), method, present ) && present && js_invoke ( m, method, &self, nullptr, 0, shown ) && shown.type == kind::TEXT ) {
					out.add ( shown.ref->text.get ( ) ? shown.ref->text.get ( ) : "", shown.ref->text.size );
					break;
				}
			}

			if ( name && ( base::equal ( name, "Map" ) || base::equal ( name, "Set" ) ) ) {
				bool keyed = base::equal ( name, "Map" );
				int32_t keys_at = map_find_text ( *one.ref, keyed ? "__keys" : "__items" );
				int32_t values_at = keyed ? map_find_text ( *one.ref, "__values" ) : keys_at;

				if ( keys_at >= 0 && values_at >= 0 && one.ref->items [ keys_at ].type == kind::LIST && one.ref->items [ values_at ].type == kind::LIST ) {
					const value& keys = one.ref->items [ keys_at ];
					const value& items = one.ref->items [ values_at ];

					out.add ( name ).letter ( '(' ).number ( keys.ref->items.count ( ) ).add ( ") {" );

					for ( int32_t i = 0; i < keys.ref->items.count ( ) && i < items.ref->items.count ( ); i++ ) {
						out.add ( i == 0 ? " " : ", " );
						js_inspect_at ( m, keys.ref->items [ i ], out, level + 1, current );

						if ( keyed ) {
							out.add ( " => " );
							js_inspect_at ( m, items.ref->items [ i ], out, level + 1, current );
						}
					}

					out.add ( keys.ref->items.empty ( ) ? "}" : " }" );
					break;
				}
			}

			if ( level > 2 ) {
				out.add ( list ? "[Array]" : "[" ).add ( list ? "" : name ? name : "Object" ).add ( list ? "" : "]" );
				break;
			}

			int32_t size = list ? one.ref->items.count ( ) : one.ref->keys.count ( );
			int32_t hidden = 0;

			for ( int32_t i = 0; !list && i < size; i++ )
				hidden += js_private ( one.ref->keys [ i ] ) || js_listed ( one, "\x01#hidden", one.ref->keys [ i ] ) ? 1 : 0;

			if ( name )
				out.add ( name ).letter ( ' ' );

			if ( size == hidden ) {
				out.add ( list ? "[]" : "{}" );
				break;
			}

			current = level;

			base::list < base::text > parts;
			int32_t shown = list && size > js_array_shown ? js_array_shown : size;

			for ( int32_t i = 0; i < shown; i++ ) {
				base::writer piece;
				const value& item = one.ref->items [ i ];

				if ( !list && ( js_private ( one.ref->keys [ i ] ) || js_listed ( one, "\x01#hidden", one.ref->keys [ i ] ) ) )
					continue;

				if ( !list && js_symbol ( one.ref->keys [ i ] ) ) {
					piece.letter ( '[' );
					js_symbol_write ( one.ref->keys [ i ], piece );
					piece.add ( "]: " );
				} else if ( !list ) {
					const char* key = one.ref->keys [ i ].type == kind::TEXT && one.ref->keys [ i ].ref->text.get ( ) ? one.ref->keys [ i ].ref->text.get ( ) : "";
					bool plain = key [ 0 ] && !( key [ 0 ] >= '0' && key [ 0 ] <= '9' );

					for ( int32_t k = 0; key [ k ]; k++ )
						plain = plain && ( ( key [ k ] >= 'a' && key [ k ] <= 'z' ) || ( key [ k ] >= 'A' && key [ k ] <= 'Z' ) || ( key [ k ] >= '0' && key [ k ] <= '9' ) || key [ k ] == '_' || key [ k ] == '$' );

					if ( plain )
						piece.add ( key );
					else
						js_quote ( key, piece );

					piece.add ( ": " );
				}

				if ( item.type == kind::ACCESSOR )
					piece.add ( item.ref->items [ 0 ].type != kind::UNDEFINED && item.ref->items [ 1 ].type != kind::UNDEFINED ? "[Getter/Setter]" : item.ref->items [ 0 ].type != kind::UNDEFINED ? "[Getter]" : "[Setter]" );
				else
					js_inspect_at ( m, item, piece, level + 1, current );

				parts.push ( base::text ( piece.size ( ) ? piece.get ( ) : "", piece.size ( ) ) );
			}

			if ( shown < size ) {
				base::writer more;

				more.add ( "... " ).number ( size - shown ).add ( size - shown == 1 ? " more item" : " more items" );
				parts.push ( base::text ( more.get ( ), more.size ( ) ) );
			}

			if ( list && one.ref->held.type == kind::MAP ) {
				for ( int32_t i = 0; i < one.ref->held.ref->keys.count ( ); i++ ) {
					base::writer piece;

					js_string ( m, one.ref->held.ref->keys [ i ], piece );
					piece.add ( ": " );
					js_inspect_at ( m, one.ref->held.ref->items [ i ], piece, level + 1, current );
					parts.push ( base::text ( piece.get ( ), piece.size ( ) ) );
				}
			}

			int32_t entries = parts.count ( );

			if ( list && entries > 6 )
				js_inspect_group ( one, parts, level * 2 );

			int32_t start = parts.count ( ) + level * 2 + ( name ? base::length ( name ) + 2 : 1 ) + 10;
			int32_t total = parts.count ( ) + start;
			bool fits = current - level < 3 && entries == parts.count ( ) && total + parts.count ( ) <= 80;

			for ( const base::text& part : parts ) {
				total += part.size;
				fits = fits && base::find ( part.get ( ) ? part.get ( ) : "", "\n" ) < 0;
			}

			fits = fits && total <= 80;

			out.add ( list ? "[" : "{" );

			for ( int32_t i = 0; i < parts.count ( ); i++ ) {
				if ( fits ) {
					out.add ( i == 0 ? " " : ", " );
				} else {
					out.add ( i == 0 ? "\n" : ",\n" );

					for ( int32_t k = 0; k < level * 2 + 2; k++ )
						out.letter ( ' ' );
				}

				out.add ( parts [ i ].get ( ), parts [ i ].size );
			}

			if ( fits ) {
				out.letter ( ' ' );
			} else {
				out.letter ( '\n' );

				for ( int32_t k = 0; k < level * 2; k++ )
					out.letter ( ' ' );
			}

			out.add ( list ? "]" : "}" );
			break;
		}
		case kind::FUNCTION:
		case kind::NATIVE: {
			const char* name = one.ref->text.get ( ) ? one.ref->text.get ( ) : "";

			if ( !name [ 0 ] || base::equal ( name, "function" ) || base::equal ( name, "<lambda>" ) )
				out.add ( "[Function (anonymous)]" );
			else
				out.add ( "[Function: " ).add ( name ).add ( "]" );

			break;
		}
		case kind::ERROR: {
			int32_t extra = 0;

			if ( level > 0 )
				out.letter ( '[' );

			js_string ( m, one, out );

			if ( level > 0 )
				out.letter ( ']' );

			for ( int32_t i = 0; i < one.ref->keys.count ( ); i++ ) {
				const value& key = one.ref->keys [ i ];

				if ( key.type != kind::TEXT || js_symbol ( key ) )
					continue;

				bool hidden = js_listed ( one, "\x01#hidden", key );

				out.add ( extra == 0 ? " { " : ", " ).add ( hidden ? "[" : "" ).add ( key.ref->text.get ( ) ? key.ref->text.get ( ) : "" ).add ( hidden ? "]: " : ": " );
				js_inspect_at ( m, one.ref->items [ i ], out, level + 1, current );
				extra++;
			}

			if ( extra > 0 )
				out.add ( " }" );

			break;
		}
		default:
			js_string ( m, one, out );
			break;
	}
}

void script::js_json_break ( base::writer& out, const char* gap, int32_t level ) {
	if ( !gap || !gap [ 0 ] )
		return;

	out.letter ( '\n' );

	for ( int32_t i = 0; i < level; i++ )
		out.add ( gap );
}

void script::js_json ( machine& m, const value& one, base::writer& out, const char* gap, int32_t level ) {
	if ( one.type == kind::BIG ) {
		vm_raise ( m, "TypeError", "Do not know how to serialize a BigInt" );

		return;
	}

	if ( js_is_proxy ( one ) ) {
		value plain = one;

		if ( !m.failed && js_proxy_plain ( m, plain ) )
			js_json ( m, plain, out, gap, level );

		return;
	}

	if ( one.type == kind::MAP && !m.failed ) {
		value method;
		bool present = false;

		if ( js_lookup ( m, one, make_text ( *m.memory, "toJSON" ), method, present ) && present && method.type == kind::FUNCTION ) {
			value made;
			value self = one;

			if ( js_invoke ( m, method, &self, nullptr, 0, made ) && made.type != kind::MAP ) {
				js_json ( m, made, out, gap, level );

				return;
			}
		}
	}

	switch ( one.type ) {
		case kind::TEXT: {
			const char* text = one.ref->text.get ( ) ? one.ref->text.get ( ) : "";

			out.letter ( '"' );

			for ( int32_t i = 0; i < one.ref->text.size; i++ ) {
				char c = text [ i ];

				if ( c == '"' || c == '\\' )
					out.letter ( '\\' ).letter ( c );
				else if ( c == '\n' )
					out.add ( "\\n" );
				else if ( c == '\t' )
					out.add ( "\\t" );
				else if ( c == '\r' )
					out.add ( "\\r" );
				else if ( static_cast < uint8_t > ( c ) < 0x20 )
					out.add ( "\\u" ).hex ( static_cast < uint8_t > ( c ), 4 );
				else
					out.letter ( c );
			}

			out.letter ( '"' );
			break;
		}
		case kind::REAL:
			if ( one.real != one.real || one.real > 1.7976931348623157e308 || one.real < -1.7976931348623157e308 )
				out.add ( "null" );
			else
				base::write_number_script ( out, one.real );

			break;
		case kind::LIST:
			out.letter ( '[' );

			for ( int32_t i = 0; i < one.ref->items.count ( ); i++ ) {
				const value& item = one.ref->items [ i ];

				if ( i > 0 )
					out.letter ( ',' );

				js_json_break ( out, gap, level + 1 );

				if ( item.type == kind::UNDEFINED || item.type == kind::FUNCTION || item.type == kind::NATIVE )
					out.add ( "null" );
				else
					js_json ( m, item, out, gap, level + 1 );
			}

			if ( !one.ref->items.empty ( ) )
				js_json_break ( out, gap, level );

			out.letter ( ']' );
			break;
		case kind::MAP: {
			bool first = true;

			out.letter ( '{' );

			for ( int32_t i = 0; i < one.ref->keys.count ( ); i++ ) {
				const value& item = one.ref->items [ i ];

				if ( item.type == kind::UNDEFINED || item.type == kind::FUNCTION || item.type == kind::NATIVE || item.type == kind::ACCESSOR || js_symbol ( item ) || !js_enumerable ( one, one.ref->keys [ i ] ) )
					continue;

				if ( !first )
					out.letter ( ',' );

				js_json_break ( out, gap, level + 1 );
				js_json ( m, js_text ( m, one.ref->keys [ i ] ), out, gap, level + 1 );
				out.add ( gap && gap [ 0 ] ? ": " : ":" );
				js_json ( m, item, out, gap, level + 1 );
				first = false;
			}

			if ( !first )
				js_json_break ( out, gap, level );

			out.letter ( '}' );
			break;
		}
		case kind::ERROR:
			out.add ( "{}" );
			break;
		default:
			js_string ( m, one, out );
			break;
	}
}

bool script::js_strict_equal ( const value& a, const value& b ) {
	bool a_number = a.type == kind::INT || a.type == kind::REAL;
	bool b_number = b.type == kind::INT || b.type == kind::REAL;

	if ( a_number && b_number )
		return a.type == kind::INT && b.type == kind::INT ? a.whole == b.whole : as_real ( a ) == as_real ( b );

	if ( a.type != b.type )
		return false;

	if ( a.type == kind::BIG ) {
		int32_t order = 0;

		return js_big_order ( a, b, order ) && order == 0;
	}

	switch ( a.type ) {
		case kind::NONE:
		case kind::UNDEFINED:
			return true;
		case kind::BOOL:
			return a.flag == b.flag;
		case kind::TEXT:
			return same ( a, b );
		default:
			return a.ref == b.ref;
	}
}

bool script::js_loose_equal ( machine& m, const value& a, const value& b ) {
	if ( nullish ( a ) || nullish ( b ) )
		return nullish ( a ) && nullish ( b );

	bool a_object = js_is_object ( a );
	bool b_object = js_is_object ( b );

	if ( a_object && b_object )
		return a.ref == b.ref;

	if ( !a_object && !b_object && ( a.type == kind::BIG || b.type == kind::BIG ) ) {
		int32_t order = 0;

		return js_big_order ( a, b, order ) && order == 0;
	}

	if ( a_object )
		return js_loose_equal ( m, js_text ( m, a ), b );

	if ( b_object )
		return js_loose_equal ( m, a, js_text ( m, b ) );

	if ( a.type == kind::TEXT && b.type == kind::TEXT )
		return same ( a, b );

	return js_number ( a ) == js_number ( b );
}

bool script::js_unary ( machine& m, op how, const value& one, value& out ) {
	if ( one.type == kind::BIG && ( how == op::NEGATE || how == op::BIT_NOT || how == op::ADD ) )
		return js_big_unary ( m, how, one, out );

	switch ( how ) {
		case op::NOT:
			out = make_bool ( !js_truthy ( one ) );
			return true;
		case op::NEGATE:
			if ( one.type == kind::INT && one.whole != 0 )
				out = make_int ( -one.whole );
			else
				out = make_real ( -js_number ( one ) );

			return true;
		case op::ADD:
			out = js_number_value ( js_number ( one ) );
			return true;
		case op::BIT_NOT:
			out = make_int ( ~js_int32 ( one ) );
			return true;
		case op::VOID:
			out = make_undefined ( );
			return true;
		case op::TYPE_OF: {
			const char* name = "object";

			if ( one.type == kind::UNDEFINED )
				name = "undefined";
			else if ( one.type == kind::BOOL )
				name = "boolean";
			else if ( one.type == kind::INT || one.type == kind::REAL )
				name = "number";
			else if ( js_symbol ( one ) )
				name = "symbol";
			else if ( one.type == kind::BIG )
				name = "bigint";
			else if ( one.type == kind::TEXT )
				name = "string";
			else if ( one.type == kind::FUNCTION || ( one.type == kind::NATIVE && one.ref->native != -3 ) || js_proxy_callable ( one ) )
				name = "function";

			out = make_text ( *m.memory, name );
			return true;
		}
		default:
			return vm_fail ( m, "unknown operator" );
	}
}

bool script::js_binary ( machine& m, op how, const value& a, const value& b, value& out ) {
	switch ( how ) {
		case op::EQUAL:
		case op::NOT_EQUAL:
			out = make_bool ( js_loose_equal ( m, a, b ) == ( how == op::EQUAL ) );
			return true;
		case op::STRICT_EQUAL:
		case op::STRICT_NOT_EQUAL:
			out = make_bool ( js_strict_equal ( a, b ) == ( how == op::STRICT_EQUAL ) );
			return true;
		case op::INSTANCE_OF: {
			if ( js_is_proxy ( a ) || js_is_proxy ( b ) ) {
				value said;
				value other = js_is_proxy ( b ) ? a : b;

				if ( !js_proxy_run ( m, js_is_proxy ( b ) ? "hasInstance" : "instanceOf", js_is_proxy ( b ) ? b : a, &other, 1, said ) )
					return false;

				out = make_bool ( js_truthy ( said ) );

				return true;
			}

			if ( b.type == kind::FUNCTION || b.type == kind::MAP ) {
				value checker;
				bool present = false;

				if ( !js_lookup ( m, b, make_text ( *m.memory, "\x01Symbol.hasInstance" ), checker, present ) )
					return false;

				if ( present && checker.type == kind::FUNCTION ) {
					value said;

					if ( !js_invoke ( m, checker, &b, &a, 1, said ) )
						return false;

					out = make_bool ( js_truthy ( said ) );

					return true;
				}
			}

			if ( b.type != kind::FUNCTION && b.type != kind::NATIVE )
				return vm_raise ( m, "TypeError", "Right-hand side of 'instanceof' is not callable" );

			if ( b.type == kind::NATIVE ) {
				bool error = b.ref->native == js_base + static_cast < int32_t > ( js::ERROR );
				const char* derived = js_error_kind ( a );

				if ( error && derived )
					out = make_bool ( b.ref->text.is ( "Error" ) || error_matches ( derived, b.ref->text.get ( ) ) );
				else
					out = make_bool ( error && a.type == kind::ERROR && ( b.ref->text.is ( "Error" ) || error_matches ( a.ref->held.ref->text.get ( ), b.ref->text.get ( ) ) ) );

				return true;
			}

			const char* named = b.ref->text.get ( ) ? b.ref->text.get ( ) : "";
			value global = js_global_value ( m, named );

			if ( global.type == kind::FUNCTION && global.ref == b.ref ) {
				bool builtin = true;

				if ( base::equal ( named, "Array" ) )
					out = make_bool ( a.type == kind::LIST );
				else if ( base::equal ( named, "Object" ) )
					out = make_bool ( js_is_object ( a ) );
				else if ( base::equal ( named, "Function" ) )
					out = make_bool ( a.type == kind::FUNCTION || ( a.type == kind::NATIVE && a.ref->native != -3 ) );
				else
					builtin = false;

				if ( builtin )
					return true;
			}

			value wanted = js_prototype ( m, b );
			value walk = a.type == kind::MAP ? a.ref->held : make_none ( );
			bool found = false;

			for ( int32_t depth = 0; depth < 1000 && walk.type == kind::MAP && !found; depth++ ) {
				found = walk.ref == wanted.ref;
				walk = walk.ref->held;
			}

			out = make_bool ( found );
			return true;
		}
		case op::HAS: {
			if ( js_is_proxy ( b ) ) {
				value key = js_key ( m, a );
				value said;

				if ( !js_proxy_run ( m, "has", b, &key, 1, said ) )
					return false;

				out = make_bool ( js_truthy ( said ) );

				return true;
			}

			if ( !js_is_object ( b ) ) {
				base::writer text;

				text.add ( "Cannot use 'in' operator to search for '" );
				js_string ( m, a, text );
				text.add ( "' in " );
				js_string ( m, b, text );

				return vm_raise ( m, "TypeError", text.get ( ) );
			}

			value found;
			bool present = false;

			if ( !js_lookup ( m, b, js_key ( m, a ), found, present ) )
				return false;

			out = make_bool ( present );
			return true;
		}
		default:
			break;
	}

	if ( ( a.type == kind::MAP && !js_is_regexp ( a ) ) || ( b.type == kind::MAP && !js_is_regexp ( b ) ) ) {
		const char* left_name = js_class_name ( a );
		const char* right_name = js_class_name ( b );
		value left;
		value right;

		if ( !js_primitive ( m, a, how == op::ADD && left_name && base::equal ( left_name, "Date" ), left ) || !js_primitive ( m, b, how == op::ADD && right_name && base::equal ( right_name, "Date" ), right ) )
			return false;

		bool changed = left.type != a.type || right.type != b.type || left.ref != a.ref || right.ref != b.ref;

		if ( changed )
			return js_binary ( m, how, left, right, out );
	}

	if ( js_symbol ( a ) || js_symbol ( b ) ) {
		bool equality = how == op::EQUAL || how == op::NOT_EQUAL || how == op::STRICT_EQUAL || how == op::STRICT_NOT_EQUAL || how == op::INSTANCE_OF || how == op::HAS;

		if ( !equality )
			return vm_raise ( m, "TypeError", how == op::ADD ? "Cannot convert a Symbol value to a string" : "Cannot convert a Symbol value to a number" );
	}

	if ( ( a.type == kind::BIG || b.type == kind::BIG ) && how != op::ADD )
		return js_big_binary ( m, how, a, b, out );

	if ( how == op::ADD ) {
		value left = js_is_object ( a ) ? js_text ( m, a ) : a;
		value right = js_is_object ( b ) ? js_text ( m, b ) : b;

		if ( left.type == kind::TEXT || right.type == kind::TEXT ) {
			base::writer text;

			js_string ( m, left, text );
			js_string ( m, right, text );
			out = make_text ( *m.memory, text.size ( ) ? text.get ( ) : "", text.size ( ) );

			return true;
		}

		if ( left.type == kind::BIG || right.type == kind::BIG )
			return js_big_binary ( m, how, left, right, out );

		if ( left.type == kind::INT && right.type == kind::INT ) {
			int64_t made = 0;

			if ( !__builtin_add_overflow ( left.whole, right.whole, &made ) && made > -9007199254740992ll && made < 9007199254740992ll ) {
				out = make_int ( made );

				return true;
			}
		}

		out = js_number_value ( js_number ( left ) + js_number ( right ) );

		return true;
	}

	if ( how == op::LESS || how == op::LESS_EQUAL || how == op::GREATER || how == op::GREATER_EQUAL ) {
		value left = js_is_object ( a ) ? js_text ( m, a ) : a;
		value right = js_is_object ( b ) ? js_text ( m, b ) : b;

		if ( left.type == kind::TEXT && right.type == kind::TEXT ) {
			int32_t order = value_order ( left, right );

			out = make_bool ( how == op::LESS ? order < 0 : how == op::LESS_EQUAL ? order <= 0 : how == op::GREATER ? order > 0 : order >= 0 );

			return true;
		}

		double x = js_number ( left );
		double y = js_number ( right );

		out = make_bool ( how == op::LESS ? x < y : how == op::LESS_EQUAL ? x <= y : how == op::GREATER ? x > y : x >= y );

		return true;
	}

	if ( how == op::BIT_AND || how == op::BIT_OR || how == op::BIT_XOR || how == op::SHIFT_LEFT || how == op::SHIFT_RIGHT || how == op::UNSIGNED_SHIFT ) {
		int32_t x = js_int32 ( a );
		int32_t y = js_int32 ( b );
		int32_t shift = y & 31;

		if ( how == op::BIT_AND )
			out = make_int ( x & y );
		else if ( how == op::BIT_OR )
			out = make_int ( x | y );
		else if ( how == op::BIT_XOR )
			out = make_int ( x ^ y );
		else if ( how == op::SHIFT_LEFT )
			out = make_int ( static_cast < int32_t > ( static_cast < uint32_t > ( x ) << shift ) );
		else if ( how == op::SHIFT_RIGHT )
			out = make_int ( x >> shift );
		else
			out = make_int ( static_cast < int64_t > ( static_cast < uint32_t > ( x ) >> shift ) );

		return true;
	}

	if ( a.type == kind::INT && b.type == kind::INT ) {
		int64_t made = 0;

		if ( how == op::SUBTRACT && !__builtin_sub_overflow ( a.whole, b.whole, &made ) && made > -9007199254740992ll && made < 9007199254740992ll ) {
			out = make_int ( made );

			return true;
		}

		if ( how == op::MULTIPLY && !__builtin_mul_overflow ( a.whole, b.whole, &made ) && made > -9007199254740992ll && made < 9007199254740992ll && !( made == 0 && ( a.whole < 0 || b.whole < 0 ) ) ) {
			out = make_int ( made );

			return true;
		}

		if ( how == op::REMAINDER && b.whole != 0 && !( a.whole < 0 && a.whole % b.whole == 0 ) ) {
			out = make_int ( a.whole % b.whole );

			return true;
		}
	}

	double x = js_number ( a );
	double y = js_number ( b );
	double zero = 0.0;

	switch ( how ) {
		case op::SUBTRACT:
			out = js_number_value ( x - y );
			return true;
		case op::MULTIPLY:
			out = js_number_value ( x * y );
			return true;
		case op::DIVIDE:
			if ( y == 0.0 )
				out = make_real ( x == 0.0 || x != x ? zero / zero : ( ( x < 0.0 ) != ( 1.0 / y < 0.0 ) ? -1.0e308 * 10.0 : 1.0e308 * 10.0 ) );
			else
				out = js_number_value ( x / y );

			return true;
		case op::REMAINDER:
			out = y == 0.0 || x != x || y != y ? make_real ( zero / zero ) : js_number_value ( real_mod ( x, y ) );
			return true;
		case op::POWER:
			out = js_number_value ( y != y || ( ( x == 1.0 || x == -1.0 ) && y - y != 0.0 ) ? zero / zero : base::power_exact ( x, y ) );
			return true;
		default: {
			base::writer text;

			text.add ( "unsupported operator for " ).add ( type_name_in ( a, style::JAVASCRIPT ) );

			return vm_raise ( m, "TypeError", text.get ( ) );
		}
	}
}

script::value script::js_key ( machine& m, const value& key ) {
	if ( key.type == kind::TEXT )
		return key;

	return js_text ( m, key );
}

script::value script::js_prototype ( machine& m, const value& function ) {
	int32_t at = map_find_text ( *function.ref, "prototype" );

	if ( at >= 0 )
		return function.ref->items [ at ];

	value made = make_map ( *m.memory );

	map_put ( *m.memory, *made.ref, "constructor", function );
	map_put ( *m.memory, *function.ref, "prototype", made );

	return made;
}

bool script::js_lookup ( machine& m, const value& owner, const value& key, value& found, bool& present ) {
	present = false;
	found = make_undefined ( );

	if ( owner.type == kind::LIST ) {
		if ( key.type == kind::TEXT && key.ref->text.is ( "length" ) ) {
			found = make_int ( owner.ref->items.count ( ) );
			present = true;

			return true;
		}

		int64_t place = -1;

		if ( key.type == kind::INT )
			place = key.whole;
		else if ( key.type == kind::TEXT && !base::parse_whole ( key.ref->text.get ( ) ? key.ref->text.get ( ) : "", place ) )
			place = -1;

		if ( place >= 0 && place < owner.ref->items.count ( ) ) {
			found = owner.ref->items [ static_cast < int32_t > ( place ) ];
			present = true;
		} else if ( key.type == kind::TEXT && owner.ref->held.type == kind::MAP ) {
			int32_t at = map_find ( *owner.ref->held.ref, key );

			if ( at >= 0 ) {
				found = owner.ref->held.ref->items [ at ];
				present = true;
			}
		}

		return true;
	}

	if ( owner.type != kind::MAP && owner.type != kind::FUNCTION && owner.type != kind::NATIVE )
		return true;

	value name = js_key ( m, key );

	if ( js_is_regexp ( owner ) && name.type == kind::TEXT && js_regexp_property ( m, owner, name.ref->text.get ( ) ? name.ref->text.get ( ) : "", found ) ) {
		present = true;

		return true;
	}
	value walk = owner;

	for ( int32_t depth = 0; depth < 1000; depth++ ) {
		int32_t at = map_find ( *walk.ref, name );

		if ( at >= 0 ) {
			found = walk.ref->items [ at ];
			present = true;

			return true;
		}

		if ( walk.type != kind::MAP || walk.ref->held.type != kind::MAP )
			break;

		walk = walk.ref->held;
	}

	return true;
}

bool script::js_get ( machine& m, const value& owner, const value& key, value& out ) {
	out = make_undefined ( );

	if ( nullish ( owner ) ) {
		base::writer text;

		text.add ( "Cannot read properties of " ).add ( owner.type == kind::NONE ? "null" : "undefined" ).add ( " (reading '" );
		js_string ( m, key, text );
		text.add ( "')" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	if ( js_is_proxy ( owner ) ) {
		value given [ 2 ] = { js_key ( m, key ), owner };

		return js_proxy_run ( m, "get", owner, given, 2, out );
	}

	if ( owner.type == kind::GENERATOR && key.type == kind::TEXT && ( key.ref->text.is ( "next" ) || key.ref->text.is ( "return" ) || key.ref->text.is ( "throw" ) ) ) {
		value maker = js_global_value ( m, key.ref->text.is ( "next" ) ? "__generator_next" : key.ref->text.is ( "return" ) ? "__generator_return" : "__generator_throw" );

		if ( maker.type == kind::FUNCTION )
			out = js_bind ( m, maker, owner );

		return true;
	}

	if ( ( owner.type == kind::LIST || owner.type == kind::TEXT || owner.type == kind::GENERATOR ) && key.type == kind::TEXT && key.ref->text.is ( "\x01Symbol.iterator" ) && !js_symbol ( owner ) ) {
		value maker = js_global_value ( m, owner.type == kind::GENERATOR ? "__self_iterator" : "__list_iterator" );

		if ( maker.type == kind::FUNCTION )
			out = js_bind ( m, maker, owner );

		return true;
	}

	if ( js_symbol ( owner ) ) {
		if ( key.type == kind::TEXT && key.ref->text.is ( "description" ) ) {
			const char* text = owner.ref->text.get ( ) + 1;
			int32_t cut = base::find ( text, "\x02" );

			if ( cut >= 0 || base::find ( text, "\x03" ) < 0 )
				out = make_text ( *m.memory, cut >= 0 ? text + cut + 1 : text );
		}

		return true;
	}

	if ( owner.type == kind::TEXT ) {
		int64_t place = -1;
		bool wide = js_wide ( owner );

		if ( key.type == kind::TEXT && key.ref->text.is ( "length" ) )
			out = make_int ( js_unit_count ( owner ) );
		else if ( key.type == kind::INT )
			place = key.whole;
		else if ( key.type == kind::TEXT && !base::parse_whole ( key.ref->text.get ( ) ? key.ref->text.get ( ) : "", place ) )
			place = -1;

		if ( place >= 0 && !wide && place < owner.ref->text.size ) {
			out = make_text ( *m.memory, owner.ref->text.get ( ) + place, 1 );
		} else if ( place >= 0 && wide && place < js_unit_count ( owner ) ) {
			base::writer piece;

			js_unit_slice ( owner.ref->text.get ( ), owner.ref->text.size, place, place + 1, piece );
			out = make_text ( *m.memory, piece.get ( ), piece.size ( ) );
		}

		if ( out.type == kind::UNDEFINED && key.type == kind::TEXT && place < 0 ) {
			value shared = js_shared_prototype ( m, owner );
			bool present = false;

			if ( shared.type == kind::MAP && !js_lookup ( m, shared, key, out, present ) )
				return false;
		}

		return true;
	}

	if ( js_is_view ( owner ) ) {
		int64_t index = 0;

		if ( map_get ( *owner.ref, "\x01#kind" ).whole != js_data_view && js_view_index ( key, index ) )
			return js_view_get ( m, owner, index, out );
	}

	if ( owner.type == kind::NATIVE && owner.ref->native == js_base + static_cast < int32_t > ( js::ERROR ) && key.type == kind::TEXT && key.ref->text.is ( "captureStackTrace" ) ) {
		out = js_global_value ( m, "__capture_stack" );

		return true;
	}

	if ( owner.type == kind::ERROR ) {
		value name = js_key ( m, key );
		int32_t at = map_find ( *owner.ref, name );

		if ( at >= 0 && !js_private ( name ) )
			out = owner.ref->items [ at ];
		else if ( name.ref->text.is ( "message" ) )
			out = make_text ( *m.memory, owner.ref->text.get ( ) ? owner.ref->text.get ( ) : "" );
		else if ( name.ref->text.is ( "name" ) )
			out = owner.ref->held;
		else if ( name.ref->text.is ( "stack" ) )
			out = js_text ( m, owner );

		return true;
	}

	if ( owner.type == kind::NATIVE && owner.ref->native == -3 ) {
		value name = js_key ( m, key );

		if ( !py_module_member ( m, owner.ref->text.get ( ), name.ref->text.get ( ), out ) )
			out = make_undefined ( );

		return true;
	}

	value found;
	bool present = false;

	if ( !js_lookup ( m, owner, key, found, present ) )
		return false;

	if ( !present && owner.type != kind::MAP && key.type == kind::TEXT && !( owner.type == kind::FUNCTION && ( key.ref->text.is ( "prototype" ) || key.ref->text.is ( "name" ) || key.ref->text.is ( "length" ) ) ) ) {
		value shared = js_shared_prototype ( m, owner );

		if ( shared.type == kind::MAP && !js_lookup ( m, shared, key, found, present ) )
			return false;
	}

	if ( !present ) {
		if ( owner.type == kind::MAP && js_error_kind ( owner ) && js_key ( m, key ).ref->text.is ( "stack" ) ) {
			base::writer made;

			js_error_write ( m, owner, made );
			out = make_text ( *m.memory, made.size ( ) ? made.get ( ) : "", made.size ( ) );
		}

		if ( owner.type == kind::FUNCTION ) {
			value name = js_key ( m, key );

			if ( name.ref->text.is ( "prototype" ) )
				out = js_prototype ( m, owner );
			else if ( name.ref->text.is ( "name" ) )
				out = make_text ( *m.memory, owner.ref->text.get ( ) ? owner.ref->text.get ( ) : "" );
			else if ( name.ref->text.is ( "length" ) )
				out = make_int ( m.code->protos [ owner.ref->proto ].params - ( m.code->protos [ owner.ref->proto ].takes_this ? 1 : 0 ) );
		}

		return true;
	}

	if ( found.type == kind::ACCESSOR ) {
		if ( found.ref->items [ 0 ].type == kind::UNDEFINED )
			return true;

		return js_invoke ( m, found.ref->items [ 0 ], &owner, nullptr, 0, out );
	}

	out = found;

	return true;
}

bool script::js_set ( machine& m, const value& owner, const value& key, const value& item ) {
	if ( nullish ( owner ) ) {
		base::writer text;

		text.add ( "Cannot set properties of " ).add ( owner.type == kind::NONE ? "null" : "undefined" ).add ( " (setting '" );
		js_string ( m, key, text );
		text.add ( "')" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	if ( js_is_proxy ( owner ) ) {
		value given [ 3 ] = { js_key ( m, key ), item, owner };
		value ignored;

		return js_proxy_run ( m, "set", owner, given, 3, ignored );
	}

	if ( owner.type == kind::LIST && owner.ref->lock >= 3 )
		return true;

	if ( owner.type == kind::LIST ) {
		if ( key.type == kind::TEXT && key.ref->text.is ( "length" ) ) {
			int64_t size = static_cast < int64_t > ( js_number ( item ) );

			if ( owner.ref->lock >= 1 )
				return true;

			if ( size < 0 || size > 50000000 )
				return vm_raise ( m, "RangeError", "Invalid array length" );

			while ( owner.ref->items.count ( ) > size )
				owner.ref->items.pop ( );

			while ( owner.ref->items.count ( ) < size )
				owner.ref->items.push ( make_undefined ( ) );

			return true;
		}

		int64_t place = -1;

		if ( key.type == kind::INT )
			place = key.whole;
		else if ( key.type == kind::TEXT && !base::parse_whole ( key.ref->text.get ( ) ? key.ref->text.get ( ) : "", place ) )
			place = -1;

		if ( place < 0 && key.type == kind::TEXT ) {
			if ( owner.ref->held.type != kind::MAP )
				owner.ref->held = make_map ( *m.memory );

			map_put ( *owner.ref->held.ref, key, item );

			return true;
		}

		if ( place < 0 )
			return true;

		if ( place > 50000000 )
			return vm_raise ( m, "RangeError", "Invalid array length" );

		if ( owner.ref->lock >= 1 && place >= owner.ref->items.count ( ) )
			return true;

		while ( owner.ref->items.count ( ) <= place )
			owner.ref->items.push ( make_undefined ( ) );

		owner.ref->items [ static_cast < int32_t > ( place ) ] = item;

		return true;
	}

	if ( js_is_view ( owner ) ) {
		int64_t index = 0;

		if ( map_get ( *owner.ref, "\x01#kind" ).whole != js_data_view && js_view_index ( key, index ) )
			return js_view_set ( m, owner, index, item );
	}

	if ( owner.type == kind::ERROR ) {
		value name = js_key ( m, key );
		value said = js_text ( m, item );

		if ( name.ref->text.is ( "message" ) )
			owner.ref->text = base::text ( said.ref->text.get ( ) ? said.ref->text.get ( ) : "" );
		else if ( name.ref->text.is ( "name" ) )
			owner.ref->held = js_text ( m, item );
		else
			map_put ( *owner.ref, name, item );

		return true;
	}

	if ( owner.type != kind::MAP && owner.type != kind::FUNCTION )
		return true;

	value name = js_key ( m, key );
	value found;
	bool present = false;

	if ( !js_lookup ( m, owner, name, found, present ) )
		return false;

	if ( present && found.type == kind::ACCESSOR ) {
		if ( found.ref->items [ 1 ].type == kind::UNDEFINED )
			return true;

		value ignored;

		return js_invoke ( m, found.ref->items [ 1 ], &owner, &item, 1, ignored );
	}

	if ( owner.ref->lock >= 3 || js_listed ( owner, "\x01#fixed", name ) )
		return true;

	if ( owner.ref->lock >= 1 && map_find ( *owner.ref, name ) < 0 )
		return true;

	map_put ( *owner.ref, name, item );

	return true;
}

bool script::js_invoke ( machine& m, const value& callee, const value* receiver, const value* args, int32_t count, value& out ) {
	int32_t depth = m.frames.count ( );

	m.stack.push ( callee );

	if ( receiver )
		m.stack.push ( *receiver );

	for ( int32_t i = 0; i < count; i++ )
		m.stack.push ( args [ i ] );

	if ( !vm_call ( m, count + ( receiver ? 1 : 0 ), false, receiver != nullptr ) )
		return false;

	if ( m.frames.count ( ) > depth && !vm_run ( m ) )
		return false;

	out = vm_pop ( m );

	return true;
}

bool script::js_callback ( machine& m, const value& callee, const value* args, int32_t count, value& out ) {
	if ( callee.type != kind::FUNCTION && callee.type != kind::NATIVE ) {
		base::writer text;

		js_string ( m, callee, text );
		text.add ( " is not a function" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	return js_invoke ( m, callee, nullptr, args, count, out );
}

bool script::js_primitive ( machine& m, const value& one, bool prefer_text, value& out ) {
	out = one;

	if ( one.type != kind::MAP || js_is_regexp ( one ) )
		return true;

	value converter;
	bool converts = false;

	if ( !js_lookup ( m, one, make_text ( *m.memory, "\x01Symbol.toPrimitive" ), converter, converts ) )
		return false;

	if ( converts && converter.type == kind::FUNCTION ) {
		value hint = make_text ( *m.memory, prefer_text ? "string" : "default" );
		value self = one;

		if ( !js_invoke ( m, converter, &self, &hint, 1, out ) )
			return false;

		if ( out.type == kind::MAP || out.type == kind::LIST )
			return vm_raise ( m, "TypeError", "Cannot convert object to primitive value" );

		return true;
	}

	const char* order [ 2 ] = { prefer_text ? "toString" : "valueOf", prefer_text ? "valueOf" : "toString" };

	for ( const char* name : order ) {
		value method;
		bool present = false;

		if ( !js_lookup ( m, one, make_text ( *m.memory, name ), method, present ) )
			return false;

		if ( !present || method.type != kind::FUNCTION )
			continue;

		value made;
		value self = one;

		if ( !js_invoke ( m, method, &self, nullptr, 0, made ) )
			return false;

		if ( made.type != kind::MAP && made.type != kind::LIST ) {
			out = made;

			return true;
		}
	}

	return true;
}

bool script::js_iterator_of ( machine& m, value& from ) {
	if ( from.type != kind::MAP || js_is_regexp ( from ) )
		return true;

	value made;

	if ( js_is_proxy ( from ) ) {
		value proxy = from;

		if ( !js_proxy_run ( m, "iterate", proxy, nullptr, 0, made ) )
			return false;
	} else {
		value method;
		bool present = false;

		if ( !js_lookup ( m, from, make_text ( *m.memory, "\x01Symbol.iterator" ), method, present ) )
			return false;

		if ( !present || ( method.type != kind::FUNCTION && method.type != kind::NATIVE ) )
			return true;

		value self = from;

		if ( !js_invoke ( m, method, &self, nullptr, 0, made ) )
			return false;
	}

	if ( made.type == kind::MAP && !js_is_proxy ( made ) ) {
		value next;
		bool stepping = false;

		if ( !js_lookup ( m, made, make_text ( *m.memory, "next" ), next, stepping ) )
			return false;

		value walker = js_global_value ( m, "__iterate_object" );

		if ( stepping && ( next.type == kind::FUNCTION || next.type == kind::NATIVE ) && walker.type == kind::FUNCTION && !js_invoke ( m, walker, nullptr, &made, 1, made ) )
			return false;
	}

	from = made;

	return true;
}

bool script::js_iterable ( machine& m, value& from ) {
	if ( !js_iterator_of ( m, from ) )
		return false;

	if ( from.type == kind::GENERATOR ) {
		value drained = make_list ( *m.memory );

		if ( !py_generator_drain ( m, from, drained.ref->items ) )
			return false;

		from = drained;
	}

	return true;
}

script::js script::js_method_find ( const value& self, const char* name, bool& found ) {
	int32_t first = -1;
	int32_t last = -1;

	found = false;

	if ( self.type == kind::GENERATOR && ( base::equal ( name, "next" ) || base::equal ( name, "return" ) || base::equal ( name, "throw" ) ) ) {
		found = true;

		return base::equal ( name, "next" ) ? js::GENERATOR_NEXT : base::equal ( name, "return" ) ? js::GENERATOR_RETURN : js::GENERATOR_THROW;
	}

	if ( js_is_regexp ( self ) && ( base::equal ( name, "test" ) || base::equal ( name, "exec" ) ) ) {
		found = true;

		return base::equal ( name, "test" ) ? js::REGEXP_TEST : js::REGEXP_EXEC;
	}

	if ( self.type == kind::TEXT && ( base::equal ( name, "match" ) || base::equal ( name, "matchAll" ) || base::equal ( name, "search" ) ) ) {
		found = true;

		return base::equal ( name, "match" ) ? js::TEXT_MATCH : base::equal ( name, "search" ) ? js::TEXT_SEARCH : js::TEXT_MATCH_ALL;
	}

	if ( self.type == kind::LIST ) {
		first = static_cast < int32_t > ( js::ARRAY_PUSH );
		last = static_cast < int32_t > ( js::ARRAY_FLAT );
	} else if ( self.type == kind::TEXT ) {
		first = static_cast < int32_t > ( js::TEXT_UPPER );
		last = static_cast < int32_t > ( js::TEXT_REPEAT );
	} else if ( self.type == kind::INT || self.type == kind::REAL ) {
		first = static_cast < int32_t > ( js::NUMBER_TO_FIXED );
		last = static_cast < int32_t > ( js::NUMBER_TO_STRING );
	} else if ( self.type == kind::FUNCTION || self.type == kind::NATIVE ) {
		first = static_cast < int32_t > ( js::FUNCTION_CALL );
		last = static_cast < int32_t > ( js::FUNCTION_APPLY );
	} else if ( self.type == kind::MAP ) {
		first = static_cast < int32_t > ( js::OBJECT_HAS_OWN );
		last = first;
	}

	for ( int32_t i = first; i >= 0 && i <= last; i++ ) {
		if ( base::equal ( js_names [ i ], name ) ) {
			found = true;

			return static_cast < js > ( i );
		}
	}

	if ( ( self.type == kind::LIST || self.type == kind::MAP || self.type == kind::TEXT || self.type == kind::BOOL ) && base::equal ( name, "toString" ) ) {
		found = true;

		return js::STRING;
	}

	return js::COUNT;
}

bool script::js_method ( machine& m, int32_t self, const value& name, int32_t count ) {
	value owner = m.stack [ self ];
	const char* member = name.ref->text.get ( );

	if ( js_is_proxy ( owner ) ) {
		value found;

		if ( !js_get ( m, owner, name, found ) )
			return false;

		if ( found.type != kind::FUNCTION && found.type != kind::NATIVE && !js_proxy_callable ( found ) ) {
			base::writer text;

			text.add ( member ).add ( " is not a function" );

			return vm_raise ( m, "TypeError", text.get ( ) );
		}

		m.stack.insert ( self, found );

		return vm_call ( m, count + 1, false, true );
	}

	if ( owner.type == kind::NATIVE && owner.ref->native == js_base + static_cast < int32_t > ( js::ERROR ) && base::equal ( member, "captureStackTrace" ) ) {
		m.stack [ self ] = js_global_value ( m, "__capture_stack" );

		return vm_call ( m, count, false, false );
	}

	if ( owner.type == kind::NATIVE && owner.ref->native == js_base + static_cast < int32_t > ( js::NUMBER ) && base::equal ( member, "isInteger" ) ) {
		m.stack [ self ] = js_native ( *m.memory, js::NUMBER_IS_INTEGER, member );

		return vm_call ( m, count, false, false );
	}

	if ( owner.type == kind::MAP || owner.type == kind::FUNCTION || ( owner.type == kind::NATIVE && owner.ref->native == -3 ) ) {
		value found;
		bool present = false;

		if ( owner.type == kind::NATIVE ) {
			if ( !js_get ( m, owner, name, found ) )
				return false;

			present = found.type != kind::UNDEFINED;
		} else if ( !js_lookup ( m, owner, name, found, present ) ) {
			return false;
		}

		if ( present && found.type == kind::ACCESSOR ) {
			value got;

			if ( found.ref->items [ 0 ].type == kind::UNDEFINED || !js_invoke ( m, found.ref->items [ 0 ], &owner, nullptr, 0, got ) ) {
				if ( m.failed )
					return false;
			}

			found = got;
		}

		if ( present && found.type == kind::FUNCTION ) {
			m.stack.insert ( self, found );

			return vm_call ( m, count + 1, false, true );
		}

		if ( present && found.type == kind::NATIVE ) {
			m.stack [ self ] = found;

			return vm_call ( m, count, false, false );
		}

		if ( present ) {
			base::writer text;

			text.add ( member ).add ( " is not a function" );

			return vm_raise ( m, "TypeError", text.get ( ) );
		}
	}

	bool known = false;
	js which = js_method_find ( owner, member, known );

	if ( !known && !nullish ( owner ) ) {
		value shared = js_shared_prototype ( m, owner );
		value found;
		bool present = false;

		if ( shared.type == kind::MAP && !js_lookup ( m, shared, name, found, present ) )
			return false;

		if ( present && found.type == kind::FUNCTION ) {
			m.stack.insert ( self, found );

			return vm_call ( m, count + 1, false, true );
		}
	}

	if ( !known ) {
		base::writer text;

		if ( nullish ( owner ) )
			text.add ( "Cannot read properties of " ).add ( owner.type == kind::NONE ? "null" : "undefined" ).add ( " (reading '" ).add ( member ).add ( "')" );
		else
			text.add ( member ).add ( " is not a function" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	m.stack.insert ( self, js_native ( *m.memory, which, member ) );

	return vm_call ( m, count + 1, false, false );
}

void script::js_globals ( machine& m ) {
	heap& memory = *m.memory;
	value console = make_map ( memory );
	const char* outputs [ 4 ] = { "log", "error", "warn", "info" };

	for ( const char* each : outputs )
		map_put ( memory, *console.ref, each, js_native ( memory, js::LOG, each ) );

	map_put ( memory, *m.globals, "console", console );

	value math = make_map ( memory );

	for ( int32_t i = static_cast < int32_t > ( js::MATH_ABS ); i <= static_cast < int32_t > ( js::MATH_RANDOM ); i++ )
		map_put ( memory, *math.ref, js_names [ i ], js_native ( memory, static_cast < js > ( i ), js_names [ i ] ) );

	map_put ( memory, *math.ref, "PI", make_real ( 3.141592653589793 ) );
	map_put ( memory, *math.ref, "E", make_real ( 2.718281828459045 ) );
	map_put ( memory, *math.ref, "LN2", make_real ( 0.6931471805599453 ) );
	map_put ( memory, *math.ref, "LN10", make_real ( 2.302585092994046 ) );
	map_put ( memory, *math.ref, "SQRT2", make_real ( 1.4142135623730951 ) );
	map_put ( memory, *math.ref, "SQRT1_2", make_real ( 0.7071067811865476 ) );
	map_put ( memory, *math.ref, "LOG2E", make_real ( 1.4426950408889634 ) );
	map_put ( memory, *math.ref, "LOG10E", make_real ( 0.4342944819032518 ) );
	map_put ( memory, *m.globals, "Math", math );

	value json = make_map ( memory );

	map_put ( memory, *json.ref, "stringify", js_native ( memory, js::JSON_STRINGIFY, "stringify" ) );
	map_put ( memory, *json.ref, "parse", js_native ( memory, js::JSON_PARSE, "parse" ) );
	map_put ( memory, *m.globals, "JSON", json );

	value object = make_map ( memory );

	for ( int32_t i = static_cast < int32_t > ( js::OBJECT_KEYS ); i <= static_cast < int32_t > ( js::OBJECT_FREEZE ); i++ )
		map_put ( memory, *object.ref, js_names [ i ], js_native ( memory, static_cast < js > ( i ), js_names [ i ] ) );

	map_put ( memory, *m.globals, "Object", object );

	value array = make_map ( memory );

	map_put ( memory, *array.ref, "isArray", js_native ( memory, js::ARRAY_IS_ARRAY, "isArray" ) );
	map_put ( memory, *array.ref, "from", js_native ( memory, js::ARRAY_FROM, "from" ) );
	map_put ( memory, *m.globals, "Array", array );

	value dollar = make_map ( memory );

	map_put ( memory, *dollar.ref, "writeln", js_native ( memory, js::LOG, "writeln" ) );
	map_put ( memory, *m.globals, "$", dollar );
	map_put ( memory, *m.globals, "undefined", make_undefined ( ) );
	map_put ( memory, *m.globals, "this", make_undefined ( ) );

	double zero = 0.0;

	map_put ( memory, *m.globals, "NaN", make_real ( zero / zero ) );
	map_put ( memory, *m.globals, "Infinity", make_real ( 1.0e308 * 10.0 ) );

	value everything;

	everything.type = kind::MAP;
	everything.ref = m.globals;
	map_put ( memory, *m.globals, "globalThis", everything );
}

script::value script::js_global ( machine& m, const char* name ) {
	const js callable [ 18 ] = { js::STRING, js::NUMBER, js::BOOLEAN, js::PARSE_INT, js::PARSE_FLOAT, js::IS_NAN, js::IS_FINITE, js::ALERT, js::KEYS_OF, js::CLASS, js::SUPER, js::SUPER_GET, js::ERROR, js::REGEXP, js::DATE_NOW, js::DATE_ZONE, js::NEW_TARGET, js::SYMBOL_MAKE };

	for ( js each : callable )
		if ( base::equal ( js_names [ static_cast < int32_t > ( each ) ], name ) )
			return js_native ( *m.memory, each, name );

	const char* errors [ 6 ] = { "TypeError", "RangeError", "ReferenceError", "SyntaxError", "EvalError", "URIError" };

	for ( const char* each : errors )
		if ( base::equal ( each, name ) )
			return js_native ( *m.memory, js::ERROR, name );

	for ( int32_t i = 0; i < js_host_now.count; i++ )
		if ( base::equal ( js_host_now.names [ i ], name ) )
			return js_native ( *m.memory, static_cast < js > ( js_host_first + i ), name );

	for ( int32_t i = 0; i < js_ui_now.count; i++ )
		if ( base::equal ( js_ui_now.names [ i ], name ) )
			return js_native ( *m.memory, static_cast < js > ( js_ui_first + i ), name );

	bool alias = base::starts ( name, "__js_" );

	if ( alias || ( base::starts ( name, "__" ) && base::length ( name ) > 4 ) ) {
		const char* wanted = alias ? name + 5 : name;

		for ( int32_t i = 0; i < static_cast < int32_t > ( js::COUNT ); i++ )
			if ( js_names [ i ] && base::equal ( js_names [ i ], wanted ) )
				return js_native ( *m.memory, static_cast < js > ( i ), wanted );
	}

	if ( base::equal ( name, "slate" ) ) {
		value made;

		made.type = kind::NATIVE;
		made.ref = heap_new ( *m.memory, kind::NATIVE );
		made.ref->native = -3;
		made.ref->text = base::text ( "slate" );

		return made;
	}

	return make_none ( );
}

int64_t script::js_place ( const value& one, int64_t size, int64_t otherwise ) {
	if ( one.type == kind::UNDEFINED )
		return otherwise;

	double number = js_number ( one );

	if ( number != number )
		return 0;

	int64_t place = number < -9.0e18 ? -size : number > 9.0e18 ? size : static_cast < int64_t > ( number );

	if ( place < 0 )
		place += size;

	return place < 0 ? 0 : place > size ? size : place;
}

bool script::js_sort ( machine& m, base::list < value >& items, const value& compare ) {
	int32_t count = items.count ( );
	base::list < value > held;

	held.resize ( count );

	for ( int32_t width = 1; width < count; width *= 2 ) {
		for ( int32_t low = 0; low < count; low += width * 2 ) {
			int32_t middle = base::least ( low + width, count );
			int32_t high = base::least ( low + width * 2, count );
			int32_t left = low;
			int32_t right = middle;
			int32_t place = low;

			while ( left < middle || right < high ) {
				bool take_right = left >= middle;

				if ( left < middle && right < high ) {
					const value& a = items [ left ];
					const value& b = items [ right ];

					if ( a.type == kind::UNDEFINED || b.type == kind::UNDEFINED ) {
						take_right = a.type == kind::UNDEFINED && b.type != kind::UNDEFINED;
					} else if ( compare.type != kind::UNDEFINED ) {
						value pair [ 2 ] = { a, b };
						value made;

						if ( !js_callback ( m, compare, pair, 2, made ) )
							return false;

						take_right = js_number ( made ) > 0.0;
					} else {
						value left_text = js_text ( m, a );
						value right_text = js_text ( m, b );

						take_right = value_order ( right_text, left_text ) < 0;
					}
				}

				held [ place++ ] = take_right ? items [ right++ ] : items [ left++ ];
			}
		}

		for ( int32_t i = 0; i < count; i++ )
			items [ i ] = held [ i ];
	}

	return true;
}

bool script::js_array_method ( machine& m, js which, value* args, int32_t count, value& out ) {
	value self = args [ 0 ];
	base::list < value >& items = self.ref->items;
	value first = count > 1 ? args [ 1 ] : make_undefined ( );
	value second = count > 2 ? args [ 2 ] : make_undefined ( );
	int64_t size = items.count ( );
	bool growing = which == js::ARRAY_PUSH || which == js::ARRAY_UNSHIFT || ( which == js::ARRAY_SPLICE && count > 3 );
	bool changing = growing || which == js::ARRAY_POP || which == js::ARRAY_SHIFT || which == js::ARRAY_SPLICE || which == js::ARRAY_REVERSE || which == js::ARRAY_SORT || which == js::ARRAY_FILL;

	out = make_undefined ( );

	bool shrinking = which == js::ARRAY_POP || which == js::ARRAY_SHIFT;

	if ( changing && ( self.ref->lock >= 3 || ( growing && self.ref->lock >= 1 ) || ( shrinking && self.ref->lock >= 2 ) ) && !( shrinking && size == 0 ) ) {
		base::writer text;

		if ( growing )
			text.add ( "Cannot add property " ).number ( size ).add ( ", object is not extensible" );
		else if ( shrinking )
			text.add ( "Cannot delete property '" ).number ( size - 1 ).add ( "' of [object Array]" );
		else
			text.add ( "Cannot assign to read only property '0' of object '[object Array]'" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	switch ( which ) {
		case js::ARRAY_PUSH:
			for ( int32_t i = 1; i < count; i++ )
				items.push ( args [ i ] );

			out = make_int ( items.count ( ) );
			return true;
		case js::ARRAY_POP:
			if ( !items.empty ( ) ) {
				out = items.back ( );
				items.pop ( );
			}

			return true;
		case js::ARRAY_SHIFT:
			if ( !items.empty ( ) ) {
				out = items [ 0 ];
				items.remove_at ( 0 );
			}

			return true;
		case js::ARRAY_UNSHIFT:
			for ( int32_t i = count - 1; i >= 1; i-- )
				items.insert ( 0, args [ i ] );

			out = make_int ( items.count ( ) );
			return true;
		case js::ARRAY_SLICE: {
			int64_t start = js_place ( first, size, 0 );
			int64_t end = js_place ( second, size, size );

			out = make_list ( *m.memory );

			for ( int64_t i = start; i < end; i++ )
				out.ref->items.push ( items [ static_cast < int32_t > ( i ) ] );

			return true;
		}
		case js::ARRAY_SPLICE: {
			int64_t start = js_place ( first, size, 0 );
			int64_t remove = count > 2 ? static_cast < int64_t > ( js_number ( second ) ) : size - start;

			remove = remove < 0 ? 0 : remove > size - start ? size - start : remove;
			out = make_list ( *m.memory );

			for ( int64_t i = 0; i < remove; i++ ) {
				out.ref->items.push ( items [ static_cast < int32_t > ( start ) ] );
				items.remove_at ( static_cast < int32_t > ( start ) );
			}

			for ( int32_t i = count - 1; i >= 3; i-- )
				items.insert ( static_cast < int32_t > ( start ), args [ i ] );

			return true;
		}
		case js::ARRAY_CONCAT:
			out = make_list ( *m.memory );

			for ( const value& each : items )
				out.ref->items.push ( each );

			for ( int32_t i = 1; i < count; i++ ) {
				if ( args [ i ].type == kind::LIST ) {
					for ( const value& each : args [ i ].ref->items )
						out.ref->items.push ( each );
				} else {
					out.ref->items.push ( args [ i ] );
				}
			}

			return true;
		case js::ARRAY_JOIN: {
			base::writer text;
			value gap = first.type == kind::UNDEFINED ? make_text ( *m.memory, "," ) : js_text ( m, first );

			for ( int32_t i = 0; i < items.count ( ); i++ ) {
				if ( i > 0 )
					text.add ( gap.ref->text.get ( ) ? gap.ref->text.get ( ) : "", gap.ref->text.size );

				if ( !nullish ( items [ i ] ) )
					js_string ( m, items [ i ], text );
			}

			out = make_text ( *m.memory, text.size ( ) ? text.get ( ) : "", text.size ( ) );
			return true;
		}
		case js::ARRAY_INDEX_OF:
		case js::ARRAY_LAST_INDEX_OF:
		case js::ARRAY_INCLUDES: {
			int64_t found = -1;

			for ( int32_t i = 0; i < items.count ( ); i++ ) {
				bool match = js_strict_equal ( items [ i ], first ) || ( which == js::ARRAY_INCLUDES && items [ i ].type == kind::REAL && first.type == kind::REAL && items [ i ].real != items [ i ].real && first.real != first.real );

				if ( match && ( found < 0 || which == js::ARRAY_LAST_INDEX_OF ) )
					found = i;
			}

			out = which == js::ARRAY_INCLUDES ? make_bool ( found >= 0 ) : make_int ( found );
			return true;
		}
		case js::ARRAY_REVERSE:
			for ( int32_t i = 0, k = items.count ( ) - 1; i < k; i++, k-- ) {
				value held = items [ i ];

				items [ i ] = items [ k ];
				items [ k ] = held;
			}

			out = self;
			return true;
		case js::ARRAY_SORT:
			out = self;

			return js_sort ( m, self.ref->items, first );
		case js::ARRAY_MAP:
		case js::ARRAY_FILTER:
		case js::ARRAY_FOR_EACH:
		case js::ARRAY_FIND:
		case js::ARRAY_FIND_INDEX:
		case js::ARRAY_SOME:
		case js::ARRAY_EVERY: {
			value made = which == js::ARRAY_MAP || which == js::ARRAY_FILTER ? make_list ( *m.memory ) : make_undefined ( );
			int32_t total = items.count ( );

			if ( which == js::ARRAY_FIND_INDEX )
				made = make_int ( -1 );
			else if ( which == js::ARRAY_SOME )
				made = make_bool ( false );
			else if ( which == js::ARRAY_EVERY )
				made = make_bool ( true );

			for ( int32_t i = 0; i < total && i < self.ref->items.count ( ); i++ ) {
				value item = self.ref->items [ i ];
				value given [ 3 ] = { item, make_int ( i ), self };
				value result;

				if ( !js_callback ( m, first, given, 3, result ) )
					return false;

				bool yes = js_truthy ( result );

				if ( which == js::ARRAY_MAP ) {
					made.ref->items.push ( result );
				} else if ( which == js::ARRAY_FILTER && yes ) {
					made.ref->items.push ( item );
				} else if ( which == js::ARRAY_FIND && yes ) {
					made = item;
					break;
				} else if ( which == js::ARRAY_FIND_INDEX && yes ) {
					made = make_int ( i );
					break;
				} else if ( which == js::ARRAY_SOME && yes ) {
					made = make_bool ( true );
					break;
				} else if ( which == js::ARRAY_EVERY && !yes ) {
					made = make_bool ( false );
					break;
				}
			}

			out = made;
			return true;
		}
		case js::ARRAY_REDUCE: {
			int32_t start = 0;
			value total = second;

			if ( count < 3 ) {
				if ( items.empty ( ) )
					return vm_raise ( m, "TypeError", "Reduce of empty array with no initial value" );

				total = items [ 0 ];
				start = 1;
			}

			for ( int32_t i = start; i < self.ref->items.count ( ); i++ ) {
				value given [ 4 ] = { total, self.ref->items [ i ], make_int ( i ), self };

				if ( !js_callback ( m, first, given, 4, total ) )
					return false;
			}

			out = total;
			return true;
		}
		case js::ARRAY_FILL: {
			int64_t start = js_place ( second, size, 0 );
			int64_t end = js_place ( count > 3 ? args [ 3 ] : make_undefined ( ), size, size );

			for ( int64_t i = start; i < end; i++ )
				items [ static_cast < int32_t > ( i ) ] = first;

			out = self;
			return true;
		}
		case js::ARRAY_FLAT: {
			int64_t depth = first.type == kind::UNDEFINED ? 1 : static_cast < int64_t > ( js_number ( first ) );
			base::list < value > stack;
			base::list < int64_t > levels;

			out = make_list ( *m.memory );

			for ( int32_t i = items.count ( ) - 1; i >= 0; i-- ) {
				stack.push ( items [ i ] );
				levels.push ( 0 );
			}

			while ( !stack.empty ( ) ) {
				value item = stack.back ( );
				int64_t level = levels.back ( );

				stack.pop ( );
				levels.pop ( );

				if ( item.type == kind::LIST && level < depth ) {
					for ( int32_t i = item.ref->items.count ( ) - 1; i >= 0; i-- ) {
						stack.push ( item.ref->items [ i ] );
						levels.push ( level + 1 );
					}
				} else {
					out.ref->items.push ( item );
				}
			}

			return true;
		}
		default:
			return vm_fail ( m, "unknown array method" );
	}
}

bool script::js_text_method ( machine& m, js which, value* args, int32_t count, value& out ) {
	const value& self = args [ 0 ];
	const char* text = self.ref->text.get ( ) ? self.ref->text.get ( ) : "";
	int32_t size = self.ref->text.size;
	value first = count > 1 ? args [ 1 ] : make_undefined ( );
	value second = count > 2 ? args [ 2 ] : make_undefined ( );
	base::writer made;

	int32_t units = js_unit_count ( self );

	switch ( which ) {
		case js::TEXT_UPPER:
		case js::TEXT_LOWER:
			js_case_text ( text, size, which == js::TEXT_UPPER, made );
			break;
		case js::TEXT_TRIM:
		case js::TEXT_TRIM_START:
		case js::TEXT_TRIM_END: {
			int32_t start = 0;
			int32_t end = size;
			uint32_t code = 0;

			while ( which != js::TEXT_TRIM_END && start < end ) {
				int32_t used = js_code_size ( text, size, start );

				base::next_code ( text + start, code );

				if ( !js_space_code ( code ) )
					break;

				start += used;
			}

			while ( which != js::TEXT_TRIM_START && end > start ) {
				int32_t back = end - 1;

				while ( back > start && ( static_cast < uint8_t > ( text [ back ] ) & 0xc0 ) == 0x80 )
					back--;

				base::next_code ( text + back, code );

				if ( !js_space_code ( code ) )
					break;

				end = back;
			}

			made.add ( text + start, end - start );
			break;
		}
		case js::TEXT_SPLIT: {
			out = make_list ( *m.memory );

			if ( first.type == kind::UNDEFINED ) {
				out.ref->items.push ( self );

				return true;
			}

			value gap = js_text ( m, first );
			int64_t limit = second.type == kind::UNDEFINED ? 2147483647 : static_cast < int64_t > ( js_number ( second ) );

			if ( gap.ref->text.size == 0 ) {
				for ( int32_t i = 0; i < units && out.ref->items.count ( ) < limit; i++ ) {
					base::writer piece;

					js_unit_slice ( text, size, i, i + 1, piece );
					out.ref->items.push ( make_text ( *m.memory, piece.get ( ), piece.size ( ) ) );
				}

				return true;
			}

			int32_t start = 0;

			for ( int32_t i = 0; i <= size && out.ref->items.count ( ) < limit; i++ ) {
				if ( i == size || base::starts ( text + i, gap.ref->text.get ( ) ) ) {
					out.ref->items.push ( make_text ( *m.memory, text + start, i - start ) );

					if ( i < size ) {
						i += gap.ref->text.size - 1;
						start = i + 1;
					}
				}
			}

			return true;
		}
		case js::TEXT_INDEX_OF:
		case js::TEXT_LAST_INDEX_OF:
		case js::TEXT_INCLUDES:
		case js::TEXT_STARTS_WITH:
		case js::TEXT_ENDS_WITH: {
			value part = js_text ( m, first );
			const char* find = part.ref->text.get ( ) ? part.ref->text.get ( ) : "";
			int32_t length = part.ref->text.size;
			double given = second.type == kind::UNDEFINED ? ( which == js::TEXT_LAST_INDEX_OF || which == js::TEXT_ENDS_WITH ? 1.0e308 * 10.0 : 0.0 ) : js_number ( second );
			int64_t place = given != given ? ( which == js::TEXT_LAST_INDEX_OF ? units : 0 ) : given < 0.0 ? 0 : given > units ? units : static_cast < int64_t > ( given );
			int32_t at = js_unit_byte ( text, size, place );
			int32_t found = -1;

			if ( which == js::TEXT_STARTS_WITH ) {
				out = make_bool ( at + length <= size && base::starts ( text + at, find ) );

				return true;
			}

			if ( which == js::TEXT_ENDS_WITH ) {
				out = make_bool ( at >= length && base::starts ( text + at - length, find ) );

				return true;
			}

			for ( int32_t i = which == js::TEXT_LAST_INDEX_OF ? 0 : at; i + length <= size; i++ ) {
				if ( which == js::TEXT_LAST_INDEX_OF && i > at )
					break;

				if ( base::starts ( text + i, find ) || length == 0 ) {
					found = i;

					if ( which != js::TEXT_LAST_INDEX_OF )
						break;
				}
			}

			if ( which == js::TEXT_INCLUDES )
				out = make_bool ( found >= 0 );
			else
				out = make_int ( found < 0 ? -1 : js_byte_unit ( text, size, found ) );

			return true;
		}
		case js::TEXT_SLICE: {
			int64_t start = js_place ( first, units, 0 );
			int64_t end = js_place ( second, units, units );

			if ( end > start )
				js_unit_slice ( text, size, start, end, made );

			break;
		}
		case js::TEXT_SUBSTRING: {
			double a = first.type == kind::UNDEFINED ? 0.0 : js_number ( first );
			double b = second.type == kind::UNDEFINED ? units : js_number ( second );
			int64_t start = a != a || a < 0.0 ? 0 : a > units ? units : static_cast < int64_t > ( a );
			int64_t end = b != b || b < 0.0 ? 0 : b > units ? units : static_cast < int64_t > ( b );

			if ( start > end ) {
				int64_t held = start;

				start = end;
				end = held;
			}

			js_unit_slice ( text, size, start, end, made );
			break;
		}
		case js::TEXT_CHAR_AT:
		case js::TEXT_CHAR_CODE_AT: {
			double given = first.type == kind::UNDEFINED ? 0.0 : js_number ( first );
			int64_t place = given != given ? 0 : static_cast < int64_t > ( given < 0.0 ? -1.0 : given );
			double zero = 0.0;

			if ( which == js::TEXT_CHAR_CODE_AT ) {
				int64_t unit = place >= 0 && place < units ? js_unit_value ( text, size, place ) : -1;

				out = unit >= 0 ? make_int ( unit ) : make_real ( zero / zero );

				return true;
			}

			if ( place >= 0 && place < units )
				js_unit_slice ( text, size, place, place + 1, made );

			break;
		}
		case js::TEXT_REPLACE:
		case js::TEXT_REPLACE_ALL: {
			value part = js_text ( m, first );
			const char* find = part.ref->text.get ( ) ? part.ref->text.get ( ) : "";
			bool done = false;

			for ( int32_t i = 0; i <= size; i++ ) {
				bool hit = !done && ( part.ref->text.size == 0 ? true : i < size && base::starts ( text + i, find ) );

				if ( hit ) {
					value swap;

					if ( second.type == kind::FUNCTION || second.type == kind::NATIVE ) {
						value given [ 3 ] = { part, make_int ( js_byte_unit ( text, size, i ) ), self };

						if ( !js_callback ( m, second, given, 3, swap ) )
							return false;

						swap = js_text ( m, swap );
						made.add ( swap.ref->text.get ( ) ? swap.ref->text.get ( ) : "", swap.ref->text.size );
					} else {
						swap = js_text ( m, second );

						const char* pattern = swap.ref->text.get ( ) ? swap.ref->text.get ( ) : "";

						for ( int32_t k = 0; k < swap.ref->text.size; k++ ) {
							char next = k + 1 < swap.ref->text.size ? pattern [ k + 1 ] : 0;

							if ( pattern [ k ] != '$' || ( next != '$' && next != '&' && next != '`' && next != '\'' ) ) {
								made.letter ( pattern [ k ] );
								continue;
							}

							if ( next == '$' )
								made.letter ( '$' );
							else if ( next == '&' )
								made.add ( find, part.ref->text.size );
							else if ( next == '`' )
								made.add ( text, i );
							else
								made.add ( text + i + part.ref->text.size, size - i - part.ref->text.size );

							k++;
						}
					}

					if ( which == js::TEXT_REPLACE )
						done = true;

					if ( part.ref->text.size > 0 ) {
						i += part.ref->text.size - 1;
						continue;
					}
				}

				if ( i < size )
					made.letter ( text [ i ] );
			}

			break;
		}
		case js::TEXT_PAD_START:
		case js::TEXT_PAD_END: {
			int64_t wanted = static_cast < int64_t > ( js_number ( first ) );
			value fill = second.type == kind::UNDEFINED ? make_text ( *m.memory, " " ) : js_text ( m, second );
			int32_t fill_units = js_unit_count ( fill );
			base::writer pad;

			for ( int64_t i = units; i < wanted && fill_units > 0; i += fill_units ) {
				int64_t take = wanted - i < fill_units ? wanted - i : fill_units;

				js_unit_slice ( fill.ref->text.get ( ), fill.ref->text.size, 0, take, pad );
			}

			if ( which == js::TEXT_PAD_START )
				made.add ( pad.size ( ) ? pad.get ( ) : "", pad.size ( ) ).add ( text, size );
			else
				made.add ( text, size ).add ( pad.size ( ) ? pad.get ( ) : "", pad.size ( ) );

			break;
		}
		case js::TEXT_REPEAT: {
			double times = js_number ( first );

			if ( times < 0.0 || times > 100000000.0 || times != times )
				return vm_raise ( m, "RangeError", "Invalid count value" );

			for ( int64_t i = 0; i < static_cast < int64_t > ( times ); i++ )
				made.add ( text, size );

			break;
		}
		default:
			return vm_fail ( m, "unknown string method" );
	}

	out = make_text ( *m.memory, made.size ( ) ? made.get ( ) : "", made.size ( ) );

	return true;
}

bool script::js_math ( machine& m, js which, value* args, int32_t count, value& out ) {
	double zero = 0.0;
	double x = count > 0 ? js_number ( args [ 0 ] ) : zero / zero;
	double y = count > 1 ? js_number ( args [ 1 ] ) : zero / zero;

	switch ( which ) {
		case js::MATH_ABS:
			out = js_number_value ( x < 0.0 ? -x : x );
			return true;
		case js::MATH_FLOOR:
			out = js_number_value ( base::floor_wide ( x ) );
			return true;
		case js::MATH_CEIL:
			out = js_number_value ( -base::floor_wide ( -x ) );
			return true;
		case js::MATH_ROUND:
			out = js_number_value ( base::floor_wide ( x + 0.5 ) );
			return true;
		case js::MATH_TRUNC:
			out = js_number_value ( x < 0.0 ? -base::floor_wide ( -x ) : base::floor_wide ( x ) );
			return true;
		case js::MATH_SIGN:
			out = x != x ? make_real ( x ) : make_int ( x > 0.0 ? 1 : x < 0.0 ? -1 : 0 );
			return true;
		case js::MATH_SQRT:
			out = js_number_value ( x < 0.0 ? zero / zero : base::root_wide ( x ) );
			return true;
		case js::MATH_POW:
			out = js_number_value ( y != y || ( ( x == 1.0 || x == -1.0 ) && y - y != 0.0 ) ? zero / zero : base::power_exact ( x, y ) );
			return true;
		case js::MATH_MIN:
		case js::MATH_MAX: {
			double best = which == js::MATH_MIN ? 1.0e308 * 10.0 : -1.0e308 * 10.0;

			for ( int32_t i = 0; i < count; i++ ) {
				double each = js_number ( args [ i ] );

				if ( each != each ) {
					best = each;
					break;
				}

				best = which == js::MATH_MIN ? ( each < best ? each : best ) : ( each > best ? each : best );
			}

			out = js_number_value ( best );
			return true;
		}
		case js::MATH_SIN:
			out = js_number_value ( base::sine_wide ( x ) );
			return true;
		case js::MATH_COS:
			out = js_number_value ( base::cosine_wide ( x ) );
			return true;
		case js::MATH_TAN:
			out = js_number_value ( base::sine_wide ( x ) / base::cosine_wide ( x ) );
			return true;
		case js::MATH_ATAN:
			out = js_number_value ( base::arc_tangent_wide ( x ) );
			return true;
		case js::MATH_ASIN:
		case js::MATH_ACOS: {
			if ( x < -1.0 || x > 1.0 ) {
				out = make_real ( zero / zero );

				return true;
			}

			double asin = x == 1.0 ? 1.5707963267948966 : x == -1.0 ? -1.5707963267948966 : base::arc_tangent_wide ( x / base::root_wide ( 1.0 - x * x ) );

			out = js_number_value ( which == js::MATH_ASIN ? asin : 1.5707963267948966 - asin );
			return true;
		}
		case js::MATH_ATAN2:
			out = js_number_value ( real_atan2 ( x, y ) );
			return true;
		case js::MATH_LOG:
			out = js_number_value ( x < 0.0 ? zero / zero : x == 0.0 ? -1.0e308 * 10.0 : base::logarithm_wide ( x ) );
			return true;
		case js::MATH_EXP:
			out = js_number_value ( base::exponent_wide ( x ) );
			return true;
		case js::MATH_HYPOT: {
			double sum = 0.0;

			for ( int32_t i = 0; i < count; i++ )
				sum += js_number ( args [ i ] ) * js_number ( args [ i ] );

			out = js_number_value ( base::root_wide ( sum ) );
			return true;
		}
		case js::MATH_CBRT:
			out = js_number_value ( base::cube_root ( x ) );
			return true;
		case js::MATH_LOG2:
		case js::MATH_LOG10: {
			double grounds = which == js::MATH_LOG2 ? 2.0 : 10.0;

			if ( x != x || x < 0.0 ) {
				out = make_real ( zero / zero );

				return true;
			}

			if ( x == 0.0 || x > 1.7976931348623157e308 ) {
				out = make_real ( x == 0.0 ? -1.0e308 * 10.0 : x );

				return true;
			}

			double made = base::logarithm_wide ( x ) / base::logarithm_wide ( grounds );
			double near = base::floor_wide ( made + 0.5 );

			if ( near >= -1074.0 && near <= 1023.0 && base::power_exact ( grounds, near ) == x )
				made = near;

			out = js_number_value ( made );
			return true;
		}
		case js::MATH_LOG1P:
			out = js_number_value ( base::logarithm_plus_one ( x ) );
			return true;
		case js::MATH_EXPM1:
			out = js_number_value ( base::exponent_minus_one ( x ) );
			return true;
		case js::MATH_SINH:
		case js::MATH_COSH:
		case js::MATH_TANH: {
			double size = x < 0.0 ? -x : x;

			if ( x != x || x == 0.0 ) {
				out = which == js::MATH_COSH && x == x ? make_int ( 1 ) : js_number_value ( x );

				return true;
			}

			if ( which == js::MATH_TANH ) {
				double grown = base::exponent_minus_one ( 2.0 * size );
				double made = size > 22.0 ? 1.0 : grown / ( grown + 2.0 );

				out = js_number_value ( x < 0.0 ? -made : made );

				return true;
			}

			if ( which == js::MATH_COSH ) {
				double raised = base::exponent_wide ( size );

				out = js_number_value ( size > 709.0 ? raised : ( raised + 1.0 / raised ) / 2.0 );

				return true;
			}

			double grown = base::exponent_minus_one ( size );
			double made = size > 709.0 ? grown : ( grown + grown / ( grown + 1.0 ) ) / 2.0;

			out = js_number_value ( x < 0.0 ? -made : made );
			return true;
		}
		case js::MATH_ASINH: {
			double size = x < 0.0 ? -x : x;

			if ( x != x || x == 0.0 || size > 1.7976931348623157e308 ) {
				out = js_number_value ( x );

				return true;
			}

			double made = size > 1.0e150 ? base::logarithm_wide ( size ) + 0.6931471805599453 : base::logarithm_plus_one ( size + size * size / ( 1.0 + base::root_wide ( 1.0 + size * size ) ) );

			out = js_number_value ( x < 0.0 ? -made : made );
			return true;
		}
		case js::MATH_ACOSH:
			if ( x != x || x < 1.0 )
				out = make_real ( zero / zero );
			else if ( x > 1.0e150 )
				out = js_number_value ( base::logarithm_wide ( x ) + 0.6931471805599453 );
			else
				out = js_number_value ( base::logarithm_plus_one ( ( x - 1.0 ) + base::root_wide ( ( x - 1.0 ) * ( x + 1.0 ) ) ) );

			return true;
		case js::MATH_ATANH:
			if ( x != x || x < -1.0 || x > 1.0 )
				out = make_real ( zero / zero );
			else if ( x == 1.0 || x == -1.0 )
				out = make_real ( x * 1.0e308 * 10.0 );
			else if ( x == 0.0 )
				out = js_number_value ( x );
			else
				out = js_number_value ( 0.5 * base::logarithm_plus_one ( 2.0 * x / ( 1.0 - x ) ) );

			return true;
		case js::MATH_CLZ32: {
			uint32_t bits = static_cast < uint32_t > ( js_int32 ( count > 0 ? args [ 0 ] : make_int ( 0 ) ) );
			int32_t zeros = 0;

			while ( zeros < 32 && ( bits & ( 0x80000000u >> zeros ) ) == 0 )
				zeros++;

			out = make_int ( zeros );
			return true;
		}
		case js::MATH_IMUL: {
			uint32_t a = static_cast < uint32_t > ( js_int32 ( count > 0 ? args [ 0 ] : make_int ( 0 ) ) );
			uint32_t b = static_cast < uint32_t > ( js_int32 ( count > 1 ? args [ 1 ] : make_int ( 0 ) ) );

			out = make_int ( static_cast < int32_t > ( a * b ) );
			return true;
		}
		case js::MATH_FROUND:
			out = js_number_value ( static_cast < double > ( static_cast < float > ( x ) ) );
			return true;
		case js::MATH_RANDOM:
			m.seed ^= m.seed << 13;
			m.seed ^= m.seed >> 7;
			m.seed ^= m.seed << 17;
			out = make_real ( static_cast < double > ( m.seed >> 11 ) / 9007199254740992.0 );
			return true;
		default:
			return vm_fail ( m, "unknown Math function" );
	}
}

bool script::js_call ( machine& m, int32_t code, const char* text, value* args, int32_t count, value& out ) {
	if ( code >= js_ui_first ) {
		out = make_undefined ( );

		if ( !js_ui_now.call )
			return vm_raise ( m, "TypeError", "script windows are not available here" );

		return js_ui_now.call ( m, code - js_ui_first, args, count, out );
	}

	if ( code >= js_host_first ) {
		out = make_undefined ( );

		if ( !js_host_now.call )
			return vm_raise ( m, "TypeError", "this is only available inside expressions" );

		return js_host_now.call ( m, code - js_host_first, args, count, out );
	}

	js which = static_cast < js > ( code );
	value first = count > 0 ? args [ 0 ] : make_undefined ( );

	out = make_undefined ( );

	if ( which >= js::MATH_ABS && which <= js::MATH_RANDOM )
		return js_math ( m, which, args, count, out );

	if ( which >= js::ARRAY_PUSH && which <= js::ARRAY_FLAT )
		return js_array_method ( m, which, args, count, out );

	if ( which >= js::REGEXP && which <= js::TEXT_SEARCH )
		return js_regexp_call ( m, which, args, count, out );

	if ( which >= js::FILE_READ && which <= js::FOLDER_MAKE )
		return js_file_call ( m, which, args, count, out );

	if ( which == js::GENERATOR_NEXT || which == js::GENERATOR_RETURN || which == js::GENERATOR_THROW ) {
		value item = make_undefined ( );
		bool done = true;

		if ( count < 1 || args [ 0 ].type != kind::GENERATOR )
			return vm_raise ( m, "TypeError", "next method called on an object that is not a generator" );

		if ( !js_generator_step ( m, which, args [ 0 ], count > 1 ? args [ 1 ] : make_undefined ( ), item, done ) )
			return false;

		out = make_map ( *m.memory );
		map_put ( *m.memory, *out.ref, "value", item );
		map_put ( *m.memory, *out.ref, "done", make_bool ( done ) );

		return true;
	}

	if ( which == js::SYMBOL_MAKE ) {
		base::writer made;

		made.letter ( '\x01' );

		if ( count > 0 && args [ 0 ].type == kind::TEXT )
			made.add ( args [ 0 ].ref->text.get ( ) ? args [ 0 ].ref->text.get ( ) : "", args [ 0 ].ref->text.size );

		if ( count > 1 && args [ 1 ].type == kind::TEXT ) {
			made.letter ( '\x02' );
			made.add ( args [ 1 ].ref->text.get ( ) ? args [ 1 ].ref->text.get ( ) : "", args [ 1 ].ref->text.size );
		}

		out = make_text ( *m.memory, made.get ( ), made.size ( ) );

		return true;
	}

	if ( which >= js::INVOKE && which <= js::CODE_POINT )
		return js_object_call ( m, which, args, count, out );

	if ( which == js::URI_CODE || which == js::BASE64 )
		return js_codec_call ( m, which, args, count, out );

	if ( which >= js::BUFFER_MAKE && which <= js::BYTES_TEXT )
		return js_typed_call ( m, which, args, count, out );

	if ( which == js::TO_BIG )
		return js_big_from ( m, first, out );

	if ( which >= js::PROXY_MAKE && which <= js::CONSTRUCT )
		return js_proxy_call ( m, which, args, count, out );

	if ( which == js::BIG_TEXT ) {
		base::writer made;
		int32_t radix = count > 1 && args [ 1 ].type != kind::UNDEFINED ? js_int32 ( args [ 1 ] ) : 10;

		if ( radix < 2 || radix > 36 )
			return vm_raise ( m, "RangeError", "toString() radix must be between 2 and 36" );

		js_big_text ( first, radix, made );
		out = make_text ( *m.memory, made.get ( ), made.size ( ) );

		return true;
	}

	if ( which == js::NORMALIZE || which == js::COLLATE ) {
		value one = js_text ( m, first );
		value other = js_text ( m, count > 1 ? args [ 1 ] : make_undefined ( ) );
		const char* text = one.ref->text.get ( ) ? one.ref->text.get ( ) : "";
		const char* form = other.ref->text.get ( ) ? other.ref->text.get ( ) : "";

		if ( which == js::COLLATE ) {
			out = make_int ( base::unicode_collate ( text, one.ref->text.size, form, other.ref->text.size ) );

			return true;
		}

		if ( !base::equal ( form, "NFC" ) && !base::equal ( form, "NFD" ) && !base::equal ( form, "NFKC" ) && !base::equal ( form, "NFKD" ) )
			return vm_raise ( m, "RangeError", "The normalization form should be one of NFC, NFD, NFKC, NFKD." );

		base::writer made;

		base::unicode_normalize ( text, one.ref->text.size, form [ 2 ] == 'C' || form [ 3 ] == 'C', form [ 2 ] == 'K', made );
		out = make_text ( *m.memory, made.size ( ) ? made.get ( ) : "", made.size ( ) );

		return true;
	}

	if ( which == js::CLOSE_ITERATOR ) {
		value item;
		bool done = true;

		if ( first.type == kind::GENERATOR && first.ref->role == py_generator_paused )
			return js_generator_step ( m, js::GENERATOR_RETURN, first, make_undefined ( ), item, done );

		return true;
	}

	if ( which == js::NEW_TARGET ) {
		out = make_undefined ( );

		if ( !m.frames.empty ( ) && m.frames.back ( ).made && m.frames.back ( ).closure ) {
			out.type = kind::FUNCTION;
			out.ref = m.frames.back ( ).closure;
		}

		return true;
	}

	if ( which == js::DATE_NOW || which == js::DATE_ZONE ) {
		out = which == js::DATE_NOW ? js_number_value ( host::epoch_milliseconds ( ) ) : make_int ( host::zone_minutes ( ) );

		return true;
	}

	if ( ( which == js::TEXT_REPLACE || which == js::TEXT_REPLACE_ALL || which == js::TEXT_SPLIT ) && count > 1 && js_is_regexp ( args [ 1 ] ) )
		return js_regexp_call ( m, which, args, count, out );

	if ( which >= js::TEXT_UPPER && which <= js::TEXT_REPEAT )
		return js_text_method ( m, which, args, count, out );

	switch ( which ) {
		case js::LOG: {
			base::writer line;

			for ( int32_t i = 0; i < count; i++ ) {
				if ( i > 0 )
					line.letter ( ' ' );

				js_inspect ( m, args [ i ], line, 0 );
			}

			if ( m.output )
				m.output->add ( line.size ( ) ? line.get ( ) : "" ).add ( "\n" );

			return true;
		}
		case js::ALERT: {
			base::writer line;

			js_string ( m, first, line );

			if ( m.output )
				m.output->add ( line.size ( ) ? line.get ( ) : "" ).add ( "\n" );

			return true;
		}
		case js::STRING:
			if ( count > 0 && js_symbol ( first ) ) {
				base::writer shown;

				js_symbol_write ( first, shown );
				out = make_text ( *m.memory, shown.get ( ), shown.size ( ) );

				return true;
			}

			out = count == 0 ? make_text ( *m.memory, "" ) : js_text ( m, first );
			return true;
		case js::NUMBER:
			out = count == 0 ? make_int ( 0 ) : js_number_value ( js_number ( first ) );
			return true;
		case js::BOOLEAN:
			out = make_bool ( js_truthy ( first ) );
			return true;
		case js::PARSE_INT: {
			value given = js_text ( m, first );
			const char* text_value = given.ref->text.get ( ) ? given.ref->text.get ( ) : "";
			int64_t radix = count > 1 && args [ 1 ].type != kind::UNDEFINED ? static_cast < int64_t > ( js_number ( args [ 1 ] ) ) : 10;
			int32_t at = 0;
			bool negative = false;
			double made = 0.0;
			int32_t digits = 0;
			double zero = 0.0;

			while ( text_value [ at ] == ' ' || text_value [ at ] == '\t' || text_value [ at ] == '\n' )
				at++;

			if ( text_value [ at ] == '-' || text_value [ at ] == '+' )
				negative = text_value [ at++ ] == '-';

			if ( ( radix == 16 || ( radix == 10 && count < 2 ) ) && text_value [ at ] == '0' && ( text_value [ at + 1 ] == 'x' || text_value [ at + 1 ] == 'X' ) ) {
				radix = 16;
				at += 2;
			}

			if ( radix < 2 || radix > 36 ) {
				out = make_real ( zero / zero );

				return true;
			}

			for ( ; text_value [ at ]; at++ ) {
				char c = text_value [ at ];
				int32_t digit = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'z' ? c - 'a' + 10 : c >= 'A' && c <= 'Z' ? c - 'A' + 10 : 99;

				if ( digit >= radix )
					break;

				made = made * static_cast < double > ( radix ) + digit;
				digits++;
			}

			out = digits == 0 ? make_real ( zero / zero ) : js_number_value ( negative ? -made : made );
			return true;
		}
		case js::PARSE_FLOAT: {
			value given = js_text ( m, first );
			const char* text_value = given.ref->text.get ( ) ? given.ref->text.get ( ) : "";
			int32_t at = 0;
			int32_t end = 0;
			double zero = 0.0;

			while ( text_value [ at ] == ' ' || text_value [ at ] == '\t' || text_value [ at ] == '\n' )
				at++;

			end = at;

			if ( text_value [ end ] == '-' || text_value [ end ] == '+' )
				end++;

			while ( ( text_value [ end ] >= '0' && text_value [ end ] <= '9' ) || text_value [ end ] == '.' )
				end++;

			if ( ( text_value [ end ] == 'e' || text_value [ end ] == 'E' ) && ( ( text_value [ end + 1 ] >= '0' && text_value [ end + 1 ] <= '9' ) || ( ( text_value [ end + 1 ] == '-' || text_value [ end + 1 ] == '+' ) && text_value [ end + 2 ] >= '0' && text_value [ end + 2 ] <= '9' ) ) ) {
				end += 2;

				while ( text_value [ end ] >= '0' && text_value [ end ] <= '9' )
					end++;
			}

			base::text part ( text_value + at, end - at );
			double made = 0.0;

			out = end > at && base::parse_number ( part.get ( ), made ) ? js_number_value ( made ) : make_real ( zero / zero );
			return true;
		}
		case js::IS_NAN: {
			double made = js_number ( first );

			out = make_bool ( made != made );
			return true;
		}
		case js::IS_FINITE: {
			double made = js_number ( first );

			out = make_bool ( made == made && made < 1.7976931348623157e308 * 2.0 && made > -1.7976931348623157e308 * 2.0 && made <= 1.7976931348623157e308 && made >= -1.7976931348623157e308 );
			return true;
		}
		case js::NUMBER_IS_INTEGER:
			out = make_bool ( first.type == kind::INT || ( first.type == kind::REAL && first.real == base::floor_wide ( first.real ) && first.real <= 1.7976931348623157e308 && first.real >= -1.7976931348623157e308 ) );
			return true;
		case js::ERROR: {
			value message = count > 0 && first.type != kind::UNDEFINED ? js_text ( m, first ) : make_text ( *m.memory, "" );

			base::writer where;
			value options = count > 1 ? args [ 1 ] : make_undefined ( );

			vm_locate ( m, where );
			out = make_error ( *m.memory, text, message.ref->text.get ( ) ? message.ref->text.get ( ) : "" );
			map_put ( *m.memory, *out.ref, "\x01#where", make_text ( *m.memory, where.size ( ) ? where.get ( ) : "", where.size ( ) ) );

			if ( options.type == kind::MAP && map_find_text ( *options.ref, "cause" ) >= 0 ) {
				map_put ( *m.memory, *out.ref, "cause", options.ref->items [ map_find_text ( *options.ref, "cause" ) ] );
				js_list_add ( m, out, "\x01#hidden", make_text ( *m.memory, "cause" ) );
			}

			return true;
		}
		case js::KEYS_OF:
		case js::OBJECT_KEYS:
		case js::OBJECT_VALUES:
		case js::OBJECT_ENTRIES: {
			if ( js_is_proxy ( first ) ) {
				value shape = make_int ( which == js::OBJECT_VALUES ? 1 : which == js::OBJECT_ENTRIES ? 2 : 0 );

				return js_proxy_run ( m, "keys", first, &shape, 1, out );
			}

			out = make_list ( *m.memory );

			if ( first.type == kind::LIST || first.type == kind::TEXT ) {
				int32_t size = first.type == kind::LIST ? first.ref->items.count ( ) : first.ref->text.size;

				for ( int32_t i = 0; i < size; i++ ) {
					value key = js_text ( m, make_int ( i ) );
					value item;

					if ( !js_get ( m, first, make_int ( i ), item ) )
						return false;

					if ( which == js::OBJECT_ENTRIES ) {
						value pair = make_list ( *m.memory );

						pair.ref->items.push ( key );
						pair.ref->items.push ( item );
						out.ref->items.push ( pair );
					} else {
						out.ref->items.push ( which == js::OBJECT_VALUES ? item : key );
					}
				}

				return true;
			}

			if ( first.type != kind::MAP && first.type != kind::FUNCTION && first.type != kind::ERROR ) {
				if ( nullish ( first ) )
					return vm_raise ( m, "TypeError", "Cannot convert undefined or null to object" );

				return true;
			}

			for ( int32_t i = 0; i < first.ref->keys.count ( ); i++ ) {
				value key = first.ref->keys [ i ];
				value item;

				if ( !js_enumerable ( first, key ) )
					continue;

				if ( which == js::KEYS_OF || which == js::OBJECT_KEYS ) {
					out.ref->items.push ( key );
					continue;
				}

				if ( !js_get ( m, first, key, item ) )
					return false;

				if ( which == js::OBJECT_ENTRIES ) {
					value pair = make_list ( *m.memory );

					pair.ref->items.push ( key );
					pair.ref->items.push ( item );
					out.ref->items.push ( pair );
				} else {
					out.ref->items.push ( item );
				}
			}

			return true;
		}
		case js::OBJECT_ASSIGN:
			for ( int32_t i = 1; i < count; i++ ) {
				value source = args [ i ];

				if ( !js_proxy_plain ( m, source ) )
					return false;

				if ( source.type != kind::MAP )
					continue;

				for ( int32_t k = 0; k < source.ref->keys.count ( ); k++ ) {
					value item;

					if ( js_private ( source.ref->keys [ k ] ) || js_listed ( source, "\x01#hidden", source.ref->keys [ k ] ) )
						continue;

					if ( !js_get ( m, source, source.ref->keys [ k ], item ) || !js_set ( m, first, source.ref->keys [ k ], item ) )
						return false;
				}
			}

			out = first;
			return true;
		case js::OBJECT_FREEZE:
			if ( first.type == kind::MAP || first.type == kind::FUNCTION || first.type == kind::LIST )
				first.ref->lock = 3;

			out = first;
			return true;
		case js::ARRAY_IS_ARRAY: {
			value walk = first;

			for ( int32_t depth = 0; depth < 1000 && js_is_proxy ( walk ); depth++ ) {
				walk = js_proxy_target ( walk );

				if ( walk.type == kind::NONE )
					return vm_raise ( m, "TypeError", "Cannot perform 'IsArray' on a proxy that has been revoked" );
			}

			out = make_bool ( walk.type == kind::LIST );
			return true;
		}
		case js::ARRAY_FROM: {
			out = make_list ( *m.memory );

			if ( !js_iterable ( m, first ) )
				return false;

			if ( first.type == kind::LIST ) {
				out.ref->items = first.ref->items;
			} else if ( first.type == kind::TEXT ) {
				js_code_points ( *m.memory, first, out.ref->items );
			} else if ( first.type == kind::MAP ) {
				value length;

				if ( !js_get ( m, first, make_text ( *m.memory, "length" ), length ) )
					return false;

				int64_t size = static_cast < int64_t > ( js_number ( length ) );

				for ( int64_t i = 0; i < size && i < 50000000; i++ ) {
					value item;

					if ( !js_get ( m, first, make_int ( i ), item ) )
						return false;

					out.ref->items.push ( item );
				}
			}

			if ( count > 1 ) {
				for ( int32_t i = 0; i < out.ref->items.count ( ); i++ ) {
					value given [ 2 ] = { out.ref->items [ i ], make_int ( i ) };

					if ( !js_callback ( m, args [ 1 ], given, 2, out.ref->items [ i ] ) )
						return false;
				}
			}

			return true;
		}
		case js::JSON_STRINGIFY: {
			if ( first.type == kind::UNDEFINED || first.type == kind::FUNCTION )
				return true;

			base::writer made;
			base::writer gap;

			if ( count > 2 && ( args [ 2 ].type == kind::INT || args [ 2 ].type == kind::REAL ) ) {
				for ( int32_t i = 0; i < 10 && i < static_cast < int32_t > ( js_number ( args [ 2 ] ) ); i++ )
					gap.letter ( ' ' );
			} else if ( count > 2 && args [ 2 ].type == kind::TEXT ) {
				gap.add ( args [ 2 ].ref->text.get ( ) ? args [ 2 ].ref->text.get ( ) : "", args [ 2 ].ref->text.size < 10 ? args [ 2 ].ref->text.size : 10 );
			}

			js_json ( m, first, made, gap.size ( ) ? gap.get ( ) : "", 0 );

			if ( m.failed )
				return false;

			out = make_text ( *m.memory, made.size ( ) ? made.get ( ) : "", made.size ( ) );
			return true;
		}
		case js::JSON_PARSE: {
			value given = js_text ( m, first );
			base::json made;

			if ( !base::json_parse ( given.ref->text.get ( ) ? given.ref->text.get ( ) : "", given.ref->text.size, made ) )
				return vm_raise ( m, "SyntaxError", "Unexpected token in JSON" );

			out = value_from_json ( *m.memory, made );
			return true;
		}
		case js::CLASS: {
			value parent = first;
			value builder = count > 1 ? args [ 1 ] : make_undefined ( );
			value methods = count > 2 ? args [ 2 ] : make_undefined ( );
			value statics = count > 3 ? args [ 3 ] : make_undefined ( );
			value prototype = js_prototype ( m, builder );

			if ( methods.type == kind::MAP ) {
				for ( int32_t i = 0; i < methods.ref->keys.count ( ); i++ )
					map_put ( *prototype.ref, methods.ref->keys [ i ], methods.ref->items [ i ] );
			}

			if ( statics.type == kind::MAP ) {
				for ( int32_t i = 0; i < statics.ref->keys.count ( ); i++ )
					map_put ( *builder.ref, statics.ref->keys [ i ], statics.ref->items [ i ] );
			}

			if ( parent.type == kind::FUNCTION )
				prototype.ref->held = js_prototype ( m, parent );
			else if ( parent.type == kind::NATIVE && parent.ref->native == js_base + static_cast < int32_t > ( js::ERROR ) )
				prototype.ref->held = js_error_base ( m, parent );
			else if ( parent.type != kind::UNDEFINED && parent.type != kind::NONE )
				return vm_raise ( m, "TypeError", "Class extends value is not a constructor or null" );

			out = builder;
			return true;
		}
		case js::SUPER: {
			value self = count > 1 ? args [ 1 ] : make_undefined ( );

			if ( first.type == kind::NATIVE && first.ref->native == js_base + static_cast < int32_t > ( js::ERROR ) && self.type == kind::MAP ) {
				if ( count > 2 && args [ 2 ].type != kind::UNDEFINED )
					map_put ( *m.memory, *self.ref, "message", js_text ( m, args [ 2 ] ) );

				if ( count > 3 && args [ 3 ].type == kind::MAP && map_find_text ( *args [ 3 ].ref, "cause" ) >= 0 )
					map_put ( *m.memory, *self.ref, "cause", args [ 3 ].ref->items [ map_find_text ( *args [ 3 ].ref, "cause" ) ] );

				out = make_undefined ( );
				return true;
			}

			if ( first.type != kind::FUNCTION )
				return vm_raise ( m, "SyntaxError", "'super' keyword unexpected here" );

			return js_invoke ( m, first, &self, args + 2, count > 2 ? count - 2 : 0, out );
		}
		case js::SUPER_GET: {
			if ( first.type != kind::FUNCTION )
				return vm_raise ( m, "SyntaxError", "'super' keyword unexpected here" );

			value self = count > 2 ? args [ 2 ] : make_undefined ( );
			value found;
			bool present = false;

			if ( !js_lookup ( m, js_prototype ( m, first ), count > 1 ? args [ 1 ] : make_undefined ( ), found, present ) )
				return false;

			if ( present && found.type == kind::ACCESSOR )
				return found.ref->items [ 0 ].type == kind::UNDEFINED ? true : js_invoke ( m, found.ref->items [ 0 ], &self, nullptr, 0, out );

			out = present ? found : make_undefined ( );
			return true;
		}
		case js::NUMBER_TO_PRECISION:
		case js::NUMBER_TO_EXPONENTIAL: {
			double number = js_number ( first );
			bool given = count > 1 && args [ 1 ].type != kind::UNDEFINED;
			int64_t digits = given ? static_cast < int64_t > ( js_number ( args [ 1 ] ) ) : -1;
			base::writer made;

			if ( which == js::NUMBER_TO_PRECISION && !given ) {
				out = js_text ( m, first );

				return true;
			}

			bool finite = number == number && number <= 1.7976931348623157e308 && number >= -1.7976931348623157e308;

			if ( finite && which == js::NUMBER_TO_PRECISION && ( digits < 1 || digits > 100 ) )
				return vm_raise ( m, "RangeError", "toPrecision() argument must be between 1 and 100" );

			if ( finite && which == js::NUMBER_TO_EXPONENTIAL && given && ( digits < 0 || digits > 100 ) )
				return vm_raise ( m, "RangeError", "toExponential() argument must be between 0 and 100" );

			if ( which == js::NUMBER_TO_PRECISION )
				base::write_precision ( made, number, static_cast < int32_t > ( digits ) );
			else
				base::write_exponential ( made, number, static_cast < int32_t > ( digits ) );

			out = make_text ( *m.memory, made.get ( ), made.size ( ) );
			return true;
		}
		case js::NUMBER_TO_FIXED: {
			int64_t digits = count > 1 ? static_cast < int64_t > ( js_number ( args [ 1 ] ) ) : 0;
			double number = js_number ( first );
			base::writer made;

			if ( digits < 0 || digits > 100 )
				return vm_raise ( m, "RangeError", "toFixed() digits argument must be between 0 and 100" );

			if ( number != number || number >= 1.0e21 || number <= -1.0e21 ) {
				out = js_text ( m, make_real ( number ) );

				return true;
			}

			base::write_fixed_exact ( made, number, static_cast < int32_t > ( digits ) );
			out = make_text ( *m.memory, made.get ( ), made.size ( ) );
			return true;
		}
		case js::NUMBER_TO_STRING: {
			int64_t radix = count > 1 && args [ 1 ].type != kind::UNDEFINED ? static_cast < int64_t > ( js_number ( args [ 1 ] ) ) : 10;

			if ( radix < 2 || radix > 36 )
				return vm_raise ( m, "RangeError", "toString() radix must be between 2 and 36" );

			if ( radix == 10 ) {
				out = js_text ( m, first );

				return true;
			}

			if ( first.type != kind::INT ) {
				base::writer made;

				base::write_radix ( made, js_number ( first ), static_cast < int32_t > ( radix ) );
				out = make_text ( *m.memory, made.get ( ), made.size ( ) );

				return true;
			}

			uint64_t number = static_cast < uint64_t > ( first.whole < 0 ? -first.whole : first.whole );
			char digits [ 70 ];
			int32_t size = 0;
			base::writer made;

			do {
				uint64_t digit = number % static_cast < uint64_t > ( radix );

				digits [ size++ ] = static_cast < char > ( digit < 10 ? '0' + digit : 'a' + digit - 10 );
				number /= static_cast < uint64_t > ( radix );
			} while ( number > 0 );

			if ( first.whole < 0 )
				made.letter ( '-' );

			while ( size > 0 )
				made.letter ( digits [ --size ] );

			out = make_text ( *m.memory, made.get ( ), made.size ( ) );
			return true;
		}
		case js::FUNCTION_CALL: {
			value self = count > 1 ? args [ 1 ] : make_undefined ( );

			return js_invoke ( m, first, &self, args + 2, count > 2 ? count - 2 : 0, out );
		}
		case js::FUNCTION_APPLY: {
			value self = count > 1 ? args [ 1 ] : make_undefined ( );
			base::list < value > given;

			if ( count > 2 && args [ 2 ].type == kind::LIST )
				given = args [ 2 ].ref->items;

			return js_invoke ( m, first, &self, given.data ( ), given.count ( ), out );
		}
		case js::OBJECT_HAS_OWN:
			out = make_bool ( first.type == kind::MAP && map_find ( *first.ref, js_key ( m, count > 1 ? args [ 1 ] : make_undefined ( ) ) ) >= 0 );
			return true;
		default:
			return vm_fail ( m, "unknown JavaScript built-in" );
	}
}