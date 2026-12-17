#include "script/py_lexer/py_lexer.h"
#include "base/bigint/bigint.h"
#include "base/strings/strings.h"
#include "base/unicode_names/unicode_names.h"

const char* const script::py_marks [ py_mark_count ] = { "**=", "//=", ">>=", "<<=", "...", "**", "//", "<<", ">>", "<=", ">=", "==", "!=", "->", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", ":=", "+", "-", "*", "/", "%", "@", "&", "|", "^", "~", "<", ">", "(", ")", "[", "]", "{", "}", ",", ":", ".", ";", "=", "!" };

bool script::py_name_letter ( char one ) {
	return ( one >= 'a' && one <= 'z' ) || ( one >= 'A' && one <= 'Z' ) || ( one >= '0' && one <= '9' ) || one == '_' || static_cast < uint8_t > ( one ) >= 0x80;
}

bool script::py_string_start ( const py_lexer& from, int32_t& prefix, bool& raw, bool& format ) {
	prefix = 0;
	raw = false;
	format = false;

	for ( int32_t i = 0; i < 3; i++ ) {
		char one = lexer_peek ( from.at, i );

		if ( one == '"' || one == '\'' ) {
			prefix = i;

			return true;
		}

		if ( one == 'r' || one == 'R' )
			raw = true;
		else if ( one == 'f' || one == 'F' )
			format = true;
		else if ( one != 'b' && one != 'B' && one != 'u' && one != 'U' )
			return false;
	}

	return false;
}

void script::py_escape_error ( base::writer& error, const token& at, int32_t first, int32_t last, const char* why ) {
	error.number ( at.line ).add ( ":" ).number ( at.column ).add ( ": SyntaxError: (unicode error) 'unicodeescape' codec can't decode bytes in position " ).number ( first ).add ( "-" ).number ( last ).add ( ": " ).add ( why );
}

void script::py_push_code ( uint32_t code, base::list < char >& out ) {
	char bytes [ 4 ];
	int32_t size = base::put_code ( code, bytes );

	for ( int32_t i = 0; i < size; i++ )
		out.push ( bytes [ i ] );
}

bool script::py_read_string ( py_lexer& from, token& out, base::writer& error ) {
	int32_t prefix = 0;
	bool raw = false;
	bool format = false;

	py_string_start ( from, prefix, raw, format );

	bool binary = false;

	for ( int32_t i = 0; i < prefix; i++ ) {
		binary = binary || lexer_peek ( from.at, 0 ) == 'b' || lexer_peek ( from.at, 0 ) == 'B';
		lexer_step ( from.at );
	}

	char quote = lexer_peek ( from.at, 0 );
	bool triple = lexer_peek ( from.at, 1 ) == quote && lexer_peek ( from.at, 2 ) == quote;
	base::list < char > data;
	int32_t spot = 0;

	for ( int32_t i = 0; i < ( triple ? 3 : 1 ); i++ )
		lexer_step ( from.at );

	for ( ;; ) {
		char one = lexer_peek ( from.at, 0 );

		if ( !one || ( one == '\n' && !triple ) ) {
			error.number ( out.line ).add ( ":" ).number ( out.column ).add ( triple ? ": SyntaxError: unterminated triple-quoted string literal" : ": SyntaxError: unterminated string literal" );

			return false;
		}

		if ( one == quote && ( !triple || ( lexer_peek ( from.at, 1 ) == quote && lexer_peek ( from.at, 2 ) == quote ) ) ) {
			for ( int32_t i = 0; i < ( triple ? 3 : 1 ); i++ )
				lexer_step ( from.at );

			break;
		}

		if ( one == '\\' && raw && lexer_peek ( from.at, 1 ) && ( lexer_peek ( from.at, 1 ) != '\n' || triple ) ) {
			data.push ( one );
			lexer_step ( from.at );
			data.push ( lexer_peek ( from.at, 0 ) );
			lexer_step ( from.at );

			continue;
		}

		if ( one == '\\' && !raw ) {
			char next = lexer_peek ( from.at, 1 );
			int32_t start = spot;

			lexer_step ( from.at );

			if ( next == '\n' ) {
				lexer_step ( from.at );
				spot += 2;

				continue;
			}

			if ( next >= '0' && next <= '7' ) {
				uint32_t code = 0;
				int32_t read = 0;

				for ( ; read < 3 && lexer_peek ( from.at, 0 ) >= '0' && lexer_peek ( from.at, 0 ) <= '7'; read++ ) {
					code = code * 8 + static_cast < uint32_t > ( lexer_peek ( from.at, 0 ) - '0' );
					lexer_step ( from.at );
				}

				spot += 1 + read;

				if ( binary )
					data.push ( static_cast < char > ( code & 0xFF ) );
				else
					py_push_code ( code, data );

				continue;
			}

			if ( binary && ( next == 'u' || next == 'U' || next == 'N' ) ) {
				data.push ( '\\' );
				spot++;

				continue;
			}

			if ( next == 'N' ) {
				int32_t scanned = 0;
				bool braced = lexer_peek ( from.at, 1 ) == '{';
				char probe = braced ? lexer_peek ( from.at, 2 ) : 0;

				while ( braced && probe && probe != '}' && probe != quote && ( probe != '\n' || triple ) ) {
					scanned++;
					probe = lexer_peek ( from.at, 2 + scanned );
				}

				if ( !braced || probe != '}' || scanned == 0 ) {
					py_escape_error ( error, out, start, braced ? start + 2 + scanned : start + 1, "malformed \\N character escape" );

					return false;
				}

				base::writer name;
				uint32_t codes [ base::unicode_name_sequence_longest ];

				for ( int32_t k = 0; k < scanned; k++ )
					name.letter ( lexer_peek ( from.at, 2 + k ) );

				if ( base::unicode_lookup ( name.get ( ), name.size ( ), true, false, codes ) != 1 ) {
					py_escape_error ( error, out, start, start + 3 + scanned, "unknown Unicode character name" );

					return false;
				}

				for ( int32_t k = 0; k < scanned + 3; k++ )
					lexer_step ( from.at );

				py_push_code ( codes [ 0 ], data );
				spot += 4 + scanned;

				continue;
			}

			if ( next == 'x' || next == 'u' || next == 'U' ) {
				int32_t digits = next == 'x' ? 2 : next == 'u' ? 4 : 8;
				uint32_t code = 0;

				lexer_step ( from.at );

				for ( int32_t i = 0; i < digits; i++ ) {
					char hex = lexer_peek ( from.at, 0 );
					int32_t digit = hex >= '0' && hex <= '9' ? hex - '0' : hex >= 'a' && hex <= 'f' ? hex - 'a' + 10 : hex >= 'A' && hex <= 'F' ? hex - 'A' + 10 : -1;

					if ( digit < 0 ) {
						if ( binary )
							error.number ( from.at.line ).add ( ":" ).number ( from.at.column ).add ( ": SyntaxError: (value error) invalid \\x escape at position " ).number ( data.count ( ) );
						else
							py_escape_error ( error, out, start, start + 1 + i, next == 'x' ? "truncated \\xXX escape" : next == 'u' ? "truncated \\uXXXX escape" : "truncated \\UXXXXXXXX escape" );

						return false;
					}

					code = code * 16 + static_cast < uint32_t > ( digit );
					lexer_step ( from.at );
				}

				if ( code > 0x10ffff ) {
					py_escape_error ( error, out, start, start + 1 + digits, "illegal Unicode character" );

					return false;
				}

				spot += 2 + digits;

				if ( binary )
					data.push ( static_cast < char > ( code ) );
				else
					py_push_code ( code, data );

				continue;
			}

			const char from_letters [ 10 ] = { 'n', 't', 'r', '\\', '\'', '"', 'a', 'b', 'f', 'v' };
			const char to_letters [ 10 ] = { '\n', '\t', '\r', '\\', '\'', '"', 7, 8, 12, 11 };
			bool known = false;

			for ( int32_t i = 0; i < 10 && !known; i++ ) {
				if ( next == from_letters [ i ] ) {
					data.push ( to_letters [ i ] );
					known = true;
				}
			}

			if ( !known ) {
				data.push ( '\\' );
				data.push ( next );
			}

			spot += static_cast < uint8_t > ( next ) >= 0x80 ? 16 : 2;
			lexer_step ( from.at );

			continue;
		}

		if ( binary && static_cast < uint8_t > ( one ) >= 0x80 ) {
			error.number ( out.line ).add ( ":" ).number ( out.column ).add ( ": SyntaxError: bytes can only contain ASCII literal characters" );

			return false;
		}

		data.push ( one );
		spot += static_cast < uint8_t > ( one ) < 0x80 ? 1 : static_cast < uint8_t > ( one ) >= 0xc0 ? 10 : 0;

		lexer_step ( from.at );
	}

	out.kind = format ? token_kind::FORMAT : token_kind::TEXT;
	out.whole = binary ? 1 : 0;
	out.text = base::text ( data.data ( ), data.count ( ) );

	return true;
}

bool script::py_read_number ( py_lexer& from, token& out, base::writer& error ) {
	char second = lexer_peek ( from.at, 1 );

	if ( lexer_peek ( from.at, 0 ) == '0' && ( second == 'x' || second == 'X' || second == 'o' || second == 'O' || second == 'b' || second == 'B' ) ) {
		int32_t radix = second == 'x' || second == 'X' ? 16 : second == 'o' || second == 'O' ? 8 : 2;
		uint64_t made = 0;
		int32_t count = 0;
		bool spilled = false;
		base::writer raw;

		lexer_step ( from.at );
		lexer_step ( from.at );

		for ( ;; ) {
			char one = lexer_peek ( from.at, 0 );
			int32_t digit = one >= '0' && one <= '9' ? one - '0' : one >= 'a' && one <= 'f' ? one - 'a' + 10 : one >= 'A' && one <= 'F' ? one - 'A' + 10 : one == '_' ? -2 : -1;

			if ( digit == -1 || digit >= radix )
				break;

			lexer_step ( from.at );

			if ( digit == -2 )
				continue;

			raw.letter ( one );

			if ( made > ( 0x7fffffffffffffffull - static_cast < uint64_t > ( digit ) ) / static_cast < uint64_t > ( radix ) )
				spilled = true;

			made = made * static_cast < uint64_t > ( radix ) + static_cast < uint64_t > ( digit );
			count++;
		}

		if ( count == 0 ) {
			error.number ( out.line ).add ( ":" ).number ( out.column ).add ( ": SyntaxError: invalid number literal" );

			return false;
		}

		out.kind = token_kind::INT;
		out.whole = static_cast < int64_t > ( made );

		if ( spilled ) {
			bool negative = false;
			base::limbs digits;
			base::writer decimal;

			base::big_parse ( raw.get ( ), radix, negative, digits );
			base::big_write ( false, digits, decimal );
			out.whole = 0;
			out.text = base::text ( decimal.get ( ) );
		}

		return true;
	}

	base::writer digits;
	bool real = false;

	for ( ;; ) {
		char one = lexer_peek ( from.at, 0 );

		if ( one >= '0' && one <= '9' ) {
			digits.letter ( one );
		} else if ( one == '.' && !real && !( lexer_peek ( from.at, 1 ) == '.' ) ) {
			real = true;
			digits.letter ( one );
		} else if ( ( one == 'e' || one == 'E' ) && ( ( lexer_peek ( from.at, 1 ) >= '0' && lexer_peek ( from.at, 1 ) <= '9' ) || ( ( lexer_peek ( from.at, 1 ) == '-' || lexer_peek ( from.at, 1 ) == '+' ) && lexer_peek ( from.at, 2 ) >= '0' && lexer_peek ( from.at, 2 ) <= '9' ) ) ) {
			real = true;
			digits.letter ( one );
			lexer_step ( from.at );
			digits.letter ( lexer_peek ( from.at, 0 ) );
		} else if ( one != '_' ) {
			break;
		}

		lexer_step ( from.at );
	}

	if ( lexer_peek ( from.at, 0 ) == 'j' || lexer_peek ( from.at, 0 ) == 'J' ) {
		error.number ( out.line ).add ( ":" ).number ( out.column ).add ( ": SyntaxError: complex numbers are not supported" );

		return false;
	}

	if ( real ) {
		out.kind = token_kind::REAL;

		if ( digits.size ( ) == 1 )
			digits.add ( "0" );

		return base::parse_number ( digits.get ( ), out.real );
	}

	out.kind = token_kind::INT;

	if ( !base::parse_whole_checked ( digits.get ( ), out.whole ) ) {
		out.whole = 0;
		out.text = base::text ( digits.get ( ) );
	}

	return true;
}

bool script::py_indent ( py_lexer& from, base::list < token >& out, base::writer& error ) {
	for ( ;; ) {
		int32_t width = 0;

		while ( lexer_peek ( from.at, 0 ) == ' ' || lexer_peek ( from.at, 0 ) == '\t' || lexer_peek ( from.at, 0 ) == '\f' ) {
			width = lexer_peek ( from.at, 0 ) == '\t' ? ( width / 8 + 1 ) * 8 : width + 1;
			lexer_step ( from.at );
		}

		char one = lexer_peek ( from.at, 0 );

		if ( one == '#' ) {
			while ( lexer_peek ( from.at, 0 ) && lexer_peek ( from.at, 0 ) != '\n' )
				lexer_step ( from.at );

			one = lexer_peek ( from.at, 0 );
		}

		if ( one == '\r' ) {
			lexer_step ( from.at );
			one = lexer_peek ( from.at, 0 );
		}

		if ( one == '\n' ) {
			lexer_step ( from.at );
			continue;
		}

		if ( !one )
			return true;

		int32_t current = from.indents.back ( );

		if ( width > current ) {
			token& made = out.emplace ( );

			made.kind = token_kind::INDENT;
			made.line = from.at.line;
			made.column = 1;
			from.indents.push ( width );
		}

		while ( width < from.indents.back ( ) ) {
			token& made = out.emplace ( );

			made.kind = token_kind::DEDENT;
			made.line = from.at.line;
			made.column = 1;
			from.indents.pop ( );
		}

		if ( width != from.indents.back ( ) ) {
			error.number ( from.at.line ).add ( ":1: IndentationError: unindent does not match any outer indentation level" );

			return false;
		}

		return true;
	}
}

bool script::py_tokens ( const char* source, base::list < token >& out, base::writer& error ) {
	py_lexer from;

	from.at.source = source;
	from.indents.push ( 0 );

	for ( ;; ) {
		if ( from.line_start && from.brackets == 0 ) {
			if ( !py_indent ( from, out, error ) )
				return false;
		}

		from.line_start = false;

		char one = lexer_peek ( from.at, 0 );

		if ( one == ' ' || one == '\t' || one == '\r' || one == '\f' ) {
			lexer_step ( from.at );
			continue;
		}

		if ( one == '#' ) {
			while ( lexer_peek ( from.at, 0 ) && lexer_peek ( from.at, 0 ) != '\n' )
				lexer_step ( from.at );

			continue;
		}

		if ( one == '\\' && ( lexer_peek ( from.at, 1 ) == '\n' || ( lexer_peek ( from.at, 1 ) == '\r' && lexer_peek ( from.at, 2 ) == '\n' ) ) ) {
			lexer_step ( from.at );

			if ( lexer_peek ( from.at, 0 ) == '\r' )
				lexer_step ( from.at );

			lexer_step ( from.at );
			continue;
		}

		if ( one == '\n' || !one ) {
			if ( from.brackets == 0 && !out.empty ( ) && out.back ( ).kind != token_kind::NEWLINE && out.back ( ).kind != token_kind::INDENT && out.back ( ).kind != token_kind::DEDENT ) {
				token& made = out.emplace ( );

				made.kind = token_kind::NEWLINE;
				made.line = from.at.line;
				made.column = from.at.column;
			}

			if ( !one ) {
				if ( from.brackets > 0 && !from.opened.empty ( ) ) {
					const token& first = from.opened [ 0 ];

					error.number ( first.line ).add ( ":" ).number ( first.column ).add ( ": SyntaxError: '" ).add ( first.text.get ( ) ).add ( "' was never closed" );

					return false;
				}

				while ( from.indents.count ( ) > 1 ) {
					token& made = out.emplace ( );

					made.kind = token_kind::DEDENT;
					made.line = from.at.line;
					from.indents.pop ( );
				}

				token& end = out.emplace ( );

				end.kind = token_kind::END;
				end.line = from.at.line;
				end.column = from.at.column;

				return true;
			}

			lexer_step ( from.at );
			from.line_start = true;
			continue;
		}

		token& made = out.emplace ( );
		int32_t prefix = 0;
		bool raw = false;
		bool format = false;

		made.line = from.at.line;
		made.column = from.at.column;

		if ( py_string_start ( from, prefix, raw, format ) ) {
			if ( !py_read_string ( from, made, error ) )
				return false;

			continue;
		}

		if ( ( one >= '0' && one <= '9' ) || ( one == '.' && lexer_peek ( from.at, 1 ) >= '0' && lexer_peek ( from.at, 1 ) <= '9' ) ) {
			if ( !py_read_number ( from, made, error ) )
				return false;

			continue;
		}

		if ( py_name_letter ( one ) ) {
			int32_t start = from.at.at;

			while ( py_name_letter ( lexer_peek ( from.at, 0 ) ) )
				lexer_step ( from.at );

			made.kind = token_kind::NAME;
			made.text = base::text ( source + start, from.at.at - start );

			continue;
		}

		bool found = false;

		for ( int32_t i = 0; i < py_mark_count && !found; i++ ) {
			if ( !base::starts ( source + from.at.at, py_marks [ i ] ) )
				continue;

			int32_t size = base::length ( py_marks [ i ] );

			made.kind = token_kind::MARK;
			made.text = base::text ( py_marks [ i ] );

			for ( int32_t k = 0; k < size; k++ )
				lexer_step ( from.at );

			if ( made.text.is ( "(" ) || made.text.is ( "[" ) || made.text.is ( "{" ) ) {
				from.brackets++;
				from.opened.push ( made );
			} else if ( ( made.text.is ( ")" ) || made.text.is ( "]" ) || made.text.is ( "}" ) ) && from.brackets > 0 ) {
				from.brackets--;
				from.opened.pop ( );
			}

			found = true;
		}

		if ( !found ) {
			error.number ( from.at.line ).add ( ":" ).number ( from.at.column ).add ( ": SyntaxError: invalid character '" ).letter ( one ).add ( "'" );

			return false;
		}
	}
}