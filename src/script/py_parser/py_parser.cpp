#include "script/py_parser/py_parser.h"
#include "script/py_lexer/py_lexer.h"
#include "base/strings/strings.h"

bool script::py_is_word ( const parser& from, const char* word ) {
	const token& now = parser_peek ( from, 0 );

	return now.kind == token_kind::NAME && now.text.is ( word );
}

bool script::py_keyword ( const char* word ) {
	const char* words [ 35 ] = { "False", "None", "True", "and", "as", "assert", "async", "await", "break", "class", "continue", "def", "del", "elif", "else", "except", "finally", "for", "from", "global", "if", "import", "in", "is", "lambda", "nonlocal", "not", "or", "pass", "raise", "return", "try", "while", "with", "yield" };

	for ( const char* each : words )
		if ( base::equal ( each, word ) )
			return true;

	return false;
}

bool script::py_end_of_line ( const parser& from ) {
	token_kind now = parser_peek ( from, 0 ).kind;

	return now == token_kind::NEWLINE || now == token_kind::END || now == token_kind::DEDENT || parser_is ( from, ";" );
}

int32_t script::py_fail ( parser& from, const char* message ) {
	base::writer text;

	text.add ( "SyntaxError: " ).add ( message );

	return parser_fail ( from, text.get ( ) );
}

bool script::py_expect ( parser& from, const char* mark ) {
	if ( parser_take ( from, mark ) )
		return true;

	base::writer message;

	message.add ( "expected '" ).add ( mark ).add ( "'" );
	py_fail ( from, message.get ( ) );

	return false;
}

int32_t script::py_text ( parser& from, node_kind kind, const char* text ) {
	int32_t made = parser_node ( from, kind );

	from.out->nodes [ made ].text = base::text ( text );

	return made;
}

int32_t script::py_call ( parser& from, const char* name, int32_t first, int32_t second ) {
	int32_t call = parser_node ( from, node_kind::CALL );

	tree_kid ( *from.out, call, py_text ( from, node_kind::NAME, name ) );

	if ( first >= 0 )
		tree_kid ( *from.out, call, first );

	if ( second >= 0 )
		tree_kid ( *from.out, call, second );

	return call;
}

int32_t script::py_format ( parser& from, const token& part ) {
	const char* text = part.text.get ( ) ? part.text.get ( ) : "";
	int32_t size = part.text.size;
	base::list < int32_t > pieces;
	base::writer literal;

	for ( int32_t i = 0; i < size && !from.failed; i++ ) {
		char one = text [ i ];

		if ( ( one == '{' && i + 1 < size && text [ i + 1 ] == '{' ) || ( one == '}' && i + 1 < size && text [ i + 1 ] == '}' ) ) {
			literal.letter ( one );
			i++;
			continue;
		}

		if ( one == '}' )
			return py_fail ( from, "f-string: single '}' is not allowed" );

		if ( one != '{' ) {
			literal.letter ( one );
			continue;
		}

		if ( literal.size ( ) ) {
			int32_t made = py_text ( from, node_kind::TEXT, literal.get ( ) );

			pieces.push ( made );
			literal.clear ( );
		}

		int32_t depth = 0;
		int32_t end = -1;
		int32_t colon = -1;
		int32_t bang = -1;
		char quote = 0;

		for ( int32_t k = i + 1; k < size && end < 0; k++ ) {
			char c = text [ k ];

			if ( quote ) {
				if ( c == quote )
					quote = 0;

				continue;
			}

			if ( c == '\'' || c == '"' )
				quote = c;
			else if ( c == '(' || c == '[' || c == '{' )
				depth++;
			else if ( ( c == ')' || c == ']' || c == '}' ) && depth > 0 )
				depth--;
			else if ( c == '}' && depth == 0 )
				end = k;
			else if ( c == ':' && depth == 0 && colon < 0 )
				colon = k;
			else if ( c == '!' && depth == 0 && colon < 0 && k + 1 < size && text [ k + 1 ] != '=' )
				bang = k;
		}

		if ( end < 0 )
			return py_fail ( from, "f-string: expecting '}'" );

		int32_t stop = bang >= 0 ? bang : colon >= 0 ? colon : end;
		base::writer source;
		parser inner;
		int32_t trim = stop;

		while ( trim > i + 1 && ( text [ trim - 1 ] == ' ' || text [ trim - 1 ] == '\t' ) )
			trim--;

		bool debug = trim > i + 2 && text [ trim - 1 ] == '=' && text [ trim - 2 ] != '=' && text [ trim - 2 ] != '!' && text [ trim - 2 ] != '<' && text [ trim - 2 ] != '>';

		if ( debug ) {
			base::writer shown;

			shown.add ( text + i + 1, stop - i - 1 );
			pieces.push ( py_text ( from, node_kind::TEXT, shown.get ( ) ) );
			source.add ( text + i + 1, trim - i - 2 );
		} else {
			source.add ( text + i + 1, stop - i - 1 );
		}

		if ( !py_tokens ( source.size ( ) ? source.get ( ) : "", inner.tokens, *from.error ) ) {
			from.failed = true;

			return -1;
		}

		inner.out = from.out;
		inner.error = from.error;

		for ( token& each : inner.tokens ) {
			each.line = part.line;
			each.column = part.column;
		}

		int32_t value = py_tests ( inner );

		if ( inner.failed ) {
			from.failed = true;

			return -1;
		}

		base::writer spec;
		char conversion = bang >= 0 ? text [ bang + 1 ] : ( debug && colon < 0 ? 'r' : 0 );

		if ( colon >= 0 )
			spec.add ( text + colon + 1, end - colon - 1 );

		if ( conversion == 'r' )
			value = py_call ( from, "repr", value, -1 );
		else if ( conversion == 'a' )
			value = py_call ( from, "ascii", value, -1 );
		else if ( conversion == 's' )
			value = py_call ( from, "str", value, -1 );
		else if ( conversion != 0 )
			return py_fail ( from, "f-string: invalid conversion character: expected 's', 'r', or 'a'" );

		if ( colon >= 0 ) {
			int32_t spec_node = -1;

			if ( base::find ( spec.size ( ) ? spec.get ( ) : "", "{" ) >= 0 ) {
				token nested = part;

				nested.text = base::text ( spec.get ( ) );
				spec_node = py_format ( from, nested );

				if ( from.failed )
					return -1;
			} else {
				spec_node = py_text ( from, node_kind::TEXT, spec.size ( ) ? spec.get ( ) : "" );
			}

			value = py_call ( from, "format", value, spec_node );
		} else if ( conversion == 0 ) {
			value = py_call ( from, "str", value, -1 );
		}

		pieces.push ( value );
		i = end;
	}

	if ( literal.size ( ) || pieces.empty ( ) )
		pieces.push ( py_text ( from, node_kind::TEXT, literal.size ( ) ? literal.get ( ) : "" ) );

	int32_t made = pieces [ 0 ];

	for ( int32_t i = 1; i < pieces.count ( ); i++ ) {
		int32_t join = parser_node ( from, node_kind::BINARY );

		from.out->nodes [ join ].how = op::ADD;
		tree_kid ( *from.out, join, made );
		tree_kid ( *from.out, join, pieces [ i ] );
		made = join;
	}

	return made;
}

int32_t script::py_strings ( parser& from ) {
	base::list < int32_t > pieces;
	base::list < char > plain;
	bool formats = false;
	bool binary = parser_peek ( from, 0 ).kind == token_kind::TEXT && parser_peek ( from, 0 ).whole == 1;

	if ( binary ) {
		base::list < char > data;

		while ( parser_peek ( from, 0 ).kind == token_kind::TEXT || parser_peek ( from, 0 ).kind == token_kind::FORMAT ) {
			const token& part = parser_peek ( from, 0 );

			if ( part.kind != token_kind::TEXT || part.whole != 1 )
				return py_fail ( from, "cannot mix bytes and nonbytes literals" );

			for ( int32_t i = 0; i < part.text.size; i++ )
				data.push ( part.text.chars [ i ] );

			from.at++;
		}

		int32_t made = parser_node ( from, node_kind::TEXT );

		from.out->nodes [ made ].text = base::text ( data.data ( ), data.count ( ) );
		from.out->nodes [ made ].whole = text_bytes_mark;

		return made;
	}

	while ( parser_peek ( from, 0 ).kind == token_kind::TEXT || parser_peek ( from, 0 ).kind == token_kind::FORMAT ) {
		const token& part = parser_peek ( from, 0 );

		if ( part.kind == token_kind::TEXT && part.whole == 1 )
			return py_fail ( from, "cannot mix bytes and nonbytes literals" );

		if ( part.kind == token_kind::FORMAT )
			formats = true;

		from.at++;

		if ( part.kind == token_kind::TEXT ) {
			if ( formats )
				pieces.push ( py_text ( from, node_kind::TEXT, part.text.get ( ) ? part.text.get ( ) : "" ) );
			else
				for ( int32_t i = 0; i < part.text.size; i++ )
					plain.push ( part.text.chars [ i ] );
		} else {
			if ( plain.count ( ) ) {
				int32_t piece = parser_node ( from, node_kind::TEXT );

				from.out->nodes [ piece ].text = base::text ( plain.data ( ), plain.count ( ) );
				pieces.push ( piece );
				plain.clear ( );
			}

			pieces.push ( py_format ( from, part ) );
		}
	}

	if ( !formats ) {
		int32_t made = parser_node ( from, node_kind::TEXT );

		from.out->nodes [ made ].text = base::text ( plain.data ( ), plain.count ( ) );

		return made;
	}

	int32_t made = pieces [ 0 ];

	for ( int32_t i = 1; i < pieces.count ( ); i++ ) {
		int32_t join = parser_node ( from, node_kind::BINARY );

		from.out->nodes [ join ].how = op::ADD;
		tree_kid ( *from.out, join, made );
		tree_kid ( *from.out, join, pieces [ i ] );
		made = join;
	}

	return made;
}

int32_t script::py_comprehension ( parser& from, int32_t element, int32_t value, const char* close ) {
	int32_t made = parser_node ( from, node_kind::COMPREHENSION );

	from.out->nodes [ made ].whole = value >= 0 ? 2 : 1;
	tree_kid ( *from.out, made, element );

	if ( value >= 0 )
		tree_kid ( *from.out, made, value );

	while ( !from.failed && ( py_comprehension_next ( from ) || py_is_word ( from, "if" ) ) ) {
		if ( py_comprehension_next ( from ) ) {
			int32_t clause = parser_node ( from, node_kind::FOR_IN );

			if ( py_is_word ( from, "async" ) ) {
				from.at++;
				from.out->nodes [ clause ].whole = 1;
				from.out->nodes [ made ].text = base::text ( "async" );
			}

			from.at++;

			int32_t target = py_target_list ( from );

			if ( !py_is_word ( from, "in" ) )
				return py_fail ( from, "expected 'in'" );

			from.at++;
			tree_kid ( *from.out, clause, py_or ( from ) );
			tree_kid ( *from.out, clause, target );
			tree_kid ( *from.out, made, clause );
		} else {
			int32_t clause = parser_node ( from, node_kind::IF );

			from.at++;
			tree_kid ( *from.out, clause, py_or ( from ) );
			tree_kid ( *from.out, made, clause );
		}
	}

	if ( close )
		py_expect ( from, close );

	return made;
}

bool script::py_slice_target ( parser& from, int32_t target ) {
	if ( target < 0 || from.out->nodes [ target ].kind != node_kind::CALL || from.out->nodes [ target ].kids.count ( ) != 5 )
		return false;

	int32_t head = from.out->nodes [ target ].kids [ 0 ];

	return from.out->nodes [ head ].kind == node_kind::NAME && from.out->nodes [ head ].text.is ( "__slice__" );
}

bool script::py_comprehension_next ( parser& from ) {
	return py_is_word ( from, "for" ) || ( py_is_word ( from, "async" ) && parser_peek ( from, 1 ).text.is ( "for" ) );
}

bool script::py_comprehension_waits ( parser& from, int32_t made ) {
	int32_t guarded = -1;

	if ( made < 0 || from.out->nodes [ made ].kind != node_kind::COMPREHENSION )
		return false;

	if ( from.out->nodes [ made ].text.is ( "async" ) )
		return true;

	for ( int32_t kid : from.out->nodes [ made ].kids )
		if ( py_find_yield ( *from.out, kid, false, guarded ) )
			return true;

	return false;
}

int32_t script::py_comprehension_finish ( parser& from, int32_t made, const char* kind ) {
	if ( made < 0 || from.out->nodes [ made ].kind != node_kind::COMPREHENSION || !from.out->nodes [ made ].text.is ( "async" ) )
		return made;

	return py_async_comprehension ( from, made, kind );
}

int32_t script::py_async_comprehension ( parser& from, int32_t made, const char* kind ) {
	int32_t line = from.out->nodes [ made ].line;
	int32_t column = from.out->nodes [ made ].column;
	bool pairs = from.out->nodes [ made ].whole == 2;
	int32_t start = pairs ? 2 : 1;
	int32_t first = -1;
	base::list < int32_t > clauses = from.out->nodes [ made ].kids;

	if ( !base::equal ( kind, "generator" ) && from.async_depth == 0 )
		return py_fail ( from, "asynchronous comprehension outside of an asynchronous function" );

	for ( int32_t i = start; i < clauses.count ( ) && first < 0; i++ )
		if ( from.out->nodes [ clauses [ i ] ].kind == node_kind::FOR_IN )
			first = clauses [ i ];

	if ( first < 0 )
		return made;

	int32_t source = from.out->nodes [ first ].kids [ 0 ];
	int32_t element = clauses [ 0 ];

	if ( pairs ) {
		element = tree_add ( *from.out, node_kind::TUPLE, line, column );
		tree_kid ( *from.out, element, clauses [ 0 ] );
		tree_kid ( *from.out, element, clauses [ 1 ] );
	}

	int32_t inner = tree_add ( *from.out, node_kind::BLOCK, line, column );
	int32_t statement = tree_add ( *from.out, node_kind::EXPRESSION, line, column );
	int32_t produce = tree_add ( *from.out, node_kind::YIELD, line, column );

	tree_kid ( *from.out, produce, py_call ( from, "__async_yield__", element, -1 ) );
	tree_kid ( *from.out, statement, produce );
	tree_kid ( *from.out, inner, statement );

	for ( int32_t i = clauses.count ( ) - 1; i >= start; i-- ) {
		int32_t clause = clauses [ i ];
		int32_t block = tree_add ( *from.out, node_kind::BLOCK, line, column );

		if ( from.out->nodes [ clause ].kind == node_kind::IF ) {
			int32_t check = tree_add ( *from.out, node_kind::IF, line, column );

			tree_kid ( *from.out, check, from.out->nodes [ clause ].kids [ 0 ] );
			tree_kid ( *from.out, check, inner );
			tree_kid ( *from.out, block, check );
			inner = block;
			continue;
		}

		int32_t iterable = from.out->nodes [ clause ].kids [ 0 ];
		int32_t target = from.out->nodes [ clause ].kids [ 1 ];

		if ( clause == first ) {
			iterable = tree_add ( *from.out, node_kind::NAME, line, column );
			from.out->nodes [ iterable ].text = base::text ( "(source)" );
		}

		if ( from.out->nodes [ clause ].whole == 1 ) {
			tree_kid ( *from.out, block, py_async_loop ( from, target, iterable, inner, -1 ) );
		} else {
			int32_t loop = tree_add ( *from.out, node_kind::FOR_IN, line, column );

			tree_kid ( *from.out, loop, iterable );
			tree_kid ( *from.out, loop, inner );
			tree_kid ( *from.out, loop, target );
			tree_kid ( *from.out, block, loop );
		}

		inner = block;
	}

	base::list < base::text > names;
	base::list < base::text > outside;
	int32_t full = tree_add ( *from.out, node_kind::BLOCK, line, column );
	int32_t function = tree_add ( *from.out, node_kind::FUNCTION, line, column );
	int32_t param = tree_add ( *from.out, node_kind::NAME, line, column );

	py_collect ( *from.out, inner, names, outside );

	for ( const base::text& each : names ) {
		if ( each.is ( "(source)" ) )
			continue;

		int32_t declare = tree_add ( *from.out, node_kind::LET, line, column );

		from.out->nodes [ declare ].text = each;
		tree_kid ( *from.out, full, declare );
	}

	int32_t kids = from.out->nodes [ inner ].kids.count ( );

	for ( int32_t i = 0; i < kids; i++ )
		tree_kid ( *from.out, full, from.out->nodes [ inner ].kids [ i ] );

	from.out->nodes [ param ].text = base::text ( "(source)" );
	from.out->nodes [ function ].text = base::text ( "<genexpr>" );
	from.out->nodes [ function ].whole = 4;
	tree_kid ( *from.out, function, param );
	tree_kid ( *from.out, function, full );

	int32_t made_generator = py_call ( from, "__asyncgen__", function, -1 );
	int32_t started = tree_add ( *from.out, node_kind::CALL, line, column );

	tree_kid ( *from.out, started, made_generator );
	tree_kid ( *from.out, started, source );

	if ( base::equal ( kind, "generator" ) )
		return started;

	int32_t label = tree_add ( *from.out, node_kind::TEXT, line, column );

	from.out->nodes [ label ].text = base::text ( kind );

	return py_await_node ( from, py_call ( from, "__async_collect__", started, label ) );
}

int32_t script::py_yield_value ( parser& from ) {
	int32_t made = parser_node ( from, node_kind::YIELD );

	from.at++;

	if ( py_is_word ( from, "from" ) ) {
		if ( from.async_depth > 0 )
			return py_fail ( from, "'yield from' inside async function" );

		from.at++;
		from.out->nodes [ made ].whole = 1;
		tree_kid ( *from.out, made, py_test ( from ) );

		return made;
	}

	int32_t value = -1;

	if ( !py_end_of_line ( from ) && !parser_is ( from, ")" ) && !parser_is ( from, "]" ) && !parser_is ( from, "}" ) && !parser_is ( from, "," ) )
		value = py_tests ( from );

	if ( from.async_depth > 0 ) {
		from.async_yielded = true;
		value = py_call ( from, "__async_yield__", value >= 0 ? value : parser_node ( from, node_kind::NONE_VALUE ), -1 );
	}

	if ( value >= 0 )
		tree_kid ( *from.out, made, value );

	return made;
}

int32_t script::py_generator_expression ( parser& from, int32_t made ) {
	if ( made < 0 )
		return made;

	if ( py_comprehension_waits ( from, made ) )
		return py_async_comprehension ( from, made, "generator" );

	int32_t line = from.out->nodes [ made ].line;
	int32_t column = from.out->nodes [ made ].column;
	int32_t first = -1;

	for ( int32_t i = 1; i < from.out->nodes [ made ].kids.count ( ) && first < 0; i++ )
		if ( from.out->nodes [ from.out->nodes [ made ].kids [ i ] ].kind == node_kind::FOR_IN )
			first = from.out->nodes [ made ].kids [ i ];

	if ( first < 0 )
		return made;

	int32_t source = from.out->nodes [ first ].kids [ 0 ];
	int32_t param = tree_add ( *from.out, node_kind::NAME, line, column );
	int32_t reader = tree_add ( *from.out, node_kind::NAME, line, column );
	int32_t function = tree_add ( *from.out, node_kind::FUNCTION, line, column );
	int32_t body = tree_add ( *from.out, node_kind::BLOCK, line, column );
	int32_t statement = tree_add ( *from.out, node_kind::EXPRESSION, line, column );
	int32_t call = tree_add ( *from.out, node_kind::CALL, line, column );

	from.out->nodes [ param ].text = base::text ( "(source)" );
	from.out->nodes [ reader ].text = base::text ( "(source)" );
	from.out->nodes [ first ].kids [ 0 ] = reader;
	from.out->nodes [ made ].whole = 3;
	from.out->nodes [ function ].text = base::text ( "<genexpr>" );
	from.out->nodes [ function ].whole = 4;
	tree_kid ( *from.out, statement, made );
	tree_kid ( *from.out, body, statement );
	tree_kid ( *from.out, function, param );
	tree_kid ( *from.out, function, body );
	tree_kid ( *from.out, call, function );
	tree_kid ( *from.out, call, source );

	return call;
}

int32_t script::py_display_item ( parser& from ) {
	if ( !parser_is ( from, "*" ) )
		return py_test ( from );

	int32_t spread = parser_node ( from, node_kind::SPREAD );

	from.at++;
	tree_kid ( *from.out, spread, py_test ( from ) );

	return spread;
}

void script::py_dict_item ( parser& from, int32_t made ) {
	if ( parser_is ( from, "**" ) ) {
		int32_t spread = parser_node ( from, node_kind::SPREAD );

		from.out->nodes [ spread ].whole = 2;
		from.at++;
		tree_kid ( *from.out, spread, py_test ( from ) );
		tree_kid ( *from.out, made, spread );
		tree_kid ( *from.out, made, parser_node ( from, node_kind::NONE_VALUE ) );

		return;
	}

	tree_kid ( *from.out, made, py_test ( from ) );
	py_expect ( from, ":" );
	tree_kid ( *from.out, made, py_test ( from ) );
}

int32_t script::py_display ( parser& from, const char* close, node_kind kind ) {
	int32_t made = parser_node ( from, kind );

	from.at++;

	if ( parser_take ( from, close ) )
		return made;

	if ( kind == node_kind::TUPLE && py_is_word ( from, "yield" ) ) {
		int32_t value = py_yield_value ( from );

		py_expect ( from, close );

		return value;
	}

	int32_t first = py_display_item ( from );

	if ( py_comprehension_next ( from ) ) {
		int32_t built = py_comprehension ( from, first, -1, close );

		return kind == node_kind::TUPLE ? py_generator_expression ( from, built ) : py_comprehension_finish ( from, built, "list" );
	}

	tree_kid ( *from.out, made, first );

	bool comma = false;

	while ( !from.failed && parser_take ( from, "," ) ) {
		comma = true;

		if ( parser_is ( from, close ) )
			break;

		tree_kid ( *from.out, made, py_display_item ( from ) );
	}

	py_expect ( from, close );

	if ( kind == node_kind::TUPLE && !comma )
		return first;

	return made;
}

int32_t script::py_atom ( parser& from ) {
	const token& now = parser_peek ( from, 0 );

	if ( now.kind == token_kind::TEXT || now.kind == token_kind::FORMAT )
		return py_strings ( from );

	if ( parser_is ( from, "..." ) ) {
		from.at++;

		return py_text ( from, node_kind::NAME, "Ellipsis" );
	}

	if ( now.kind == token_kind::INT && !now.text.empty ( ) ) {
		int32_t digits = py_text ( from, node_kind::TEXT, now.text.get ( ) );

		from.at++;

		return py_call ( from, "int", digits, -1 );
	}

	if ( now.kind == token_kind::INT || now.kind == token_kind::REAL ) {
		int32_t made = parser_node ( from, now.kind == token_kind::INT ? node_kind::INT : node_kind::REAL );

		from.out->nodes [ made ].whole = now.whole;
		from.out->nodes [ made ].real = now.real;
		from.at++;

		return made;
	}

	if ( now.kind == token_kind::NAME ) {
		if ( now.text.is ( "True" ) || now.text.is ( "False" ) || now.text.is ( "None" ) ) {
			int32_t made = parser_node ( from, now.text.is ( "True" ) ? node_kind::TRUE_VALUE : now.text.is ( "False" ) ? node_kind::FALSE_VALUE : node_kind::NONE_VALUE );

			from.at++;

			return made;
		}

		if ( py_keyword ( now.text.get ( ) ) )
			return py_fail ( from, "invalid syntax" );

		if ( now.text.is ( "super" ) && parser_peek ( from, 1 ).kind == token_kind::MARK && parser_peek ( from, 1 ).text.is ( "(" ) && parser_peek ( from, 2 ).kind == token_kind::MARK && parser_peek ( from, 2 ).text.is ( ")" ) ) {
			if ( from.classes.empty ( ) || from.selves.empty ( ) || from.selves.back ( ).empty ( ) )
				return py_fail ( from, "super() is only supported inside a method yet" );

			int32_t call = py_call ( from, "__pysuper__", py_text ( from, node_kind::NAME, from.classes.back ( ).get ( ) ), py_text ( from, node_kind::NAME, from.selves.back ( ).get ( ) ) );

			from.at += 3;

			return call;
		}

		int32_t made = parser_node ( from, node_kind::NAME );

		from.out->nodes [ made ].text = now.text;
		from.at++;

		return made;
	}

	if ( parser_is ( from, "(" ) )
		return py_display ( from, ")", node_kind::TUPLE );

	if ( parser_is ( from, "[" ) )
		return py_display ( from, "]", node_kind::LIST );

	if ( parser_is ( from, "{" ) ) {
		int32_t made = parser_node ( from, node_kind::MAP );

		from.at++;

		if ( parser_take ( from, "}" ) )
			return made;

		if ( parser_is ( from, "**" ) ) {
			py_dict_item ( from, made );

			while ( !from.failed && parser_take ( from, "," ) ) {
				if ( parser_is ( from, "}" ) )
					break;

				py_dict_item ( from, made );
			}

			py_expect ( from, "}" );

			return made;
		}

		int32_t key = py_display_item ( from );

		if ( !parser_is ( from, ":" ) ) {
			if ( py_comprehension_next ( from ) ) {
				int32_t built = py_comprehension ( from, key, -1, "}" );

				if ( built >= 0 && from.out->nodes [ built ].kind == node_kind::COMPREHENSION && from.out->nodes [ built ].text.is ( "async" ) )
					return py_async_comprehension ( from, built, "set" );

				return py_call ( from, "set", built, -1 );
			}

			int32_t members = parser_node ( from, node_kind::LIST );

			tree_kid ( *from.out, members, key );

			while ( !from.failed && parser_take ( from, "," ) ) {
				if ( parser_is ( from, "}" ) )
					break;

				tree_kid ( *from.out, members, py_display_item ( from ) );
			}

			py_expect ( from, "}" );

			return py_call ( from, "set", members, -1 );
		}

		from.at++;

		int32_t item = py_test ( from );

		if ( py_comprehension_next ( from ) )
			return py_comprehension_finish ( from, py_comprehension ( from, key, item, "}" ), "dict" );

		tree_kid ( *from.out, made, key );
		tree_kid ( *from.out, made, item );

		while ( !from.failed && parser_take ( from, "," ) ) {
			if ( parser_is ( from, "}" ) )
				break;

			py_dict_item ( from, made );
		}

		py_expect ( from, "}" );

		return made;
	}

	if ( parser_take ( from, "..." ) )
		return parser_node ( from, node_kind::NONE_VALUE );

	return py_fail ( from, "invalid syntax" );
}

int32_t script::py_slice_item ( parser& from, int32_t* parts, bool& sliced ) {
	int32_t count = 0;

	sliced = false;
	parts [ 0 ] = -1;
	parts [ 1 ] = -1;
	parts [ 2 ] = -1;

	for ( ;; ) {
		if ( parser_is ( from, ":" ) || parser_is ( from, "]" ) || parser_is ( from, "," ) )
			parts [ count ] = parser_node ( from, node_kind::NONE_VALUE );
		else
			parts [ count ] = py_test ( from );

		count++;

		if ( count < 3 && parser_take ( from, ":" ) ) {
			sliced = true;
			continue;
		}

		break;
	}

	for ( int32_t i = 0; i < 3; i++ )
		if ( parts [ i ] < 0 )
			parts [ i ] = parser_node ( from, node_kind::NONE_VALUE );

	return count;
}

int32_t script::py_slice ( parser& from, int32_t target ) {
	int32_t parts [ 3 ] = { -1, -1, -1 };
	bool sliced = false;

	py_slice_item ( from, parts, sliced );

	if ( parser_is ( from, "," ) ) {
		int32_t tuple = parser_node ( from, node_kind::TUPLE );

		for ( bool first = true; first || parser_take ( from, "," ); first = false ) {
			if ( !first && parser_is ( from, "]" ) )
				break;

			if ( !first )
				py_slice_item ( from, parts, sliced );

			if ( sliced ) {
				int32_t call = py_call ( from, "slice", parts [ 0 ], parts [ 1 ] );

				tree_kid ( *from.out, call, parts [ 2 ] );
				tree_kid ( *from.out, tuple, call );
			} else {
				tree_kid ( *from.out, tuple, parts [ 0 ] );
			}
		}

		py_expect ( from, "]" );

		int32_t made = parser_node ( from, node_kind::INDEX );

		tree_kid ( *from.out, made, target );
		tree_kid ( *from.out, made, tuple );

		return made;
	}

	py_expect ( from, "]" );

	if ( !sliced ) {
		int32_t made = parser_node ( from, node_kind::INDEX );

		tree_kid ( *from.out, made, target );
		tree_kid ( *from.out, made, parts [ 0 ] );

		return made;
	}

	int32_t call = py_call ( from, "__slice__", target, parts [ 0 ] );

	for ( int32_t i = 1; i < 3; i++ )
		tree_kid ( *from.out, call, parts [ i ] );

	return call;
}

int32_t script::py_postfix ( parser& from ) {
	int32_t made = py_atom ( from );

	while ( !from.failed ) {
		if ( parser_is ( from, "(" ) ) {
			int32_t call = parser_node ( from, node_kind::CALL );

			from.at++;
			tree_kid ( *from.out, call, made );

			while ( !from.failed && !parser_is ( from, ")" ) ) {
				const token& name = parser_peek ( from, 0 );
				const token& after = parser_peek ( from, 1 );

				if ( parser_is ( from, "*" ) || parser_is ( from, "**" ) ) {
					int32_t spread = parser_node ( from, node_kind::SPREAD );

					from.out->nodes [ spread ].whole = parser_is ( from, "**" ) ? 2 : 0;
					from.at++;
					tree_kid ( *from.out, spread, py_test ( from ) );
					tree_kid ( *from.out, call, spread );
				} else if ( name.kind == token_kind::NAME && after.kind == token_kind::MARK && after.text.is ( "=" ) ) {
					int32_t named = parser_node ( from, node_kind::NAMED );

					from.out->nodes [ named ].text = name.text;
					from.at += 2;
					tree_kid ( *from.out, named, py_test ( from ) );
					tree_kid ( *from.out, call, named );
				} else {
					int32_t argument = py_test ( from );

					if ( py_comprehension_next ( from ) )
						argument = py_generator_expression ( from, py_comprehension ( from, argument, -1, nullptr ) );

					tree_kid ( *from.out, call, argument );
				}

				if ( !parser_take ( from, "," ) )
					break;
			}

			py_expect ( from, ")" );
			made = call;
		} else if ( parser_take ( from, "[" ) ) {
			made = py_slice ( from, made );
		} else if ( parser_take ( from, "." ) ) {
			const token& name = parser_peek ( from, 0 );

			if ( name.kind != token_kind::NAME )
				return py_fail ( from, "invalid syntax" );

			int32_t member = parser_node ( from, node_kind::MEMBER );

			from.out->nodes [ member ].text = name.text;
			from.at++;
			tree_kid ( *from.out, member, made );
			made = member;
		} else {
			break;
		}
	}

	return made;
}

int32_t script::py_power ( parser& from ) {
	int32_t base = -1;

	if ( py_is_word ( from, "await" ) ) {
		if ( from.async_depth == 0 )
			return py_fail ( from, "'await' outside async function" );

		int32_t made = parser_node ( from, node_kind::YIELD );

		from.at++;
		from.out->nodes [ made ].whole = 1;
		tree_kid ( *from.out, made, py_call ( from, "__awaitable__", py_postfix ( from ), -1 ) );
		base = made;
	} else {
		base = py_postfix ( from );
	}

	if ( !parser_is ( from, "**" ) )
		return base;

	int32_t made = parser_node ( from, node_kind::BINARY );

	from.at++;
	from.out->nodes [ made ].how = op::POWER;
	tree_kid ( *from.out, made, base );
	tree_kid ( *from.out, made, py_unary ( from ) );

	return made;
}

int32_t script::py_unary ( parser& from ) {
	op how = parser_is ( from, "-" ) ? op::NEGATE : parser_is ( from, "+" ) ? op::ADD : parser_is ( from, "~" ) ? op::BIT_NOT : op::NONE;

	if ( how == op::NONE )
		return py_power ( from );

	if ( ++from.depth > parser_depth_limit )
		return py_fail ( from, "too many nested parentheses" );

	int32_t made = parser_node ( from, node_kind::UNARY );

	from.at++;
	from.out->nodes [ made ].how = how;
	tree_kid ( *from.out, made, py_unary ( from ) );
	from.depth--;

	return made;
}

int32_t script::py_binary ( parser& from, int32_t rank ) {
	if ( rank > 6 )
		return py_unary ( from );

	if ( ++from.depth > parser_depth_limit )
		return py_fail ( from, "too many nested parentheses" );

	const char* marks [ 6 ] [ 4 ] = { { "|", nullptr, nullptr, nullptr }, { "^", nullptr, nullptr, nullptr }, { "&", nullptr, nullptr, nullptr }, { "<<", ">>", nullptr, nullptr }, { "+", "-", nullptr, nullptr }, { "*", "/", "//", "%" } };
	const op hows [ 6 ] [ 4 ] = { { op::BIT_OR, op::NONE, op::NONE, op::NONE }, { op::BIT_XOR, op::NONE, op::NONE, op::NONE }, { op::BIT_AND, op::NONE, op::NONE, op::NONE }, { op::SHIFT_LEFT, op::SHIFT_RIGHT, op::NONE, op::NONE }, { op::ADD, op::SUBTRACT, op::NONE, op::NONE }, { op::MULTIPLY, op::DIVIDE, op::FLOOR_DIVIDE, op::REMAINDER } };
	int32_t left = py_binary ( from, rank + 1 );

	while ( !from.failed ) {
		op how = op::NONE;

		for ( int32_t i = 0; i < 4 && how == op::NONE; i++ )
			if ( marks [ rank - 1 ] [ i ] && parser_is ( from, marks [ rank - 1 ] [ i ] ) )
				how = hows [ rank - 1 ] [ i ];

		if ( how == op::NONE )
			break;

		int32_t made = parser_node ( from, node_kind::BINARY );

		from.at++;
		from.out->nodes [ made ].how = how;
		tree_kid ( *from.out, made, left );
		tree_kid ( *from.out, made, py_binary ( from, rank + 1 ) );
		left = made;
	}

	from.depth--;

	return left;
}

int32_t script::py_compare ( parser& from ) {
	int32_t left = py_binary ( from, 1 );
	int32_t chain = -1;

	while ( !from.failed ) {
		op how = op::NONE;
		int32_t skip = 1;

		if ( parser_is ( from, "<" ) )
			how = op::LESS;
		else if ( parser_is ( from, "<=" ) )
			how = op::LESS_EQUAL;
		else if ( parser_is ( from, ">" ) )
			how = op::GREATER;
		else if ( parser_is ( from, ">=" ) )
			how = op::GREATER_EQUAL;
		else if ( parser_is ( from, "==" ) )
			how = op::EQUAL;
		else if ( parser_is ( from, "!=" ) )
			how = op::NOT_EQUAL;
		else if ( py_is_word ( from, "in" ) )
			how = op::IN;
		else if ( py_is_word ( from, "not" ) && parser_peek ( from, 1 ).kind == token_kind::NAME && parser_peek ( from, 1 ).text.is ( "in" ) )
			how = op::NOT_IN, skip = 2;
		else if ( py_is_word ( from, "is" ) && parser_peek ( from, 1 ).kind == token_kind::NAME && parser_peek ( from, 1 ).text.is ( "not" ) )
			how = op::IS_NOT, skip = 2;
		else if ( py_is_word ( from, "is" ) )
			how = op::IS;

		if ( how == op::NONE )
			break;

		int32_t made = parser_node ( from, node_kind::BINARY );

		from.at += skip;
		from.out->nodes [ made ].how = how;
		tree_kid ( *from.out, made, left );

		int32_t right = py_binary ( from, 1 );

		tree_kid ( *from.out, made, right );

		if ( chain < 0 ) {
			chain = made;
		} else {
			int32_t both = parser_node ( from, node_kind::AND );

			tree_kid ( *from.out, both, chain );
			tree_kid ( *from.out, both, made );
			chain = both;
		}

		left = right;
	}

	return chain >= 0 ? chain : left;
}

int32_t script::py_not ( parser& from ) {
	if ( !py_is_word ( from, "not" ) )
		return py_compare ( from );

	int32_t made = parser_node ( from, node_kind::UNARY );

	from.at++;
	from.out->nodes [ made ].how = op::NOT;
	tree_kid ( *from.out, made, py_not ( from ) );

	return made;
}

int32_t script::py_and ( parser& from ) {
	int32_t left = py_not ( from );

	while ( !from.failed && py_is_word ( from, "and" ) ) {
		int32_t made = parser_node ( from, node_kind::AND );

		from.at++;
		tree_kid ( *from.out, made, left );
		tree_kid ( *from.out, made, py_not ( from ) );
		left = made;
	}

	return left;
}

int32_t script::py_or ( parser& from ) {
	int32_t left = py_and ( from );

	while ( !from.failed && py_is_word ( from, "or" ) ) {
		int32_t made = parser_node ( from, node_kind::OR );

		from.at++;
		tree_kid ( *from.out, made, left );
		tree_kid ( *from.out, made, py_and ( from ) );
		left = made;
	}

	return left;
}

void script::py_tokens_text ( const parser& from, int32_t start, int32_t end, base::writer& out ) {
	for ( int32_t i = start; i < end; i++ ) {
		const token& one = from.tokens [ i ];
		const char* text = one.text.get ( ) ? one.text.get ( ) : "";

		if ( one.kind == token_kind::TEXT ) {
			out.letter ( '\'' ).add ( text, one.text.size ).letter ( '\'' );
			continue;
		}

		if ( one.kind == token_kind::MARK && ( one.text.is ( "|" ) || one.text.is ( "->" ) ) ) {
			out.letter ( ' ' ).add ( text ).letter ( ' ' );
			continue;
		}

		out.add ( text, one.text.size );

		if ( one.kind == token_kind::MARK && one.text.is ( "," ) )
			out.letter ( ' ' );
	}
}

int32_t script::py_thunk ( parser& from, int32_t expression ) {
	int32_t made = parser_node ( from, node_kind::FUNCTION );
	int32_t body = parser_node ( from, node_kind::BLOCK );
	int32_t back = parser_node ( from, node_kind::RETURN );

	from.out->nodes [ made ].text = base::text ( "__annotate__" );
	tree_kid ( *from.out, back, expression );
	tree_kid ( *from.out, body, back );
	tree_kid ( *from.out, made, body );

	return made;
}

int32_t script::py_annotation_value ( parser& from, int32_t annotation, int32_t start, int32_t end ) {
	base::writer text;

	py_tokens_text ( from, start, end, text );

	return py_call ( from, "__pyannotate__", py_thunk ( from, annotation ), py_text ( from, node_kind::TEXT, text.size ( ) ? text.get ( ) : "" ) );
}

int32_t script::py_annotation_store ( parser& from, base::text name, int32_t annotation, int32_t start, int32_t end ) {
	int32_t target = parser_node ( from, node_kind::INDEX );
	int32_t assign = parser_node ( from, node_kind::ASSIGN );
	int32_t statement = parser_node ( from, node_kind::EXPRESSION );
	int32_t key = parser_node ( from, node_kind::TEXT );

	from.annotations++;
	from.out->nodes [ key ].text = name;
	tree_kid ( *from.out, target, py_text ( from, node_kind::NAME, "__annotations__" ) );
	tree_kid ( *from.out, target, key );
	tree_kid ( *from.out, assign, target );
	tree_kid ( *from.out, assign, py_annotation_value ( from, annotation, start, end ) );
	tree_kid ( *from.out, statement, assign );

	return statement;
}

void script::py_annotations_open ( parser& from, int32_t body ) {
	int32_t assign = parser_node ( from, node_kind::ASSIGN );
	int32_t statement = parser_node ( from, node_kind::EXPRESSION );

	tree_kid ( *from.out, assign, py_text ( from, node_kind::NAME, "__annotations__" ) );
	tree_kid ( *from.out, assign, parser_node ( from, node_kind::MAP ) );
	tree_kid ( *from.out, statement, assign );
	from.out->nodes [ body ].kids.insert ( 0, statement );
}

int32_t script::py_lambda ( parser& from ) {
	int32_t made = parser_node ( from, node_kind::FUNCTION );

	from.at++;
	from.out->nodes [ made ].text = base::text ( "<lambda>" );

	bool keyword_only = false;
	bool keywords_taken = false;

	while ( !from.failed && !parser_is ( from, ":" ) ) {
		if ( keywords_taken )
			return py_fail ( from, "arguments cannot follow var-keyword argument" );

		if ( parser_take ( from, "/" ) ) {
			if ( !parser_take ( from, "," ) )
				break;

			continue;
		}

		if ( parser_is ( from, "*" ) && parser_peek ( from, 1 ).kind == token_kind::MARK && parser_peek ( from, 1 ).text.is ( "," ) ) {
			if ( keyword_only )
				return py_fail ( from, "* argument may appear only once" );

			keyword_only = true;
			from.at += 2;
			continue;
		}

		int64_t star = 0;

		if ( parser_is ( from, "*" ) || parser_is ( from, "**" ) ) {
			star = parser_is ( from, "**" ) ? 2 : 1;

			if ( star == 1 && keyword_only )
				return py_fail ( from, "* argument may appear only once" );

			from.at++;
		}

		const token& name = parser_peek ( from, 0 );

		if ( name.kind != token_kind::NAME || py_keyword ( name.text.get ( ) ) )
			return py_fail ( from, "invalid syntax" );

		int32_t param = parser_node ( from, node_kind::NAME );

		from.out->nodes [ param ].text = name.text;
		from.out->nodes [ param ].whole = star != 0 ? star : keyword_only ? 3 : 0;
		from.at++;

		if ( star == 1 )
			keyword_only = true;

		if ( star == 2 )
			keywords_taken = true;

		if ( parser_is ( from, "=" ) && star != 0 )
			return py_fail ( from, "var-positional and var-keyword arguments cannot have default values" );

		if ( parser_take ( from, "=" ) )
			tree_kid ( *from.out, param, py_test ( from ) );

		tree_kid ( *from.out, made, param );

		if ( !parser_take ( from, "," ) )
			break;
	}

	py_expect ( from, ":" );

	int32_t body = parser_node ( from, node_kind::BLOCK );
	int32_t back = parser_node ( from, node_kind::RETURN );

	tree_kid ( *from.out, back, py_test ( from ) );
	tree_kid ( *from.out, body, back );
	tree_kid ( *from.out, made, body );

	return made;
}

int32_t script::py_test ( parser& from ) {
	if ( py_is_word ( from, "lambda" ) )
		return py_lambda ( from );

	int32_t value = py_or ( from );

	if ( !from.failed && parser_is ( from, ":=" ) ) {
		node_kind target = from.out->nodes [ value ].kind;

		if ( target != node_kind::NAME )
			return py_fail ( from, target == node_kind::MEMBER ? "cannot use assignment expressions with attribute" : target == node_kind::INDEX ? "cannot use assignment expressions with subscript" : "cannot use assignment expressions with expression" );

		int32_t assign = parser_node ( from, node_kind::ASSIGN );

		from.at++;
		tree_kid ( *from.out, assign, value );
		tree_kid ( *from.out, assign, py_test ( from ) );

		return assign;
	}

	if ( !py_is_word ( from, "if" ) || from.failed )
		return value;

	int32_t made = parser_node ( from, node_kind::PICK );

	from.at++;
	tree_kid ( *from.out, made, py_or ( from ) );

	if ( !py_is_word ( from, "else" ) )
		return py_fail ( from, "expected 'else' after 'if' expression" );

	from.at++;
	tree_kid ( *from.out, made, value );
	tree_kid ( *from.out, made, py_test ( from ) );

	return made;
}

int32_t script::py_star_item ( parser& from, bool target ) {
	if ( !parser_is ( from, "*" ) )
		return target ? py_binary ( from, 1 ) : py_test ( from );

	int32_t spread = parser_node ( from, node_kind::SPREAD );

	from.at++;
	tree_kid ( *from.out, spread, target ? py_binary ( from, 1 ) : py_or ( from ) );

	return spread;
}

int32_t script::py_tests ( parser& from ) {
	int32_t first = py_star_item ( from, false );

	if ( !parser_is ( from, "," ) ) {
		if ( from.out->nodes [ first ].kind == node_kind::SPREAD && !from.failed && !parser_is ( from, "=" ) )
			return py_fail ( from, "can't use starred expression here" );

		return first;
	}

	int32_t made = parser_node ( from, node_kind::TUPLE );

	tree_kid ( *from.out, made, first );

	while ( !from.failed && parser_take ( from, "," ) ) {
		if ( py_end_of_line ( from ) || parser_is ( from, "=" ) || parser_is ( from, ")" ) )
			break;

		tree_kid ( *from.out, made, py_star_item ( from, false ) );
	}

	return made;
}

int32_t script::py_target_list ( parser& from ) {
	int32_t first = py_star_item ( from, true );

	if ( !parser_is ( from, "," ) )
		return first;

	int32_t made = parser_node ( from, node_kind::TUPLE );

	tree_kid ( *from.out, made, first );

	while ( !from.failed && parser_take ( from, "," ) ) {
		if ( py_is_word ( from, "in" ) )
			break;

		tree_kid ( *from.out, made, py_star_item ( from, true ) );
	}

	return made;
}

void script::py_add_name ( base::list < base::text >& names, const char* name ) {
	for ( const base::text& each : names )
		if ( each.is ( name ) )
			return;

	names.push ( base::text ( name ) );
}

void script::py_collect ( tree& from, int32_t at, base::list < base::text >& names, base::list < base::text >& outside ) {
	if ( at < 0 )
		return;

	const node& made = from.nodes [ at ];

	switch ( made.kind ) {
		case node_kind::FUNCTION:
		case node_kind::COMPREHENSION:
			return;
		case node_kind::NAME:
			py_add_name ( names, made.text.get ( ) );
			return;
		case node_kind::ASSIGN: {
			int32_t target = made.kids [ 0 ];
			const node& goal = from.nodes [ target ];

			if ( goal.kind == node_kind::NAME || goal.kind == node_kind::TUPLE || goal.kind == node_kind::LIST )
				py_collect ( from, target, names, outside );

			if ( from.nodes [ made.kids [ 1 ] ].kind == node_kind::ASSIGN )
				py_collect ( from, made.kids [ 1 ], names, outside );

			return;
		}
		case node_kind::EXPRESSION:
			if ( !made.kids.empty ( ) && made.kids [ 0 ] >= 0 && from.nodes [ made.kids [ 0 ] ].kind == node_kind::ASSIGN )
				py_collect ( from, made.kids [ 0 ], names, outside );

			return;
		case node_kind::TUPLE:
		case node_kind::LIST:
			for ( int32_t kid : made.kids )
				if ( from.nodes [ kid ].kind == node_kind::NAME || from.nodes [ kid ].kind == node_kind::TUPLE || from.nodes [ kid ].kind == node_kind::LIST )
					py_collect ( from, kid, names, outside );

			return;
		case node_kind::FOR_IN:
			if ( made.kids.count ( ) > 2 )
				py_collect ( from, made.kids [ 2 ], names, outside );

			py_collect ( from, made.kids [ 1 ], names, outside );

			if ( made.kids.count ( ) > 3 )
				py_collect ( from, made.kids [ 3 ], names, outside );

			return;
		case node_kind::HANDLER:
			py_collect ( from, made.kids [ 0 ], names, outside );
			py_collect ( from, made.kids [ 1 ], names, outside );
			return;
		case node_kind::IMPORT:
			for ( int32_t i = made.whole == 0 ? 0 : 1; i < made.kids.count ( ); i += made.whole == 0 ? 1 : 2 )
				py_add_name ( names, from.nodes [ made.kids [ i ] ].text.get ( ) );

			return;
		case node_kind::BLOCK:
			if ( base::starts ( made.text.get ( ) ? made.text.get ( ) : "", "global:" ) || base::starts ( made.text.get ( ) ? made.text.get ( ) : "", "nonlocal:" ) ) {
				const char* list = made.text.get ( ) + ( base::starts ( made.text.get ( ), "global:" ) ? 7 : 9 );
				base::writer one;

				for ( int32_t i = 0; ; i++ ) {
					if ( list [ i ] == ',' || list [ i ] == 0 ) {
						if ( one.size ( ) )
							py_add_name ( outside, one.get ( ) );

						one.clear ( );

						if ( list [ i ] == 0 )
							break;
					} else {
						one.letter ( list [ i ] );
					}
				}
			}

			for ( int32_t kid : made.kids )
				py_collect ( from, kid, names, outside );

			return;
		case node_kind::IF:
		case node_kind::WHILE:
		case node_kind::TRY:
			for ( int32_t i = made.kind == node_kind::TRY ? 0 : 1; i < made.kids.count ( ); i++ )
				py_collect ( from, made.kids [ i ], names, outside );

			return;
		default:
			return;
	}
}

bool script::py_find_yield ( const tree& from, int32_t at, bool in_try, int32_t& guarded ) {
	if ( at < 0 )
		return false;

	const node& made = from.nodes [ at ];

	if ( made.kind == node_kind::FUNCTION || made.kind == node_kind::COMPREHENSION )
		return false;

	if ( made.kind == node_kind::YIELD ) {
		if ( in_try && guarded < 0 )
			guarded = at;

		return true;
	}

	bool found = false;

	for ( int32_t kid : made.kids )
		found = py_find_yield ( from, kid, in_try || made.kind == node_kind::TRY, guarded ) || found;

	return found;
}

int32_t script::py_def ( parser& from, int32_t decorators ) {
	bool asynchronous = from.async_next;

	from.async_next = false;

	int32_t made = parser_node ( from, node_kind::FUNCTION );
	int32_t line = parser_peek ( from, 0 ).line;
	int32_t column = parser_peek ( from, 0 ).column;

	from.at++;

	const token& name = parser_peek ( from, 0 );

	if ( name.kind != token_kind::NAME || py_keyword ( name.text.get ( ) ) )
		return py_fail ( from, "invalid syntax" );

	from.out->nodes [ made ].text = name.text;
	from.at++;
	py_expect ( from, "(" );

	base::list < base::text > params;
	bool keyword_only = false;
	bool keywords_taken = false;
	int32_t notes = parser_node ( from, node_kind::MAP );

	while ( !from.failed && !parser_is ( from, ")" ) ) {
		if ( keywords_taken )
			return py_fail ( from, "arguments cannot follow var-keyword argument" );

		if ( parser_take ( from, "/" ) ) {
			if ( !parser_take ( from, "," ) )
				break;

			continue;
		}

		if ( parser_is ( from, "*" ) && parser_peek ( from, 1 ).kind == token_kind::MARK && parser_peek ( from, 1 ).text.is ( "," ) ) {
			if ( keyword_only )
				return py_fail ( from, "* argument may appear only once" );

			keyword_only = true;
			from.at += 2;
			continue;
		}

		int64_t star = 0;

		if ( parser_is ( from, "*" ) || parser_is ( from, "**" ) ) {
			star = parser_is ( from, "**" ) ? 2 : 1;

			if ( star == 1 && keyword_only )
				return py_fail ( from, "* argument may appear only once" );

			from.at++;
		}

		const token& param_name = parser_peek ( from, 0 );

		if ( param_name.kind != token_kind::NAME || py_keyword ( param_name.text.get ( ) ) )
			return py_fail ( from, "invalid syntax" );

		int32_t param = parser_node ( from, node_kind::NAME );

		from.out->nodes [ param ].text = param_name.text;
		from.out->nodes [ param ].whole = star != 0 ? star : keyword_only ? 3 : 0;
		params.push ( param_name.text );
		from.at++;

		if ( star == 1 )
			keyword_only = true;

		if ( star == 2 )
			keywords_taken = true;

		if ( parser_take ( from, ":" ) ) {
			int32_t start = from.at;
			int32_t note = py_test ( from );

			tree_kid ( *from.out, notes, py_text ( from, node_kind::TEXT, from.out->nodes [ param ].text.get ( ) ) );
			tree_kid ( *from.out, notes, py_annotation_value ( from, note, start, from.at ) );
		}

		if ( parser_is ( from, "=" ) && star != 0 )
			return py_fail ( from, "var-positional and var-keyword arguments cannot have default values" );

		if ( parser_take ( from, "=" ) )
			tree_kid ( *from.out, param, py_test ( from ) );
		else if ( star == 0 && !keyword_only && !from.out->nodes [ made ].kids.empty ( ) && !from.out->nodes [ from.out->nodes [ made ].kids.back ( ) ].kids.empty ( ) )
			return py_fail ( from, "parameter without a default follows parameter with a default" );

		tree_kid ( *from.out, made, param );

		if ( !parser_take ( from, "," ) )
			break;
	}

	py_expect ( from, ")" );

	if ( parser_take ( from, "->" ) ) {
		int32_t start = from.at;
		int32_t note = py_test ( from );

		tree_kid ( *from.out, notes, py_text ( from, node_kind::TEXT, "return" ) );
		tree_kid ( *from.out, notes, py_annotation_value ( from, note, start, from.at ) );
	}

	bool method = from.class_body;
	int32_t outer_async = from.async_depth;
	bool outer_yielded = from.async_yielded;

	from.selves.push ( method && !params.empty ( ) ? params [ 0 ] : base::text ( "" ) );
	from.class_body = false;
	from.async_depth = asynchronous ? 1 : 0;
	from.async_yielded = false;
	from.function_depth++;

	int32_t body = py_suite ( from );
	bool async_generator = asynchronous && from.async_yielded;

	from.function_depth--;
	from.selves.pop ( );
	from.class_body = method;
	from.async_depth = outer_async;
	from.async_yielded = outer_yielded;

	if ( from.failed )
		return -1;

	int32_t guarded = -1;

	if ( py_find_yield ( *from.out, body, false, guarded ) || asynchronous )
		from.out->nodes [ made ].whole |= 4;

	base::list < base::text > names;
	base::list < base::text > outside;

	py_collect ( *from.out, body, names, outside );

	int32_t full = tree_add ( *from.out, node_kind::BLOCK, from.out->nodes [ body ].line, from.out->nodes [ body ].column );

	for ( const base::text& each : names ) {
		bool skip = false;

		for ( const base::text& param : params )
			skip = skip || param.is ( each.get ( ) );

		for ( const base::text& away : outside )
			skip = skip || away.is ( each.get ( ) );

		if ( skip )
			continue;

		int32_t declare = tree_add ( *from.out, node_kind::LET, from.out->nodes [ body ].line, from.out->nodes [ body ].column );

		from.out->nodes [ declare ].text = each;
		tree_kid ( *from.out, full, declare );
	}

	int32_t kids = from.out->nodes [ body ].kids.count ( );

	for ( int32_t i = 0; i < kids; i++ )
		tree_kid ( *from.out, full, from.out->nodes [ body ].kids [ i ] );

	tree_kid ( *from.out, made, full );

	int32_t value = made;

	if ( !from.out->nodes [ notes ].kids.empty ( ) )
		value = py_call ( from, "__pyannotated__", made, notes );

	if ( async_generator ) {
		int32_t wrap = tree_add ( *from.out, node_kind::CALL, line, column );
		int32_t maker = tree_add ( *from.out, node_kind::NAME, line, column );

		from.out->nodes [ maker ].text = base::text ( "__asyncgen__" );
		tree_kid ( *from.out, wrap, maker );
		tree_kid ( *from.out, wrap, value );
		value = wrap;
	}

	if ( decorators >= 0 ) {
		for ( int32_t i = from.out->nodes [ decorators ].kids.count ( ) - 1; i >= 0; i-- ) {
			int32_t call = tree_add ( *from.out, node_kind::CALL, line, column );

			tree_kid ( *from.out, call, from.out->nodes [ decorators ].kids [ i ] );
			tree_kid ( *from.out, call, value );
			value = call;
		}
	}

	int32_t assign = tree_add ( *from.out, node_kind::ASSIGN, line, column );
	int32_t target = tree_add ( *from.out, node_kind::NAME, line, column );

	from.out->nodes [ target ].text = from.out->nodes [ made ].text;
	tree_kid ( *from.out, assign, target );
	tree_kid ( *from.out, assign, value );

	if ( method && !from.classes.empty ( ) ) {
		base::writer qualified;

		qualified.add ( from.classes.back ( ).get ( ) ).letter ( '.' ).add ( from.out->nodes [ made ].text.get ( ) );
		from.out->nodes [ made ].text = base::text ( qualified.get ( ) );
	}

	int32_t statement = tree_add ( *from.out, node_kind::EXPRESSION, line, column );

	tree_kid ( *from.out, statement, assign );

	return statement;
}

int32_t script::py_class ( parser& from, int32_t decorators ) {
	int32_t line = parser_peek ( from, 0 ).line;
	int32_t column = parser_peek ( from, 0 ).column;

	from.at++;

	const token& name = parser_peek ( from, 0 );

	if ( name.kind != token_kind::NAME || py_keyword ( name.text.get ( ) ) )
		return py_fail ( from, "invalid syntax" );

	base::text class_name = name.text;
	int32_t bases = tree_add ( *from.out, node_kind::TUPLE, line, column );
	int32_t keywords = tree_add ( *from.out, node_kind::MAP, line, column );

	from.at++;

	if ( parser_take ( from, "(" ) ) {
		while ( !from.failed && !parser_is ( from, ")" ) ) {
			const token& head = parser_peek ( from, 0 );
			const token& after = parser_peek ( from, 1 );
			bool closing = after.kind == token_kind::MARK && ( after.text.is ( ")" ) || after.text.is ( "," ) );

			if ( head.kind == token_kind::NAME && after.kind == token_kind::MARK && after.text.is ( "=" ) ) {
				int32_t key = tree_add ( *from.out, node_kind::TEXT, line, column );

				from.out->nodes [ key ].text = head.text;
				from.at += 2;
				tree_kid ( *from.out, keywords, key );
				tree_kid ( *from.out, keywords, py_test ( from ) );
			} else if ( py_is_word ( from, "object" ) && closing ) {
				from.at++;
			} else {
				tree_kid ( *from.out, bases, py_test ( from ) );
			}

			if ( !parser_take ( from, "," ) )
				break;
		}

		py_expect ( from, ")" );
	}

	bool kept = from.class_body;
	int32_t kept_depth = from.function_depth;
	int32_t kept_notes = from.annotations;

	from.classes.push ( class_name );
	from.class_body = true;
	from.function_depth = 0;
	from.annotations = 0;

	int32_t body = py_suite ( from );
	bool annotated = from.annotations > 0;

	from.class_body = kept;
	from.function_depth = kept_depth;
	from.annotations = kept_notes;
	from.classes.pop ( );

	if ( from.failed )
		return -1;

	if ( annotated )
		py_annotations_open ( from, body );

	base::list < base::text > names;
	base::list < base::text > outside;

	py_collect ( *from.out, body, names, outside );

	int32_t scope = tree_add ( *from.out, node_kind::FUNCTION, line, column );
	int32_t full = tree_add ( *from.out, node_kind::BLOCK, line, column );
	int32_t listed = tree_add ( *from.out, node_kind::TUPLE, line, column );
	int32_t gather = py_call ( from, "__pynamespace__", listed, -1 );
	int32_t back = tree_add ( *from.out, node_kind::RETURN, line, column );

	from.out->nodes [ scope ].text = class_name;
	from.out->nodes [ scope ].whole = 32;

	for ( const base::text& each : names ) {
		bool skip = false;

		for ( const base::text& away : outside )
			skip = skip || away.is ( each.get ( ) );

		if ( skip )
			continue;

		int32_t declare = tree_add ( *from.out, node_kind::LET, line, column );
		int32_t key = tree_add ( *from.out, node_kind::TEXT, line, column );
		int32_t named = tree_add ( *from.out, node_kind::NAME, line, column );

		from.out->nodes [ declare ].text = each;
		from.out->nodes [ key ].text = each;
		from.out->nodes [ named ].text = each;
		tree_kid ( *from.out, declare, py_call ( from, "__pyunbound__", -1, -1 ) );
		tree_kid ( *from.out, full, declare );
		tree_kid ( *from.out, listed, key );
		tree_kid ( *from.out, gather, named );
	}

	int32_t kids = from.out->nodes [ body ].kids.count ( );

	for ( int32_t i = 0; i < kids; i++ )
		tree_kid ( *from.out, full, from.out->nodes [ body ].kids [ i ] );

	tree_kid ( *from.out, back, gather );
	tree_kid ( *from.out, full, back );
	tree_kid ( *from.out, scope, full );

	int32_t run = tree_add ( *from.out, node_kind::CALL, line, column );
	int32_t call = tree_add ( *from.out, node_kind::CALL, line, column );
	int32_t maker = tree_add ( *from.out, node_kind::NAME, line, column );
	int32_t label = tree_add ( *from.out, node_kind::TEXT, line, column );

	tree_kid ( *from.out, run, scope );
	from.out->nodes [ maker ].text = base::text ( "__pyclass__" );
	from.out->nodes [ label ].text = class_name;
	tree_kid ( *from.out, call, maker );
	tree_kid ( *from.out, call, label );
	tree_kid ( *from.out, call, bases );
	tree_kid ( *from.out, call, keywords );
	tree_kid ( *from.out, call, run );

	if ( decorators >= 0 ) {
		for ( int32_t i = from.out->nodes [ decorators ].kids.count ( ) - 1; i >= 0; i-- ) {
			int32_t wrapped = tree_add ( *from.out, node_kind::CALL, line, column );

			tree_kid ( *from.out, wrapped, from.out->nodes [ decorators ].kids [ i ] );
			tree_kid ( *from.out, wrapped, call );
			call = wrapped;
		}
	}

	int32_t assign = tree_add ( *from.out, node_kind::ASSIGN, line, column );
	int32_t target = tree_add ( *from.out, node_kind::NAME, line, column );

	from.out->nodes [ target ].text = class_name;
	tree_kid ( *from.out, assign, target );
	tree_kid ( *from.out, assign, call );

	int32_t statement = tree_add ( *from.out, node_kind::EXPRESSION, line, column );

	tree_kid ( *from.out, statement, assign );

	return statement;
}

int32_t script::py_suite ( parser& from ) {
	int32_t made = parser_node ( from, node_kind::BLOCK );

	if ( !py_expect ( from, ":" ) )
		return made;

	if ( parser_peek ( from, 0 ).kind != token_kind::NEWLINE ) {
		py_line ( from, made );

		return made;
	}

	from.at++;

	if ( parser_peek ( from, 0 ).kind != token_kind::INDENT ) {
		py_fail ( from, "expected an indented block" );

		return made;
	}

	from.at++;

	while ( !from.failed && parser_peek ( from, 0 ).kind != token_kind::DEDENT && parser_peek ( from, 0 ).kind != token_kind::END )
		py_statement ( from, made );

	if ( parser_peek ( from, 0 ).kind == token_kind::DEDENT )
		from.at++;

	return made;
}

int32_t script::py_if ( parser& from ) {
	int32_t made = parser_node ( from, node_kind::IF );

	from.at++;
	tree_kid ( *from.out, made, py_test ( from ) );
	tree_kid ( *from.out, made, py_suite ( from ) );

	if ( py_is_word ( from, "elif" ) ) {
		int32_t other = parser_node ( from, node_kind::BLOCK );

		tree_kid ( *from.out, other, py_if ( from ) );
		tree_kid ( *from.out, made, other );
	} else if ( py_is_word ( from, "else" ) ) {
		from.at++;
		tree_kid ( *from.out, made, py_suite ( from ) );
	}

	return made;
}

int32_t script::py_hidden_set ( parser& from, const char* name, int32_t value ) {
	int32_t statement = parser_node ( from, node_kind::EXPRESSION );
	int32_t assign = parser_node ( from, node_kind::ASSIGN );

	tree_kid ( *from.out, assign, py_text ( from, node_kind::NAME, name ) );
	tree_kid ( *from.out, assign, value );
	tree_kid ( *from.out, statement, assign );

	return statement;
}

int32_t script::py_hidden_method ( parser& from, const char* owner, const char* method ) {
	int32_t call = parser_node ( from, node_kind::CALL );
	int32_t member = parser_node ( from, node_kind::MEMBER );

	from.out->nodes [ member ].text = base::text ( method );
	tree_kid ( *from.out, member, py_text ( from, node_kind::NAME, owner ) );
	tree_kid ( *from.out, call, member );

	return call;
}

int32_t script::py_await_node ( parser& from, int32_t value ) {
	int32_t made = parser_node ( from, node_kind::YIELD );

	from.out->nodes [ made ].whole = 1;
	tree_kid ( *from.out, made, py_call ( from, "__awaitable__", value, -1 ) );

	return made;
}

int32_t script::py_async_loop ( parser& from, int32_t target, int32_t source, int32_t body, int32_t otherwise ) {
	base::writer walker;
	base::writer ended;
	base::writer ready;
	base::writer item;

	from.with_serial++;
	walker.add ( "__afor_it_" ).number ( from.with_serial );
	ended.add ( "__afor_end_" ).number ( from.with_serial );
	ready.add ( "__afor_ok_" ).number ( from.with_serial );
	item.add ( "__afor_item_" ).number ( from.with_serial );

	int32_t block = parser_node ( from, node_kind::BLOCK );
	int32_t loop = parser_node ( from, node_kind::WHILE );
	int32_t inner = parser_node ( from, node_kind::BLOCK );
	int32_t pair = parser_node ( from, node_kind::TUPLE );
	int32_t step = parser_node ( from, node_kind::EXPRESSION );
	int32_t assign = parser_node ( from, node_kind::ASSIGN );
	int32_t check = parser_node ( from, node_kind::IF );
	int32_t negate = parser_node ( from, node_kind::UNARY );
	int32_t leave = parser_node ( from, node_kind::BLOCK );
	int32_t store = parser_node ( from, node_kind::EXPRESSION );
	int32_t place = parser_node ( from, node_kind::ASSIGN );

	tree_kid ( *from.out, block, py_hidden_set ( from, walker.get ( ), py_call ( from, "__aiter_of__", source, -1 ) ) );
	tree_kid ( *from.out, block, py_hidden_set ( from, ended.get ( ), parser_node ( from, node_kind::FALSE_VALUE ) ) );
	tree_kid ( *from.out, pair, py_text ( from, node_kind::NAME, ready.get ( ) ) );
	tree_kid ( *from.out, pair, py_text ( from, node_kind::NAME, item.get ( ) ) );
	tree_kid ( *from.out, assign, pair );
	tree_kid ( *from.out, assign, py_await_node ( from, py_call ( from, "__anext_step__", py_text ( from, node_kind::NAME, walker.get ( ) ), -1 ) ) );
	tree_kid ( *from.out, step, assign );
	tree_kid ( *from.out, inner, step );
	from.out->nodes [ negate ].how = op::NOT;
	tree_kid ( *from.out, negate, py_text ( from, node_kind::NAME, ready.get ( ) ) );
	tree_kid ( *from.out, leave, py_hidden_set ( from, ended.get ( ), parser_node ( from, node_kind::TRUE_VALUE ) ) );
	tree_kid ( *from.out, leave, parser_node ( from, node_kind::BREAK ) );
	tree_kid ( *from.out, check, negate );
	tree_kid ( *from.out, check, leave );
	tree_kid ( *from.out, inner, check );
	tree_kid ( *from.out, place, target );
	tree_kid ( *from.out, place, py_text ( from, node_kind::NAME, item.get ( ) ) );
	tree_kid ( *from.out, store, place );
	tree_kid ( *from.out, inner, store );

	int32_t kids = from.out->nodes [ body ].kids.count ( );

	for ( int32_t i = 0; i < kids; i++ )
		tree_kid ( *from.out, inner, from.out->nodes [ body ].kids [ i ] );

	tree_kid ( *from.out, loop, parser_node ( from, node_kind::TRUE_VALUE ) );
	tree_kid ( *from.out, loop, inner );
	tree_kid ( *from.out, block, loop );

	if ( otherwise >= 0 ) {
		int32_t after = parser_node ( from, node_kind::IF );

		tree_kid ( *from.out, after, py_text ( from, node_kind::NAME, ended.get ( ) ) );
		tree_kid ( *from.out, after, otherwise );
		tree_kid ( *from.out, block, after );
	}

	return block;
}

int32_t script::py_async_for ( parser& from ) {
	if ( from.async_depth == 0 )
		return py_fail ( from, "'async for' outside async function" );

	from.at++;

	int32_t target = py_target_list ( from );

	if ( !py_is_word ( from, "in" ) )
		return py_fail ( from, "expected 'in'" );

	from.at++;

	int32_t source = py_tests ( from );
	int32_t body = py_suite ( from );
	int32_t otherwise = -1;

	if ( py_is_word ( from, "else" ) ) {
		from.at++;
		otherwise = py_suite ( from );
	}

	if ( from.failed )
		return -1;

	return py_async_loop ( from, target, source, body, otherwise );
}

int32_t script::py_with_wrap ( parser& from, int32_t context, int32_t target, int32_t inner, int32_t serial, bool awaited ) {
	base::writer manager;
	base::writer failed;
	base::writer caught;

	manager.add ( "__with_" ).number ( serial );
	failed.add ( "__with_failed_" ).number ( serial );
	caught.add ( "__with_error_" ).number ( serial );

	int32_t block = parser_node ( from, node_kind::BLOCK );

	tree_kid ( *from.out, block, py_hidden_set ( from, manager.get ( ), context ) );

	int32_t entered = py_hidden_method ( from, manager.get ( ), awaited ? "__aenter__" : "__enter__" );

	if ( awaited )
		entered = py_await_node ( from, entered );

	if ( target >= 0 ) {
		int32_t statement = parser_node ( from, node_kind::EXPRESSION );
		int32_t assign = parser_node ( from, node_kind::ASSIGN );

		tree_kid ( *from.out, assign, target );
		tree_kid ( *from.out, assign, entered );
		tree_kid ( *from.out, statement, assign );
		tree_kid ( *from.out, block, statement );
	} else {
		int32_t statement = parser_node ( from, node_kind::EXPRESSION );

		tree_kid ( *from.out, statement, entered );
		tree_kid ( *from.out, block, statement );
	}

	tree_kid ( *from.out, block, py_hidden_set ( from, failed.get ( ), parser_node ( from, node_kind::FALSE_VALUE ) ) );

	int32_t guard = parser_node ( from, node_kind::TRY );
	int32_t handler = parser_node ( from, node_kind::HANDLER );
	int32_t handled = parser_node ( from, node_kind::BLOCK );
	int32_t check = parser_node ( from, node_kind::IF );
	int32_t negate = parser_node ( from, node_kind::UNARY );
	int32_t leave = py_hidden_method ( from, manager.get ( ), awaited ? "__aexit__" : "__exit__" );
	int32_t rethrow = parser_node ( from, node_kind::BLOCK );

	tree_kid ( *from.out, guard, inner );
	from.out->nodes [ handler ].text = base::text ( "BaseException" );
	tree_kid ( *from.out, handler, py_text ( from, node_kind::NAME, caught.get ( ) ) );
	tree_kid ( *from.out, handled, py_hidden_set ( from, failed.get ( ), parser_node ( from, node_kind::TRUE_VALUE ) ) );
	tree_kid ( *from.out, leave, py_call ( from, "type", py_text ( from, node_kind::NAME, caught.get ( ) ), -1 ) );
	tree_kid ( *from.out, leave, py_text ( from, node_kind::NAME, caught.get ( ) ) );
	tree_kid ( *from.out, leave, parser_node ( from, node_kind::NONE_VALUE ) );
	from.out->nodes [ negate ].how = op::NOT;
	tree_kid ( *from.out, negate, awaited ? py_await_node ( from, leave ) : leave );
	tree_kid ( *from.out, rethrow, parser_node ( from, node_kind::RAISE ) );
	tree_kid ( *from.out, check, negate );
	tree_kid ( *from.out, check, rethrow );
	tree_kid ( *from.out, handled, check );
	tree_kid ( *from.out, handler, handled );
	tree_kid ( *from.out, guard, handler );

	int32_t closing = parser_node ( from, node_kind::BLOCK );
	int32_t clean = parser_node ( from, node_kind::IF );
	int32_t calm = parser_node ( from, node_kind::UNARY );
	int32_t quiet_leave = py_hidden_method ( from, manager.get ( ), awaited ? "__aexit__" : "__exit__" );
	int32_t quiet_block = parser_node ( from, node_kind::BLOCK );
	int32_t quiet_statement = parser_node ( from, node_kind::EXPRESSION );

	from.out->nodes [ calm ].how = op::NOT;
	tree_kid ( *from.out, calm, py_text ( from, node_kind::NAME, failed.get ( ) ) );

	for ( int32_t i = 0; i < 3; i++ )
		tree_kid ( *from.out, quiet_leave, parser_node ( from, node_kind::NONE_VALUE ) );

	tree_kid ( *from.out, quiet_statement, awaited ? py_await_node ( from, quiet_leave ) : quiet_leave );
	tree_kid ( *from.out, quiet_block, quiet_statement );
	tree_kid ( *from.out, clean, calm );
	tree_kid ( *from.out, clean, quiet_block );
	tree_kid ( *from.out, closing, clean );
	from.out->nodes [ guard ].whole = 1;
	tree_kid ( *from.out, guard, closing );
	tree_kid ( *from.out, block, guard );

	return block;
}

int32_t script::py_with ( parser& from, bool awaited ) {
	base::list < int32_t > contexts;
	base::list < int32_t > targets;

	if ( awaited && from.async_depth == 0 )
		return py_fail ( from, "'async with' outside async function" );

	from.at++;

	bool wrapped = parser_take ( from, "(" );

	while ( !from.failed ) {
		contexts.push ( py_test ( from ) );

		if ( py_is_word ( from, "as" ) ) {
			from.at++;
			targets.push ( py_postfix ( from ) );
		} else {
			targets.push ( -1 );
		}

		if ( !parser_take ( from, "," ) )
			break;

		if ( wrapped && parser_is ( from, ")" ) )
			break;
	}

	if ( wrapped )
		py_expect ( from, ")" );

	int32_t inner = py_suite ( from );

	if ( from.failed )
		return -1;

	for ( int32_t i = contexts.count ( ) - 1; i >= 0; i-- ) {
		from.with_serial++;
		inner = py_with_wrap ( from, contexts [ i ], targets [ i ], inner, from.with_serial, awaited );
	}

	return inner;
}

int32_t script::py_try ( parser& from ) {
	int32_t made = parser_node ( from, node_kind::TRY );

	from.at++;

	int32_t body = py_suite ( from );

	tree_kid ( *from.out, made, body );

	bool handled = false;

	while ( !from.failed && py_is_word ( from, "except" ) ) {
		int32_t one = parser_node ( from, node_kind::HANDLER );

		from.at++;
		handled = true;

		if ( !parser_is ( from, ":" ) ) {
			int32_t types = py_test ( from );

			if ( !from.failed && parser_is ( from, "," ) ) {
				int32_t group = parser_node ( from, node_kind::TUPLE );

				tree_kid ( *from.out, group, types );

				while ( !from.failed && parser_take ( from, "," ) && !parser_is ( from, ":" ) )
					tree_kid ( *from.out, group, py_test ( from ) );

				types = group;
			}

			if ( from.failed )
				return -1;

			const node& kind = from.out->nodes [ types ];
			base::writer names;

			if ( kind.kind == node_kind::NAME || kind.kind == node_kind::MEMBER ) {
				names.add ( kind.text.get ( ) );
			} else if ( kind.kind == node_kind::TUPLE ) {
				for ( int32_t i = 0; i < kind.kids.count ( ); i++ ) {
					node_kind each = from.out->nodes [ kind.kids [ i ] ].kind;

					names.add ( i > 0 ? "," : "" ).add ( each == node_kind::NAME || each == node_kind::MEMBER ? from.out->nodes [ kind.kids [ i ] ].text.get ( ) : "\x01expr" );
				}
			} else {
				names.add ( "\x01expr" );
			}

			from.out->nodes [ one ].text = base::text ( names.get ( ) );

			if ( py_is_word ( from, "as" ) ) {
				from.at++;

				const token& alias = parser_peek ( from, 0 );

				if ( alias.kind != token_kind::NAME )
					return py_fail ( from, "invalid syntax" );

				int32_t name = parser_node ( from, node_kind::NAME );

				from.out->nodes [ name ].text = alias.text;
				from.at++;
				tree_kid ( *from.out, one, name );
			} else {
				tree_kid ( *from.out, one, -1 );
			}

			tree_kid ( *from.out, one, py_suite ( from ) );
			tree_kid ( *from.out, one, types );
		} else {
			tree_kid ( *from.out, one, -1 );
			tree_kid ( *from.out, one, py_suite ( from ) );
		}

		tree_kid ( *from.out, made, one );
	}

	if ( py_is_word ( from, "else" ) ) {
		from.at++;

		int32_t extra = py_suite ( from );

		tree_kid ( *from.out, body, extra );
	}

	if ( py_is_word ( from, "finally" ) ) {
		from.at++;
		from.out->nodes [ made ].whole = 1;
		tree_kid ( *from.out, made, py_suite ( from ) );
		handled = true;
	}

	if ( !handled )
		return py_fail ( from, "expected 'except' or 'finally' block" );

	return made;
}

int32_t script::py_import ( parser& from ) {
	bool from_form = py_is_word ( from, "from" );
	int32_t group = parser_node ( from, node_kind::BLOCK );

	from.at++;

	base::writer module;

	for ( ;; ) {
		const token& part = parser_peek ( from, 0 );

		if ( part.kind != token_kind::NAME )
			return py_fail ( from, "invalid syntax" );

		module.add ( part.text.get ( ) );
		from.at++;

		if ( !parser_take ( from, "." ) )
			break;

		module.add ( "." );
	}

	if ( !from_form ) {
		for ( ;; ) {
			int32_t made = py_text ( from, node_kind::IMPORT, module.get ( ) );
			const char* bound = module.get ( );
			base::writer first;

			for ( int32_t i = 0; bound [ i ] && bound [ i ] != '.'; i++ )
				first.letter ( bound [ i ] );

			if ( py_is_word ( from, "as" ) ) {
				from.at++;
				from.out->nodes [ made ].real = 1.0;
				tree_kid ( *from.out, made, py_text ( from, node_kind::TEXT, parser_peek ( from, 0 ).text.get ( ) ) );
				from.at++;
			} else {
				tree_kid ( *from.out, made, py_text ( from, node_kind::TEXT, first.get ( ) ) );
			}

			tree_kid ( *from.out, group, made );

			if ( !parser_take ( from, "," ) )
				break;

			module.clear ( );

			const token& next = parser_peek ( from, 0 );

			if ( next.kind != token_kind::NAME )
				return py_fail ( from, "invalid syntax" );

			module.add ( next.text.get ( ) );
			from.at++;

			while ( parser_take ( from, "." ) ) {
				const token& part = parser_peek ( from, 0 );

				if ( part.kind != token_kind::NAME )
					return py_fail ( from, "invalid syntax" );

				module.add ( "." ).add ( part.text.get ( ) );
				from.at++;
			}
		}

		return group;
	}

	if ( !py_is_word ( from, "import" ) )
		return py_fail ( from, "expected 'import'" );

	from.at++;

	if ( parser_is ( from, "*" ) )
		return py_fail ( from, "from ... import * is not supported; name what you need" );

	bool wrapped = parser_take ( from, "(" );
	int32_t made = py_text ( from, node_kind::IMPORT, module.get ( ) );

	from.out->nodes [ made ].whole = 1;

	while ( !from.failed ) {
		const token& name = parser_peek ( from, 0 );

		if ( name.kind != token_kind::NAME )
			return py_fail ( from, "invalid syntax" );

		from.at++;
		tree_kid ( *from.out, made, py_text ( from, node_kind::TEXT, name.text.get ( ) ) );

		if ( py_is_word ( from, "as" ) ) {
			from.at++;
			tree_kid ( *from.out, made, py_text ( from, node_kind::TEXT, parser_peek ( from, 0 ).text.get ( ) ) );
			from.at++;
		} else {
			tree_kid ( *from.out, made, py_text ( from, node_kind::TEXT, name.text.get ( ) ) );
		}

		if ( !parser_take ( from, "," ) || ( wrapped && parser_is ( from, ")" ) ) )
			break;
	}

	if ( wrapped )
		py_expect ( from, ")" );

	tree_kid ( *from.out, group, made );

	return group;
}

int32_t script::py_simple ( parser& from ) {
	if ( py_is_word ( from, "pass" ) ) {
		int32_t made = parser_node ( from, node_kind::BLOCK );

		from.at++;

		return made;
	}

	if ( py_is_word ( from, "break" ) || py_is_word ( from, "continue" ) ) {
		int32_t made = parser_node ( from, py_is_word ( from, "break" ) ? node_kind::BREAK : node_kind::CONTINUE );

		from.at++;

		return made;
	}

	if ( py_is_word ( from, "return" ) ) {
		int32_t made = parser_node ( from, node_kind::RETURN );

		from.at++;

		if ( !py_end_of_line ( from ) )
			tree_kid ( *from.out, made, py_tests ( from ) );

		return made;
	}

	if ( py_is_word ( from, "yield" ) ) {
		int32_t line = parser_peek ( from, 0 ).line;
		int32_t column = parser_peek ( from, 0 ).column;
		int32_t made = py_yield_value ( from );
		int32_t statement = tree_add ( *from.out, node_kind::EXPRESSION, line, column );

		tree_kid ( *from.out, statement, made );

		return statement;
	}

	if ( py_is_word ( from, "raise" ) ) {
		int32_t made = parser_node ( from, node_kind::RAISE );

		from.at++;

		if ( !py_end_of_line ( from ) ) {
			int32_t error = py_test ( from );

			if ( py_is_word ( from, "from" ) ) {
				from.at++;
				error = py_call ( from, "__raise_from__", error, py_test ( from ) );
			}

			tree_kid ( *from.out, made, error );
		}

		return made;
	}

	if ( py_is_word ( from, "global" ) || py_is_word ( from, "nonlocal" ) ) {
		base::writer names;
		int32_t made = parser_node ( from, node_kind::BLOCK );

		names.add ( py_is_word ( from, "global" ) ? "global:" : "nonlocal:" );
		from.at++;

		for ( ;; ) {
			const token& name = parser_peek ( from, 0 );

			if ( name.kind != token_kind::NAME )
				return py_fail ( from, "invalid syntax" );

			names.add ( name.text.get ( ) );
			from.at++;

			if ( !parser_take ( from, "," ) )
				break;

			names.add ( "," );
		}

		from.out->nodes [ made ].text = base::text ( names.get ( ) );

		return made;
	}

	if ( py_is_word ( from, "del" ) ) {
		int32_t made = parser_node ( from, node_kind::BLOCK );

		from.at++;

		for ( ;; ) {
			int32_t target = py_binary ( from, 1 );
			node_kind kind = from.out->nodes [ target ].kind;
			int32_t owner = kind == node_kind::INDEX ? from.out->nodes [ target ].kids [ 0 ] : -1;
			int32_t key = kind == node_kind::INDEX ? from.out->nodes [ target ].kids [ 1 ] : -1;
			int32_t statement = parser_node ( from, node_kind::EXPRESSION );

			if ( kind == node_kind::INDEX ) {
				tree_kid ( *from.out, statement, py_call ( from, "__delete__", owner, key ) );
			} else if ( py_slice_target ( from, target ) ) {
				from.out->nodes [ from.out->nodes [ target ].kids [ 0 ] ].text = base::text ( "__delslice__" );
				tree_kid ( *from.out, statement, target );
			} else if ( kind == node_kind::MEMBER ) {
				int32_t label = parser_node ( from, node_kind::TEXT );

				from.out->nodes [ label ].text = from.out->nodes [ target ].text;
				tree_kid ( *from.out, statement, py_call ( from, "delattr", from.out->nodes [ target ].kids [ 0 ], label ) );
			} else if ( kind == node_kind::NAME ) {
				int32_t assign = parser_node ( from, node_kind::ASSIGN );

				tree_kid ( *from.out, assign, target );
				tree_kid ( *from.out, assign, py_call ( from, "__pyunbound__", -1, -1 ) );
				tree_kid ( *from.out, statement, assign );
			} else {
				return py_fail ( from, "cannot delete this" );
			}

			tree_kid ( *from.out, made, statement );

			if ( !parser_take ( from, "," ) )
				break;
		}

		return made;
	}

	if ( py_is_word ( from, "assert" ) ) {
		int32_t made = parser_node ( from, node_kind::IF );
		int32_t negate = parser_node ( from, node_kind::UNARY );

		from.at++;
		from.out->nodes [ negate ].how = op::NOT;
		tree_kid ( *from.out, negate, py_test ( from ) );

		int32_t message = parser_take ( from, "," ) ? py_test ( from ) : -1;
		int32_t raise = parser_node ( from, node_kind::RAISE );

		tree_kid ( *from.out, raise, py_call ( from, "AssertionError", message, -1 ) );
		tree_kid ( *from.out, made, negate );
		tree_kid ( *from.out, made, raise );

		return made;
	}

	if ( py_is_word ( from, "import" ) || py_is_word ( from, "from" ) )
		return py_import ( from );

	if ( py_is_word ( from, "with" ) || py_is_word ( from, "async" ) )
		return py_fail ( from, "invalid syntax" );

	int32_t first = py_tests ( from );

	if ( from.failed )
		return -1;

	int32_t noted = -1;

	if ( parser_take ( from, ":" ) ) {
		int32_t start = from.at;
		int32_t annotation = py_test ( from );

		if ( from.failed )
			return -1;

		if ( from.class_body && from.function_depth == 0 && from.out->nodes [ first ].kind == node_kind::NAME )
			noted = py_annotation_store ( from, from.out->nodes [ first ].text, annotation, start, from.at );

		if ( !parser_is ( from, "=" ) )
			return noted >= 0 ? noted : parser_node ( from, node_kind::BLOCK );
	}

	const char* names [ 12 ] = { "+=", "-=", "*=", "/=", "//=", "%=", "**=", "&=", "|=", "^=", "<<=", ">>=" };
	const op hows [ 12 ] = { op::ADD, op::SUBTRACT, op::MULTIPLY, op::DIVIDE, op::FLOOR_DIVIDE, op::REMAINDER, op::POWER, op::BIT_AND, op::BIT_OR, op::BIT_XOR, op::SHIFT_LEFT, op::SHIFT_RIGHT };

	for ( int32_t i = 0; i < 12; i++ ) {
		if ( !parser_is ( from, names [ i ] ) )
			continue;

		node_kind kind = from.out->nodes [ first ].kind;

		if ( kind != node_kind::NAME && kind != node_kind::INDEX && kind != node_kind::MEMBER )
			return py_fail ( from, "'expression' is an illegal expression for augmented assignment" );

		int32_t assign = parser_node ( from, node_kind::ASSIGN );

		from.at++;
		from.out->nodes [ assign ].how = hows [ i ];
		tree_kid ( *from.out, assign, first );
		tree_kid ( *from.out, assign, py_is_word ( from, "yield" ) ? py_yield_value ( from ) : py_tests ( from ) );

		int32_t statement = parser_node ( from, node_kind::EXPRESSION );

		tree_kid ( *from.out, statement, assign );

		return statement;
	}

	if ( !parser_is ( from, "=" ) ) {
		int32_t statement = parser_node ( from, node_kind::EXPRESSION );

		tree_kid ( *from.out, statement, first );

		return statement;
	}

	base::list < int32_t > targets;

	targets.push ( first );

	int32_t value = -1;

	while ( !from.failed && parser_take ( from, "=" ) ) {
		value = py_is_word ( from, "yield" ) ? py_yield_value ( from ) : py_tests ( from );

		if ( parser_is ( from, "=" ) )
			targets.push ( value );
	}

	if ( targets.count ( ) == 1 && py_slice_target ( from, targets [ 0 ] ) ) {
		int32_t call = targets [ 0 ];
		int32_t statement = parser_node ( from, node_kind::EXPRESSION );

		from.out->nodes [ from.out->nodes [ call ].kids [ 0 ] ].text = base::text ( "__setslice__" );
		tree_kid ( *from.out, call, value );
		tree_kid ( *from.out, statement, call );

		return statement;
	}

	for ( int32_t target : targets ) {
		node_kind kind = from.out->nodes [ target ].kind;

		if ( kind != node_kind::NAME && kind != node_kind::INDEX && kind != node_kind::MEMBER && kind != node_kind::TUPLE && kind != node_kind::LIST )
			return py_fail ( from, "cannot assign to expression" );
	}

	for ( int32_t i = targets.count ( ) - 1; i >= 0; i-- ) {
		int32_t assign = parser_node ( from, node_kind::ASSIGN );

		tree_kid ( *from.out, assign, targets [ i ] );
		tree_kid ( *from.out, assign, value );
		value = assign;
	}

	int32_t statement = parser_node ( from, node_kind::EXPRESSION );

	tree_kid ( *from.out, statement, value );

	if ( noted < 0 )
		return statement;

	int32_t both = parser_node ( from, node_kind::BLOCK );

	tree_kid ( *from.out, both, statement );
	tree_kid ( *from.out, both, noted );

	return both;
}

void script::py_line ( parser& from, int32_t block ) {
	for ( ;; ) {
		tree_kid ( *from.out, block, py_simple ( from ) );

		if ( from.failed )
			return;

		if ( parser_take ( from, ";" ) ) {
			if ( parser_peek ( from, 0 ).kind == token_kind::NEWLINE || parser_peek ( from, 0 ).kind == token_kind::END )
				break;

			continue;
		}

		break;
	}

	if ( parser_peek ( from, 0 ).kind == token_kind::NEWLINE ) {
		from.at++;

		return;
	}

	if ( parser_peek ( from, 0 ).kind != token_kind::END && parser_peek ( from, 0 ).kind != token_kind::DEDENT )
		py_fail ( from, "invalid syntax" );
}

void script::py_statement ( parser& from, int32_t block ) {
	if ( ++from.depth > parser_depth_limit ) {
		py_fail ( from, "too many statically nested blocks" );

		return;
	}

	if ( py_is_word ( from, "if" ) ) {
		tree_kid ( *from.out, block, py_if ( from ) );
	} else if ( py_is_word ( from, "while" ) ) {
		int32_t made = parser_node ( from, node_kind::WHILE );

		from.at++;
		tree_kid ( *from.out, made, py_test ( from ) );
		tree_kid ( *from.out, made, py_suite ( from ) );
		tree_kid ( *from.out, block, made );

		if ( py_is_word ( from, "else" ) ) {
			from.at++;
			tree_kid ( *from.out, made, py_suite ( from ) );
		}
	} else if ( py_is_word ( from, "for" ) ) {
		int32_t made = parser_node ( from, node_kind::FOR_IN );

		from.at++;

		int32_t target = py_target_list ( from );

		if ( !py_is_word ( from, "in" ) ) {
			py_fail ( from, "expected 'in'" );

			return;
		}

		from.at++;
		tree_kid ( *from.out, made, py_tests ( from ) );
		tree_kid ( *from.out, made, py_suite ( from ) );
		tree_kid ( *from.out, made, target );
		tree_kid ( *from.out, block, made );

		if ( py_is_word ( from, "else" ) ) {
			from.at++;
			tree_kid ( *from.out, made, py_suite ( from ) );
		}
	} else if ( py_is_word ( from, "def" ) ) {
		tree_kid ( *from.out, block, py_def ( from, -1 ) );
	} else if ( py_is_word ( from, "class" ) ) {
		tree_kid ( *from.out, block, py_class ( from, -1 ) );
	} else if ( parser_is ( from, "@" ) ) {
		int32_t decorators = parser_node ( from, node_kind::LIST );

		while ( !from.failed && parser_take ( from, "@" ) ) {
			tree_kid ( *from.out, decorators, py_test ( from ) );

			if ( parser_peek ( from, 0 ).kind == token_kind::NEWLINE )
				from.at++;
		}

		if ( py_is_word ( from, "async" ) && parser_peek ( from, 1 ).kind == token_kind::NAME && parser_peek ( from, 1 ).text.is ( "def" ) ) {
			from.at++;
			from.async_next = true;
		}

		if ( py_is_word ( from, "class" ) ) {
			tree_kid ( *from.out, block, py_class ( from, decorators ) );
		} else if ( !py_is_word ( from, "def" ) ) {
			py_fail ( from, "decorators must come before a def or class" );

			return;
		} else {
			tree_kid ( *from.out, block, py_def ( from, decorators ) );
		}
	} else if ( py_is_word ( from, "async" ) ) {
		from.at++;

		if ( py_is_word ( from, "def" ) ) {
			from.async_next = true;
			tree_kid ( *from.out, block, py_def ( from, -1 ) );
		} else if ( py_is_word ( from, "with" ) ) {
			tree_kid ( *from.out, block, py_with ( from, true ) );
		} else if ( py_is_word ( from, "for" ) ) {
			tree_kid ( *from.out, block, py_async_for ( from ) );
		} else {
			py_fail ( from, "invalid syntax" );
		}
	} else if ( py_is_word ( from, "try" ) ) {
		tree_kid ( *from.out, block, py_try ( from ) );
	} else if ( py_is_word ( from, "with" ) ) {
		tree_kid ( *from.out, block, py_with ( from, false ) );
	} else if ( parser_peek ( from, 0 ).kind == token_kind::INDENT ) {
		py_fail ( from, "unexpected indent" );
	} else {
		py_line ( from, block );
	}

	from.depth--;
}

bool script::py_parse ( const char* source, tree& out, base::writer& error ) {
	parser from;

	from.out = &out;
	from.error = &error;

	if ( !py_tokens ( source, from.tokens, error ) )
		return false;

	out.root = tree_add ( out, node_kind::PROGRAM, 1, 1 );

	while ( !from.failed && parser_peek ( from, 0 ).kind != token_kind::END ) {
		if ( parser_peek ( from, 0 ).kind == token_kind::NEWLINE ) {
			from.at++;
			continue;
		}

		py_statement ( from, out.root );
	}

	return !from.failed;
}