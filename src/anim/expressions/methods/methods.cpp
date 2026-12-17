#include "anim/expressions/methods/methods.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool anim::method_known ( value_kind receiver, const char* name ) {
	const char* numbers [ 4 ] = { "toFixed", "toPrecision", "toString", "valueOf" };
	const char* strings [ 20 ] = { "toUpperCase", "toLowerCase", "trim", "trimStart", "trimEnd", "slice", "substring", "substr", "charAt", "indexOf", "lastIndexOf", "includes", "startsWith", "endsWith", "padStart", "padEnd", "repeat", "replace", "concat", "toString" };

	if ( receiver == value_kind::NUMBER ) {
		for ( const char* each : numbers )
			if ( base::equal ( each, name ) )
				return true;
	}

	if ( receiver == value_kind::STRING ) {
		for ( const char* each : strings )
			if ( base::equal ( each, name ) )
				return true;
	}

	return false;
}

anim::value anim::method_bind ( const value& receiver, const char* name ) {
	value made;

	made.kind = value_kind::CALLABLE;
	made.index = method_callable;
	made.string = base::text ( name );
	made.held_kind = receiver.kind;
	made.held = receiver.string;
	made.n [ 0 ] = receiver.n [ 0 ];

	return made;
}

anim::value anim::method_text ( const char* from, int32_t count ) {
	value made;

	made.kind = value_kind::STRING;
	made.string = base::text ( from, count );

	return made;
}

int32_t anim::method_index ( double at, int32_t size, int32_t fallback ) {
	if ( at != at )
		return fallback;

	int32_t whole = static_cast < int32_t > ( at );

	if ( whole < 0 )
		whole += size;

	return whole < 0 ? 0 : whole > size ? size : whole;
}

void anim::method_fill ( const value& with, int32_t length, base::writer& out ) {
	const char* pad = with.kind == value_kind::STRING ? with.string.get ( ) : " ";
	int32_t pad_size = with.kind == value_kind::STRING ? with.string.size : 1;

	for ( int32_t i = 0; pad_size > 0 && i < length; i++ )
		out.letter ( pad [ i % pad_size ] );
}

anim::value anim::method_call ( run_state& state, const value& callee, const base::list < value >& args ) {
	const char* name = callee.string.get ( );
	int32_t count = args.count ( );
	double first = count > 0 && args [ 0 ].kind != value_kind::STRING ? run_number ( state, args [ 0 ] ) : 0.0;
	double second = count > 1 && args [ 1 ].kind != value_kind::STRING ? run_number ( state, args [ 1 ] ) : 0.0;
	bool has_second = count > 1 && args [ 1 ].kind != value_kind::NOTHING;
	base::writer out;

	if ( callee.held_kind == value_kind::NUMBER ) {
		double number = callee.n [ 0 ];

		if ( base::equal ( name, "valueOf" ) )
			return value_number ( number );

		if ( base::equal ( name, "toFixed" ) ) {
			int32_t digits = static_cast < int32_t > ( first );

			if ( digits < 0 || digits > 100 ) {
				run_fail ( state, "toFixed() digits must be between 0 and 100" );

				return value { };
			}

			if ( number != number )
				out.add ( "NaN" );
			else
				out.fixed ( base::round_decimal ( number, digits, false ), digits );

			return method_text ( out.get ( ), out.size ( ) );
		}

		if ( base::equal ( name, "toPrecision" ) && count > 0 ) {
			int32_t digits = static_cast < int32_t > ( first );
			double size = number < 0.0 ? -number : number;
			int32_t whole = 0;

			if ( digits < 1 || digits > 100 ) {
				run_fail ( state, "toPrecision() precision must be between 1 and 100" );

				return value { };
			}

			while ( size >= 10.0 ) {
				size /= 10.0;
				whole++;
			}

			while ( size > 0.0 && size < 1.0 ) {
				size *= 10.0;
				whole--;
			}

			int32_t decimals = digits - 1 - whole;

			out.fixed ( base::round_decimal ( number, decimals < 0 ? 0 : decimals, false ), decimals < 0 ? 0 : decimals );

			return method_text ( out.get ( ), out.size ( ) );
		}

		run_format ( number, out );

		return method_text ( out.get ( ), out.size ( ) );
	}

	const char* text = callee.held.get ( );
	int32_t size = callee.held.size;

	if ( base::equal ( name, "toString" ) || ( base::equal ( name, "concat" ) && count == 0 ) )
		return method_text ( text, size );

	if ( base::equal ( name, "toUpperCase" ) || base::equal ( name, "toLowerCase" ) ) {
		bool up = name [ 2 ] == 'U';

		for ( int32_t i = 0; i < size; i++ )
			out.letter ( up ? base::upper ( text [ i ] ) : base::lower ( text [ i ] ) );

		return method_text ( out.get ( ), out.size ( ) );
	}

	if ( base::equal ( name, "trim" ) || base::equal ( name, "trimStart" ) || base::equal ( name, "trimEnd" ) ) {
		int32_t from = 0;
		int32_t to = size;

		while ( !base::equal ( name, "trimEnd" ) && from < to && ( text [ from ] == ' ' || text [ from ] == '\t' || text [ from ] == '\n' || text [ from ] == '\r' ) )
			from++;

		while ( !base::equal ( name, "trimStart" ) && to > from && ( text [ to - 1 ] == ' ' || text [ to - 1 ] == '\t' || text [ to - 1 ] == '\n' || text [ to - 1 ] == '\r' ) )
			to--;

		return method_text ( text + from, to - from );
	}

	if ( base::equal ( name, "slice" ) ) {
		int32_t from = method_index ( first, size, 0 );
		int32_t to = has_second ? method_index ( second, size, size ) : size;

		return method_text ( text + from, to > from ? to - from : 0 );
	}

	if ( base::equal ( name, "substring" ) ) {
		int32_t from = static_cast < int32_t > ( first < 0.0 ? 0.0 : first > size ? size : first );
		int32_t to = has_second ? static_cast < int32_t > ( second < 0.0 ? 0.0 : second > size ? size : second ) : size;

		if ( from > to ) {
			int32_t swap = from;

			from = to;
			to = swap;
		}

		return method_text ( text + from, to - from );
	}

	if ( base::equal ( name, "substr" ) ) {
		int32_t from = method_index ( first, size, 0 );
		int32_t length = has_second ? static_cast < int32_t > ( second ) : size - from;

		length = length < 0 ? 0 : from + length > size ? size - from : length;

		return method_text ( text + from, length );
	}

	if ( base::equal ( name, "charAt" ) ) {
		int32_t at = static_cast < int32_t > ( first );

		return at >= 0 && at < size ? method_text ( text + at, 1 ) : method_text ( "", 0 );
	}

	if ( base::equal ( name, "repeat" ) ) {
		if ( first < 0.0 ) {
			run_fail ( state, "repeat() count must not be negative" );

			return value { };
		}

		for ( int32_t i = 0; i < static_cast < int32_t > ( first ); i++ )
			out.add ( text, size );

		return method_text ( out.get ( ), out.size ( ) );
	}

	if ( base::equal ( name, "padStart" ) || base::equal ( name, "padEnd" ) ) {
		int32_t length = static_cast < int32_t > ( first ) - size;
		value with = count > 1 ? args [ 1 ] : value { };

		if ( base::equal ( name, "padEnd" ) )
			out.add ( text, size );

		method_fill ( with, length, out );

		if ( base::equal ( name, "padStart" ) )
			out.add ( text, size );

		return method_text ( out.get ( ), out.size ( ) );
	}

	if ( base::equal ( name, "concat" ) ) {
		out.add ( text, size );

		for ( int32_t i = 0; i < count; i++ ) {
			if ( args [ i ].kind == value_kind::STRING )
				out.add ( args [ i ].string.get ( ), args [ i ].string.size );
			else
				run_format ( run_number ( state, args [ i ] ), out );
		}

		return method_text ( out.get ( ), out.size ( ) );
	}

	const char* part = count > 0 && args [ 0 ].kind == value_kind::STRING ? args [ 0 ].string.get ( ) : "";
	int32_t part_size = count > 0 && args [ 0 ].kind == value_kind::STRING ? args [ 0 ].string.size : 0;
	int32_t found = -1;

	for ( int32_t i = 0; i + part_size <= size; i++ ) {
		bool same = true;

		for ( int32_t j = 0; same && j < part_size; j++ )
			same = text [ i + j ] == part [ j ];

		if ( same ) {
			found = i;

			if ( !base::equal ( name, "lastIndexOf" ) )
				break;
		}
	}

	if ( base::equal ( name, "indexOf" ) || base::equal ( name, "lastIndexOf" ) )
		return value_number ( found );

	if ( base::equal ( name, "includes" ) )
		return value_number ( found >= 0 ? 1.0 : 0.0 );

	if ( base::equal ( name, "startsWith" ) )
		return value_number ( part_size <= size && found == 0 ? 1.0 : 0.0 );

	if ( base::equal ( name, "endsWith" ) ) {
		bool ends = part_size <= size;

		for ( int32_t j = 0; ends && j < part_size; j++ )
			ends = text [ size - part_size + j ] == part [ j ];

		return value_number ( ends ? 1.0 : 0.0 );
	}

	if ( base::equal ( name, "replace" ) ) {
		if ( found < 0 )
			return method_text ( text, size );

		out.add ( text, found );

		if ( count > 1 && args [ 1 ].kind == value_kind::STRING )
			out.add ( args [ 1 ].string.get ( ), args [ 1 ].string.size );
		else if ( count > 1 )
			run_format ( run_number ( state, args [ 1 ] ), out );

		out.add ( text + found + part_size, size - found - part_size );

		return method_text ( out.get ( ), out.size ( ) );
	}

	run_fail ( state, "unknown method", name );

	return value { };
}