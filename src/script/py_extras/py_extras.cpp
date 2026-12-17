#include "script/py_extras/py_extras.h"
#include "script/py_class/py_class.h"
#include "script/py_text/py_text.h"
#include "script/py_bytes/py_bytes.h"
#include "script/py_builtin_base/py_builtin_base.h"
#include "script/js_bigint/js_bigint.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool script::py_callable ( const value& one ) {
	value item;

	if ( one.type == kind::FUNCTION )
		return true;

	if ( one.type == kind::CLASS )
		return one.ref->role != value_role_module;

	if ( one.type == kind::NATIVE )
		return one.ref->native != -3;

	if ( one.type == kind::INSTANCE )
		return one.ref->role != py_role_super && py_class_find ( one.ref->held, "__call__", item );

	return false;
}

bool script::py_hash_value ( machine& m, const value& one, int64_t& out ) {
	const uint64_t modulus = ( 1ull << 61 ) - 1;

	switch ( one.type ) {
		case kind::NONE:
			out = 0xfca86420;

			return true;
		case kind::BOOL:
			out = one.flag ? 1 : 0;

			return true;
		case kind::INT: {
			uint64_t size = one.whole < 0 ? 0ull - static_cast < uint64_t > ( one.whole ) : static_cast < uint64_t > ( one.whole );

			size %= modulus;
			out = one.whole < 0 ? -static_cast < int64_t > ( size ) : static_cast < int64_t > ( size );

			if ( out == -1 )
				out = -2;

			return true;
		}
		case kind::BIG: {
			uint64_t made = 0;

			for ( int32_t i = one.ref->digits.count ( ) - 1; i >= 0; i-- ) {
				for ( int32_t bit = 31; bit >= 0; bit-- ) {
					made = ( made << 1 ) | ( ( one.ref->digits [ i ] >> bit ) & 1u );

					if ( made >= modulus )
						made -= modulus;
				}
			}

			out = one.flag ? -static_cast < int64_t > ( made ) : static_cast < int64_t > ( made );

			if ( out == -1 )
				out = -2;

			return true;
		}
		case kind::REAL: {
			double real = one.real;

			if ( real != real ) {
				out = 0;

				return true;
			}

			if ( real > 1.7976931348623157e308 || real < -1.7976931348623157e308 ) {
				out = real > 0.0 ? 314159 : -314159;

				return true;
			}

			int64_t sign = 1;
			int32_t exponent = 0;
			double part = real;

			if ( part < 0.0 ) {
				sign = -1;
				part = -part;
			}

			while ( part >= 1.0 ) {
				part /= 2.0;
				exponent++;
			}

			while ( part > 0.0 && part < 0.5 ) {
				part *= 2.0;
				exponent--;
			}

			uint64_t made = 0;

			while ( part != 0.0 ) {
				made = ( ( made << 28 ) & modulus ) | made >> ( 61 - 28 );
				part *= 268435456.0;
				exponent -= 28;

				uint64_t whole = static_cast < uint64_t > ( part );

				part -= static_cast < double > ( whole );
				made += whole;

				if ( made >= modulus )
					made -= modulus;
			}

			int32_t shift = exponent >= 0 ? exponent % 61 : 61 - 1 - ( ( -1 - exponent ) % 61 );

			made = ( ( made << shift ) & modulus ) | made >> ( 61 - shift );
			out = static_cast < int64_t > ( made ) * sign;

			if ( out == -1 )
				out = -2;

			return true;
		}
		case kind::BYTES:
		case kind::TEXT: {
			uint64_t made = 1469598103934665603ull;
			const char* text = one.ref->text.get ( ) ? one.ref->text.get ( ) : "";

			if ( one.type == kind::BYTES && !one.ref->frozen )
				return vm_raise ( m, "TypeError", "unhashable type: 'bytearray'" );

			for ( int32_t i = 0; i < one.ref->text.size; i++ ) {
				made ^= static_cast < uint8_t > ( text [ i ] );
				made *= 1099511628211ull;
			}

			out = static_cast < int64_t > ( made >> 3 );

			if ( out == -1 )
				out = -2;

			return true;
		}
		case kind::LIST: {
			if ( !one.ref->frozen )
				break;

			uint64_t made = 2870177450012600261ull;

			for ( const value& each : one.ref->items ) {
				int64_t lane = 0;

				if ( !py_hash_value ( m, each, lane ) )
					return false;

				made += static_cast < uint64_t > ( lane ) * 14029467366897019727ull;
				made = ( made << 31 ) | ( made >> 33 );
				made *= 11400714785074694791ull;
			}

			made += static_cast < uint64_t > ( one.ref->items.count ( ) ) ^ ( 2870177450012600261ull ^ 3527539ull );

			if ( made == static_cast < uint64_t > ( -1 ) )
				made = 1546275796;

			out = static_cast < int64_t > ( made );

			return true;
		}
		case kind::MAP: {
			if ( !value_is_set ( one ) || !one.ref->frozen )
				break;

			uint64_t made = 0;

			for ( const value& each : one.ref->keys ) {
				int64_t lane = 0;

				if ( !py_hash_value ( m, each, lane ) )
					return false;

				made ^= ( static_cast < uint64_t > ( lane ) ^ 89869747ull ) * 3644798167ull;
			}

			out = static_cast < int64_t > ( made >> 1 );

			return true;
		}
		case kind::INSTANCE: {
			value method;
			value equal;

			if ( one.ref->role != py_role_super && py_class_find ( one.ref->held, "__hash__", method ) ) {
				if ( method.type != kind::FUNCTION )
					break;

				value self = one;
				value got;

				if ( !py_call_value ( m, method, &self, 1, got ) )
					return false;

				if ( got.type != kind::INT )
					return vm_raise ( m, "TypeError", "__hash__ method should return an integer" );

				out = got.whole;

				return true;
			}

			if ( one.ref->role != py_role_super && py_class_find ( one.ref->held, "__eq__", equal ) )
				break;

			value payload;

			if ( py_payload ( one, payload ) ) {
				if ( payload.type == kind::LIST && !payload.ref->frozen )
					break;

				if ( payload.type == kind::MAP && !( value_is_set ( payload ) && payload.ref->frozen ) )
					break;

				if ( payload.type == kind::BYTES && !payload.ref->frozen )
					break;

				return py_hash_value ( m, payload, out );
			}

			out = static_cast < int64_t > ( reinterpret_cast < uint64_t > ( one.ref ) >> 4 );

			return true;
		}
		case kind::NATIVE: {
			if ( !one.ref ) {
				out = one.whole;

				return true;
			}

			uint64_t made = 1469598103934665603ull ^ static_cast < uint64_t > ( one.ref->native );
			const char* text = one.ref->text.get ( ) ? one.ref->text.get ( ) : "";

			for ( int32_t i = 0; i < one.ref->text.size; i++ ) {
				made ^= static_cast < uint8_t > ( text [ i ] );
				made *= 1099511628211ull;
			}

			out = static_cast < int64_t > ( made >> 4 );

			return true;
		}
		default:
			out = static_cast < int64_t > ( reinterpret_cast < uint64_t > ( one.ref ) >> 4 );

			return true;
	}

	base::writer text;

	text.add ( "unhashable type: '" ).add ( type_name_in ( one, style::PYTHON ) ).add ( "'" );

	return vm_raise ( m, "TypeError", text.get ( ) );
}

bool script::py_holds_instance ( const value& one ) {
	if ( one.type == kind::INSTANCE )
		return true;

	if ( one.type == kind::LIST && one.ref->frozen )
		for ( const value& each : one.ref->items )
			if ( py_holds_instance ( each ) )
				return true;

	return false;
}

bool script::py_key_equal ( machine& m, const value& a, const value& b, bool& out ) {
	if ( a.type == kind::INSTANCE || b.type == kind::INSTANCE ) {
		value got;
		bool handled = false;

		if ( !py_binary_dunder ( m, op::EQUAL, a, b, got, handled ) )
			return false;

		out = handled ? truthy ( got ) : a.ref == b.ref;

		return true;
	}

	if ( a.type == kind::LIST && b.type == kind::LIST && a.ref->frozen && b.ref->frozen ) {
		out = a.ref->items.count ( ) == b.ref->items.count ( );

		for ( int32_t i = 0; out && i < a.ref->items.count ( ); i++ )
			if ( !py_key_equal ( m, a.ref->items [ i ], b.ref->items [ i ], out ) )
				return false;

		return true;
	}

	out = same ( a, b );

	return true;
}

bool script::py_map_find ( machine& m, const object& map, const value& key, int32_t& out ) {
	if ( !py_holds_instance ( key ) ) {
		out = map_find ( map, key );

		if ( out >= 0 || !map.keyed )
			return true;
	}

	int64_t wanted = 0;

	out = -1;

	if ( !py_hash_value ( m, key, wanted ) )
		return false;

	for ( int32_t i = 0; i < map.keys.count ( ); i++ ) {
		const value& each = map.keys [ i ];
		int64_t hashed = 0;
		bool equal = false;

		if ( !py_holds_instance ( each ) )
			continue;

		if ( !py_hash_value ( m, each, hashed ) )
			return false;

		if ( hashed != wanted )
			continue;

		if ( !py_key_equal ( m, each, key, equal ) )
			return false;

		if ( equal ) {
			out = i;

			return true;
		}
	}

	return true;
}

bool script::py_hidden_key ( const value& key ) {
	return key.type == kind::TEXT && key.ref->text.get ( ) && key.ref->text.get ( ) [ 0 ] == '\x01';
}

void script::py_names_of ( const value& one, base::list < value >& out ) {
	if ( one.type == kind::INSTANCE ) {
		for ( const value& key : one.ref->keys )
			if ( !py_hidden_key ( key ) )
				out.push ( key );

		if ( one.ref->held.type == kind::CLASS )
			py_names_of ( one.ref->held, out );

		return;
	}

	if ( one.type != kind::CLASS )
		return;

	if ( one.ref->ups.empty ( ) ) {
		for ( const value& key : one.ref->keys )
			if ( !py_hidden_key ( key ) )
				out.push ( key );

		return;
	}

	for ( object* step : one.ref->ups )
		for ( const value& key : step->keys )
			if ( !py_hidden_key ( key ) )
				out.push ( key );
}

bool script::py_extra_call ( machine& m, py which, py_args& given, value& out ) {
	const char* name = py_names [ static_cast < int32_t > ( which ) ];
	const value first = given.count > 0 ? given.items [ 0 ] : make_none ( );

	switch ( which ) {
		case py::ASCII: {
			base::writer shown;
			base::writer escaped;

			if ( !py_need ( m, name, given, 1, 1 ) || !py_show ( m, first, shown, true ) )
				return false;

			py_ascii_text ( shown.size ( ) ? shown.get ( ) : "", shown.size ( ), escaped );
			out = py_new_text ( m, escaped );

			return true;
		}
		case py::BIN:
		case py::HEX:
		case py::OCT: {
			if ( !py_need ( m, name, given, 1, 1 ) )
				return false;

			if ( first.type != kind::INT && first.type != kind::BOOL && first.type != kind::BIG ) {
				base::writer text;

				text.add ( "'" ).add ( type_name_in ( first, style::PYTHON ) ).add ( "' object cannot be interpreted as an integer" );

				return vm_raise ( m, "TypeError", text.get ( ) );
			}

			base::writer made;

			if ( first.type == kind::BIG ) {
				base::writer digits;

				js_big_text ( first, which == py::BIN ? 2 : which == py::OCT ? 8 : 16, digits );

				const char* text = digits.get ( );
				bool negative = text [ 0 ] == '-';

				made.add ( negative ? "-" : "" ).add ( which == py::BIN ? "0b" : which == py::OCT ? "0o" : "0x" ).add ( text + ( negative ? 1 : 0 ) );
			} else if ( !py_format_spec ( m, first.type == kind::BOOL ? make_int ( first.flag ? 1 : 0 ) : first, which == py::BIN ? "#b" : which == py::OCT ? "#o" : "#x", made ) ) {
				return false;
			}

			out = py_new_text ( m, made );

			return true;
		}
		case py::CALLABLE:
			if ( !py_need ( m, name, given, 1, 1 ) )
				return false;

			out = make_bool ( py_callable ( first ) );

			return true;
		case py::DELATTR: {
			if ( !py_need ( m, name, given, 2, 2 ) )
				return false;

			if ( given.items [ 1 ].type != kind::TEXT )
				return vm_raise ( m, "TypeError", "attribute name must be string" );

			int32_t at = first.type == kind::INSTANCE || first.type == kind::CLASS ? map_find ( *first.ref, given.items [ 1 ] ) : -1;

			if ( at < 0 ) {
				base::writer text;

				text.add ( "'" ).add ( type_name_in ( first, style::PYTHON ) ).add ( "' object has no attribute '" ).add ( given.items [ 1 ].ref->text.get ( ) ? given.items [ 1 ].ref->text.get ( ) : "" ).add ( "'" );

				return vm_raise ( m, "AttributeError", text.get ( ) );
			}

			first.ref->keys.remove_at ( at );
			first.ref->items.remove_at ( at );
			out = make_none ( );

			return true;
		}
		case py::HASH: {
			int64_t made = 0;

			if ( !py_need ( m, name, given, 1, 1 ) || !py_hash_value ( m, first, made ) )
				return false;

			out = make_int ( made );

			return true;
		}
		case py::ID:
			if ( !py_need ( m, name, given, 1, 1 ) )
				return false;

			if ( first.ref ) {
				out = make_int ( static_cast < int64_t > ( reinterpret_cast < uint64_t > ( first.ref ) ) );
			} else {
				int64_t made = 0;

				py_hash_value ( m, first, made );
				out = make_int ( 140000000000000ll + ( made & 0xffffffffll ) * 32 );
			}

			return true;
		case py::VARS: {
			if ( !py_need ( m, name, given, 1, 1 ) )
				return false;

			if ( first.type != kind::INSTANCE && first.type != kind::CLASS )
				return vm_raise ( m, "TypeError", "vars() argument must have __dict__ attribute" );

			out = make_map ( *m.memory );

			for ( int32_t i = 0; i < first.ref->keys.count ( ); i++ ) {
				if ( py_hidden_key ( first.ref->keys [ i ] ) )
					continue;

				out.ref->keys.push ( first.ref->keys [ i ] );
				out.ref->items.push ( first.ref->items [ i ] );
			}

			return true;
		}
		case py::DIR: {
			const char* plain [ 27 ] = { "__class__", "__delattr__", "__dict__", "__dir__", "__doc__", "__eq__", "__format__", "__ge__", "__getattribute__", "__getstate__", "__gt__", "__hash__", "__init__", "__init_subclass__", "__le__", "__lt__", "__module__", "__ne__", "__new__", "__reduce__", "__reduce_ex__", "__repr__", "__setattr__", "__sizeof__", "__str__", "__subclasshook__", "__weakref__" };
			base::list < value > names;

			if ( !py_need ( m, name, given, 0, 1 ) )
				return false;

			if ( given.count == 0 ) {
				for ( const value& key : m.globals->keys )
					if ( key.type == kind::TEXT && !base::starts ( key.ref->text.get ( ) ? key.ref->text.get ( ) : "", "__module_" ) && !base::starts ( key.ref->text.get ( ) ? key.ref->text.get ( ) : "", "__load_" ) )
						names.push ( key );
			} else {
				py_names_of ( first, names );

				if ( first.type == kind::INSTANCE || ( first.type == kind::CLASS && first.ref->role != value_role_module ) )
					for ( const char* each : plain )
						names.push ( make_text ( *m.memory, each ) );
			}

			out = make_list ( *m.memory );

			for ( const value& each : names ) {
				bool seen = false;

				for ( const value& kept : out.ref->items )
					seen = seen || same ( kept, each );

				if ( !seen && each.type == kind::TEXT )
					out.ref->items.push ( each );
			}

			base::list < value > keys = out.ref->items;

			return py_sort ( m, out.ref->items, keys, false );
		}
		case py::GLOBALS:
			if ( !py_need ( m, name, given, 0, 0 ) )
				return false;

			out.type = kind::MAP;
			out.ref = m.globals;

			return true;
		case py::INPUT: {
			if ( !py_need ( m, name, given, 0, 1 ) )
				return false;

			if ( given.count == 1 && m.output ) {
				base::writer shown;

				if ( !py_show ( m, first, shown, false ) )
					return false;

				m.output->add ( shown.size ( ) ? shown.get ( ) : "" );
			}

			return vm_raise ( m, "EOFError", "EOF when reading a line" );
		}
		case py::SETSLICE:
		case py::DELSLICE: {
			bool setting = which == py::SETSLICE;

			if ( given.count != ( setting ? 5 : 4 ) )
				return vm_raise ( m, "TypeError", "bad slice" );

			value seq = given.items [ 0 ];

			if ( seq.type == kind::BYTES && !seq.ref->frozen ) {
				value work = make_list ( *m.memory );
				value args [ 5 ];
				py_args inner;
				base::list < char > data;

				if ( setting && ( given.items [ 4 ].type == kind::TEXT || given.items [ 4 ].type == kind::INT ) )
					return vm_raise ( m, "TypeError", "can assign only bytes, buffers, or iterables of ints in range(0, 256)" );

				for ( int32_t i = 0; i < seq.ref->text.size; i++ )
					work.ref->items.push ( make_int ( static_cast < uint8_t > ( seq.ref->text.chars [ i ] ) ) );

				for ( int32_t i = 0; i < given.count; i++ )
					args [ i ] = given.items [ i ];

				args [ 0 ] = work;
				inner.items = args;
				inner.count = given.count;

				if ( !py_extra_call ( m, which, inner, out ) )
					return false;

				for ( const value& each : work.ref->items ) {
					char byte = 0;

					if ( !py_byte_value ( m, each, byte ) )
						return false;

					data.push ( byte );
				}

				seq.ref->text.set ( data.data ( ), data.count ( ) );

				return true;
			}

			if ( seq.type != kind::LIST || seq.ref->frozen ) {
				base::writer text;

				text.add ( "'" ).add ( type_name_in ( seq, style::PYTHON ) ).add ( setting ? "' object does not support item assignment" : "' object does not support item deletion" );

				return vm_raise ( m, "TypeError", text.get ( ) );
			}

			for ( int32_t i = 1; i < 4; i++ )
				if ( given.items [ i ].type != kind::NONE && given.items [ i ].type != kind::INT )
					return vm_raise ( m, "TypeError", "slice indices must be integers or None or have an __index__ method" );

			base::list < value >& items = seq.ref->items;
			int64_t size = items.count ( );
			int64_t step = given.items [ 3 ].type == kind::INT ? given.items [ 3 ].whole : 1;

			if ( step == 0 )
				return vm_raise ( m, "ValueError", "slice step cannot be zero" );

			int64_t start = step > 0 ? 0 : size - 1;
			int64_t stop = step > 0 ? size : -1;

			if ( given.items [ 1 ].type == kind::INT ) {
				start = given.items [ 1 ].whole < 0 ? given.items [ 1 ].whole + size : given.items [ 1 ].whole;
				start = step > 0 ? base::clamp ( start, 0ll, size ) : base::clamp ( start, -1ll, size - 1 );
			}

			if ( given.items [ 2 ].type == kind::INT ) {
				stop = given.items [ 2 ].whole < 0 ? given.items [ 2 ].whole + size : given.items [ 2 ].whole;
				stop = step > 0 ? base::clamp ( stop, 0ll, size ) : base::clamp ( stop, -1ll, size - 1 );
			}

			base::list < value > fresh;

			if ( setting && !py_iterate ( m, given.items [ 4 ], fresh ) )
				return false;

			out = make_none ( );

			if ( step == 1 ) {
				if ( stop < start )
					stop = start;

				base::list < value > made;

				for ( int64_t i = 0; i < start; i++ )
					made.push ( items [ static_cast < int32_t > ( i ) ] );

				for ( const value& each : fresh )
					made.push ( each );

				for ( int64_t i = stop; i < size; i++ )
					made.push ( items [ static_cast < int32_t > ( i ) ] );

				items = made;

				return true;
			}

			base::list < int32_t > spots;

			for ( int64_t i = start; step > 0 ? i < stop : i > stop; i += step )
				spots.push ( static_cast < int32_t > ( i ) );

			if ( setting ) {
				if ( fresh.count ( ) != spots.count ( ) ) {
					base::writer text;

					text.add ( "attempt to assign sequence of size " ).number ( fresh.count ( ) ).add ( " to extended slice of size " ).number ( spots.count ( ) );

					return vm_raise ( m, "ValueError", text.get ( ) );
				}

				for ( int32_t i = 0; i < spots.count ( ); i++ )
					items [ spots [ i ] ] = fresh [ i ];

				return true;
			}

			base::list < value > kept;

			for ( int32_t i = 0; i < items.count ( ); i++ ) {
				bool gone = false;

				for ( int32_t spot : spots )
					gone = gone || spot == i;

				if ( !gone )
					kept.push ( items [ i ] );
			}

			items = kept;

			return true;
		}
		case py::FRAMES: {
			value holder;

			holder.type = kind::ERROR;
			holder.ref = heap_new ( *m.memory, kind::ERROR );
			vm_keep_frames ( m, holder );
			out = map_get ( *holder.ref, "\x01#frames" );

			return true;
		}
		case py::UNPACK_STAR: {
			if ( given.count != 3 || given.items [ 1 ].type != kind::INT || given.items [ 2 ].type != kind::INT )
				return vm_raise ( m, "TypeError", "__unpack_star__ needs a value and two counts" );

			base::list < value > items;

			if ( first.type == kind::INT || first.type == kind::REAL || first.type == kind::NONE || first.type == kind::BOOL || first.type == kind::BIG ) {
				base::writer text;

				text.add ( "cannot unpack non-iterable " ).add ( type_name_in ( first, style::PYTHON ) ).add ( " object" );

				return vm_raise ( m, "TypeError", text.get ( ) );
			}

			if ( !py_iterate ( m, first, items ) )
				return false;

			int32_t before = static_cast < int32_t > ( given.items [ 1 ].whole );
			int32_t after = static_cast < int32_t > ( given.items [ 2 ].whole );

			if ( items.count ( ) < before + after ) {
				base::writer text;

				text.add ( "not enough values to unpack (expected at least " ).number ( before + after ).add ( ", got " ).number ( items.count ( ) ).add ( ")" );

				return vm_raise ( m, "ValueError", text.get ( ) );
			}

			value middle = make_list ( *m.memory );

			out = make_list ( *m.memory );

			for ( int32_t i = 0; i < before; i++ )
				out.ref->items.push ( items [ i ] );

			for ( int32_t i = before; i < items.count ( ) - after; i++ )
				middle.ref->items.push ( items [ i ] );

			out.ref->items.push ( middle );

			for ( int32_t i = items.count ( ) - after; i < items.count ( ); i++ )
				out.ref->items.push ( items [ i ] );

			return true;
		}
		case py::HANDLED:
			out = make_none ( );

			while ( !m.handled.empty ( ) ) {
				const handled_entry& entry = m.handled.back ( );

				if ( entry.frames <= m.frames.count ( ) && m.frames [ entry.frames - 1 ].base == entry.base && m.frames [ entry.frames - 1 ].proto == entry.proto ) {
					out = entry.error;

					break;
				}

				m.handled.pop ( );
			}

			return true;
		case py::BLANK_INSTANCE:
			if ( given.count != 1 || first.type != kind::CLASS )
				return vm_raise ( m, "TypeError", "a class is needed" );

			out.type = kind::INSTANCE;
			out.ref = heap_new ( *m.memory, kind::INSTANCE );
			out.ref->held = first;

			return true;
		case py::FILE_READ:
		case py::FILE_WRITE:
		case py::FILE_EXISTS: {
			if ( given.count < 1 || first.type != kind::TEXT )
				return vm_raise ( m, "TypeError", "expected a file path" );

			const char* path = first.ref->text.get ( ) ? first.ref->text.get ( ) : "";
			base::list < uint8_t > bytes;

			if ( which == py::FILE_EXISTS ) {
				out = make_bool ( host::file_exists ( path ) );

				return true;
			}

			bool append = which == py::FILE_WRITE && given.count > 2 && truthy ( given.items [ 2 ] );

			if ( ( which == py::FILE_READ || append ) && !host::read_file ( path, bytes ) && ( which == py::FILE_READ || host::file_exists ( path ) ) ) {
				base::writer text;

				text.add ( "[Errno 2] No such file or directory: '" ).add ( path ).add ( "'" );

				return vm_raise ( m, "FileNotFoundError", text.get ( ) );
			}

			if ( which == py::FILE_READ ) {
				if ( given.count > 1 && truthy ( given.items [ 1 ] ) )
					out = make_bytes ( *m.memory, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), true );
				else
					out = make_text ( *m.memory, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

				return true;
			}

			if ( given.count > 1 && ( given.items [ 1 ].type == kind::TEXT || given.items [ 1 ].type == kind::BYTES ) )
				for ( int32_t i = 0; i < given.items [ 1 ].ref->text.size; i++ )
					bytes.push ( static_cast < uint8_t > ( given.items [ 1 ].ref->text.chars [ i ] ) );

			if ( !host::write_file ( path, bytes.data ( ), bytes.count ( ) ) ) {
				base::writer text;

				text.add ( "[Errno 2] No such file or directory: '" ).add ( path ).add ( "'" );

				return vm_raise ( m, "FileNotFoundError", text.get ( ) );
			}

			out = make_none ( );

			return true;
		}
		default:
			return vm_raise ( m, "TypeError", "unknown builtin" );
	}
}