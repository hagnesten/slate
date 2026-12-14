#include "script/builtins/builtins.h"
#include "actions/registry/registry.h"
#include "comp/project/project.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const char* const script::builtin_names [ static_cast < int32_t > ( builtin::COUNT ) ] = { "print", "len", "push", "pop", "insert", "remove", "keys", "values", "has", "text", "int", "float", "bool", "type", "range", "abs", "min", "max", "floor", "ceil", "round", "sqrt", "pow", "sin", "cos", "tan", "atan2", "log", "exp", "split", "join", "upper", "lower", "trim", "starts", "ends", "find", "replace", "slice", "sort", "reverse", "contains", "json", "parse_json", "slate", "project", "error", "format" };

int32_t script::builtin_find ( const char* name ) {
	for ( int32_t i = 0; i < static_cast < int32_t > ( builtin::COUNT ); i++ )
		if ( base::equal ( builtin_names [ i ], name ) )
			return i;

	return -1;
}

script::value script::builtin_value ( heap& memory, int32_t index ) {
	value made;

	made.type = kind::NATIVE;
	made.ref = heap_new ( memory, kind::NATIVE );
	made.ref->native = index;
	made.ref->text = base::text ( builtin_names [ index ] );

	return made;
}

script::value script::action_value ( heap& memory, const char* name ) {
	if ( !actions::registry_find ( name ) )
		return make_none ( );

	value made;

	made.type = kind::NATIVE;
	made.ref = heap_new ( memory, kind::NATIVE );
	made.ref->native = -2;
	made.ref->text = base::text ( name );

	return made;
}

void script::text_of ( const value& one, base::writer& out ) {
	write_value ( one, out, false );
}

double script::real_mod ( double a, double b ) {
	double ratio = a / b;
	double whole = ratio < 0.0 ? -base::floor_wide ( -ratio ) : base::floor_wide ( ratio );

	return a - whole * b;
}

double script::real_round ( double a ) {
	return a < 0.0 ? -base::floor_wide ( -a + 0.5 ) : base::floor_wide ( a + 0.5 );
}

double script::real_atan2 ( double y, double x ) {
	const double half_turn = 3.14159265358979323846;

	if ( x > 0.0 )
		return base::arc_tangent_wide ( y / x );

	if ( x < 0.0 )
		return base::arc_tangent_wide ( y / x ) + ( y >= 0.0 ? half_turn : -half_turn );

	if ( y > 0.0 )
		return half_turn * 0.5;

	if ( y < 0.0 )
		return -half_turn * 0.5;

	return 0.0;
}

int32_t script::value_order ( const value& a, const value& b ) {
	if ( numeric ( a ) && numeric ( b ) ) {
		if ( a.type == kind::INT && b.type == kind::INT )
			return a.whole < b.whole ? -1 : a.whole > b.whole ? 1 : 0;

		double left = as_real ( a );
		double right = as_real ( b );

		return left < right ? -1 : left > right ? 1 : 0;
	}

	if ( a.type == kind::TEXT && b.type == kind::TEXT ) {
		const char* x = a.ref->text.get ( ) ? a.ref->text.get ( ) : "";
		const char* y = b.ref->text.get ( ) ? b.ref->text.get ( ) : "";

		while ( *x && *x == *y ) {
			x++;
			y++;
		}

		return static_cast < uint8_t > ( *x ) < static_cast < uint8_t > ( *y ) ? -1 : static_cast < uint8_t > ( *x ) > static_cast < uint8_t > ( *y ) ? 1 : 0;
	}

	return static_cast < int32_t > ( a.type ) - static_cast < int32_t > ( b.type );
}

void script::sort_values ( base::list < value >& items, int32_t low, int32_t high ) {
	if ( high - low < 1 )
		return;

	int32_t middle = ( low + high ) / 2;

	sort_values ( items, low, middle );
	sort_values ( items, middle + 1, high );

	base::list < value > merged;
	int32_t left = low;
	int32_t right = middle + 1;

	while ( left <= middle || right <= high ) {
		if ( right > high || ( left <= middle && value_order ( items [ left ], items [ right ] ) <= 0 ) )
			merged.push ( items [ left++ ] );
		else
			merged.push ( items [ right++ ] );
	}

	for ( int32_t i = 0; i < merged.count ( ); i++ )
		items [ low + i ] = merged [ i ];
}

void script::json_from_value ( const value& one, base::json& out ) {
	out = base::json ( );

	switch ( one.type ) {
		case kind::BOOL:
			out.kind = base::json_kind::FLAG;
			out.flag = one.flag;
			break;
		case kind::INT:
			out.kind = base::json_kind::NUMBER;
			out.number = static_cast < double > ( one.whole );
			break;
		case kind::REAL:
			out.kind = base::json_kind::NUMBER;
			out.number = one.real;
			break;
		case kind::TEXT:
			out.kind = base::json_kind::STRING;
			out.string = one.ref->text;
			break;
		case kind::LIST:
			out.kind = base::json_kind::ARRAY;

			for ( const value& each : one.ref->items )
				json_from_value ( each, base::json_add ( out ) );

			break;
		case kind::MAP:
			out.kind = base::json_kind::OBJECT;

			for ( int32_t i = 0; i < one.ref->keys.count ( ); i++ ) {
				base::writer key;

				text_of ( one.ref->keys [ i ], key );
				json_from_value ( one.ref->items [ i ], base::json_set ( out, key.get ( ) ) );
			}

			break;
		default:
			break;
	}
}

script::value script::value_from_json ( heap& memory, const base::json& from ) {
	switch ( from.kind ) {
		case base::json_kind::FLAG:
			return make_bool ( from.flag );
		case base::json_kind::NUMBER:
			if ( from.number == base::floor_wide ( from.number ) && from.number > -9.0e15 && from.number < 9.0e15 )
				return make_int ( static_cast < int64_t > ( from.number ) );

			return make_real ( from.number );
		case base::json_kind::STRING:
			return make_text ( memory, from.string.get ( ) ? from.string.get ( ) : "", from.string.size );
		case base::json_kind::ARRAY: {
			value made = make_list ( memory );

			for ( const base::json& each : from.items )
				made.ref->items.push ( value_from_json ( memory, each ) );

			return made;
		}
		case base::json_kind::OBJECT: {
			value made = make_map ( memory );

			for ( int32_t i = 0; i < from.keys.count ( ); i++ )
				map_put ( memory, *made.ref, from.keys [ i ].get ( ), value_from_json ( memory, from.items [ i ] ) );

			return made;
		}
		default:
			return make_none ( );
	}
}

bool script::call_action ( machine& m, const char* name, const value* args, int32_t count, value& out ) {
	base::json given;
	base::json result;
	base::writer problem;

	given.kind = base::json_kind::OBJECT;

	if ( count == 1 && args [ 0 ].type == kind::MAP ) {
		json_from_value ( args [ 0 ], given );
	} else if ( count > 0 ) {
		base::writer text;

		text.add ( name ).add ( " takes named arguments, like " ).add ( name ).add ( "(name: value)" );

		return vm_fail ( m, text.get ( ) );
	}

	if ( !actions::registry_call ( name, given, result, problem ) ) {
		base::writer text;

		text.add ( name ).add ( ": " ).add ( problem.size ( ) ? problem.get ( ) : "failed" );

		return vm_fail ( m, text.get ( ) );
	}

	out = value_from_json ( *m.memory, result );

	return true;
}

bool script::builtin_call ( machine& m, int32_t index, value* args, int32_t count, value& out ) {
	builtin which = static_cast < builtin > ( index );
	const char* name = builtin_names [ index ];
	const int8_t least [ static_cast < int32_t > ( builtin::COUNT ) ] = { 0, 1, 2, 1, 3, 2, 1, 1, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 1, 1, 1, 2, 1, 1, 2, 2, 1, 1, 1, 2, 2, 2, 3, 2, 1, 1, 2, 1, 1, 1, 0, 1, 1 };
	const int8_t most [ static_cast < int32_t > ( builtin::COUNT ) ] = { 99, 1, 2, 1, 3, 2, 1, 1, 2, 1, 1, 1, 1, 1, 3, 1, 99, 99, 1, 1, 2, 1, 2, 1, 1, 1, 2, 1, 1, 2, 2, 1, 1, 1, 2, 2, 2, 3, 3, 1, 1, 2, 1, 1, 2, 0, 1, 99 };

	out = make_none ( );

	if ( count < least [ index ] || count > most [ index ] ) {
		base::writer text;

		text.add ( name ).add ( " takes " );

		if ( least [ index ] == most [ index ] )
			text.number ( least [ index ] );
		else if ( most [ index ] == 99 )
			text.add ( "at least " ).number ( least [ index ] );
		else
			text.number ( least [ index ] ).add ( " to " ).number ( most [ index ] );

		text.add ( " arguments, not " ).number ( count );

		return vm_fail ( m, text.get ( ) );
	}

	switch ( which ) {
		case builtin::PRINT: {
			base::writer line;

			for ( int32_t i = 0; i < count; i++ ) {
				if ( i > 0 )
					line.add ( " " );

				text_of ( args [ i ], line );
			}

			if ( m.output )
				m.output->add ( line.size ( ) ? line.get ( ) : "" ).add ( "\n" );

			return true;
		}
		case builtin::LEN:
			if ( args [ 0 ].type == kind::TEXT )
				out = make_int ( args [ 0 ].ref->text.size );
			else if ( args [ 0 ].type == kind::LIST )
				out = make_int ( args [ 0 ].ref->items.count ( ) );
			else if ( args [ 0 ].type == kind::MAP )
				out = make_int ( args [ 0 ].ref->keys.count ( ) );
			else
				return vm_fail_with ( m, "len needs text, a list or a map, not", args [ 0 ] );

			return true;
		case builtin::PUSH:
			if ( args [ 0 ].type != kind::LIST )
				return vm_fail_with ( m, "push needs a list, not", args [ 0 ] );

			args [ 0 ].ref->items.push ( args [ 1 ] );
			out = args [ 0 ];

			return true;
		case builtin::POP:
			if ( args [ 0 ].type != kind::LIST || args [ 0 ].ref->items.empty ( ) )
				return vm_fail ( m, "pop needs a list with something in it" );

			out = args [ 0 ].ref->items.back ( );
			args [ 0 ].ref->items.pop ( );

			return true;
		case builtin::INSERT: {
			if ( args [ 0 ].type != kind::LIST || args [ 1 ].type != kind::INT )
				return vm_fail ( m, "insert needs a list, an int place and a value" );

			int64_t at = args [ 1 ].whole < 0 ? args [ 1 ].whole + args [ 0 ].ref->items.count ( ) : args [ 1 ].whole;

			if ( at < 0 || at > args [ 0 ].ref->items.count ( ) )
				return vm_fail ( m, "insert place is outside the list" );

			args [ 0 ].ref->items.insert ( static_cast < int32_t > ( at ), args [ 2 ] );
			out = args [ 0 ];

			return true;
		}
		case builtin::REMOVE:
			if ( args [ 0 ].type == kind::MAP ) {
				int32_t at = map_find ( *args [ 0 ].ref, args [ 1 ] );

				if ( at >= 0 ) {
					out = args [ 0 ].ref->items [ at ];
					args [ 0 ].ref->keys.remove_at ( at );
					args [ 0 ].ref->items.remove_at ( at );
				}

				return true;
			}

			if ( args [ 0 ].type == kind::LIST && args [ 1 ].type == kind::INT ) {
				int64_t at = args [ 1 ].whole < 0 ? args [ 1 ].whole + args [ 0 ].ref->items.count ( ) : args [ 1 ].whole;

				if ( at < 0 || at >= args [ 0 ].ref->items.count ( ) )
					return vm_fail ( m, "remove place is outside the list" );

				out = args [ 0 ].ref->items [ static_cast < int32_t > ( at ) ];
				args [ 0 ].ref->items.remove_at ( static_cast < int32_t > ( at ) );

				return true;
			}

			return vm_fail ( m, "remove needs a map and a key, or a list and an int place" );
		case builtin::KEYS:
		case builtin::VALUES:
			if ( args [ 0 ].type != kind::MAP )
				return vm_fail_with ( m, which == builtin::KEYS ? "keys needs a map, not" : "values needs a map, not", args [ 0 ] );

			out = make_list ( *m.memory );

			for ( int32_t i = 0; i < args [ 0 ].ref->keys.count ( ); i++ )
				out.ref->items.push ( which == builtin::KEYS ? args [ 0 ].ref->keys [ i ] : args [ 0 ].ref->items [ i ] );

			return true;
		case builtin::HAS:
			if ( args [ 0 ].type == kind::MAP )
				out = make_bool ( map_find ( *args [ 0 ].ref, args [ 1 ] ) >= 0 );
			else
				return vm_fail_with ( m, "has needs a map, not", args [ 0 ] );

			return true;
		case builtin::TEXT: {
			base::writer text;

			text_of ( args [ 0 ], text );
			out = make_text ( *m.memory, text.size ( ) ? text.get ( ) : "", text.size ( ) );

			return true;
		}
		case builtin::INT:
			if ( args [ 0 ].type == kind::TEXT ) {
				int64_t whole = 0;
				double real = 0.0;

				if ( base::parse_whole ( args [ 0 ].ref->text.get ( ), whole ) )
					out = make_int ( whole );
				else if ( base::parse_number ( args [ 0 ].ref->text.get ( ), real ) && real > -9.2e18 && real < 9.2e18 )
					out = make_int ( static_cast < int64_t > ( real ) );
				else
					return vm_fail ( m, "int cannot read that text as a number" );

				return true;
			}

			if ( args [ 0 ].type == kind::REAL ) {
				if ( !( args [ 0 ].real > -9.2e18 && args [ 0 ].real < 9.2e18 ) )
					return vm_fail ( m, "that float does not fit in a 64-bit int" );

				out = make_int ( static_cast < int64_t > ( args [ 0 ].real ) );

				return true;
			}

			if ( !numeric ( args [ 0 ] ) )
				return vm_fail_with ( m, "int cannot convert", args [ 0 ] );

			out = make_int ( args [ 0 ].type == kind::BOOL ? ( args [ 0 ].flag ? 1 : 0 ) : args [ 0 ].whole );

			return true;
		case builtin::FLOAT:
			if ( args [ 0 ].type == kind::TEXT ) {
				double real = 0.0;

				if ( !base::parse_number ( args [ 0 ].ref->text.get ( ), real ) )
					return vm_fail ( m, "float cannot read that text as a number" );

				out = make_real ( real );

				return true;
			}

			if ( !numeric ( args [ 0 ] ) )
				return vm_fail_with ( m, "float cannot convert", args [ 0 ] );

			out = make_real ( as_real ( args [ 0 ] ) );

			return true;
		case builtin::BOOL:
			out = make_bool ( truthy ( args [ 0 ] ) );

			return true;
		case builtin::TYPE:
			out = make_text ( *m.memory, type_name ( args [ 0 ] ) );

			return true;
		case builtin::RANGE: {
			for ( int32_t i = 0; i < count; i++ )
				if ( args [ i ].type != kind::INT )
					return vm_fail ( m, "range needs ints" );

			int64_t start = count >= 2 ? args [ 0 ].whole : 0;
			int64_t stop = count >= 2 ? args [ 1 ].whole : args [ 0 ].whole;
			int64_t step = count == 3 ? args [ 2 ].whole : 1;

			if ( step == 0 )
				return vm_fail ( m, "range step cannot be 0" );

			int64_t size = step > 0 ? ( stop - start + step - 1 ) / step : ( start - stop - step - 1 ) / -step;

			if ( size > 50000000 )
				return vm_fail ( m, "range would make more than 50000000 numbers" );

			out = make_list ( *m.memory );

			for ( int64_t i = start; step > 0 ? i < stop : i > stop; i += step )
				out.ref->items.push ( make_int ( i ) );

			return true;
		}
		case builtin::ABS:
			if ( args [ 0 ].type == kind::INT )
				out = make_int ( args [ 0 ].whole < 0 ? -args [ 0 ].whole : args [ 0 ].whole );
			else if ( numeric ( args [ 0 ] ) )
				out = make_real ( as_real ( args [ 0 ] ) < 0.0 ? -as_real ( args [ 0 ] ) : as_real ( args [ 0 ] ) );
			else
				return vm_fail_with ( m, "abs needs a number, not", args [ 0 ] );

			return true;
		case builtin::MIN:
		case builtin::MAX: {
			const value* items = args;
			int32_t size = count;

			if ( count == 1 && args [ 0 ].type == kind::LIST ) {
				items = args [ 0 ].ref->items.data ( );
				size = args [ 0 ].ref->items.count ( );
			}

			if ( size == 0 )
				return vm_fail ( m, "min and max need at least one value" );

			out = items [ 0 ];

			for ( int32_t i = 1; i < size; i++ ) {
				int32_t order = value_order ( items [ i ], out );

				if ( ( which == builtin::MIN && order < 0 ) || ( which == builtin::MAX && order > 0 ) )
					out = items [ i ];
			}

			return true;
		}
		case builtin::FLOOR:
		case builtin::CEIL:
		case builtin::ROUND:
		case builtin::SQRT:
		case builtin::SIN:
		case builtin::COS:
		case builtin::TAN:
		case builtin::LOG:
		case builtin::EXP: {
			if ( !numeric ( args [ 0 ] ) )
				return vm_fail_with ( m, "this math function needs a number, not", args [ 0 ] );

			double x = as_real ( args [ 0 ] );

			if ( which == builtin::FLOOR || which == builtin::CEIL || which == builtin::ROUND ) {
				if ( args [ 0 ].type == kind::INT ) {
					out = args [ 0 ];

					return true;
				}

				int64_t places = count == 2 && args [ 1 ].type == kind::INT ? args [ 1 ].whole : 0;
				double scale = 1.0;

				if ( places < -15 || places > 15 )
					return vm_fail ( m, "round places must be from -15 to 15" );

				for ( int64_t i = 0; i < ( places < 0 ? -places : places ); i++ )
					scale = places < 0 ? scale / 10.0 : scale * 10.0;
				double y = which == builtin::FLOOR ? base::floor_wide ( x ) : which == builtin::CEIL ? -base::floor_wide ( -x ) : real_round ( x * scale ) / scale;

				if ( count == 2 || !( y > -9.2e18 && y < 9.2e18 ) )
					out = make_real ( y );
				else
					out = make_int ( static_cast < int64_t > ( y ) );

				return true;
			}

			if ( which == builtin::SQRT ) {
				if ( x < 0.0 )
					return vm_fail ( m, "sqrt of a negative number" );

				out = make_real ( base::root_wide ( x ) );
			} else if ( which == builtin::SIN ) {
				out = make_real ( base::sine_wide ( x ) );
			} else if ( which == builtin::COS ) {
				out = make_real ( base::cosine_wide ( x ) );
			} else if ( which == builtin::TAN ) {
				out = make_real ( base::sine_wide ( x ) / base::cosine_wide ( x ) );
			} else if ( which == builtin::LOG ) {
				if ( x <= 0.0 )
					return vm_fail ( m, "log needs a number above 0" );

				out = make_real ( base::logarithm_wide ( x ) );
			} else {
				out = make_real ( base::exponent_wide ( x ) );
			}

			return true;
		}
		case builtin::POW: {
			value made;

			if ( !vm_binary ( m, op::POWER, args [ 0 ], args [ 1 ], made ) )
				return false;

			out = made;

			return true;
		}
		case builtin::ATAN2:
			if ( !numeric ( args [ 0 ] ) || !numeric ( args [ 1 ] ) )
				return vm_fail ( m, "atan2 needs two numbers" );

			out = make_real ( real_atan2 ( as_real ( args [ 0 ] ), as_real ( args [ 1 ] ) ) );

			return true;
		case builtin::SPLIT: {
			if ( args [ 0 ].type != kind::TEXT || args [ 1 ].type != kind::TEXT || args [ 1 ].ref->text.size == 0 )
				return vm_fail ( m, "split needs text and a separator that is not empty" );

			const char* text = args [ 0 ].ref->text.get ( ) ? args [ 0 ].ref->text.get ( ) : "";
			const char* gap = args [ 1 ].ref->text.get ( );
			int32_t size = args [ 1 ].ref->text.size;
			int32_t start = 0;

			out = make_list ( *m.memory );

			for ( int32_t i = 0; i <= args [ 0 ].ref->text.size; i++ ) {
				if ( i == args [ 0 ].ref->text.size || base::starts ( text + i, gap ) ) {
					out.ref->items.push ( make_text ( *m.memory, text + start, i - start ) );

					if ( i < args [ 0 ].ref->text.size ) {
						i += size - 1;
						start = i + 1;
					}
				}
			}

			return true;
		}
		case builtin::JOIN: {
			if ( args [ 0 ].type != kind::LIST || args [ 1 ].type != kind::TEXT )
				return vm_fail ( m, "join needs a list and a separator" );

			base::writer text;

			for ( int32_t i = 0; i < args [ 0 ].ref->items.count ( ); i++ ) {
				if ( i > 0 )
					text.add ( args [ 1 ].ref->text.get ( ) ? args [ 1 ].ref->text.get ( ) : "" );

				text_of ( args [ 0 ].ref->items [ i ], text );
			}

			out = make_text ( *m.memory, text.size ( ) ? text.get ( ) : "", text.size ( ) );

			return true;
		}
		case builtin::UPPER:
		case builtin::LOWER:
		case builtin::TRIM: {
			if ( args [ 0 ].type != kind::TEXT )
				return vm_fail_with ( m, "this text function needs text, not", args [ 0 ] );

			const char* text = args [ 0 ].ref->text.get ( ) ? args [ 0 ].ref->text.get ( ) : "";
			int32_t size = args [ 0 ].ref->text.size;
			base::writer made;

			if ( which == builtin::TRIM ) {
				int32_t first = 0;
				int32_t last = size;

				while ( first < last && ( text [ first ] == ' ' || text [ first ] == '\t' || text [ first ] == '\n' || text [ first ] == '\r' ) )
					first++;

				while ( last > first && ( text [ last - 1 ] == ' ' || text [ last - 1 ] == '\t' || text [ last - 1 ] == '\n' || text [ last - 1 ] == '\r' ) )
					last--;

				out = make_text ( *m.memory, text + first, last - first );

				return true;
			}

			for ( int32_t i = 0; i < size; i++ )
				made.letter ( which == builtin::UPPER ? base::upper ( text [ i ] ) : base::lower ( text [ i ] ) );

			out = make_text ( *m.memory, made.size ( ) ? made.get ( ) : "", made.size ( ) );

			return true;
		}
		case builtin::STARTS:
		case builtin::ENDS:
		case builtin::FIND:
			if ( args [ 0 ].type != kind::TEXT || args [ 1 ].type != kind::TEXT )
				return vm_fail ( m, "this text function needs two texts" );

			if ( which == builtin::STARTS )
				out = make_bool ( base::starts ( args [ 0 ].ref->text.get ( ) ? args [ 0 ].ref->text.get ( ) : "", args [ 1 ].ref->text.get ( ) ? args [ 1 ].ref->text.get ( ) : "" ) );
			else if ( which == builtin::ENDS )
				out = make_bool ( base::ends ( args [ 0 ].ref->text.get ( ) ? args [ 0 ].ref->text.get ( ) : "", args [ 1 ].ref->text.get ( ) ? args [ 1 ].ref->text.get ( ) : "" ) );
			else
				out = make_int ( base::find ( args [ 0 ].ref->text.get ( ) ? args [ 0 ].ref->text.get ( ) : "", args [ 1 ].ref->text.get ( ) ? args [ 1 ].ref->text.get ( ) : "" ) );

			return true;
		case builtin::REPLACE: {
			if ( args [ 0 ].type != kind::TEXT || args [ 1 ].type != kind::TEXT || args [ 2 ].type != kind::TEXT || args [ 1 ].ref->text.size == 0 )
				return vm_fail ( m, "replace needs text, a part to find that is not empty, and its replacement" );

			const char* text = args [ 0 ].ref->text.get ( ) ? args [ 0 ].ref->text.get ( ) : "";
			base::writer made;

			for ( int32_t i = 0; i < args [ 0 ].ref->text.size; i++ ) {
				if ( base::starts ( text + i, args [ 1 ].ref->text.get ( ) ) ) {
					made.add ( args [ 2 ].ref->text.get ( ) ? args [ 2 ].ref->text.get ( ) : "", args [ 2 ].ref->text.size );
					i += args [ 1 ].ref->text.size - 1;
				} else {
					made.letter ( text [ i ] );
				}
			}

			out = make_text ( *m.memory, made.size ( ) ? made.get ( ) : "", made.size ( ) );

			return true;
		}
		case builtin::SLICE: {
			if ( ( args [ 0 ].type != kind::TEXT && args [ 0 ].type != kind::LIST ) || args [ 1 ].type != kind::INT || ( count == 3 && args [ 2 ].type != kind::INT ) )
				return vm_fail ( m, "slice needs text or a list and int places" );

			int64_t size = args [ 0 ].type == kind::TEXT ? args [ 0 ].ref->text.size : args [ 0 ].ref->items.count ( );
			int64_t first = args [ 1 ].whole < 0 ? args [ 1 ].whole + size : args [ 1 ].whole;
			int64_t last = count == 3 ? ( args [ 2 ].whole < 0 ? args [ 2 ].whole + size : args [ 2 ].whole ) : size;

			first = first < 0 ? 0 : first > size ? size : first;
			last = last < first ? first : last > size ? size : last;

			if ( args [ 0 ].type == kind::TEXT ) {
				out = make_text ( *m.memory, args [ 0 ].ref->text.get ( ) + first, static_cast < int32_t > ( last - first ) );
			} else {
				out = make_list ( *m.memory );

				for ( int64_t i = first; i < last; i++ )
					out.ref->items.push ( args [ 0 ].ref->items [ static_cast < int32_t > ( i ) ] );
			}

			return true;
		}
		case builtin::SORT:
		case builtin::REVERSE: {
			if ( args [ 0 ].type != kind::LIST )
				return vm_fail_with ( m, "sort and reverse need a list, not", args [ 0 ] );

			out = make_list ( *m.memory );

			for ( const value& each : args [ 0 ].ref->items )
				out.ref->items.push ( each );

			if ( which == builtin::SORT ) {
				sort_values ( out.ref->items, 0, out.ref->items.count ( ) - 1 );
			} else {
				for ( int32_t i = 0, k = out.ref->items.count ( ) - 1; i < k; i++, k-- ) {
					value held = out.ref->items [ i ];

					out.ref->items [ i ] = out.ref->items [ k ];
					out.ref->items [ k ] = held;
				}
			}

			return true;
		}
		case builtin::CONTAINS:
			if ( args [ 0 ].type == kind::TEXT && args [ 1 ].type == kind::TEXT ) {
				out = make_bool ( base::find ( args [ 0 ].ref->text.get ( ) ? args [ 0 ].ref->text.get ( ) : "", args [ 1 ].ref->text.get ( ) ? args [ 1 ].ref->text.get ( ) : "" ) >= 0 );
			} else if ( args [ 0 ].type == kind::LIST ) {
				bool found = false;

				for ( const value& each : args [ 0 ].ref->items )
					found = found || same ( each, args [ 1 ] );

				out = make_bool ( found );
			} else if ( args [ 0 ].type == kind::MAP ) {
				out = make_bool ( map_find ( *args [ 0 ].ref, args [ 1 ] ) >= 0 );
			} else {
				return vm_fail_with ( m, "contains needs text, a list or a map, not", args [ 0 ] );
			}

			return true;
		case builtin::JSON: {
			base::json made;
			base::writer text;

			json_from_value ( args [ 0 ], made );
			base::json_write ( made, text );
			out = make_text ( *m.memory, text.size ( ) ? text.get ( ) : "", text.size ( ) );

			return true;
		}
		case builtin::PARSE_JSON: {
			base::json made;

			if ( args [ 0 ].type != kind::TEXT || !base::json_parse ( args [ 0 ].ref->text.get ( ) ? args [ 0 ].ref->text.get ( ) : "", args [ 0 ].ref->text.size, made ) )
				return vm_fail ( m, "parse_json needs text holding valid JSON" );

			out = value_from_json ( *m.memory, made );

			return true;
		}
		case builtin::SLATE:
			if ( args [ 0 ].type != kind::TEXT || !actions::registry_find ( args [ 0 ].ref->text.get ( ) ) ) {
				base::writer text;

				text.add ( "slate needs the name of an action" );

				if ( args [ 0 ].type == kind::TEXT )
					text.add ( "; there is no action named " ).add ( args [ 0 ].ref->text.get ( ) );

				return vm_fail ( m, text.get ( ) );
			}

			return call_action ( m, args [ 0 ].ref->text.get ( ), args + 1, count - 1, out );
		case builtin::PROJECT: {
			base::json whole;

			comp::project_write ( whole );
			out = value_from_json ( *m.memory, whole );

			return true;
		}
		case builtin::ERROR: {
			base::writer text;

			text_of ( args [ 0 ], text );

			return vm_fail ( m, text.get ( ) );
		}
		case builtin::FORMAT: {
			if ( args [ 0 ].type != kind::TEXT )
				return vm_fail ( m, "format needs a pattern text with {} where each value goes" );

			const char* pattern = args [ 0 ].ref->text.get ( ) ? args [ 0 ].ref->text.get ( ) : "";
			base::writer text;
			int32_t next = 1;

			for ( int32_t i = 0; pattern [ i ]; i++ ) {
				if ( pattern [ i ] == '{' && pattern [ i + 1 ] == '}' ) {
					if ( next >= count )
						return vm_fail ( m, "format has more {} than values" );

					text_of ( args [ next++ ], text );
					i++;
				} else {
					text.letter ( pattern [ i ] );
				}
			}

			out = make_text ( *m.memory, text.size ( ) ? text.get ( ) : "", text.size ( ) );

			return true;
		}
		default:
			return vm_fail ( m, "unknown built-in" );
	}
}