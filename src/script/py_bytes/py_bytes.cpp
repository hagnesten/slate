#include "script/py_bytes/py_bytes.h"
#include "script/py_codecs/py_codecs.h"
#include "script/py_class/py_class.h"
#include "script/py_text/py_text.h"
#include "script/py_lexer/py_lexer.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool script::py_bytes_blank ( char letter ) {
	return letter == ' ' || letter == '\t' || letter == '\n' || letter == '\r' || letter == 0x0B || letter == 0x0C;
}

script::value script::py_latin ( machine& m, const char* data, int32_t size ) {
	base::list < char > made;

	for ( int32_t i = 0; i < size; i++ )
		py_push_code ( static_cast < uint8_t > ( data [ i ] ), made );

	return make_text ( *m.memory, made.data ( ), made.count ( ) );
}

void script::py_unlatin ( const char* text, int32_t size, base::list < char >& out ) {
	out.clear ( );

	for ( int32_t at = 0; at < size; at += py_point_length ( text, size, at ) )
		out.push ( static_cast < char > ( py_point_at ( text, size, at ) & 0xFF ) );
}

script::value script::py_from_latin ( machine& m, const value& result, bool frozen ) {
	if ( result.type == kind::TEXT ) {
		base::list < char > data;

		py_unlatin ( result.ref->text.get ( ), result.ref->text.size, data );

		return make_bytes ( *m.memory, data.data ( ), data.count ( ), frozen );
	}

	if ( result.type == kind::LIST ) {
		value made = make_list ( *m.memory );

		made.ref->frozen = result.ref->frozen;

		for ( const value& each : result.ref->items )
			made.ref->items.push ( py_from_latin ( m, each, frozen ) );

		return made;
	}

	return result;
}

bool script::py_byte_value ( machine& m, const value& one, char& out ) {
	if ( one.type == kind::BOOL ) {
		out = one.flag ? 1 : 0;

		return true;
	}

	if ( one.type != kind::INT && one.type != kind::BIG ) {
		base::writer text;

		text.add ( "'" ).add ( type_name_in ( one, style::PYTHON ) ).add ( "' object cannot be interpreted as an integer" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	if ( one.type == kind::BIG || one.whole < 0 || one.whole > 255 )
		return vm_raise ( m, "ValueError", "byte must be in range(0, 256)" );

	out = static_cast < char > ( one.whole );

	return true;
}

bool script::py_bytes_fill ( machine& m, const value& source, base::list < char >& out ) {
	out.clear ( );

	if ( source.type == kind::BYTES ) {
		for ( int32_t i = 0; i < source.ref->text.size; i++ )
			out.push ( source.ref->text.chars [ i ] );

		return true;
	}

	if ( source.type == kind::INT || source.type == kind::BOOL ) {
		int64_t count = source.type == kind::BOOL ? ( source.flag ? 1 : 0 ) : source.whole;

		if ( count < 0 )
			return vm_raise ( m, "ValueError", "negative count" );

		for ( int64_t i = 0; i < count; i++ )
			out.push ( 0 );

		return true;
	}

	if ( source.type == kind::INSTANCE ) {
		value made;
		bool found = false;

		if ( !py_dunder ( m, source, "__bytes__", nullptr, 0, made, found ) )
			return false;

		if ( found ) {
			if ( made.type != kind::BYTES || !made.ref->frozen ) {
				base::writer text;

				text.add ( "__bytes__ returned non-bytes (type " ).add ( type_name_in ( made, style::PYTHON ) ).add ( ")" );

				return vm_raise ( m, "TypeError", text.get ( ) );
			}

			return py_bytes_fill ( m, made, out );
		}
	}

	if ( source.type != kind::LIST && source.type != kind::MAP && source.type != kind::GENERATOR && source.type != kind::INSTANCE ) {
		base::writer text;

		text.add ( "cannot convert '" ).add ( type_name_in ( source, style::PYTHON ) ).add ( "' object to bytes" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	base::list < value > items;

	if ( !py_iterate ( m, source, items ) )
		return false;

	for ( const value& each : items ) {
		if ( ( each.type == kind::INT && ( each.whole < 0 || each.whole > 255 ) ) || each.type == kind::BIG )
			return vm_raise ( m, "ValueError", "bytes must be in range(0, 256)" );

		char byte = 0;

		if ( !py_byte_value ( m, each, byte ) )
			return false;

		out.push ( byte );
	}

	return true;
}

bool script::py_bytes_make ( machine& m, py which, py_args& given, value& out ) {
	bool frozen = which == py::BYTES_TYPE;
	value encoding = given.count > 1 ? given.items [ 1 ] : py_keyword ( given, "encoding" );
	value errors = given.count > 2 ? given.items [ 2 ] : py_keyword ( given, "errors" );
	value source = given.count > 0 ? given.items [ 0 ] : py_keyword ( given, "source" );
	base::list < char > data;

	if ( given.count > 3 ) {
		base::writer text;

		text.add ( frozen ? "bytes" : "bytearray" ).add ( "() takes at most 3 arguments (" ).number ( given.count ).add ( " given)" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	if ( !vm_is_missing ( encoding ) || !vm_is_missing ( errors ) ) {
		if ( source.type != kind::TEXT )
			return vm_raise ( m, "TypeError", vm_is_missing ( encoding ) ? "errors without a string argument" : "encoding without a string argument" );

		const char* code = !vm_is_missing ( encoding ) && encoding.type == kind::TEXT ? encoding.ref->text.get ( ) : "utf-8";
		const char* handling = !vm_is_missing ( errors ) && errors.type == kind::TEXT ? errors.ref->text.get ( ) : "strict";

		if ( !py_encode ( m, source, code, handling, data ) )
			return false;

		out = make_bytes ( *m.memory, data.data ( ), data.count ( ), frozen );

		return true;
	}

	if ( vm_is_missing ( source ) ) {
		out = make_bytes ( *m.memory, "", 0, frozen );

		return true;
	}

	if ( source.type == kind::TEXT )
		return vm_raise ( m, "TypeError", "string argument without an encoding" );

	if ( !py_bytes_fill ( m, source, data ) )
		return false;

	out = make_bytes ( *m.memory, data.data ( ), data.count ( ), frozen );

	return true;
}

script::py script::py_bytes_twin ( py which ) {
	switch ( which ) {
		case py::BYTES_COUNT:
			return py::STR_COUNT;
		case py::BYTES_FIND:
		case py::BYTES_INDEX:
			return py::STR_FIND;
		case py::BYTES_RFIND:
		case py::BYTES_RINDEX:
			return py::STR_RFIND;
		case py::BYTES_STARTSWITH:
			return py::STR_STARTSWITH;
		case py::BYTES_ENDSWITH:
			return py::STR_ENDSWITH;
		case py::BYTES_REPLACE:
			return py::STR_REPLACE;
		case py::BYTES_SPLIT:
			return py::STR_SPLIT;
		case py::BYTES_RSPLIT:
			return py::STR_RSPLIT;
		case py::BYTES_STRIP:
			return py::STR_STRIP;
		case py::BYTES_LSTRIP:
			return py::STR_LSTRIP;
		case py::BYTES_RSTRIP:
			return py::STR_RSTRIP;
		case py::BYTES_PARTITION:
			return py::STR_PARTITION;
		case py::BYTES_RPARTITION:
			return py::STR_RPARTITION;
		case py::BYTES_CENTER:
			return py::STR_CENTER;
		case py::BYTES_LJUST:
			return py::STR_LJUST;
		case py::BYTES_RJUST:
			return py::STR_RJUST;
		case py::BYTES_ZFILL:
			return py::STR_ZFILL;
		case py::BYTES_EXPANDTABS:
			return py::STR_EXPANDTABS;
		case py::BYTES_REMOVEPREFIX:
			return py::STR_REMOVEPREFIX;
		case py::BYTES_REMOVESUFFIX:
			return py::STR_REMOVESUFFIX;
		default:
			return py::COUNT;
	}
}

bool script::py_bytes_bridge ( machine& m, py which, py_args& given, value& out ) {
	const char* name = py_names [ static_cast < int32_t > ( which ) ];
	const value& self = given.items [ 0 ];
	bool numbers = which == py::BYTES_COUNT || which == py::BYTES_FIND || which == py::BYTES_RFIND || which == py::BYTES_INDEX || which == py::BYTES_RINDEX;
	bool padding = which == py::BYTES_CENTER || which == py::BYTES_LJUST || which == py::BYTES_RJUST;
	value args [ 8 ];
	value named = make_map ( *m.memory );
	py_args bridged;

	if ( given.count > 8 )
		return vm_raise ( m, "TypeError", "too many arguments" );

	args [ 0 ] = py_latin ( m, self.ref->text.chars, self.ref->text.size );

	for ( int32_t i = 1; i < given.count; i++ ) {
		const value& each = given.items [ i ];
		bool wanted = padding ? i == 2 : which == py::BYTES_REPLACE ? i <= 2 : which != py::BYTES_ZFILL && which != py::BYTES_EXPANDTABS && i == 1;

		if ( !wanted && each.type != kind::BYTES ) {
			args [ i ] = each;
			continue;
		}

		if ( each.type == kind::BYTES ) {
			if ( padding && each.ref->text.size != 1 ) {
				base::writer text;

				text.add ( name ).add ( "(): argument 2 must be a byte string of length 1, not a bytes object of length " ).number ( each.ref->text.size );

				return vm_raise ( m, "TypeError", text.get ( ) );
			}

			args [ i ] = py_latin ( m, each.ref->text.chars, each.ref->text.size );
		} else if ( each.type == kind::LIST && each.ref->frozen && ( which == py::BYTES_STARTSWITH || which == py::BYTES_ENDSWITH ) && i == 1 ) {
			args [ i ] = make_list ( *m.memory );
			args [ i ].ref->frozen = true;

			for ( const value& piece : each.ref->items ) {
				if ( piece.type != kind::BYTES ) {
					base::writer text;

					text.add ( "a bytes-like object is required, not '" ).add ( type_name_in ( piece, style::PYTHON ) ).add ( "'" );

					return vm_raise ( m, "TypeError", text.get ( ) );
				}

				args [ i ].ref->items.push ( py_latin ( m, piece.ref->text.chars, piece.ref->text.size ) );
			}
		} else if ( i == 1 && numbers && ( each.type == kind::INT || each.type == kind::BOOL ) ) {
			char byte = 0;

			if ( !py_byte_value ( m, each, byte ) )
				return false;

			args [ i ] = py_latin ( m, &byte, 1 );
		} else if ( each.type != kind::NONE || padding ) {
			base::writer text;

			if ( padding && i == 2 )
				text.add ( name ).add ( "() argument 2 must be a byte string of length 1, not " ).add ( type_name_in ( each, style::PYTHON ) );
			else if ( numbers && i == 1 )
				text.add ( "argument should be integer or bytes-like object, not '" ).add ( type_name_in ( each, style::PYTHON ) ).add ( "'" );
			else
				text.add ( "a bytes-like object is required, not '" ).add ( type_name_in ( each, style::PYTHON ) ).add ( "'" );

			return vm_raise ( m, "TypeError", text.get ( ) );
		} else {
			args [ i ] = each;
		}
	}

	bridged.items = args;
	bridged.count = given.count;

	if ( given.named ) {
		for ( int32_t i = 0; i < given.named->ref->keys.count ( ); i++ ) {
			const value& each = given.named->ref->items [ i ];

			if ( each.type == kind::TEXT ) {
				base::writer text;

				text.add ( "a bytes-like object is required, not 'str'" );

				return vm_raise ( m, "TypeError", text.get ( ) );
			}

			map_put ( *named.ref, given.named->ref->keys [ i ], each.type == kind::BYTES ? py_latin ( m, each.ref->text.chars, each.ref->text.size ) : each );
		}

		bridged.named = &named;
	}

	bool strips = which == py::BYTES_STRIP || which == py::BYTES_LSTRIP || which == py::BYTES_RSTRIP;

	if ( strips && ( bridged.count == 1 || args [ 1 ].type == kind::NONE ) ) {
		args [ 1 ] = make_text ( *m.memory, " \t\n\r\x0b\x0c" );
		bridged.count = 2;
	}

	value result;

	if ( !py_text_method ( m, py_bytes_twin ( which ), bridged, result ) )
		return false;

	if ( ( which == py::BYTES_INDEX || which == py::BYTES_RINDEX ) && result.type == kind::INT && result.whole < 0 )
		return vm_raise ( m, "ValueError", "subsection not found" );

	out = py_from_latin ( m, result, self.ref->frozen );

	return true;
}

bool script::py_bytes_case ( machine& m, py which, const value& self, value& out ) {
	const char* data = self.ref->text.chars;
	int32_t size = self.ref->text.size;
	base::list < char > made;
	bool cased = false;
	bool upper = false;
	bool lower = false;
	bool all = size > 0;
	bool title = true;
	bool before = false;

	for ( int32_t i = 0; i < size; i++ ) {
		char letter = data [ i ];
		bool is_upper = letter >= 'A' && letter <= 'Z';
		bool is_lower = letter >= 'a' && letter <= 'z';
		bool is_digit = letter >= '0' && letter <= '9';
		char flipped = is_upper ? static_cast < char > ( letter + 32 ) : is_lower ? static_cast < char > ( letter - 32 ) : letter;

		upper = upper || is_upper;
		lower = lower || is_lower;
		cased = cased || is_upper || is_lower;

		switch ( which ) {
			case py::BYTES_UPPER:
				made.push ( is_lower ? flipped : letter );
				break;
			case py::BYTES_LOWER:
				made.push ( is_upper ? flipped : letter );
				break;
			case py::BYTES_SWAPCASE:
				made.push ( flipped );
				break;
			case py::BYTES_TITLE:
				made.push ( before ? ( is_upper ? flipped : letter ) : ( is_lower ? flipped : letter ) );
				break;
			case py::BYTES_CAPITALIZE:
				made.push ( i == 0 ? ( is_lower ? flipped : letter ) : ( is_upper ? flipped : letter ) );
				break;
			case py::BYTES_ISALNUM:
				all = all && ( is_upper || is_lower || is_digit );
				break;
			case py::BYTES_ISALPHA:
				all = all && ( is_upper || is_lower );
				break;
			case py::BYTES_ISDIGIT:
				all = all && is_digit;
				break;
			case py::BYTES_ISSPACE:
				all = all && py_bytes_blank ( letter );
				break;
			case py::BYTES_ISASCII:
				all = all && static_cast < uint8_t > ( letter ) < 0x80;
				break;
			case py::BYTES_ISTITLE:
				if ( ( is_upper && before ) || ( is_lower && !before ) )
					title = false;

				break;
			default:
				break;
		}

		before = is_upper || is_lower;
	}

	switch ( which ) {
		case py::BYTES_ISALNUM:
		case py::BYTES_ISALPHA:
		case py::BYTES_ISDIGIT:
		case py::BYTES_ISSPACE:
			out = make_bool ( all );
			return true;
		case py::BYTES_ISASCII:
			out = make_bool ( size == 0 || all );
			return true;
		case py::BYTES_ISLOWER:
			out = make_bool ( lower && !upper );
			return true;
		case py::BYTES_ISUPPER:
			out = make_bool ( upper && !lower );
			return true;
		case py::BYTES_ISTITLE:
			out = make_bool ( title && cased );
			return true;
		default:
			out = make_bytes ( *m.memory, made.data ( ), made.count ( ), self.ref->frozen );
			return true;
	}
}

bool script::py_bytes_split_blank ( machine& m, py which, py_args& given, value& out ) {
	const value& self = given.items [ 0 ];
	const char* data = self.ref->text.chars;
	int32_t size = self.ref->text.size;
	value limit = given.count > 2 ? given.items [ 2 ] : py_keyword ( given, "maxsplit" );
	int64_t most = !vm_is_missing ( limit ) && limit.type == kind::INT ? limit.whole : -1;
	base::list < value > pieces;

	if ( which == py::BYTES_SPLIT ) {
		int32_t at = 0;

		while ( at < size ) {
			while ( at < size && py_bytes_blank ( data [ at ] ) )
				at++;

			if ( at >= size )
				break;

			if ( most >= 0 && pieces.count ( ) >= most ) {
				int32_t end = size;

				pieces.push ( make_bytes ( *m.memory, data + at, end - at, self.ref->frozen ) );
				break;
			}

			int32_t start = at;

			while ( at < size && !py_bytes_blank ( data [ at ] ) )
				at++;

			pieces.push ( make_bytes ( *m.memory, data + start, at - start, self.ref->frozen ) );
		}
	} else {
		int32_t at = size;
		base::list < value > backward;

		while ( at > 0 ) {
			while ( at > 0 && py_bytes_blank ( data [ at - 1 ] ) )
				at--;

			if ( at <= 0 )
				break;

			if ( most >= 0 && backward.count ( ) >= most ) {
				backward.push ( make_bytes ( *m.memory, data, at, self.ref->frozen ) );
				break;
			}

			int32_t end = at;

			while ( at > 0 && !py_bytes_blank ( data [ at - 1 ] ) )
				at--;

			backward.push ( make_bytes ( *m.memory, data + at, end - at, self.ref->frozen ) );
		}

		for ( int32_t i = backward.count ( ) - 1; i >= 0; i-- )
			pieces.push ( backward [ i ] );
	}

	out = make_list ( *m.memory );
	out.ref->items = pieces;

	return true;
}

bool script::py_bytes_lines ( machine& m, py_args& given, value& out ) {
	const value& self = given.items [ 0 ];
	const char* data = self.ref->text.chars;
	int32_t size = self.ref->text.size;
	value keep = given.count > 1 ? given.items [ 1 ] : py_keyword ( given, "keepends" );
	bool keeps = !vm_is_missing ( keep ) && truthy ( keep );
	int32_t start = 0;

	out = make_list ( *m.memory );

	for ( int32_t at = 0; at < size; ) {
		if ( data [ at ] == '\n' || data [ at ] == '\r' ) {
			int32_t mark = data [ at ] == '\r' && at + 1 < size && data [ at + 1 ] == '\n' ? 2 : 1;

			out.ref->items.push ( make_bytes ( *m.memory, data + start, at - start + ( keeps ? mark : 0 ), self.ref->frozen ) );
			at += mark;
			start = at;
			continue;
		}

		at++;
	}

	if ( start < size )
		out.ref->items.push ( make_bytes ( *m.memory, data + start, size - start, self.ref->frozen ) );

	return true;
}

bool script::py_bytes_change ( machine& m, py which, py_args& given, value& out ) {
	value& self = given.items [ 0 ];
	base::list < char > data;

	for ( int32_t i = 0; i < self.ref->text.size; i++ )
		data.push ( self.ref->text.chars [ i ] );

	out = make_none ( );

	switch ( which ) {
		case py::BYTES_APPEND: {
			char byte = 0;

			if ( !py_need ( m, "append", given, 2, 2 ) || !py_byte_value ( m, given.items [ 1 ], byte ) )
				return false;

			data.push ( byte );
			break;
		}
		case py::BYTES_EXTEND: {
			base::list < char > more;

			if ( !py_need ( m, "extend", given, 2, 2 ) )
				return false;

			if ( given.items [ 1 ].type == kind::TEXT )
				return vm_raise ( m, "TypeError", "expected iterable of integers; got: 'str'" );

			if ( given.items [ 1 ].type == kind::INT ) {
				base::writer text;

				text.add ( "can't extend bytearray with int" );

				return vm_raise ( m, "TypeError", text.get ( ) );
			}

			if ( !py_bytes_fill ( m, given.items [ 1 ], more ) )
				return false;

			for ( char each : more )
				data.push ( each );

			break;
		}
		case py::BYTES_INSERT: {
			char byte = 0;

			if ( !py_need ( m, "insert", given, 3, 3 ) || !py_byte_value ( m, given.items [ 2 ], byte ) )
				return false;

			if ( given.items [ 1 ].type != kind::INT ) {
				base::writer text;

				text.add ( "'" ).add ( type_name_in ( given.items [ 1 ], style::PYTHON ) ).add ( "' object cannot be interpreted as an integer" );

				return vm_raise ( m, "TypeError", text.get ( ) );
			}

			int64_t at = given.items [ 1 ].whole;

			at = at < 0 ? at + data.count ( ) : at;
			at = at < 0 ? 0 : at > data.count ( ) ? data.count ( ) : at;
			data.push ( 0 );

			for ( int32_t i = data.count ( ) - 1; i > at; i-- )
				data [ i ] = data [ i - 1 ];

			data [ static_cast < int32_t > ( at ) ] = byte;
			break;
		}
		case py::BYTES_POP: {
			if ( !py_need ( m, "pop", given, 1, 2 ) )
				return false;

			if ( data.empty ( ) )
				return vm_raise ( m, "IndexError", "pop from empty bytearray" );

			int64_t at = given.count > 1 && given.items [ 1 ].type == kind::INT ? given.items [ 1 ].whole : -1;

			at = at < 0 ? at + data.count ( ) : at;

			if ( at < 0 || at >= data.count ( ) )
				return vm_raise ( m, "IndexError", "pop index out of range" );

			out = make_int ( static_cast < uint8_t > ( data [ static_cast < int32_t > ( at ) ] ) );
			data.remove_at ( static_cast < int32_t > ( at ) );
			break;
		}
		case py::BYTES_REMOVE: {
			char byte = 0;
			int32_t found = -1;

			if ( !py_need ( m, "remove", given, 2, 2 ) || !py_byte_value ( m, given.items [ 1 ], byte ) )
				return false;

			for ( int32_t i = 0; i < data.count ( ) && found < 0; i++ )
				if ( data [ i ] == byte )
					found = i;

			if ( found < 0 )
				return vm_raise ( m, "ValueError", "value not found in bytearray" );

			data.remove_at ( found );
			break;
		}
		case py::BYTES_REVERSE:
			for ( int32_t i = 0; i < data.count ( ) / 2; i++ ) {
				char swap = data [ i ];

				data [ i ] = data [ data.count ( ) - 1 - i ];
				data [ data.count ( ) - 1 - i ] = swap;
			}

			break;
		case py::BYTES_CLEAR:
			data.clear ( );
			break;
		case py::BYTES_COPY:
			out = make_bytes ( *m.memory, data.data ( ), data.count ( ), false );
			return true;
		default:
			return vm_fail ( m, "unknown bytearray method" );
	}

	self.ref->text.set ( data.data ( ), data.count ( ) );

	return true;
}

bool script::py_bytes_hex ( machine& m, py_args& given, value& out ) {
	const value& self = given.items [ 0 ];
	value separator = given.count > 1 ? given.items [ 1 ] : py_keyword ( given, "sep" );
	value grouping = given.count > 2 ? given.items [ 2 ] : py_keyword ( given, "bytes_per_sep" );
	int64_t group = !vm_is_missing ( grouping ) && grouping.type == kind::INT ? grouping.whole : 1;
	char mark = 0;
	int32_t size = self.ref->text.size;
	base::writer text;

	if ( !vm_is_missing ( separator ) && separator.type != kind::NONE ) {
		if ( ( separator.type != kind::TEXT && separator.type != kind::BYTES ) || separator.ref->text.size != 1 )
			return vm_raise ( m, "ValueError", "sep must be length 1." );

		mark = separator.ref->text.chars [ 0 ];
	}

	for ( int32_t i = 0; i < size; i++ ) {
		if ( mark && i > 0 && group != 0 ) {
			int64_t span = group < 0 ? -group : group;
			bool cut = group > 0 ? ( size - i ) % span == 0 : i % span == 0;

			if ( cut )
				text.letter ( mark );
		}

		text.hex ( static_cast < uint8_t > ( self.ref->text.chars [ i ] ), 2 );
	}

	out = make_text ( *m.memory, text.size ( ) ? text.get ( ) : "", text.size ( ) );

	return true;
}

bool script::py_bytes_from_hex ( machine& m, py_args& given, value& out ) {
	int32_t first = given.unbound ? 0 : 1;
	bool frozen = given.unbound ? !( given.label && base::starts ( given.label, "bytearray" ) ) : given.items [ 0 ].ref->frozen;
	base::list < char > data;

	if ( given.count - first != 1 ) {
		base::writer text;

		text.add ( "fromhex() takes exactly one argument (" ).number ( given.count - first ).add ( " given)" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	const value& source = given.items [ first ];

	if ( source.type != kind::TEXT && source.type != kind::BYTES ) {
		base::writer text;

		text.add ( "fromhex() argument must be str or bytes-like, not " ).add ( type_name_in ( source, style::PYTHON ) );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	const char* text = source.ref->text.chars;
	int32_t size = source.ref->text.size;

	for ( int32_t at = 0; at < size; ) {
		if ( py_bytes_blank ( text [ at ] ) ) {
			at++;
			continue;
		}

		int32_t digits [ 2 ] = { -1, -1 };

		for ( int32_t k = 0; k < 2; k++ ) {
			char letter = at + k < size ? text [ at + k ] : 0;

			digits [ k ] = letter >= '0' && letter <= '9' ? letter - '0' : letter >= 'a' && letter <= 'f' ? letter - 'a' + 10 : letter >= 'A' && letter <= 'F' ? letter - 'A' + 10 : -1;

			if ( digits [ k ] < 0 ) {
				base::writer message;

				message.add ( "non-hexadecimal number found in fromhex() arg at position " ).number ( at + k );

				return vm_raise ( m, "ValueError", message.get ( ) );
			}
		}

		data.push ( static_cast < char > ( digits [ 0 ] * 16 + digits [ 1 ] ) );
		at += 2;
	}

	out = make_bytes ( *m.memory, data.data ( ), data.count ( ), frozen );

	return true;
}

bool script::py_bytes_join ( machine& m, py_args& given, value& out ) {
	const value& self = given.items [ 0 ];
	base::list < value > items;
	base::list < char > data;

	if ( !py_need ( m, "join", given, 2, 2 ) || !py_iterate ( m, given.items [ 1 ], items ) )
		return false;

	for ( int32_t i = 0; i < items.count ( ); i++ ) {
		if ( items [ i ].type != kind::BYTES ) {
			base::writer text;

			text.add ( "sequence item " ).number ( i ).add ( ": expected a bytes-like object, " ).add ( type_name_in ( items [ i ], style::PYTHON ) ).add ( " found" );

			return vm_raise ( m, "TypeError", text.get ( ) );
		}

		if ( i > 0 )
			for ( int32_t k = 0; k < self.ref->text.size; k++ )
				data.push ( self.ref->text.chars [ k ] );

		for ( int32_t k = 0; k < items [ i ].ref->text.size; k++ )
			data.push ( items [ i ].ref->text.chars [ k ] );
	}

	out = make_bytes ( *m.memory, data.data ( ), data.count ( ), self.ref->frozen );

	return true;
}

bool script::py_bytes_translate ( machine& m, py which, py_args& given, value& out ) {
	if ( which == py::BYTES_MAKETRANS ) {
		int32_t first = given.unbound ? 0 : 1;

		if ( given.count - first != 2 ) {
			base::writer text;

			text.add ( "maketrans expected 2 arguments, got " ).number ( given.count - first );

			return vm_raise ( m, "TypeError", text.get ( ) );
		}

		const value& from = given.items [ first ];
		const value& to = given.items [ first + 1 ];

		if ( from.type != kind::BYTES || to.type != kind::BYTES ) {
			base::writer text;

			text.add ( "a bytes-like object is required, not '" ).add ( type_name_in ( from.type != kind::BYTES ? from : to, style::PYTHON ) ).add ( "'" );

			return vm_raise ( m, "TypeError", text.get ( ) );
		}

		if ( from.ref->text.size != to.ref->text.size )
			return vm_raise ( m, "ValueError", "maketrans arguments must have same length" );

		char table [ 256 ];

		for ( int32_t i = 0; i < 256; i++ )
			table [ i ] = static_cast < char > ( i );

		for ( int32_t i = 0; i < from.ref->text.size; i++ )
			table [ static_cast < uint8_t > ( from.ref->text.chars [ i ] ) ] = to.ref->text.chars [ i ];

		out = make_bytes ( *m.memory, table, 256, true );

		return true;
	}

	const value& self = given.items [ 0 ];
	value table = given.count > 1 ? given.items [ 1 ] : make_none ( );
	value removed = given.count > 2 ? given.items [ 2 ] : py_keyword ( given, "delete" );
	bool drop [ 256 ] = { };
	base::list < char > data;

	if ( table.type != kind::NONE && ( table.type != kind::BYTES || table.ref->text.size != 256 ) )
		return vm_raise ( m, "ValueError", "translation table must be 256 characters long" );

	if ( !vm_is_missing ( removed ) && removed.type == kind::BYTES )
		for ( int32_t i = 0; i < removed.ref->text.size; i++ )
			drop [ static_cast < uint8_t > ( removed.ref->text.chars [ i ] ) ] = true;

	for ( int32_t i = 0; i < self.ref->text.size; i++ ) {
		uint8_t byte = static_cast < uint8_t > ( self.ref->text.chars [ i ] );

		if ( !drop [ byte ] )
			data.push ( table.type == kind::NONE ? static_cast < char > ( byte ) : table.ref->text.chars [ byte ] );
	}

	out = make_bytes ( *m.memory, data.data ( ), data.count ( ), self.ref->frozen );

	return true;
}

bool script::py_bytes_coded ( machine& m, py which, py_args& given, value& out ) {
	const value& self = given.items [ 0 ];
	value encoding = given.count > 1 ? given.items [ 1 ] : py_keyword ( given, "encoding" );
	value errors = given.count > 2 ? given.items [ 2 ] : py_keyword ( given, "errors" );
	const char* code = !vm_is_missing ( encoding ) && encoding.type == kind::TEXT ? encoding.ref->text.get ( ) : "utf-8";
	const char* handling = !vm_is_missing ( errors ) && errors.type == kind::TEXT ? errors.ref->text.get ( ) : "strict";
	base::list < char > data;

	for ( int32_t i = 1; i < given.count; i++ ) {
		if ( given.items [ i ].type != kind::TEXT ) {
			base::writer text;

			text.add ( which == py::STR_ENCODE ? "encode" : "decode" ).add ( "() argument '" ).add ( i == 1 ? "encoding" : "errors" ).add ( "' must be str, not " ).add ( type_name_in ( given.items [ i ], style::PYTHON ) );

			return vm_raise ( m, "TypeError", text.get ( ) );
		}
	}

	if ( which == py::STR_ENCODE ) {
		if ( !py_encode ( m, self, code, handling, data ) )
			return false;

		out = make_bytes ( *m.memory, data.data ( ), data.count ( ), true );

		return true;
	}

	if ( !py_decode ( m, self.ref->text.chars, self.ref->text.size, code, handling, data ) )
		return false;

	out = make_text ( *m.memory, data.data ( ), data.count ( ) );

	return true;
}

bool script::py_bytes_method ( machine& m, py which, py_args& given, value& out ) {
	if ( which == py::BYTES_FROMHEX )
		return py_bytes_from_hex ( m, given, out );

	if ( which == py::BYTES_MAKETRANS )
		return py_bytes_translate ( m, which, given, out );

	if ( given.count < 1 || ( which == py::STR_ENCODE ? given.items [ 0 ].type != kind::TEXT : given.items [ 0 ].type != kind::BYTES ) ) {
		base::writer text;

		text.add ( "descriptor '" ).add ( py_names [ static_cast < int32_t > ( which ) ] ).add ( "' needs an argument" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	switch ( which ) {
		case py::STR_ENCODE:
		case py::BYTES_DECODE:
			return py_bytes_coded ( m, which, given, out );
		case py::BYTES_HEX:
			return py_bytes_hex ( m, given, out );
		case py::BYTES_JOIN:
			return py_bytes_join ( m, given, out );
		case py::BYTES_TRANSLATE:
			return py_bytes_translate ( m, which, given, out );
		case py::BYTES_SPLITLINES:
			return py_bytes_lines ( m, given, out );
		case py::BYTES_SPLIT:
		case py::BYTES_RSPLIT: {
			value sep = given.count > 1 ? given.items [ 1 ] : py_keyword ( given, "sep" );

			if ( vm_is_missing ( sep ) || sep.type == kind::NONE )
				return py_bytes_split_blank ( m, which, given, out );

			return py_bytes_bridge ( m, which, given, out );
		}
		case py::BYTES_UPPER:
		case py::BYTES_LOWER:
		case py::BYTES_SWAPCASE:
		case py::BYTES_TITLE:
		case py::BYTES_CAPITALIZE:
		case py::BYTES_ISALNUM:
		case py::BYTES_ISALPHA:
		case py::BYTES_ISASCII:
		case py::BYTES_ISDIGIT:
		case py::BYTES_ISLOWER:
		case py::BYTES_ISSPACE:
		case py::BYTES_ISTITLE:
		case py::BYTES_ISUPPER:
			if ( given.count != 1 ) {
				base::writer text;

				text.add ( py_names [ static_cast < int32_t > ( which ) ] ).add ( "() takes no arguments (" ).number ( given.count - 1 ).add ( " given)" );

				return vm_raise ( m, "TypeError", text.get ( ) );
			}

			return py_bytes_case ( m, which, given.items [ 0 ], out );
		case py::BYTES_APPEND:
		case py::BYTES_EXTEND:
		case py::BYTES_INSERT:
		case py::BYTES_POP:
		case py::BYTES_REMOVE:
		case py::BYTES_REVERSE:
		case py::BYTES_CLEAR:
		case py::BYTES_COPY:
			return py_bytes_change ( m, which, given, out );
		default:
			return py_bytes_bridge ( m, which, given, out );
	}
}

bool script::py_bytes_index ( machine& m, const value& from, const value& key, value& out ) {
	if ( key.type != kind::INT && key.type != kind::BOOL ) {
		base::writer text;

		text.add ( from.ref->frozen ? "byte" : "bytearray" ).add ( " indices must be integers or slices, not " ).add ( type_name_in ( key, style::PYTHON ) );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	int64_t size = from.ref->text.size;
	int64_t place = key.type == kind::BOOL ? ( key.flag ? 1 : 0 ) : key.whole;
	int64_t at = place < 0 ? place + size : place;

	if ( at < 0 || at >= size )
		return vm_raise ( m, "IndexError", from.ref->frozen ? "index out of range" : "bytearray index out of range" );

	out = make_int ( static_cast < uint8_t > ( from.ref->text.chars [ at ] ) );

	return true;
}

bool script::py_bytes_store ( machine& m, value& into, const value& key, const value& item ) {
	if ( into.ref->frozen )
		return vm_raise ( m, "TypeError", "'bytes' object does not support item assignment" );

	if ( key.type != kind::INT && key.type != kind::BOOL ) {
		base::writer text;

		text.add ( "bytearray indices must be integers or slices, not " ).add ( type_name_in ( key, style::PYTHON ) );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	int64_t size = into.ref->text.size;
	int64_t place = key.type == kind::BOOL ? ( key.flag ? 1 : 0 ) : key.whole;
	int64_t at = place < 0 ? place + size : place;
	char byte = 0;

	if ( at < 0 || at >= size )
		return vm_raise ( m, "IndexError", "bytearray index out of range" );

	if ( !py_byte_value ( m, item, byte ) )
		return false;

	into.ref->text.chars [ at ] = byte;

	return true;
}

bool script::py_bytes_contains ( machine& m, const value& where, const value& item, bool& out ) {
	const char* data = where.ref->text.chars;
	int32_t size = where.ref->text.size;

	out = false;

	if ( item.type == kind::INT || item.type == kind::BOOL ) {
		char byte = 0;

		if ( !py_byte_value ( m, item, byte ) )
			return false;

		for ( int32_t i = 0; i < size && !out; i++ )
			out = data [ i ] == byte;

		return true;
	}

	if ( item.type != kind::BYTES ) {
		base::writer text;

		text.add ( "a bytes-like object is required, not '" ).add ( type_name_in ( item, style::PYTHON ) ).add ( "'" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	int32_t want = item.ref->text.size;

	for ( int32_t i = 0; i + want <= size && !out; i++ ) {
		bool same_here = true;

		for ( int32_t k = 0; k < want && same_here; k++ )
			same_here = data [ i + k ] == item.ref->text.chars [ k ];

		out = same_here;
	}

	return true;
}

bool script::py_bytes_binary ( machine& m, op how, const value& a, const value& b, value& out, bool& handled ) {
	handled = false;

	if ( a.type != kind::BYTES && b.type != kind::BYTES )
		return true;

	if ( how == op::ADD && a.type == kind::BYTES ) {
		handled = true;

		if ( b.type != kind::BYTES ) {
			base::writer text;

			text.add ( "can't concat " ).add ( type_name_in ( b, style::PYTHON ) ).add ( " to " ).add ( type_name_in ( a, style::PYTHON ) );

			return vm_raise ( m, "TypeError", text.get ( ) );
		}

		base::list < char > data;

		for ( int32_t i = 0; i < a.ref->text.size; i++ )
			data.push ( a.ref->text.chars [ i ] );

		for ( int32_t i = 0; i < b.ref->text.size; i++ )
			data.push ( b.ref->text.chars [ i ] );

		out = make_bytes ( *m.memory, data.data ( ), data.count ( ), a.ref->frozen );

		return true;
	}

	if ( how == op::MULTIPLY && ( ( a.type == kind::BYTES && ( b.type == kind::INT || b.type == kind::BOOL ) ) || ( b.type == kind::BYTES && ( a.type == kind::INT || a.type == kind::BOOL ) ) ) ) {
		const value& source = a.type == kind::BYTES ? a : b;
		const value& times = a.type == kind::BYTES ? b : a;
		int64_t count = times.type == kind::BOOL ? ( times.flag ? 1 : 0 ) : times.whole;
		base::list < char > data;

		handled = true;

		for ( int64_t k = 0; k < count; k++ )
			for ( int32_t i = 0; i < source.ref->text.size; i++ )
				data.push ( source.ref->text.chars [ i ] );

		out = make_bytes ( *m.memory, data.data ( ), data.count ( ), source.ref->frozen );

		return true;
	}

	bool order = how == op::LESS || how == op::LESS_EQUAL || how == op::GREATER || how == op::GREATER_EQUAL;

	if ( order && a.type == kind::BYTES && b.type == kind::BYTES ) {
		int32_t shared = a.ref->text.size < b.ref->text.size ? a.ref->text.size : b.ref->text.size;
		int32_t compared = 0;

		handled = true;

		for ( int32_t i = 0; i < shared && compared == 0; i++ ) {
			uint8_t left = static_cast < uint8_t > ( a.ref->text.chars [ i ] );
			uint8_t right = static_cast < uint8_t > ( b.ref->text.chars [ i ] );

			compared = left < right ? -1 : left > right ? 1 : 0;
		}

		if ( compared == 0 )
			compared = a.ref->text.size < b.ref->text.size ? -1 : a.ref->text.size > b.ref->text.size ? 1 : 0;

		out = make_bool ( how == op::LESS ? compared < 0 : how == op::LESS_EQUAL ? compared <= 0 : how == op::GREATER ? compared > 0 : compared >= 0 );

		return true;
	}

	if ( how == op::REMAINDER && a.type == kind::BYTES ) {
		value pattern = py_latin ( m, a.ref->text.chars, a.ref->text.size );
		value given = b;
		value result;

		handled = true;

		if ( b.type == kind::BYTES ) {
			given = py_latin ( m, b.ref->text.chars, b.ref->text.size );
		} else if ( b.type == kind::LIST && b.ref->frozen ) {
			given = make_list ( *m.memory );
			given.ref->frozen = true;

			for ( const value& each : b.ref->items )
				given.ref->items.push ( each.type == kind::BYTES ? py_latin ( m, each.ref->text.chars, each.ref->text.size ) : each );
		}

		if ( !py_percent ( m, pattern, given, result ) )
			return false;

		out = py_from_latin ( m, result, a.ref->frozen );

		return true;
	}

	return true;
}