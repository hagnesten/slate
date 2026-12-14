#include "script/ssc_parser/ssc_parser.h"
#include "base/strings/strings.h"

const script::token& script::parser_peek ( const parser& from, int32_t ahead ) {
	int32_t at = from.at + ahead;

	if ( at < 0 )
		at = 0;

	return from.tokens [ at < from.tokens.count ( ) ? at : from.tokens.count ( ) - 1 ];
}

bool script::parser_is ( const parser& from, const char* mark ) {
	const token& now = parser_peek ( from, 0 );

	return now.kind == token_kind::MARK && now.text.is ( mark );
}

bool script::parser_word ( const parser& from, const char* word ) {
	const token& now = parser_peek ( from, 0 );

	return now.kind == token_kind::NAME && now.text.is ( word );
}

bool script::parser_keyword ( const char* word ) {
	const char* words [ 26 ] = { "let", "const", "var", "fn", "function", "return", "if", "else", "while", "for", "in", "of", "switch", "case", "default", "break", "continue", "true", "false", "null", "include", "do", "try", "catch", "finally", "throw" };

	for ( const char* each : words )
		if ( base::equal ( each, word ) )
			return true;

	return false;
}

int32_t script::parser_fail ( parser& from, const char* message ) {
	if ( !from.failed ) {
		const token& now = parser_peek ( from, 0 );

		from.error->number ( now.line ).add ( ":" ).number ( now.column ).add ( ": " ).add ( message );

		if ( now.kind == token_kind::END )
			from.error->add ( ", but the script ended" );
		else if ( now.kind == token_kind::MARK || now.kind == token_kind::NAME )
			from.error->add ( ", found '" ).add ( now.text.get ( ) ).add ( "'" );
	}

	from.failed = true;

	return -1;
}

bool script::parser_take ( parser& from, const char* mark ) {
	if ( !parser_is ( from, mark ) )
		return false;

	from.at++;

	return true;
}

bool script::parser_expect ( parser& from, const char* mark ) {
	if ( parser_take ( from, mark ) )
		return true;

	base::writer message;

	message.add ( "expected '" ).add ( mark ).add ( "'" );
	parser_fail ( from, message.get ( ) );

	return false;
}

int32_t script::parser_node ( parser& from, node_kind kind ) {
	const token& now = parser_peek ( from, 0 );

	return tree_add ( *from.out, kind, now.line, now.column );
}

int32_t script::binary_rank ( const parser& from, op& how ) {
	const token& now = parser_peek ( from, 0 );
	const char* names [ 17 ] = { "||", "&&", "|", "^", "&", "==", "!=", "<", "<=", ">", ">=", "<<", ">>", "+", "-", "*", "/" };
	const int32_t ranks [ 17 ] = { 1, 2, 3, 4, 5, 6, 6, 7, 7, 7, 7, 8, 8, 9, 9, 10, 10 };
	const op hows [ 17 ] = { op::NONE, op::NONE, op::BIT_OR, op::BIT_XOR, op::BIT_AND, op::EQUAL, op::NOT_EQUAL, op::LESS, op::LESS_EQUAL, op::GREATER, op::GREATER_EQUAL, op::SHIFT_LEFT, op::SHIFT_RIGHT, op::ADD, op::SUBTRACT, op::MULTIPLY, op::DIVIDE };

	if ( now.kind != token_kind::MARK )
		return 0;

	if ( now.text.is ( "%" ) ) {
		how = op::REMAINDER;

		return 10;
	}

	if ( now.text.is ( "**" ) ) {
		how = op::POWER;

		return 11;
	}

	for ( int32_t i = 0; i < 17; i++ ) {
		if ( now.text.is ( names [ i ] ) ) {
			how = hows [ i ];

			return ranks [ i ];
		}
	}

	return 0;
}

int32_t script::parse_primary ( parser& from ) {
	const token& now = parser_peek ( from, 0 );

	if ( now.kind == token_kind::INT ) {
		int32_t made = parser_node ( from, node_kind::INT );

		from.out->nodes [ made ].whole = now.whole;
		from.at++;

		return made;
	}

	if ( now.kind == token_kind::REAL ) {
		int32_t made = parser_node ( from, node_kind::REAL );

		from.out->nodes [ made ].real = now.real;
		from.at++;

		return made;
	}

	if ( now.kind == token_kind::TEXT ) {
		int32_t made = parser_node ( from, node_kind::TEXT );

		from.out->nodes [ made ].text = now.text;
		from.at++;

		return made;
	}

	if ( now.kind == token_kind::NAME ) {
		if ( now.text.is ( "true" ) || now.text.is ( "false" ) || now.text.is ( "null" ) ) {
			int32_t made = parser_node ( from, now.text.is ( "true" ) ? node_kind::TRUE_VALUE : now.text.is ( "false" ) ? node_kind::FALSE_VALUE : node_kind::NONE_VALUE );

			from.at++;

			return made;
		}

		if ( now.text.is ( "fn" ) || now.text.is ( "function" ) )
			return parse_function ( from, false );

		if ( parser_keyword ( now.text.get ( ) ) )
			return parser_fail ( from, "expected a value" );

		int32_t made = parser_node ( from, node_kind::NAME );

		from.out->nodes [ made ].text = now.text;
		from.at++;

		return made;
	}

	if ( parser_take ( from, "(" ) ) {
		int32_t inner = parse_expression ( from );

		parser_expect ( from, ")" );

		return inner;
	}

	if ( parser_is ( from, "[" ) ) {
		int32_t made = parser_node ( from, node_kind::LIST );

		from.at++;

		while ( !from.failed && !parser_is ( from, "]" ) ) {
			tree_kid ( *from.out, made, parse_expression ( from ) );

			if ( !parser_take ( from, "," ) )
				break;
		}

		parser_expect ( from, "]" );

		return made;
	}

	if ( parser_is ( from, "{" ) ) {
		int32_t made = parser_node ( from, node_kind::MAP );

		from.at++;

		while ( !from.failed && !parser_is ( from, "}" ) ) {
			const token& key = parser_peek ( from, 0 );
			int32_t key_node = -1;

			if ( key.kind == token_kind::NAME || key.kind == token_kind::TEXT ) {
				key_node = parser_node ( from, node_kind::TEXT );
				from.out->nodes [ key_node ].text = key.text;
				from.at++;
			} else if ( key.kind == token_kind::INT ) {
				key_node = parse_primary ( from );
			} else if ( parser_take ( from, "[" ) ) {
				key_node = parse_expression ( from );
				parser_expect ( from, "]" );
			} else {
				return parser_fail ( from, "expected a map key" );
			}

			parser_expect ( from, ":" );
			tree_kid ( *from.out, made, key_node );
			tree_kid ( *from.out, made, parse_expression ( from ) );

			if ( !parser_take ( from, "," ) )
				break;
		}

		parser_expect ( from, "}" );

		return made;
	}

	return parser_fail ( from, "expected a value" );
}

int32_t script::parse_postfix ( parser& from ) {
	int32_t made = parse_primary ( from );

	while ( !from.failed ) {
		if ( parser_is ( from, "(" ) ) {
			int32_t call = parser_node ( from, node_kind::CALL );

			from.at++;
			tree_kid ( *from.out, call, made );

			while ( !from.failed && !parser_is ( from, ")" ) ) {
				const token& name = parser_peek ( from, 0 );
				const token& after = parser_peek ( from, 1 );

				if ( name.kind == token_kind::NAME && after.kind == token_kind::MARK && after.text.is ( ":" ) ) {
					int32_t named = parser_node ( from, node_kind::NAMED );

					from.out->nodes [ named ].text = name.text;
					from.at += 2;
					tree_kid ( *from.out, named, parse_expression ( from ) );
					tree_kid ( *from.out, call, named );
				} else {
					tree_kid ( *from.out, call, parse_expression ( from ) );
				}

				if ( !parser_take ( from, "," ) )
					break;
			}

			parser_expect ( from, ")" );
			made = call;
		} else if ( parser_is ( from, "[" ) ) {
			int32_t index = parser_node ( from, node_kind::INDEX );

			from.at++;
			tree_kid ( *from.out, index, made );
			tree_kid ( *from.out, index, parse_expression ( from ) );
			parser_expect ( from, "]" );
			made = index;
		} else if ( parser_is ( from, "." ) ) {
			int32_t member = parser_node ( from, node_kind::MEMBER );

			from.at++;

			const token& name = parser_peek ( from, 0 );

			if ( name.kind != token_kind::NAME )
				return parser_fail ( from, "expected a name after '.'" );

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

int32_t script::parse_unary ( parser& from ) {
	op how = op::NONE;

	if ( parser_is ( from, "-" ) )
		how = op::NEGATE;
	else if ( parser_is ( from, "!" ) )
		how = op::NOT;
	else if ( parser_is ( from, "~" ) )
		how = op::BIT_NOT;
	else if ( parser_is ( from, "+" ) )
		how = op::ADD;

	if ( how == op::NONE )
		return parse_postfix ( from );

	int32_t made = parser_node ( from, node_kind::UNARY );

	from.at++;

	if ( ++from.depth > parser_depth_limit )
		return parser_fail ( from, "the expression is nested too deeply" );

	from.out->nodes [ made ].how = how;
	tree_kid ( *from.out, made, parse_binary ( from, 11 ) );
	from.depth--;

	return made;
}

int32_t script::parse_binary ( parser& from, int32_t rank ) {
	if ( ++from.depth > parser_depth_limit )
		return parser_fail ( from, "the expression is nested too deeply" );

	int32_t left = parse_unary ( from );

	while ( !from.failed ) {
		op how = op::NONE;
		int32_t found = binary_rank ( from, how );

		if ( found == 0 || found < rank )
			break;

		const token& mark = parser_peek ( from, 0 );
		node_kind kind = mark.text.is ( "&&" ) ? node_kind::AND : mark.text.is ( "||" ) ? node_kind::OR : node_kind::BINARY;
		int32_t made = parser_node ( from, kind );

		from.at++;
		from.out->nodes [ made ].how = how;
		tree_kid ( *from.out, made, left );
		tree_kid ( *from.out, made, parse_binary ( from, how == op::POWER ? found : found + 1 ) );
		left = made;
	}

	from.depth--;

	return left;
}

int32_t script::parse_pick ( parser& from ) {
	int32_t test = parse_binary ( from, 1 );

	if ( !parser_is ( from, "?" ) )
		return test;

	int32_t made = parser_node ( from, node_kind::PICK );

	from.at++;
	tree_kid ( *from.out, made, test );
	tree_kid ( *from.out, made, parse_expression ( from ) );
	parser_expect ( from, ":" );
	tree_kid ( *from.out, made, parse_expression ( from ) );

	return made;
}

int32_t script::parse_expression ( parser& from ) {
	int32_t target = parse_pick ( from );
	const char* names [ 9 ] = { "=", "+=", "-=", "*=", "/=", "%=", "**=", "<<=", ">>=" };
	const op hows [ 9 ] = { op::NONE, op::ADD, op::SUBTRACT, op::MULTIPLY, op::DIVIDE, op::REMAINDER, op::POWER, op::SHIFT_LEFT, op::SHIFT_RIGHT };

	for ( int32_t i = 0; i < 9 && !from.failed; i++ ) {
		if ( !parser_is ( from, names [ i ] ) )
			continue;

		node_kind kind = from.out->nodes [ target ].kind;

		if ( kind != node_kind::NAME && kind != node_kind::INDEX && kind != node_kind::MEMBER )
			return parser_fail ( from, "only a name, an index or a member can be assigned" );

		int32_t made = parser_node ( from, node_kind::ASSIGN );

		from.at++;
		from.out->nodes [ made ].how = hows [ i ];
		tree_kid ( *from.out, made, target );
		tree_kid ( *from.out, made, parse_expression ( from ) );

		return made;
	}

	return target;
}

int32_t script::parse_function ( parser& from, bool named ) {
	int32_t made = parser_node ( from, node_kind::FUNCTION );

	from.at++;

	if ( parser_peek ( from, 0 ).kind == token_kind::NAME && !parser_keyword ( parser_peek ( from, 0 ).text.get ( ) ) ) {
		from.out->nodes [ made ].text = parser_peek ( from, 0 ).text;
		from.at++;
	} else if ( named ) {
		return parser_fail ( from, "expected the function's name" );
	}

	parser_expect ( from, "(" );

	while ( !from.failed && !parser_is ( from, ")" ) ) {
		const token& name = parser_peek ( from, 0 );

		if ( name.kind != token_kind::NAME || parser_keyword ( name.text.get ( ) ) )
			return parser_fail ( from, "expected a parameter name" );

		int32_t param = parser_node ( from, node_kind::NAME );

		from.out->nodes [ param ].text = name.text;
		from.at++;
		tree_kid ( *from.out, made, param );

		if ( !parser_take ( from, "," ) )
			break;
	}

	parser_expect ( from, ")" );
	tree_kid ( *from.out, made, parse_block ( from ) );

	return made;
}

int32_t script::parse_block ( parser& from ) {
	int32_t made = parser_node ( from, node_kind::BLOCK );

	if ( !parser_expect ( from, "{" ) )
		return made;

	while ( !from.failed && !parser_is ( from, "}" ) && parser_peek ( from, 0 ).kind != token_kind::END )
		tree_kid ( *from.out, made, parse_statement ( from ) );

	parser_expect ( from, "}" );

	return made;
}

int32_t script::parse_let ( parser& from ) {
	int32_t made = parser_node ( from, node_kind::LET );

	from.at++;

	const token& name = parser_peek ( from, 0 );

	if ( name.kind != token_kind::NAME || parser_keyword ( name.text.get ( ) ) )
		return parser_fail ( from, "expected a variable name" );

	from.out->nodes [ made ].text = name.text;
	from.at++;

	if ( parser_take ( from, "=" ) )
		tree_kid ( *from.out, made, parse_expression ( from ) );

	return made;
}

int32_t script::parse_for ( parser& from ) {
	int32_t start = parser_node ( from, node_kind::FOR );

	from.at++;
	parser_expect ( from, "(" );

	int32_t skip = parser_word ( from, "let" ) || parser_word ( from, "var" ) || parser_word ( from, "const" ) ? 1 : 0;
	const token& name = parser_peek ( from, skip );
	const token& after = parser_peek ( from, skip + 1 );

	if ( name.kind == token_kind::NAME && after.kind == token_kind::NAME && ( after.text.is ( "in" ) || after.text.is ( "of" ) ) ) {
		from.out->nodes [ start ].kind = node_kind::FOR_IN;
		from.out->nodes [ start ].text = name.text;
		from.at += skip + 2;
		tree_kid ( *from.out, start, parse_expression ( from ) );
		parser_expect ( from, ")" );
		tree_kid ( *from.out, start, parse_block ( from ) );

		return start;
	}

	if ( parser_is ( from, ";" ) )
		tree_kid ( *from.out, start, -1 );
	else
		tree_kid ( *from.out, start, skip ? parse_let ( from ) : parse_expression ( from ) );

	parser_expect ( from, ";" );
	tree_kid ( *from.out, start, parser_is ( from, ";" ) ? -1 : parse_expression ( from ) );
	parser_expect ( from, ";" );
	tree_kid ( *from.out, start, parser_is ( from, ")" ) ? -1 : parse_expression ( from ) );
	parser_expect ( from, ")" );
	tree_kid ( *from.out, start, parse_block ( from ) );

	return start;
}

int32_t script::parse_switch ( parser& from ) {
	int32_t made = parser_node ( from, node_kind::SWITCH );

	from.at++;
	parser_expect ( from, "(" );
	tree_kid ( *from.out, made, parse_expression ( from ) );
	parser_expect ( from, ")" );
	parser_expect ( from, "{" );

	while ( !from.failed && !parser_is ( from, "}" ) ) {
		int32_t one = parser_node ( from, node_kind::CASE );

		if ( parser_word ( from, "case" ) ) {
			from.at++;
			tree_kid ( *from.out, one, parse_expression ( from ) );
		} else if ( parser_word ( from, "default" ) ) {
			from.at++;
			tree_kid ( *from.out, one, -1 );
		} else {
			return parser_fail ( from, "expected case or default" );
		}

		parser_expect ( from, ":" );

		while ( !from.failed && !parser_is ( from, "}" ) && !parser_word ( from, "case" ) && !parser_word ( from, "default" ) && parser_peek ( from, 0 ).kind != token_kind::END )
			tree_kid ( *from.out, one, parse_statement ( from ) );

		tree_kid ( *from.out, made, one );
	}

	parser_expect ( from, "}" );

	return made;
}

int32_t script::parse_statement ( parser& from ) {
	int32_t made = -1;

	if ( ++from.depth > parser_depth_limit )
		return parser_fail ( from, "the script is nested too deeply" );

	if ( parser_is ( from, "{" ) ) {
		made = parse_block ( from );
	} else if ( parser_take ( from, ";" ) ) {
		made = tree_add ( *from.out, node_kind::BLOCK, parser_peek ( from, 0 ).line, parser_peek ( from, 0 ).column );
	} else if ( parser_word ( from, "let" ) || parser_word ( from, "var" ) || parser_word ( from, "const" ) ) {
		made = parse_let ( from );
		parser_end ( from );
	} else if ( ( parser_word ( from, "fn" ) || parser_word ( from, "function" ) ) && parser_peek ( from, 1 ).kind == token_kind::NAME ) {
		made = parse_function ( from, true );
	} else if ( parser_word ( from, "if" ) ) {
		made = parser_node ( from, node_kind::IF );
		from.at++;
		parser_expect ( from, "(" );
		tree_kid ( *from.out, made, parse_expression ( from ) );
		parser_expect ( from, ")" );
		tree_kid ( *from.out, made, parse_statement ( from ) );

		if ( parser_word ( from, "else" ) ) {
			from.at++;
			tree_kid ( *from.out, made, parse_statement ( from ) );
		}
	} else if ( parser_word ( from, "while" ) ) {
		made = parser_node ( from, node_kind::WHILE );
		from.at++;
		parser_expect ( from, "(" );
		tree_kid ( *from.out, made, parse_expression ( from ) );
		parser_expect ( from, ")" );
		tree_kid ( *from.out, made, parse_statement ( from ) );
	} else if ( parser_word ( from, "for" ) ) {
		made = parse_for ( from );
	} else if ( parser_word ( from, "switch" ) ) {
		made = parse_switch ( from );
	} else if ( parser_word ( from, "break" ) || parser_word ( from, "continue" ) ) {
		made = parser_node ( from, parser_word ( from, "break" ) ? node_kind::BREAK : node_kind::CONTINUE );
		from.at++;
		parser_end ( from );
	} else if ( parser_word ( from, "return" ) ) {
		made = parser_node ( from, node_kind::RETURN );
		from.at++;

		if ( !parser_is ( from, ";" ) && !parser_is ( from, "}" ) && parser_peek ( from, 0 ).kind != token_kind::END )
			tree_kid ( *from.out, made, parse_expression ( from ) );

		parser_end ( from );
	} else if ( parser_word ( from, "try" ) ) {
		made = parser_node ( from, node_kind::TRY );
		from.at++;
		tree_kid ( *from.out, made, parse_block ( from ) );

		bool handled = false;

		if ( parser_word ( from, "catch" ) ) {
			int32_t one = parser_node ( from, node_kind::HANDLER );

			from.at++;
			handled = true;

			if ( parser_take ( from, "(" ) ) {
				const token& name = parser_peek ( from, 0 );

				if ( name.kind != token_kind::NAME || parser_keyword ( name.text.get ( ) ) )
					return parser_fail ( from, "expected the error's name" );

				int32_t alias = parser_node ( from, node_kind::NAME );

				from.out->nodes [ alias ].text = name.text;
				from.at++;
				parser_expect ( from, ")" );
				tree_kid ( *from.out, one, alias );
			} else {
				tree_kid ( *from.out, one, -1 );
			}

			tree_kid ( *from.out, one, parse_block ( from ) );
			tree_kid ( *from.out, made, one );
		}

		if ( parser_word ( from, "finally" ) ) {
			from.at++;
			from.out->nodes [ made ].whole = 1;
			tree_kid ( *from.out, made, parse_block ( from ) );
			handled = true;
		}

		if ( !handled )
			return parser_fail ( from, "try needs catch or finally" );
	} else if ( parser_word ( from, "throw" ) ) {
		made = parser_node ( from, node_kind::RAISE );
		from.at++;

		if ( !parser_is ( from, ";" ) && !parser_is ( from, "}" ) && parser_peek ( from, 0 ).kind != token_kind::END )
			tree_kid ( *from.out, made, parse_expression ( from ) );

		parser_end ( from );
	} else if ( parser_word ( from, "include" ) ) {
		made = parser_node ( from, node_kind::INCLUDE );
		from.at++;

		if ( parser_peek ( from, 0 ).kind != token_kind::TEXT )
			return parser_fail ( from, "include needs a file name in quotes" );

		from.out->nodes [ made ].text = parser_peek ( from, 0 ).text;
		from.at++;
		parser_end ( from );
	} else {
		made = parser_node ( from, node_kind::EXPRESSION );
		tree_kid ( *from.out, made, parse_expression ( from ) );
		parser_end ( from );
	}

	from.depth--;

	return made;
}

void script::parser_end ( parser& from ) {
	if ( parser_take ( from, ";" ) || parser_is ( from, "}" ) || parser_peek ( from, 0 ).kind == token_kind::END )
		return;

	if ( parser_peek ( from, 0 ).line > parser_peek ( from, -1 ).line )
		return;

	parser_fail ( from, "expected ';' or a new line" );
}

bool script::ssc_parse ( const char* source, tree& out, base::writer& error ) {
	parser from;

	from.out = &out;
	from.error = &error;

	if ( !ssc_tokens ( source, from.tokens, error ) )
		return false;

	out.root = tree_add ( out, node_kind::PROGRAM, 1, 1 );

	while ( !from.failed && parser_peek ( from, 0 ).kind != token_kind::END )
		tree_kid ( out, out.root, parse_statement ( from ) );

	return !from.failed;
}