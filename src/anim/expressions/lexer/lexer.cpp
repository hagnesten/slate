#include "anim/expressions/lexer/lexer.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool anim::lex_letter ( char c ) {
	return ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || c == '_' || c == '$';
}

bool anim::lex ( const char* source, base::list < token >& out, base::text& error ) {
	const char* const marks [ 30 ] = { "===", "!==", "==", "!=", "<=", ">=", "&&", "||", "+=", "-=", "*=", "/=", "++", "--", "+", "-", "*", "/", "%", "<", ">", "=", "!", "?", ":", "(", ")", "[", "]", "." };
	int32_t at = 0;
	bool fresh = true;

	out.clear ( );

	while ( source && source [ at ] ) {
		char c = source [ at ];

		if ( c == '\n' ) {
			fresh = true;
			at++;

			continue;
		}

		if ( c == ' ' || c == '\t' || c == '\r' ) {
			at++;

			continue;
		}

		if ( c == '/' && source [ at + 1 ] == '/' ) {
			while ( source [ at ] && source [ at ] != '\n' )
				at++;

			continue;
		}

		if ( c == '/' && source [ at + 1 ] == '*' ) {
			at += 2;

			while ( source [ at ] && !( source [ at ] == '*' && source [ at + 1 ] == '/' ) )
				at++;

			at += source [ at ] ? 2 : 0;

			continue;
		}

		token made;

		made.at = at;
		made.starts_line = fresh;
		fresh = false;

		if ( ( c >= '0' && c <= '9' ) || ( c == '.' && source [ at + 1 ] >= '0' && source [ at + 1 ] <= '9' ) ) {
			char digits [ 64 ];
			int32_t n = 0;

			while ( n < 63 && ( ( source [ at ] >= '0' && source [ at ] <= '9' ) || source [ at ] == '.' || ( ( source [ at ] == 'e' || source [ at ] == 'E' ) && n > 0 ) || ( ( source [ at ] == '-' || source [ at ] == '+' ) && n > 0 && ( digits [ n - 1 ] == 'e' || digits [ n - 1 ] == 'E' ) ) ) )
				digits [ n++ ] = source [ at++ ];

			digits [ n ] = 0;
			made.kind = token_kind::NUMBER;

			if ( !base::parse_number ( digits, made.number ) ) {
				error = base::text ( "a number is written wrongly" );

				return false;
			}

			out.push ( made );

			continue;
		}

		if ( lex_letter ( c ) ) {
			int32_t begin = at;

			while ( lex_letter ( source [ at ] ) || ( source [ at ] >= '0' && source [ at ] <= '9' ) )
				at++;

			made.kind = token_kind::NAME;
			made.text = base::text ( source + begin, at - begin );
			out.push ( made );

			continue;
		}

		if ( c == '"' || c == '\'' ) {
			base::list < char > chars;

			at++;

			while ( source [ at ] && source [ at ] != c ) {
				if ( source [ at ] == '\\' && source [ at + 1 ] ) {
					at++;
					chars.push ( source [ at ] == 'n' ? '\n' : source [ at ] );
				} else {
					chars.push ( source [ at ] );
				}

				at++;
			}

			if ( !source [ at ] ) {
				error = base::text ( "a quote is never closed" );

				return false;
			}

			at++;
			made.kind = token_kind::STRING;
			made.text = base::text ( chars.data ( ), chars.count ( ) );
			out.push ( made );

			continue;
		}

		if ( c == '{' || c == '}' || c == ';' || c == ',' ) {
			made.kind = token_kind::MARK;
			made.text = base::text ( source + at, 1 );
			at++;
			out.push ( made );

			continue;
		}

		bool found = false;

		for ( int32_t i = 0; i < 30 && !found; i++ ) {
			if ( !base::starts ( source + at, marks [ i ] ) )
				continue;

			made.kind = token_kind::MARK;
			made.text = base::text ( marks [ i ] );
			at += base::length ( marks [ i ] );
			out.push ( made );
			found = true;
		}

		if ( !found ) {
			base::writer said;

			error = base::text ( said.add ( "the character '" ).letter ( c ).add ( "' is not understood" ).get ( ) );

			return false;
		}
	}

	token last;

	last.at = at;
	last.starts_line = true;
	out.push ( last );

	return true;
}