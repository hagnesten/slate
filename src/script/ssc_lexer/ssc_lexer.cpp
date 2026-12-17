#include "script/ssc_lexer/ssc_lexer.h"
#include "base/strings/strings.h"

const char* const script::marks [ mark_count ] = { "**=", "<<=", ">>=", "...", "==", "!=", "<=", ">=", "&&", "||", "+=", "-=", "*=", "/=", "%=", "**", "<<", ">>", "+", "-", "*", "/", "%", "<", ">", "=", "!", "&", "|", "^", "~", "?", ":", "." };

char script::lexer_peek ( const lexer& from, int32_t ahead ) {
	for ( int32_t i = 0; i < ahead; i++ )
		if ( !from.source [ from.at + i ] )
			return 0;

	return from.source [ from.at + ahead ];
}

void script::lexer_step ( lexer& from ) {
	if ( from.source [ from.at ] == '\n' ) {
		from.line++;
		from.column = 1;
	} else {
		from.column++;
	}

	from.at++;
}

bool script::lexer_blank ( lexer& from, base::writer& error ) {
	for ( ;; ) {
		char one = lexer_peek ( from, 0 );

		if ( one == ' ' || one == '\t' || one == '\r' || one == '\n' ) {
			lexer_step ( from );
		} else if ( one == '/' && lexer_peek ( from, 1 ) == '/' ) {
			while ( lexer_peek ( from, 0 ) && lexer_peek ( from, 0 ) != '\n' )
				lexer_step ( from );
		} else if ( one == '/' && lexer_peek ( from, 1 ) == '*' ) {
			int32_t line = from.line;
			int32_t column = from.column;

			lexer_step ( from );
			lexer_step ( from );

			while ( lexer_peek ( from, 0 ) && !( lexer_peek ( from, 0 ) == '*' && lexer_peek ( from, 1 ) == '/' ) )
				lexer_step ( from );

			if ( !lexer_peek ( from, 0 ) ) {
				error.number ( line ).add ( ":" ).number ( column ).add ( ": comment is never closed with */" );

				return false;
			}

			lexer_step ( from );
			lexer_step ( from );
		} else {
			return true;
		}
	}
}

bool script::lexer_text ( lexer& from, token& out, base::writer& error ) {
	char quote = lexer_peek ( from, 0 );
	base::writer made;

	out.kind = token_kind::TEXT;
	lexer_step ( from );

	for ( ;; ) {
		char one = lexer_peek ( from, 0 );

		if ( !one || one == '\n' ) {
			error.number ( out.line ).add ( ":" ).number ( out.column ).add ( ": text is never closed with " ).letter ( quote );

			return false;
		}

		if ( one == quote ) {
			lexer_step ( from );

			break;
		}

		if ( one == '\\' ) {
			char next = lexer_peek ( from, 1 );

			lexer_step ( from );

			if ( next == 'n' )
				made.letter ( '\n' );
			else if ( next == 't' )
				made.letter ( '\t' );
			else if ( next == 'r' )
				made.letter ( '\r' );
			else if ( from.loose && next >= '0' && next <= '7' ) {
				int32_t code = next - '0';
				int32_t most = next <= '3' ? 2 : 1;

				for ( int32_t k = 0; k < most && lexer_peek ( from, 1 ) >= '0' && lexer_peek ( from, 1 ) <= '7'; k++ ) {
					code = code * 8 + ( lexer_peek ( from, 1 ) - '0' );
					lexer_step ( from );
				}

				char bytes [ 4 ];

				made.add ( bytes, base::put_code ( static_cast < uint32_t > ( code ), bytes ) );
			} else if ( next == '0' )
				made.letter ( 0 );
			else if ( from.loose && ( next == 'b' || next == 'f' || next == 'v' ) )
				made.letter ( next == 'b' ? 8 : next == 'f' ? 12 : 11 );
			else if ( from.loose && ( next == '\n' || ( next == '\r' && lexer_peek ( from, 1 ) == '\n' ) ) ) {
				if ( next == '\r' )
					lexer_step ( from );
			}
			else if ( next == '\\' || next == '"' || next == '\'' || next == '`' || next == '$' )
				made.letter ( next );
			else if ( next == 'x' || next == 'u' ) {
				int32_t digits = next == 'x' ? 2 : 4;
				bool braced = next == 'u' && lexer_peek ( from, 1 ) == '{';
				uint32_t code = 0;
				int32_t read = 0;

				if ( braced ) {
					lexer_step ( from );
					digits = 6;
				}

				while ( read < digits ) {
					char hex = lexer_peek ( from, 1 );
					int32_t digit = hex >= '0' && hex <= '9' ? hex - '0' : hex >= 'a' && hex <= 'f' ? hex - 'a' + 10 : hex >= 'A' && hex <= 'F' ? hex - 'A' + 10 : -1;

					if ( digit < 0 )
						break;

					code = code * 16 + static_cast < uint32_t > ( digit );
					read++;
					lexer_step ( from );
				}

				if ( braced && lexer_peek ( from, 1 ) == '}' )
					lexer_step ( from );
				else if ( braced || read < digits )
					read = 0;

				if ( read == 0 || code > 0x10ffff ) {
					error.number ( from.line ).add ( ":" ).number ( from.column ).add ( ": invalid \\" ).letter ( next ).add ( " escape" );

					return false;
				}

				char bytes [ 4 ];

				made.add ( bytes, base::put_code ( code, bytes ) );
			} else if ( from.loose && next ) {
				made.letter ( next );
			} else {
				error.number ( from.line ).add ( ":" ).number ( from.column ).add ( ": unknown escape \\" ).letter ( next );

				return false;
			}

			lexer_step ( from );

			continue;
		}

		made.letter ( one );
		lexer_step ( from );
	}

	out.text = base::text ( made.size ( ) ? made.get ( ) : "", made.size ( ) );

	return true;
}

bool script::lexer_number ( lexer& from, token& out, base::writer& error ) {
	base::writer digits;
	bool real = false;

	if ( lexer_peek ( from, 0 ) == '0' && ( lexer_peek ( from, 1 ) == 'x' || lexer_peek ( from, 1 ) == 'X' ) ) {
		uint64_t made = 0;
		int32_t count = 0;

		lexer_step ( from );
		lexer_step ( from );

		for ( ;; ) {
			char one = lexer_peek ( from, 0 );
			int32_t digit = one >= '0' && one <= '9' ? one - '0' : one >= 'a' && one <= 'f' ? one - 'a' + 10 : one >= 'A' && one <= 'F' ? one - 'A' + 10 : one == '_' ? -2 : -1;

			if ( digit == -1 )
				break;

			lexer_step ( from );

			if ( digit == -2 )
				continue;

			made = made * 16 + static_cast < uint64_t > ( digit );
			count++;
		}

		if ( count == 0 || count > 16 ) {
			error.number ( out.line ).add ( ":" ).number ( out.column ).add ( ": a hex number needs 1 to 16 digits" );

			return false;
		}

		out.kind = token_kind::INT;
		out.whole = static_cast < int64_t > ( made );

		return true;
	}

	for ( ;; ) {
		char one = lexer_peek ( from, 0 );

		if ( one >= '0' && one <= '9' ) {
			digits.letter ( one );
		} else if ( one == '.' && !real && lexer_peek ( from, 1 ) >= '0' && lexer_peek ( from, 1 ) <= '9' ) {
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

	if ( real ) {
		out.kind = token_kind::REAL;

		return base::parse_number ( digits.get ( ), out.real );
	}

	out.kind = token_kind::INT;

	if ( !base::parse_whole ( digits.get ( ), out.whole ) ) {
		error.number ( out.line ).add ( ":" ).number ( out.column ).add ( ": " ).add ( digits.get ( ) ).add ( " does not fit in a 64-bit int" );

		return false;
	}

	return true;
}

bool script::ssc_tokens ( const char* source, base::list < token >& out, base::writer& error ) {
	lexer from;

	from.source = source;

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

		if ( one >= '0' && one <= '9' ) {
			if ( !lexer_number ( from, made, error ) )
				return false;

			continue;
		}

		if ( ( one >= 'a' && one <= 'z' ) || ( one >= 'A' && one <= 'Z' ) || one == '_' || static_cast < uint8_t > ( one ) >= 0x80 ) {
			int32_t start = from.at;

			while ( ( lexer_peek ( from, 0 ) >= 'a' && lexer_peek ( from, 0 ) <= 'z' ) || ( lexer_peek ( from, 0 ) >= 'A' && lexer_peek ( from, 0 ) <= 'Z' ) || ( lexer_peek ( from, 0 ) >= '0' && lexer_peek ( from, 0 ) <= '9' ) || lexer_peek ( from, 0 ) == '_' || static_cast < uint8_t > ( lexer_peek ( from, 0 ) ) >= 0x80 )
				lexer_step ( from );

			made.kind = token_kind::NAME;
			made.text = base::text ( source + start, from.at - start );

			continue;
		}

		if ( one == '(' || one == ')' || one == '{' || one == '}' || one == '[' || one == ']' || one == ',' || one == ';' ) {
			made.kind = token_kind::MARK;
			made.text = base::text ( source + from.at, 1 );
			lexer_step ( from );

			continue;
		}

		bool found = false;

		for ( int32_t i = 0; i < mark_count && !found; i++ ) {
			int32_t size = base::length ( marks [ i ] );

			if ( base::starts ( source + from.at, marks [ i ] ) ) {
				made.kind = token_kind::MARK;
				made.text = base::text ( marks [ i ] );

				for ( int32_t k = 0; k < size; k++ )
					lexer_step ( from );

				found = true;
			}
		}

		if ( !found ) {
			error.number ( from.line ).add ( ":" ).number ( from.column ).add ( ": unexpected character '" ).letter ( one ).add ( "'" );

			return false;
		}
	}
}