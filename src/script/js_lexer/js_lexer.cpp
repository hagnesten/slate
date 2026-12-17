#include "script/js_lexer/js_lexer.h"
#include "base/strings/strings.h"
#include "base/bigint/bigint.h"

const char* const script::js_marks [ js_mark_count ] = { ">>>=", "===", "!==", "**=", "<<=", ">>=", ">>>", "...", "&&=", "||=", "?\?=", "=>", "==", "!=", "<=", ">=", "&&", "||", "??", "?.", "++", "--", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "**", "<<", ">>", "+", "-", "*", "/", "%", "<", ">", "=", "!", "&", "|", "^", "~", "?", ":", ".", ",", ";", "(", ")", "[", "]", "{", "}", "@", "#" };

bool script::js_name_letter ( char one ) {
	return ( one >= 'a' && one <= 'z' ) || ( one >= 'A' && one <= 'Z' ) || ( one >= '0' && one <= '9' ) || one == '_' || one == '$' || static_cast < uint8_t > ( one ) >= 0x80;
}

bool script::js_read_template ( lexer& from, token& out, base::writer& error ) {
	base::writer raw;
	int32_t depth = 0;

	lexer_step ( from );

	for ( ;; ) {
		char one = lexer_peek ( from, 0 );

		if ( !one ) {
			error.number ( out.line ).add ( ":" ).number ( out.column ).add ( ": SyntaxError: Unterminated template literal" );

			return false;
		}

		if ( one == '\\' ) {
			raw.letter ( one );
			lexer_step ( from );

			if ( lexer_peek ( from, 0 ) ) {
				raw.letter ( lexer_peek ( from, 0 ) );
				lexer_step ( from );
			}

			continue;
		}

		if ( depth == 0 && one == '`' ) {
			lexer_step ( from );

			break;
		}

		if ( one == '$' && lexer_peek ( from, 1 ) == '{' ) {
			depth++;
			raw.add ( "${" );
			lexer_step ( from );
			lexer_step ( from );
			continue;
		}

		if ( depth > 0 && one == '{' )
			depth++;
		else if ( depth > 0 && one == '}' )
			depth--;

		raw.letter ( one );
		lexer_step ( from );
	}

	out.kind = token_kind::FORMAT;
	out.text = base::text ( raw.size ( ) ? raw.get ( ) : "", raw.size ( ) );

	return true;
}

bool script::js_read_number ( lexer& from, token& out, base::writer& error ) {
	char second = lexer_peek ( from, 1 );

	if ( lexer_peek ( from, 0 ) == '0' && ( second == 'x' || second == 'X' || second == 'o' || second == 'O' || second == 'b' || second == 'B' ) ) {
		int32_t radix = second == 'x' || second == 'X' ? 16 : second == 'o' || second == 'O' ? 8 : 2;
		double made = 0.0;
		int32_t count = 0;

		lexer_step ( from );
		lexer_step ( from );

		for ( ;; ) {
			char one = lexer_peek ( from, 0 );
			int32_t digit = one >= '0' && one <= '9' ? one - '0' : one >= 'a' && one <= 'f' ? one - 'a' + 10 : one >= 'A' && one <= 'F' ? one - 'A' + 10 : one == '_' ? -2 : -1;

			if ( digit == -1 || digit >= radix )
				break;

			lexer_step ( from );

			if ( digit == -2 )
				continue;

			made = made * radix + digit;
			count++;
		}

		if ( count == 0 ) {
			error.number ( out.line ).add ( ":" ).number ( out.column ).add ( ": SyntaxError: Invalid or unexpected token" );

			return false;
		}

		if ( lexer_peek ( from, 0 ) == 'n' ) {
			base::writer raw;
			base::writer decimal;
			bool negative = false;
			base::limbs digits;
			int32_t back = from.at - 1;

			while ( back > 1 && from.source [ back ] != 'x' && from.source [ back ] != 'X' && from.source [ back ] != 'o' && from.source [ back ] != 'O' && from.source [ back ] != 'b' && from.source [ back ] != 'B' )
				back--;

			for ( int32_t i = back + 1; i < from.at; i++ )
				if ( from.source [ i ] != '_' )
					raw.letter ( from.source [ i ] );

			lexer_step ( from );
			base::big_parse ( raw.size ( ) ? raw.get ( ) : "0", radix, negative, digits );
			base::big_write ( false, digits, decimal );
			out.kind = token_kind::INT;
			out.whole = 0;
			out.text = base::text ( decimal.size ( ) ? decimal.get ( ) : "0" );

			return true;
		}

		if ( made < 9007199254740992.0 ) {
			out.kind = token_kind::INT;
			out.whole = static_cast < int64_t > ( made );
		} else {
			out.kind = token_kind::REAL;
			out.real = made;
		}

		return true;
	}

	base::writer digits;
	bool real = false;

	for ( ;; ) {
		char one = lexer_peek ( from, 0 );

		if ( one >= '0' && one <= '9' ) {
			digits.letter ( one );
		} else if ( one == '.' && !real ) {
			real = true;
			digits.letter ( one );
		} else if ( ( one == 'e' || one == 'E' ) && ( ( lexer_peek ( from, 1 ) >= '0' && lexer_peek ( from, 1 ) <= '9' ) || ( ( lexer_peek ( from, 1 ) == '-' || lexer_peek ( from, 1 ) == '+' ) && lexer_peek ( from, 2 ) >= '0' && lexer_peek ( from, 2 ) <= '9' ) ) ) {
			real = true;
			digits.letter ( one );
			lexer_step ( from );
			digits.letter ( lexer_peek ( from, 0 ) );
		} else if ( one != '_' ) {
			break;
		}

		lexer_step ( from );
	}

	if ( digits.size ( ) && digits.get ( ) [ 0 ] == '.' ) {
		base::writer fixed;

		fixed.add ( "0" ).add ( digits.get ( ) );
		digits.clear ( );
		digits.add ( fixed.get ( ) );
	}

	if ( !real && lexer_peek ( from, 0 ) == 'n' ) {
		lexer_step ( from );
		out.kind = token_kind::INT;
		out.whole = 0;
		out.text = base::text ( digits.size ( ) ? digits.get ( ) : "0" );

		return true;
	}

	if ( digits.size ( ) && digits.get ( ) [ digits.size ( ) - 1 ] == '.' )
		digits.add ( "0" );

	double made = 0.0;

	if ( !base::parse_number ( digits.get ( ), made ) ) {
		error.number ( out.line ).add ( ":" ).number ( out.column ).add ( ": SyntaxError: Invalid or unexpected token" );

		return false;
	}

	if ( !real && made < 9007199254740992.0 ) {
		out.kind = token_kind::INT;
		out.whole = static_cast < int64_t > ( made );
	} else {
		out.kind = token_kind::REAL;
		out.real = made;
	}

	return true;
}

bool script::js_regex_allowed ( const base::list < token >& out ) {
	if ( out.count ( ) < 2 )
		return true;

	const token& last = out [ out.count ( ) - 2 ];
	const char* const words [ 14 ] = { "return", "typeof", "case", "do", "else", "in", "of", "new", "delete", "void", "throw", "instanceof", "yield", "await" };

	if ( last.kind == token_kind::MARK )
		return !last.text.is ( ")" ) && !last.text.is ( "]" ) && !last.text.is ( "}" ) && !last.text.is ( "++" ) && !last.text.is ( "--" );

	if ( last.kind == token_kind::NAME ) {
		for ( const char* word : words )
			if ( last.text.is ( word ) )
				return true;

		return false;
	}

	return false;
}

bool script::js_read_regex ( lexer& from, token& out, base::writer& error ) {
	base::writer pattern;
	bool in_class = false;

	lexer_step ( from );

	for ( ;; ) {
		char one = lexer_peek ( from, 0 );

		if ( !one || one == '\n' || one == '\r' ) {
			error.number ( out.line ).add ( ":" ).number ( out.column ).add ( ": SyntaxError: Invalid regular expression: missing /" );

			return false;
		}

		if ( one == '/' && !in_class )
			break;

		if ( one == '\\' ) {
			pattern.letter ( one );
			lexer_step ( from );
			one = lexer_peek ( from, 0 );

			if ( !one || one == '\n' ) {
				error.number ( out.line ).add ( ":" ).number ( out.column ).add ( ": SyntaxError: Invalid regular expression: missing /" );

				return false;
			}
		} else if ( one == '[' ) {
			in_class = true;
		} else if ( one == ']' ) {
			in_class = false;
		}

		pattern.letter ( one );
		lexer_step ( from );
	}

	lexer_step ( from );
	out.whole = pattern.size ( );
	pattern.letter ( '/' );

	while ( js_name_letter ( lexer_peek ( from, 0 ) ) ) {
		pattern.letter ( lexer_peek ( from, 0 ) );
		lexer_step ( from );
	}

	out.kind = token_kind::REGEX;
	out.text = base::text ( pattern.get ( ), pattern.size ( ) );

	return true;
}

bool script::js_tokens ( const char* source, base::list < token >& out, base::writer& error ) {
	lexer from;

	from.source = source;
	from.loose = true;

	if ( source [ 0 ] == '#' && source [ 1 ] == '!' )
		while ( lexer_peek ( from, 0 ) && lexer_peek ( from, 0 ) != '\n' )
			lexer_step ( from );

	for ( ;; ) {
		if ( !lexer_blank ( from, error ) )
			return false;

		token& made = out.emplace ( );
		char one = lexer_peek ( from, 0 );

		made.line = from.line;
		made.column = from.column;

		if ( !one ) {
			made.kind = token_kind::END;

			return true;
		}

		if ( one == '"' || one == '\'' ) {
			if ( !lexer_text ( from, made, error ) )
				return false;

			continue;
		}

		if ( one == '`' ) {
			if ( !js_read_template ( from, made, error ) )
				return false;

			continue;
		}

		if ( ( one >= '0' && one <= '9' ) || ( one == '.' && lexer_peek ( from, 1 ) >= '0' && lexer_peek ( from, 1 ) <= '9' ) ) {
			if ( !js_read_number ( from, made, error ) )
				return false;

			continue;
		}

		if ( one == '/' && js_regex_allowed ( out ) ) {
			if ( !js_read_regex ( from, made, error ) )
				return false;

			continue;
		}

		if ( js_name_letter ( one ) ) {
			int32_t start = from.at;

			while ( js_name_letter ( lexer_peek ( from, 0 ) ) )
				lexer_step ( from );

			made.kind = token_kind::NAME;
			made.text = base::text ( source + start, from.at - start );

			continue;
		}

		bool found = false;

		for ( int32_t i = 0; i < js_mark_count && !found; i++ ) {
			if ( !base::starts ( source + from.at, js_marks [ i ] ) )
				continue;

			if ( base::equal ( js_marks [ i ], "?." ) && lexer_peek ( from, 2 ) >= '0' && lexer_peek ( from, 2 ) <= '9' )
				continue;

			int32_t size = base::length ( js_marks [ i ] );

			made.kind = token_kind::MARK;
			made.text = base::text ( js_marks [ i ] );

			for ( int32_t k = 0; k < size; k++ )
				lexer_step ( from );

			found = true;
		}

		if ( !found ) {
			error.number ( from.line ).add ( ":" ).number ( from.column ).add ( ": SyntaxError: Invalid or unexpected token '" ).letter ( one ).add ( "'" );

			return false;
		}
	}
}