#include "script/js_parser/js_parser.h"
#include "script/js_lexer/js_lexer.h"
#include "base/regex/regex.h"
#include "base/strings/strings.h"

bool script::js_word ( js_parser& p, const char* word ) {
	const token& now = parser_peek ( p.at, 0 );

	return now.kind == token_kind::NAME && now.text.is ( word );
}

bool script::js_mark ( js_parser& p, const char* mark ) {
	return parser_is ( p.at, mark );
}

bool script::js_take ( js_parser& p, const char* mark ) {
	return parser_take ( p.at, mark );
}

int32_t script::js_fail ( js_parser& p, const char* message ) {
	base::writer text;

	text.add ( "SyntaxError: " ).add ( message );

	return parser_fail ( p.at, text.get ( ) );
}

bool script::js_expect ( js_parser& p, const char* mark ) {
	if ( js_take ( p, mark ) )
		return true;

	base::writer message;

	message.add ( "expected '" ).add ( mark ).add ( "'" );
	js_fail ( p, message.get ( ) );

	return false;
}

bool script::js_reserved ( const char* word ) {
	const char* words [ 33 ] = { "break", "case", "catch", "class", "const", "continue", "debugger", "default", "delete", "do", "else", "export", "extends", "finally", "for", "function", "if", "import", "in", "instanceof", "new", "return", "super", "switch", "this", "throw", "try", "typeof", "var", "void", "while", "with", "yield" };

	for ( const char* each : words )
		if ( base::equal ( each, word ) )
			return true;

	return false;
}

int32_t script::js_node ( js_parser& p, node_kind kind ) {
	return parser_node ( p.at, kind );
}

int32_t script::js_name ( js_parser& p, const char* name ) {
	int32_t made = js_node ( p, node_kind::NAME );

	p.at.out->nodes [ made ].text = base::text ( name );

	return made;
}

int32_t script::js_text_node ( js_parser& p, const char* text ) {
	int32_t made = js_node ( p, node_kind::TEXT );

	p.at.out->nodes [ made ].text = base::text ( text );

	return made;
}

bool script::js_private_name ( js_parser& p, base::text& out ) {
	if ( !js_mark ( p, "#" ) || parser_peek ( p.at, 1 ).kind != token_kind::NAME )
		return false;

	base::writer made;

	made.letter ( '\x01' ).letter ( '#' ).add ( parser_peek ( p.at, 1 ).text.get ( ) );
	out = base::text ( made.get ( ), made.size ( ) );
	p.at.at += 2;

	return true;
}

int32_t script::js_call_named ( js_parser& p, const char* name ) {
	int32_t call = js_node ( p, node_kind::CALL );

	tree_kid ( *p.at.out, call, js_name ( p, name ) );

	return call;
}

void script::js_end ( js_parser& p ) {
	if ( js_take ( p, ";" ) || js_mark ( p, "}" ) || parser_peek ( p.at, 0 ).kind == token_kind::END )
		return;

	if ( parser_peek ( p.at, 0 ).line > parser_peek ( p.at, -1 ).line )
		return;

	js_fail ( p, "Unexpected token" );
}

int32_t script::js_template ( js_parser& p, const token& part ) {
	base::list < int32_t > cooked;
	base::list < int32_t > raw;
	base::list < int32_t > values;

	if ( !js_template_parts ( p, part, cooked, raw, values ) )
		return -1;

	int32_t made = cooked [ 0 ];

	for ( int32_t i = 0; i < values.count ( ); i++ ) {
		int32_t call = js_call_named ( p, "__js_String" );
		int32_t join = js_node ( p, node_kind::BINARY );
		int32_t next = js_node ( p, node_kind::BINARY );

		tree_kid ( *p.at.out, call, values [ i ] );
		p.at.out->nodes [ join ].how = op::ADD;
		tree_kid ( *p.at.out, join, made );
		tree_kid ( *p.at.out, join, call );
		p.at.out->nodes [ next ].how = op::ADD;
		tree_kid ( *p.at.out, next, join );
		tree_kid ( *p.at.out, next, cooked [ i + 1 ] );
		made = next;
	}

	return made;
}

int32_t script::js_tagged ( js_parser& p, int32_t tag, const token& part ) {
	base::list < int32_t > cooked;
	base::list < int32_t > raw;
	base::list < int32_t > values;

	if ( !js_template_parts ( p, part, cooked, raw, values ) )
		return -1;

	int32_t call = js_node ( p, node_kind::CALL );
	int32_t strings = js_call_named ( p, "__template__" );
	int32_t cooked_list = js_node ( p, node_kind::LIST );
	int32_t raw_list = js_node ( p, node_kind::LIST );

	for ( int32_t one : cooked )
		tree_kid ( *p.at.out, cooked_list, one );

	for ( int32_t one : raw )
		tree_kid ( *p.at.out, raw_list, one );

	tree_kid ( *p.at.out, strings, cooked_list );
	tree_kid ( *p.at.out, strings, raw_list );
	tree_kid ( *p.at.out, call, tag );
	tree_kid ( *p.at.out, call, strings );

	for ( int32_t one : values )
		tree_kid ( *p.at.out, call, one );

	return call;
}

bool script::js_template_parts ( js_parser& p, const token& part, base::list < int32_t >& cooked, base::list < int32_t >& raw, base::list < int32_t >& values ) {
	const char* text = part.text.get ( ) ? part.text.get ( ) : "";
	int32_t size = part.text.size;
	int32_t raw_from = 0;
	base::writer literal;

	for ( int32_t i = 0; i < size && !p.at.failed; i++ ) {
		char one = text [ i ];

		if ( one == '\\' && i + 1 < size ) {
			char next = text [ ++i ];
			const char from [ 10 ] = { 'n', 't', 'r', '0', '\\', '`', '$', '\'', '"', 'b' };
			const char to [ 10 ] = { '\n', '\t', '\r', 0, '\\', '`', '$', '\'', '"', 8 };
			bool known = false;

			for ( int32_t k = 0; k < 10 && !known; k++ ) {
				if ( next == from [ k ] ) {
					literal.letter ( to [ k ] );
					known = true;
				}
			}

			if ( !known && ( next == 'x' || next == 'u' ) ) {
				int32_t digits = next == 'x' ? 2 : 4;
				uint32_t code = 0;

				for ( int32_t k = 0; k < digits && i + 1 < size; k++ ) {
					char hex = text [ ++i ];

					code = code * 16 + static_cast < uint32_t > ( hex >= '0' && hex <= '9' ? hex - '0' : hex >= 'a' && hex <= 'f' ? hex - 'a' + 10 : hex >= 'A' && hex <= 'F' ? hex - 'A' + 10 : 0 );
				}

				char bytes [ 4 ];

				literal.add ( bytes, base::put_code ( code, bytes ) );
				known = true;
			}

			if ( !known )
				literal.letter ( next );

			continue;
		}

		if ( !( one == '$' && i + 1 < size && text [ i + 1 ] == '{' ) ) {
			literal.letter ( one );
			continue;
		}

		base::text raw_piece ( text + raw_from, i - raw_from );

		cooked.push ( js_text_node ( p, literal.size ( ) ? literal.get ( ) : "" ) );
		raw.push ( js_text_node ( p, raw_piece.get ( ) ? raw_piece.get ( ) : "" ) );
		literal.clear ( );

		int32_t depth = 0;
		int32_t end = -1;
		char quote = 0;

		for ( int32_t k = i + 2; k < size && end < 0; k++ ) {
			char c = text [ k ];

			if ( quote ) {
				if ( c == '\\' )
					k++;
				else if ( c == quote )
					quote = 0;

				continue;
			}

			if ( c == '\'' || c == '"' || c == '`' )
				quote = c;
			else if ( c == '{' )
				depth++;
			else if ( c == '}' && depth > 0 )
				depth--;
			else if ( c == '}' )
				end = k;
		}

		if ( end < 0 ) {
			js_fail ( p, "Unterminated template literal" );

			return false;
		}

		base::writer source;
		js_parser inner;

		source.add ( text + i + 2, end - i - 2 );

		if ( !js_tokens ( source.size ( ) ? source.get ( ) : "", inner.at.tokens, *p.at.error ) ) {
			p.at.failed = true;

			return false;
		}

		for ( token& each : inner.at.tokens ) {
			each.line = part.line;
			each.column = part.column;
		}

		inner.at.out = p.at.out;
		inner.at.error = p.at.error;
		inner.classes = p.classes;

		int32_t value = js_expression ( inner );

		if ( inner.at.failed ) {
			p.at.failed = true;

			return false;
		}

		values.push ( value );
		i = end;
		raw_from = end + 1;
	}

	base::text raw_piece ( text + raw_from, size - raw_from );

	cooked.push ( js_text_node ( p, literal.size ( ) ? literal.get ( ) : "" ) );
	raw.push ( js_text_node ( p, raw_piece.get ( ) ? raw_piece.get ( ) : "" ) );

	return !p.at.failed;
}

bool script::js_arrow_ahead ( js_parser& p ) {
	const token& now = parser_peek ( p.at, 0 );

	if ( now.kind == token_kind::NAME && !js_reserved ( now.text.get ( ) ) ) {
		const token& next = parser_peek ( p.at, 1 );

		return next.kind == token_kind::MARK && next.text.is ( "=>" );
	}

	if ( !js_mark ( p, "(" ) )
		return false;

	int32_t depth = 0;

	for ( int32_t i = 0; ; i++ ) {
		const token& one = parser_peek ( p.at, i );

		if ( one.kind == token_kind::END )
			return false;

		if ( one.kind != token_kind::MARK )
			continue;

		if ( one.text.is ( "(" ) || one.text.is ( "[" ) || one.text.is ( "{" ) )
			depth++;
		else if ( one.text.is ( ")" ) || one.text.is ( "]" ) || one.text.is ( "}" ) )
			depth--;

		if ( depth == 0 ) {
			const token& after = parser_peek ( p.at, i + 1 );

			return after.kind == token_kind::MARK && after.text.is ( "=>" );
		}
	}
}

void script::js_pattern_declare ( js_parser& p, int32_t pattern, int32_t value, bool fixed, base::list < int32_t >& statements ) {
	base::list < int32_t > names;
	base::list < int32_t > walk;

	walk.push ( pattern );

	while ( !walk.empty ( ) ) {
		int32_t one = walk.back ( );
		const node& item = p.at.out->nodes [ one ];

		walk.pop ( );

		if ( item.kind == node_kind::NAME ) {
			names.push ( one );
		} else if ( item.kind == node_kind::LIST ) {
			for ( int32_t kid : item.kids )
				walk.push ( kid );
		} else if ( item.kind == node_kind::MAP ) {
			for ( int32_t i = 1; i < item.kids.count ( ); i += 2 )
				walk.push ( item.kids [ i ] >= 0 ? item.kids [ i ] : item.kids [ i - 1 ] );
		} else if ( ( item.kind == node_kind::ASSIGN || item.kind == node_kind::SPREAD ) && !item.kids.empty ( ) ) {
			walk.push ( item.kids [ 0 ] );
		}
	}

	for ( int32_t one : names ) {
		int32_t declare = js_node ( p, node_kind::LET );

		p.at.out->nodes [ declare ].text = p.at.out->nodes [ one ].text;
		p.at.out->nodes [ declare ].whole = fixed ? 1 : 0;
		statements.push ( declare );
	}

	int32_t assign = js_node ( p, node_kind::ASSIGN );
	int32_t statement = js_node ( p, node_kind::EXPRESSION );

	tree_kid ( *p.at.out, assign, pattern );
	tree_kid ( *p.at.out, assign, value );
	tree_kid ( *p.at.out, statement, assign );
	statements.push ( statement );
}

void script::js_prologue ( js_parser& p, int32_t function, int32_t body ) {
	base::list < int32_t > kids;

	for ( int32_t i = 0; i < p.prologue_owners.count ( ); i++ )
		if ( p.prologue_owners [ i ] == function )
			kids.push ( p.prologue_items [ i ] );

	if ( kids.empty ( ) || body < 0 )
		return;

	for ( int32_t kid : p.at.out->nodes [ body ].kids )
		kids.push ( kid );

	p.at.out->nodes [ body ].kids = kids;

	for ( int32_t i = p.prologue_owners.count ( ) - 1; i >= 0; i-- ) {
		if ( p.prologue_owners [ i ] != function )
			continue;

		p.prologue_owners.remove_at ( i );
		p.prologue_items.remove_at ( i );
	}
}

int32_t script::js_params ( js_parser& p, int32_t function ) {
	if ( !js_expect ( p, "(" ) )
		return -1;

	while ( !p.at.failed && !js_mark ( p, ")" ) ) {
		bool rest = js_take ( p, "..." );
		const token& name = parser_peek ( p.at, 0 );

		if ( !rest && ( js_mark ( p, "[" ) || js_mark ( p, "{" ) ) ) {
			base::writer hidden;
			int32_t param = js_node ( p, node_kind::NAME );
			int32_t pattern = js_mark ( p, "[" ) ? js_array ( p ) : js_object ( p );
			base::list < int32_t > statements;

			hidden.add ( "(param " ).number ( p.hidden++ ).add ( ")" );
			p.at.out->nodes [ param ].text = base::text ( hidden.get ( ) );

			if ( js_take ( p, "=" ) )
				tree_kid ( *p.at.out, param, js_assignment ( p ) );

			js_pattern_declare ( p, pattern, js_name ( p, hidden.get ( ) ), false, statements );

			for ( int32_t one : statements ) {
				p.prologue_owners.push ( function );
				p.prologue_items.push ( one );
			}

			tree_kid ( *p.at.out, function, param );

			if ( !js_take ( p, "," ) )
				break;

			continue;
		}

		if ( name.kind != token_kind::NAME || js_reserved ( name.text.get ( ) ) )
			return js_fail ( p, "Unexpected token in parameter list" );

		int32_t param = js_node ( p, node_kind::NAME );

		p.at.out->nodes [ param ].text = name.text;
		p.at.at++;

		if ( !rest && js_take ( p, "=" ) )
			tree_kid ( *p.at.out, param, js_assignment ( p ) );

		tree_kid ( *p.at.out, function, param );

		if ( rest ) {
			p.at.out->nodes [ function ].whole |= 2;

			break;
		}

		if ( !js_take ( p, "," ) )
			break;
	}

	js_expect ( p, ")" );

	return function;
}

int32_t script::js_function_body ( js_parser& p, int32_t function ) {
	if ( !js_mark ( p, "{" ) )
		return js_fail ( p, "expected '{'" );

	int32_t body = js_block ( p );

	js_prologue ( p, function, body );
	tree_kid ( *p.at.out, function, body );

	return function;
}

int32_t script::js_function ( js_parser& p, bool method, bool arrow ) {
	int32_t made = js_node ( p, node_kind::FUNCTION );

	p.at.out->nodes [ made ].text = base::text ( "function" );

	if ( arrow ) {
		if ( parser_peek ( p.at, 0 ).kind == token_kind::NAME ) {
			int32_t param = js_node ( p, node_kind::NAME );

			p.at.out->nodes [ param ].text = parser_peek ( p.at, 0 ).text;
			p.at.at++;
			tree_kid ( *p.at.out, made, param );
		} else {
			js_params ( p, made );
		}

		if ( !js_expect ( p, "=>" ) )
			return -1;

		if ( js_mark ( p, "{" ) )
			return js_function_body ( p, made );

		int32_t body = js_node ( p, node_kind::BLOCK );
		int32_t back = js_node ( p, node_kind::RETURN );

		tree_kid ( *p.at.out, back, js_assignment ( p ) );
		tree_kid ( *p.at.out, body, back );
		js_prologue ( p, made, body );
		tree_kid ( *p.at.out, made, body );

		return made;
	}

	p.at.out->nodes [ made ].whole |= 1;

	if ( !method ) {
		p.at.at++;

		if ( js_take ( p, "*" ) )
			p.at.out->nodes [ made ].whole |= 4;

		if ( parser_peek ( p.at, 0 ).kind == token_kind::NAME ) {
			p.at.out->nodes [ made ].text = parser_peek ( p.at, 0 ).text;
			p.at.at++;
		}
	}

	js_params ( p, made );

	return js_function_body ( p, made );
}

int32_t script::js_class ( js_parser& p, bool statement ) {
	int32_t line = parser_peek ( p.at, 0 ).line;
	int32_t column = parser_peek ( p.at, 0 ).column;
	base::text name ( "class" );
	js_class_scope scope;
	int32_t parent = -1;

	p.at.at++;

	if ( parser_peek ( p.at, 0 ).kind == token_kind::NAME && !js_word ( p, "extends" ) ) {
		name = parser_peek ( p.at, 0 ).text;
		p.at.at++;
	}

	if ( js_word ( p, "extends" ) ) {
		p.at.at++;
		parent = js_member ( p, false );
		scope.derived = true;
	}

	base::writer hidden;

	hidden.add ( "(base " ).number ( p.hidden++ ).add ( ")" );
	scope.parent = base::text ( hidden.get ( ) );

	if ( statement && scope.derived ) {
		int32_t declare = tree_add ( *p.at.out, node_kind::LET, line, column );

		p.at.out->nodes [ declare ].text = scope.parent;
		tree_kid ( *p.at.out, declare, parent );
		p.pending_lets.push ( declare );
	}

	if ( !js_expect ( p, "{" ) )
		return -1;

	p.classes.push ( scope );

	int32_t methods = js_node ( p, node_kind::MAP );
	int32_t statics = js_node ( p, node_kind::MAP );
	int32_t builder = -1;
	base::list < int32_t > fields;
	base::list < int32_t > blocks;

	while ( !p.at.failed && !js_mark ( p, "}" ) ) {
		if ( js_take ( p, ";" ) )
			continue;

		bool is_static = false;
		int32_t kind = 0;

		if ( js_word ( p, "static" ) && !( parser_peek ( p.at, 1 ).kind == token_kind::MARK && ( parser_peek ( p.at, 1 ).text.is ( "(" ) || parser_peek ( p.at, 1 ).text.is ( "=" ) ) ) ) {
			is_static = true;
			p.at.at++;
		}

		bool waiting = false;

		if ( js_word ( p, "async" ) && parser_peek ( p.at, 1 ).line == parser_peek ( p.at, 0 ).line && !( parser_peek ( p.at, 1 ).kind == token_kind::MARK && ( parser_peek ( p.at, 1 ).text.is ( "(" ) || parser_peek ( p.at, 1 ).text.is ( "=" ) ) ) ) {
			waiting = true;
			p.at.at++;
		}

		if ( !waiting && ( js_word ( p, "get" ) || js_word ( p, "set" ) ) && !( parser_peek ( p.at, 1 ).kind == token_kind::MARK && ( parser_peek ( p.at, 1 ).text.is ( "(" ) || parser_peek ( p.at, 1 ).text.is ( "=" ) ) ) ) {
			kind = js_word ( p, "get" ) ? 1 : 2;
			p.at.at++;
		}

		int32_t key = -1;
		bool producing = js_take ( p, "*" );
		const token& head = parser_peek ( p.at, 0 );
		base::text secret;

		if ( is_static && kind == 0 && !waiting && !producing && js_mark ( p, "{" ) ) {
			int32_t block = js_node ( p, node_kind::FUNCTION );

			p.at.out->nodes [ block ].whole = 1;
			p.at.out->nodes [ block ].text = base::text ( "static" );
			js_function_body ( p, block );
			blocks.push ( block );
			continue;
		}

		if ( js_private_name ( p, secret ) ) {
			key = js_text_node ( p, secret.get ( ) );
		} else if ( head.kind == token_kind::NAME || head.kind == token_kind::TEXT ) {
			key = js_text_node ( p, head.text.get ( ) ? head.text.get ( ) : "" );
			p.at.at++;
		} else if ( js_take ( p, "[" ) ) {
			key = js_assignment ( p );
			js_expect ( p, "]" );
		} else {
			return js_fail ( p, "Unexpected token in class body" );
		}

		if ( js_mark ( p, "(" ) ) {
			int32_t method = js_node ( p, node_kind::FUNCTION );

			p.at.out->nodes [ method ].whole |= waiting && producing ? 29 : waiting ? 13 : producing ? 5 : 1;
			p.at.out->nodes [ method ].text = p.at.out->nodes [ key ].kind == node_kind::TEXT ? p.at.out->nodes [ key ].text : base::text ( "method" );
			js_params ( p, method );
			js_function_body ( p, method );

			if ( !is_static && kind == 0 && p.at.out->nodes [ key ].kind == node_kind::TEXT && p.at.out->nodes [ key ].text.is ( "constructor" ) ) {
				p.at.out->nodes [ method ].text = name;
				builder = method;
				continue;
			}

			p.at.out->nodes [ key ].whole = kind;
			tree_kid ( *p.at.out, is_static ? statics : methods, key );
			tree_kid ( *p.at.out, is_static ? statics : methods, method );
			continue;
		}

		int32_t value = js_take ( p, "=" ) ? js_assignment ( p ) : js_name ( p, "undefined" );

		js_end ( p );

		if ( is_static ) {
			tree_kid ( *p.at.out, statics, key );
			tree_kid ( *p.at.out, statics, value );
		} else {
			fields.push ( key );
			fields.push ( value );
		}
	}

	js_expect ( p, "}" );

	if ( builder < 0 ) {
		builder = tree_add ( *p.at.out, node_kind::FUNCTION, line, column );
		p.at.out->nodes [ builder ].text = name;
		p.at.out->nodes [ builder ].whole = 1;

		int32_t body = tree_add ( *p.at.out, node_kind::BLOCK, line, column );

		if ( scope.derived ) {
			int32_t rest = js_name ( p, "args" );

			tree_kid ( *p.at.out, builder, rest );
			p.at.out->nodes [ builder ].whole |= 2;

			int32_t call = js_call_named ( p, "__super__" );
			int32_t spread = js_node ( p, node_kind::SPREAD );

			tree_kid ( *p.at.out, call, js_name ( p, scope.parent.get ( ) ) );
			tree_kid ( *p.at.out, call, js_name ( p, "this" ) );
			tree_kid ( *p.at.out, spread, js_name ( p, "args" ) );
			tree_kid ( *p.at.out, call, spread );

			int32_t statement_node = js_node ( p, node_kind::EXPRESSION );

			tree_kid ( *p.at.out, statement_node, call );
			tree_kid ( *p.at.out, body, statement_node );
		}

		tree_kid ( *p.at.out, builder, body );
	}

	if ( !fields.empty ( ) ) {
		int32_t body = p.at.out->nodes [ builder ].kids.back ( );
		int32_t full = tree_add ( *p.at.out, node_kind::BLOCK, line, column );
		base::list < int32_t > kept = p.at.out->nodes [ body ].kids;
		int32_t after = scope.derived && !kept.empty ( ) ? 1 : 0;

		for ( int32_t i = 0; i < after; i++ )
			tree_kid ( *p.at.out, full, kept [ i ] );

		for ( int32_t i = 0; i + 1 < fields.count ( ); i += 2 ) {
			int32_t target = js_node ( p, node_kind::INDEX );
			int32_t assign = js_node ( p, node_kind::ASSIGN );
			int32_t statement_node = js_node ( p, node_kind::EXPRESSION );

			tree_kid ( *p.at.out, target, js_name ( p, "this" ) );
			tree_kid ( *p.at.out, target, fields [ i ] );
			tree_kid ( *p.at.out, assign, target );
			tree_kid ( *p.at.out, assign, fields [ i + 1 ] );
			tree_kid ( *p.at.out, statement_node, assign );
			tree_kid ( *p.at.out, full, statement_node );
		}

		for ( int32_t i = after; i < kept.count ( ); i++ )
			tree_kid ( *p.at.out, full, kept [ i ] );

		p.at.out->nodes [ builder ].kids.back ( ) = full;
	}

	p.classes.pop ( );

	int32_t call = tree_add ( *p.at.out, node_kind::CALL, line, column );

	tree_kid ( *p.at.out, call, js_name ( p, "__class__" ) );
	tree_kid ( *p.at.out, call, scope.derived ? js_name ( p, scope.parent.get ( ) ) : js_name ( p, "undefined" ) );
	tree_kid ( *p.at.out, call, builder );
	tree_kid ( *p.at.out, call, methods );
	tree_kid ( *p.at.out, call, statics );

	if ( !statement ) {
		if ( !blocks.empty ( ) ) {
			int32_t started = js_call_named ( p, "__class_init__" );

			tree_kid ( *p.at.out, started, call );

			for ( int32_t one : blocks )
				tree_kid ( *p.at.out, started, one );

			call = started;
		}

		if ( !scope.derived )
			return call;

		int32_t arrow = tree_add ( *p.at.out, node_kind::FUNCTION, line, column );
		int32_t body = tree_add ( *p.at.out, node_kind::BLOCK, line, column );
		int32_t hold = tree_add ( *p.at.out, node_kind::LET, line, column );
		int32_t back = tree_add ( *p.at.out, node_kind::RETURN, line, column );
		int32_t invoke = tree_add ( *p.at.out, node_kind::CALL, line, column );

		p.at.out->nodes [ hold ].text = scope.parent;
		tree_kid ( *p.at.out, hold, parent );
		tree_kid ( *p.at.out, back, call );
		tree_kid ( *p.at.out, body, hold );
		tree_kid ( *p.at.out, body, back );
		tree_kid ( *p.at.out, arrow, body );
		tree_kid ( *p.at.out, invoke, arrow );

		return invoke;
	}

	int32_t declare = tree_add ( *p.at.out, node_kind::LET, line, column );

	p.at.out->nodes [ declare ].text = name;
	tree_kid ( *p.at.out, declare, call );

	if ( !blocks.empty ( ) ) {
		int32_t started = js_call_named ( p, "__class_init__" );
		int32_t statement_node = js_node ( p, node_kind::EXPRESSION );

		tree_kid ( *p.at.out, started, js_name ( p, name.get ( ) ) );

		for ( int32_t one : blocks )
			tree_kid ( *p.at.out, started, one );

		tree_kid ( *p.at.out, statement_node, started );
		p.trailing.push ( statement_node );
	}

	return declare;
}

int32_t script::js_array ( js_parser& p ) {
	int32_t made = js_node ( p, node_kind::LIST );

	p.at.at++;

	while ( !p.at.failed && !js_mark ( p, "]" ) ) {
		if ( js_mark ( p, "," ) ) {
			p.at.at++;
			tree_kid ( *p.at.out, made, js_name ( p, "undefined" ) );
			continue;
		}

		if ( js_take ( p, "..." ) ) {
			int32_t spread = js_node ( p, node_kind::SPREAD );

			tree_kid ( *p.at.out, spread, js_assignment ( p ) );
			tree_kid ( *p.at.out, made, spread );
		} else {
			tree_kid ( *p.at.out, made, js_assignment ( p ) );
		}

		if ( !js_take ( p, "," ) )
			break;
	}

	js_expect ( p, "]" );

	return made;
}

int32_t script::js_object ( js_parser& p ) {
	int32_t made = js_node ( p, node_kind::MAP );

	p.at.at++;

	while ( !p.at.failed && !js_mark ( p, "}" ) ) {
		if ( js_take ( p, "..." ) ) {
			int32_t spread = js_node ( p, node_kind::SPREAD );

			tree_kid ( *p.at.out, spread, js_assignment ( p ) );
			tree_kid ( *p.at.out, made, spread );
			tree_kid ( *p.at.out, made, -1 );

			if ( !js_take ( p, "," ) )
				break;

			continue;
		}

		int32_t kind = 0;

		bool waiting = false;

		if ( js_word ( p, "async" ) && parser_peek ( p.at, 1 ).line == parser_peek ( p.at, 0 ).line && ( parser_peek ( p.at, 1 ).kind != token_kind::MARK || parser_peek ( p.at, 1 ).text.is ( "*" ) || parser_peek ( p.at, 1 ).text.is ( "[" ) ) ) {
			waiting = true;
			p.at.at++;
		}

		if ( !waiting && ( js_word ( p, "get" ) || js_word ( p, "set" ) ) && parser_peek ( p.at, 1 ).kind != token_kind::MARK ) {
			kind = js_word ( p, "get" ) ? 1 : 2;
			p.at.at++;
		}

		bool producing = js_take ( p, "*" );
		const token& head = parser_peek ( p.at, 0 );
		int32_t key = -1;
		bool shorthand = false;

		if ( head.kind == token_kind::NAME ) {
			key = js_text_node ( p, head.text.get ( ) );
			shorthand = true;
			p.at.at++;
		} else if ( head.kind == token_kind::TEXT ) {
			key = js_text_node ( p, head.text.get ( ) ? head.text.get ( ) : "" );
			p.at.at++;
		} else if ( head.kind == token_kind::INT || head.kind == token_kind::REAL ) {
			base::writer number;

			if ( head.kind == token_kind::INT )
				number.number ( head.whole );
			else
				base::write_number_script ( number, head.real );

			key = js_text_node ( p, number.get ( ) );
			p.at.at++;
		} else if ( js_take ( p, "[" ) ) {
			key = js_assignment ( p );
			js_expect ( p, "]" );
		} else {
			return js_fail ( p, "Unexpected token in object literal" );
		}

		if ( js_mark ( p, "(" ) ) {
			int32_t method = js_node ( p, node_kind::FUNCTION );

			p.at.out->nodes [ method ].whole |= waiting && producing ? 29 : waiting ? 13 : producing ? 5 : 1;
			p.at.out->nodes [ method ].text = p.at.out->nodes [ key ].kind == node_kind::TEXT ? p.at.out->nodes [ key ].text : base::text ( "method" );
			js_params ( p, method );
			js_function_body ( p, method );
			p.at.out->nodes [ key ].whole = kind;
			tree_kid ( *p.at.out, made, key );
			tree_kid ( *p.at.out, made, method );
		} else if ( js_take ( p, ":" ) ) {
			tree_kid ( *p.at.out, made, key );
			tree_kid ( *p.at.out, made, js_assignment ( p ) );
		} else if ( shorthand ) {
			int32_t named = js_name ( p, p.at.out->nodes [ key ].text.get ( ) );

			if ( js_take ( p, "=" ) ) {
				int32_t fallback = js_node ( p, node_kind::ASSIGN );

				tree_kid ( *p.at.out, fallback, named );
				tree_kid ( *p.at.out, fallback, js_assignment ( p ) );
				named = fallback;
			}

			tree_kid ( *p.at.out, made, key );
			tree_kid ( *p.at.out, made, named );
		} else {
			return js_fail ( p, "expected ':'" );
		}

		if ( !js_take ( p, "," ) )
			break;
	}

	js_expect ( p, "}" );

	return made;
}

int32_t script::js_primary ( js_parser& p ) {
	const token& now = parser_peek ( p.at, 0 );

	if ( now.kind == token_kind::INT || now.kind == token_kind::REAL ) {
		int32_t made = js_node ( p, now.kind == token_kind::INT ? node_kind::INT : node_kind::REAL );

		p.at.out->nodes [ made ].whole = now.whole;
		p.at.out->nodes [ made ].real = now.real;
		p.at.out->nodes [ made ].text = now.text;
		p.at.at++;

		return made;
	}

	if ( now.kind == token_kind::TEXT ) {
		int32_t made = js_text_node ( p, now.text.get ( ) ? now.text.get ( ) : "" );

		p.at.out->nodes [ made ].text = now.text;
		p.at.at++;

		return made;
	}

	if ( now.kind == token_kind::FORMAT ) {
		p.at.at++;

		return js_template ( p, now );
	}

	if ( now.kind == token_kind::REGEX ) {
		base::text pattern ( now.text.get ( ), static_cast < int32_t > ( now.whole ) );
		base::text flags ( now.text.get ( ) + now.whole + 1 );
		base::regex checked;
		base::writer problem;

		if ( !base::regex_compile ( pattern.get ( ) ? pattern.get ( ) : "", flags.get ( ) ? flags.get ( ) : "", checked, problem ) ) {
			base::writer message;

			message.add ( "Invalid regular expression: /" ).add ( pattern.get ( ) ? pattern.get ( ) : "" ).add ( "/" ).add ( flags.get ( ) ? flags.get ( ) : "" ).add ( ": " ).add ( problem.get ( ) );

			return js_fail ( p, message.get ( ) );
		}

		int32_t call = js_node ( p, node_kind::CALL );
		int32_t maker = js_node ( p, node_kind::NAME );
		int32_t source = js_text_node ( p, pattern.get ( ) ? pattern.get ( ) : "" );
		int32_t marks = js_text_node ( p, flags.get ( ) ? flags.get ( ) : "" );

		p.at.out->nodes [ maker ].text = base::text ( "RegExp" );
		tree_kid ( *p.at.out, call, maker );
		tree_kid ( *p.at.out, call, source );
		tree_kid ( *p.at.out, call, marks );
		p.at.at++;

		return call;
	}

	if ( now.kind == token_kind::NAME ) {
		if ( now.text.is ( "true" ) || now.text.is ( "false" ) || now.text.is ( "null" ) ) {
			int32_t made = js_node ( p, now.text.is ( "true" ) ? node_kind::TRUE_VALUE : now.text.is ( "false" ) ? node_kind::FALSE_VALUE : node_kind::NONE_VALUE );

			p.at.at++;

			return made;
		}

		if ( now.text.is ( "function" ) )
			return js_function ( p, false, false );

		if ( now.text.is ( "class" ) )
			return js_class ( p, false );

		if ( now.text.is ( "super" ) ) {
			if ( p.classes.empty ( ) || !p.classes.back ( ).derived )
				return js_fail ( p, "'super' keyword unexpected here" );

			const char* parent = p.classes.back ( ).parent.get ( );

			p.at.at++;

			if ( js_mark ( p, "(" ) ) {
				int32_t call = js_call_named ( p, "__super__" );

				tree_kid ( *p.at.out, call, js_name ( p, parent ) );
				tree_kid ( *p.at.out, call, js_name ( p, "this" ) );

				return js_arguments ( p, call );
			}

			if ( !js_take ( p, "." ) || parser_peek ( p.at, 0 ).kind != token_kind::NAME )
				return js_fail ( p, "'super' keyword unexpected here" );

			int32_t get = js_call_named ( p, "__super_get__" );

			tree_kid ( *p.at.out, get, js_name ( p, parent ) );
			tree_kid ( *p.at.out, get, js_text_node ( p, parser_peek ( p.at, 0 ).text.get ( ) ) );
			tree_kid ( *p.at.out, get, js_name ( p, "this" ) );
			p.at.at++;

			if ( !js_mark ( p, "(" ) )
				return get;

			int32_t member = js_node ( p, node_kind::MEMBER );
			int32_t call = js_node ( p, node_kind::CALL );

			p.at.out->nodes [ member ].text = base::text ( "call" );
			tree_kid ( *p.at.out, member, get );
			tree_kid ( *p.at.out, call, member );
			tree_kid ( *p.at.out, call, js_name ( p, "this" ) );

			return js_arguments ( p, call );
		}

		if ( now.text.is ( "yield" ) ) {
			int32_t made = js_node ( p, node_kind::YIELD );

			p.at.at++;

			if ( js_take ( p, "*" ) )
				p.at.out->nodes [ made ].whole = 1;

			const token& next = parser_peek ( p.at, 0 );
			bool ends = next.kind == token_kind::END || ( next.kind == token_kind::MARK && ( next.text.is ( ")" ) || next.text.is ( "]" ) || next.text.is ( "}" ) || next.text.is ( "," ) || next.text.is ( ";" ) || next.text.is ( ":" ) ) ) || next.line != now.line;

			if ( !ends || p.at.out->nodes [ made ].whole == 1 )
				tree_kid ( *p.at.out, made, js_assignment ( p ) );

			return made;
		}

		if ( now.text.is ( "await" ) ) {
			int32_t made = js_node ( p, node_kind::YIELD );

			p.at.out->nodes [ made ].whole = 2;
			p.at.at++;
			tree_kid ( *p.at.out, made, js_unary ( p ) );

			return made;
		}

		if ( js_reserved ( now.text.get ( ) ) && !now.text.is ( "this" ) )
			return js_fail ( p, "Unexpected token" );

		int32_t made = js_node ( p, node_kind::NAME );

		p.at.out->nodes [ made ].text = now.text;
		p.at.at++;

		return made;
	}

	if ( js_mark ( p, "[" ) )
		return js_array ( p );

	if ( js_mark ( p, "{" ) )
		return js_object ( p );

	base::text secret;

	if ( js_private_name ( p, secret ) ) {
		if ( !js_word ( p, "in" ) )
			return js_fail ( p, "Private field must be declared in an enclosing class" );

		return js_text_node ( p, secret.get ( ) );
	}

	if ( js_take ( p, "(" ) ) {
		int32_t inner = js_expression ( p );

		js_expect ( p, ")" );

		return inner;
	}

	return js_fail ( p, "Unexpected token" );
}

int32_t script::js_arguments ( js_parser& p, int32_t call ) {
	js_expect ( p, "(" );

	while ( !p.at.failed && !js_mark ( p, ")" ) ) {
		if ( js_take ( p, "..." ) ) {
			int32_t spread = js_node ( p, node_kind::SPREAD );

			tree_kid ( *p.at.out, spread, js_assignment ( p ) );
			tree_kid ( *p.at.out, call, spread );
		} else {
			tree_kid ( *p.at.out, call, js_assignment ( p ) );
		}

		if ( !js_take ( p, "," ) )
			break;
	}

	js_expect ( p, ")" );

	return call;
}

int32_t script::js_member ( js_parser& p, bool allow_call ) {
	int32_t made = -1;
	bool optional = false;

	if ( js_word ( p, "new" ) && parser_peek ( p.at, 1 ).kind == token_kind::MARK && parser_peek ( p.at, 1 ).text.is ( "." ) ) {
		if ( !parser_peek ( p.at, 2 ).text.is ( "target" ) )
			return js_fail ( p, "Unexpected token after new." );

		p.at.at += 3;
		made = js_call_named ( p, "__new_target__" );
	} else if ( js_word ( p, "new" ) ) {
		int32_t created = js_node ( p, node_kind::NEW );

		p.at.at++;
		tree_kid ( *p.at.out, created, js_member ( p, false ) );

		if ( js_mark ( p, "(" ) ) {
			bool spread = false;

			p.at.at++;

			while ( !p.at.failed && !js_mark ( p, ")" ) ) {
				if ( js_take ( p, "..." ) ) {
					int32_t piece = js_node ( p, node_kind::SPREAD );

					tree_kid ( *p.at.out, piece, js_assignment ( p ) );
					tree_kid ( *p.at.out, created, piece );
					spread = true;
				} else {
					tree_kid ( *p.at.out, created, js_assignment ( p ) );
				}

				if ( !js_take ( p, "," ) )
					break;
			}

			js_expect ( p, ")" );

			if ( spread ) {
				int32_t maker = js_name ( p, "__construct__" );

				p.at.out->nodes [ created ].kind = node_kind::CALL;
				p.at.out->nodes [ created ].kids.insert ( 0, maker );
			}
		}

		made = created;
	} else {
		made = js_primary ( p );
	}

	while ( !p.at.failed ) {
		if ( js_take ( p, "." ) ) {
			const token& name = parser_peek ( p.at, 0 );
			base::text secret;
			bool hidden = js_private_name ( p, secret );

			if ( !hidden && name.kind != token_kind::NAME )
				return js_fail ( p, "Unexpected token after '.'" );

			int32_t member = js_node ( p, node_kind::MEMBER );

			p.at.out->nodes [ member ].text = hidden ? secret : name.text;

			if ( !hidden )
				p.at.at++;

			tree_kid ( *p.at.out, member, made );
			made = member;
		} else if ( js_mark ( p, "?." ) ) {
			p.at.at++;
			optional = true;

			if ( js_mark ( p, "(" ) ) {
				int32_t call = js_node ( p, node_kind::CALL );

				p.at.out->nodes [ call ].whole = 1;
				tree_kid ( *p.at.out, call, made );
				made = js_arguments ( p, call );
			} else if ( js_take ( p, "[" ) ) {
				int32_t index = js_node ( p, node_kind::INDEX );

				p.at.out->nodes [ index ].whole = 1;
				tree_kid ( *p.at.out, index, made );
				tree_kid ( *p.at.out, index, js_expression ( p ) );
				js_expect ( p, "]" );
				made = index;
			} else {
				const token& name = parser_peek ( p.at, 0 );

				if ( name.kind != token_kind::NAME )
					return js_fail ( p, "Unexpected token after '?.'" );

				int32_t member = js_node ( p, node_kind::MEMBER );

				p.at.out->nodes [ member ].text = name.text;
				p.at.out->nodes [ member ].whole = 1;
				p.at.at++;
				tree_kid ( *p.at.out, member, made );
				made = member;
			}
		} else if ( js_line_break ( p ) ) {
			break;
		} else if ( js_take ( p, "[" ) ) {
			int32_t index = js_node ( p, node_kind::INDEX );

			tree_kid ( *p.at.out, index, made );
			tree_kid ( *p.at.out, index, js_expression ( p ) );
			js_expect ( p, "]" );
			made = index;
		} else if ( allow_call && js_mark ( p, "(" ) ) {
			int32_t call = js_node ( p, node_kind::CALL );

			tree_kid ( *p.at.out, call, made );
			made = js_arguments ( p, call );
		} else if ( parser_peek ( p.at, 0 ).kind == token_kind::FORMAT ) {
			if ( optional )
				return js_fail ( p, "Invalid tagged template on optional chain" );

			const token& part = parser_peek ( p.at, 0 );

			p.at.at++;
			made = js_tagged ( p, made, part );
		} else {
			break;
		}
	}

	if ( !optional || p.at.failed )
		return made;

	int32_t chain = js_node ( p, node_kind::CHAIN );

	tree_kid ( *p.at.out, chain, made );

	return chain;
}

int32_t script::js_increment ( js_parser& p, int32_t target, op how, bool postfix ) {
	node_kind kind = p.at.out->nodes [ target ].kind;

	if ( kind != node_kind::NAME && kind != node_kind::MEMBER && kind != node_kind::INDEX )
		return js_fail ( p, "Invalid left-hand side expression in prefix or postfix operation" );

	int32_t assign = js_node ( p, node_kind::ASSIGN );
	int32_t one = js_node ( p, node_kind::INT );

	p.at.out->nodes [ one ].whole = 1;
	p.at.out->nodes [ one ].text = base::text ( "\x01inc" );
	p.at.out->nodes [ assign ].how = how;
	tree_kid ( *p.at.out, assign, target );
	tree_kid ( *p.at.out, assign, one );

	if ( !postfix )
		return assign;

	int32_t back = js_node ( p, node_kind::BINARY );
	int32_t again = js_node ( p, node_kind::INT );

	p.at.out->nodes [ again ].whole = 1;
	p.at.out->nodes [ again ].text = base::text ( "\x01inc" );
	p.at.out->nodes [ back ].how = how == op::ADD ? op::SUBTRACT : op::ADD;
	tree_kid ( *p.at.out, back, assign );
	tree_kid ( *p.at.out, back, again );

	return back;
}

int32_t script::js_postfix ( js_parser& p ) {
	int32_t made = js_member ( p, true );
	const token& now = parser_peek ( p.at, 0 );

	if ( now.kind == token_kind::MARK && ( now.text.is ( "++" ) || now.text.is ( "--" ) ) && now.line == parser_peek ( p.at, -1 ).line ) {
		op how = now.text.is ( "++" ) ? op::ADD : op::SUBTRACT;

		p.at.at++;

		return js_increment ( p, made, how, true );
	}

	return made;
}

int32_t script::js_unary ( js_parser& p ) {
	op how = op::NONE;

	if ( js_mark ( p, "++" ) || js_mark ( p, "--" ) ) {
		op step = js_mark ( p, "++" ) ? op::ADD : op::SUBTRACT;

		p.at.at++;

		return js_increment ( p, js_unary ( p ), step, false );
	}

	if ( js_word ( p, "delete" ) ) {
		int32_t made = js_node ( p, node_kind::DELETE );

		p.at.at++;
		tree_kid ( *p.at.out, made, js_unary ( p ) );

		return made;
	}

	if ( js_mark ( p, "!" ) )
		how = op::NOT;
	else if ( js_mark ( p, "-" ) )
		how = op::NEGATE;
	else if ( js_mark ( p, "+" ) )
		how = op::ADD;
	else if ( js_mark ( p, "~" ) )
		how = op::BIT_NOT;
	else if ( js_word ( p, "typeof" ) )
		how = op::TYPE_OF;
	else if ( js_word ( p, "void" ) )
		how = op::VOID;

	if ( how == op::NONE )
		return js_postfix ( p );

	if ( ++p.at.depth > parser_depth_limit )
		return js_fail ( p, "too much nesting" );

	int32_t made = js_node ( p, node_kind::UNARY );

	p.at.at++;
	p.at.out->nodes [ made ].how = how;
	tree_kid ( *p.at.out, made, js_unary ( p ) );
	p.at.depth--;

	return made;
}

int32_t script::js_power ( js_parser& p ) {
	int32_t base = js_unary ( p );

	if ( !js_mark ( p, "**" ) )
		return base;

	int32_t made = js_node ( p, node_kind::BINARY );

	p.at.at++;
	p.at.out->nodes [ made ].how = op::POWER;
	tree_kid ( *p.at.out, made, base );
	tree_kid ( *p.at.out, made, js_power ( p ) );

	return made;
}

int32_t script::js_binary ( js_parser& p, int32_t rank ) {
	if ( rank > 8 )
		return js_power ( p );

	if ( ++p.at.depth > parser_depth_limit )
		return js_fail ( p, "too much nesting" );

	const char* marks [ 8 ] [ 6 ] = { { "|", nullptr }, { "^", nullptr }, { "&", nullptr }, { "==", "!=", "===", "!==", nullptr }, { "<", ">", "<=", ">=", "instanceof", "in" }, { "<<", ">>", ">>>", nullptr }, { "+", "-", nullptr }, { "*", "/", "%", nullptr } };
	const op hows [ 8 ] [ 6 ] = { { op::BIT_OR }, { op::BIT_XOR }, { op::BIT_AND }, { op::EQUAL, op::NOT_EQUAL, op::STRICT_EQUAL, op::STRICT_NOT_EQUAL }, { op::LESS, op::GREATER, op::LESS_EQUAL, op::GREATER_EQUAL, op::INSTANCE_OF, op::HAS }, { op::SHIFT_LEFT, op::SHIFT_RIGHT, op::UNSIGNED_SHIFT }, { op::ADD, op::SUBTRACT }, { op::MULTIPLY, op::DIVIDE, op::REMAINDER } };
	int32_t left = js_binary ( p, rank + 1 );

	while ( !p.at.failed ) {
		op how = op::NONE;

		for ( int32_t i = 0; i < 6 && how == op::NONE && marks [ rank - 1 ] [ i ]; i++ ) {
			const char* mark = marks [ rank - 1 ] [ i ];
			bool word = base::equal ( mark, "instanceof" ) || base::equal ( mark, "in" );

			if ( word ? js_word ( p, mark ) : js_mark ( p, mark ) )
				how = hows [ rank - 1 ] [ i ];
		}

		if ( how == op::NONE )
			break;

		int32_t made = js_node ( p, node_kind::BINARY );

		p.at.at++;
		p.at.out->nodes [ made ].how = how;
		tree_kid ( *p.at.out, made, left );
		tree_kid ( *p.at.out, made, js_binary ( p, rank + 1 ) );
		left = made;
	}

	p.at.depth--;

	return left;
}

int32_t script::js_logic ( js_parser& p, int32_t rank ) {
	if ( rank > 2 )
		return js_binary ( p, 1 );

	int32_t left = js_logic ( p, rank + 1 );

	while ( !p.at.failed ) {
		bool nullish_mark = rank == 1 && js_mark ( p, "??" );
		bool either = rank == 1 && js_mark ( p, "||" );
		bool both = rank == 2 && js_mark ( p, "&&" );

		if ( !nullish_mark && !either && !both )
			break;

		int32_t made = js_node ( p, both ? node_kind::AND : node_kind::OR );

		p.at.at++;
		p.at.out->nodes [ made ].whole = nullish_mark ? 1 : 0;
		tree_kid ( *p.at.out, made, left );
		tree_kid ( *p.at.out, made, js_logic ( p, rank + 1 ) );
		left = made;
	}

	return left;
}

int32_t script::js_conditional ( js_parser& p ) {
	int32_t test = js_logic ( p, 1 );

	if ( !js_mark ( p, "?" ) )
		return test;

	int32_t made = js_node ( p, node_kind::PICK );

	p.at.at++;
	tree_kid ( *p.at.out, made, test );
	tree_kid ( *p.at.out, made, js_assignment ( p ) );
	js_expect ( p, ":" );
	tree_kid ( *p.at.out, made, js_assignment ( p ) );

	return made;
}

int32_t script::js_async ( js_parser& p, int32_t made ) {
	if ( made >= 0 )
		p.at.out->nodes [ made ].whole |= ( p.at.out->nodes [ made ].whole & 4 ) != 0 ? 28 : 12;

	return made;
}

int32_t script::js_assignment ( js_parser& p ) {
	if ( js_word ( p, "async" ) && parser_peek ( p.at, 1 ).line == parser_peek ( p.at, 0 ).line ) {
		if ( parser_peek ( p.at, 1 ).text.is ( "function" ) ) {
			p.at.at++;

			return js_async ( p, js_function ( p, false, false ) );
		}

		p.at.at++;

		if ( js_arrow_ahead ( p ) )
			return js_async ( p, js_function ( p, false, true ) );

		p.at.at--;
	}

	if ( js_arrow_ahead ( p ) )
		return js_function ( p, false, true );

	int32_t target = js_conditional ( p );
	const char* names [ 16 ] = { "=", "+=", "-=", "*=", "/=", "%=", "**=", "<<=", ">>=", ">>>=", "&=", "|=", "^=", "&&=", "||=", "?\?=" };
	const op hows [ 13 ] = { op::NONE, op::ADD, op::SUBTRACT, op::MULTIPLY, op::DIVIDE, op::REMAINDER, op::POWER, op::SHIFT_LEFT, op::SHIFT_RIGHT, op::UNSIGNED_SHIFT, op::BIT_AND, op::BIT_OR, op::BIT_XOR };

	for ( int32_t i = 0; i < 16 && !p.at.failed; i++ ) {
		if ( !js_mark ( p, names [ i ] ) )
			continue;

		node_kind kind = p.at.out->nodes [ target ].kind;
		bool pattern = kind == node_kind::LIST || kind == node_kind::MAP;

		if ( kind != node_kind::NAME && kind != node_kind::MEMBER && kind != node_kind::INDEX && !( pattern && i == 0 ) )
			return js_fail ( p, "Invalid left-hand side in assignment" );

		int32_t assign = js_node ( p, node_kind::ASSIGN );
		int32_t logic = i >= 13 ? js_node ( p, i == 13 ? node_kind::AND : node_kind::OR ) : -1;

		p.at.at++;

		int32_t value = js_assignment ( p );

		if ( i >= 13 ) {
			p.at.out->nodes [ logic ].whole = i == 15 ? 1 : 0;
			tree_kid ( *p.at.out, assign, target );
			tree_kid ( *p.at.out, assign, value );
			tree_kid ( *p.at.out, logic, target );
			tree_kid ( *p.at.out, logic, assign );

			return logic;
		}

		p.at.out->nodes [ assign ].how = hows [ i ];
		tree_kid ( *p.at.out, assign, target );
		tree_kid ( *p.at.out, assign, value );

		return assign;
	}

	return target;
}

int32_t script::js_expression ( js_parser& p ) {
	int32_t first = js_assignment ( p );

	if ( !js_mark ( p, "," ) || p.at.failed )
		return first;

	int32_t sequence = js_node ( p, node_kind::SEQUENCE );

	tree_kid ( *p.at.out, sequence, first );

	while ( !p.at.failed && js_take ( p, "," ) )
		tree_kid ( *p.at.out, sequence, js_assignment ( p ) );

	return sequence;
}

void script::js_declaration ( js_parser& p, int32_t block, bool loop_head ) {
	bool fixed = js_word ( p, "const" );
	bool hoisted = js_word ( p, "var" );

	p.at.at++;

	for ( ;; ) {
		const token& name = parser_peek ( p.at, 0 );

		if ( js_mark ( p, "[" ) || js_mark ( p, "{" ) ) {
			int32_t pattern = js_mark ( p, "[" ) ? js_array ( p ) : js_object ( p );
			base::list < int32_t > names;
			base::list < int32_t > walk;

			walk.push ( pattern );

			while ( !walk.empty ( ) ) {
				int32_t one = walk.back ( );
				const node& item = p.at.out->nodes [ one ];

				walk.pop ( );

				if ( item.kind == node_kind::NAME ) {
					names.push ( one );
				} else if ( item.kind == node_kind::LIST ) {
					for ( int32_t kid : item.kids )
						walk.push ( kid );
				} else if ( item.kind == node_kind::MAP ) {
					for ( int32_t i = 1; i < item.kids.count ( ); i += 2 )
						walk.push ( item.kids [ i ] >= 0 ? item.kids [ i ] : item.kids [ i - 1 ] );
				} else if ( ( item.kind == node_kind::ASSIGN || item.kind == node_kind::SPREAD ) && !item.kids.empty ( ) ) {
					walk.push ( item.kids [ 0 ] );
				}
			}

			for ( int32_t one : names ) {
				int32_t declare = js_node ( p, node_kind::LET );

				p.at.out->nodes [ declare ].text = p.at.out->nodes [ one ].text;
				p.at.out->nodes [ declare ].whole = hoisted ? 2 : 0;
				tree_kid ( *p.at.out, block, declare );
			}

			if ( !js_expect ( p, "=" ) )
				return;

			int32_t assign = js_node ( p, node_kind::ASSIGN );
			int32_t statement_node = js_node ( p, node_kind::EXPRESSION );

			tree_kid ( *p.at.out, assign, pattern );
			tree_kid ( *p.at.out, assign, js_assignment ( p ) );
			tree_kid ( *p.at.out, statement_node, assign );
			tree_kid ( *p.at.out, block, statement_node );
		} else {
			if ( name.kind != token_kind::NAME || js_reserved ( name.text.get ( ) ) ) {
				js_fail ( p, "Unexpected token in declaration" );

				return;
			}

			int32_t declare = js_node ( p, node_kind::LET );

			p.at.out->nodes [ declare ].text = name.text;
			p.at.out->nodes [ declare ].whole = fixed ? 1 : hoisted ? 2 : 0;
			p.at.at++;

			if ( js_take ( p, "=" ) )
				tree_kid ( *p.at.out, declare, js_assignment ( p ) );
			else if ( fixed && !loop_head )
				js_fail ( p, "Missing initializer in const declaration" );

			tree_kid ( *p.at.out, block, declare );
		}

		if ( !js_take ( p, "," ) )
			break;
	}

	if ( !loop_head )
		js_end ( p );
}

int32_t script::js_block ( js_parser& p ) {
	int32_t made = js_node ( p, node_kind::BLOCK );

	if ( !js_expect ( p, "{" ) )
		return made;

	while ( !p.at.failed && !js_mark ( p, "}" ) && parser_peek ( p.at, 0 ).kind != token_kind::END )
		js_statement ( p, made );

	js_expect ( p, "}" );

	return made;
}

int32_t script::js_for ( js_parser& p ) {
	int32_t start = js_node ( p, node_kind::FOR );

	p.at.at++;

	bool waiting = js_word ( p, "await" );

	if ( waiting )
		p.at.at++;

	js_expect ( p, "(" );

	bool declared = js_word ( p, "let" ) || js_word ( p, "const" ) || js_word ( p, "var" );
	int32_t skip = declared ? 1 : 0;
	const token& head = parser_peek ( p.at, skip );
	const token& after = parser_peek ( p.at, skip + 1 );
	bool simple = head.kind == token_kind::NAME && after.kind == token_kind::NAME && ( after.text.is ( "of" ) || after.text.is ( "in" ) );
	bool pattern = declared && head.kind == token_kind::MARK && ( head.text.is ( "[" ) || head.text.is ( "{" ) );

	if ( simple || pattern ) {
		p.at.at += skip;

		int32_t target = -1;

		if ( simple ) {
			target = js_name ( p, head.text.get ( ) );
			p.at.at++;
		} else {
			target = js_mark ( p, "[" ) ? js_array ( p ) : js_object ( p );
		}

		bool keys = js_word ( p, "in" );

		if ( !js_word ( p, "of" ) && !keys )
			return js_fail ( p, "expected 'of' or 'in'" );

		if ( waiting && keys )
			return js_fail ( p, "'for await' needs 'of'" );

		p.at.at++;
		p.at.out->nodes [ start ].kind = node_kind::FOR_IN;

		int32_t items = js_expression ( p );

		if ( keys ) {
			int32_t call = js_call_named ( p, "__keys__" );

			tree_kid ( *p.at.out, call, items );
			items = call;
		}

		js_expect ( p, ")" );
		tree_kid ( *p.at.out, start, items );

		int32_t body = js_node ( p, node_kind::BLOCK );

		js_statement ( p, body );
		tree_kid ( *p.at.out, start, body );

		if ( declared && simple ) {
			p.at.out->nodes [ start ].text = p.at.out->nodes [ target ].text;
		} else {
			tree_kid ( *p.at.out, start, target );

			if ( declared )
				p.at.out->nodes [ start ].whole = 5;
		}

		if ( waiting )
			p.at.out->nodes [ start ].whole |= 16;

		return start;
	}

	if ( waiting )
		return js_fail ( p, "'for await' needs 'of'" );

	if ( js_take ( p, ";" ) ) {
		tree_kid ( *p.at.out, start, -1 );
	} else if ( declared ) {
		int32_t first = js_node ( p, node_kind::BLOCK );

		p.at.out->nodes [ first ].whole = 9;
		js_declaration ( p, first, true );
		tree_kid ( *p.at.out, start, first );
		js_expect ( p, ";" );
	} else {
		tree_kid ( *p.at.out, start, js_expression ( p ) );
		js_expect ( p, ";" );
	}

	tree_kid ( *p.at.out, start, js_mark ( p, ";" ) ? -1 : js_expression ( p ) );
	js_expect ( p, ";" );
	tree_kid ( *p.at.out, start, js_mark ( p, ")" ) ? -1 : js_expression ( p ) );
	js_expect ( p, ")" );

	int32_t body = js_node ( p, node_kind::BLOCK );

	js_statement ( p, body );
	tree_kid ( *p.at.out, start, body );

	return start;
}

int32_t script::js_switch ( js_parser& p ) {
	int32_t made = js_node ( p, node_kind::SWITCH );

	p.at.at++;
	js_expect ( p, "(" );
	tree_kid ( *p.at.out, made, js_expression ( p ) );
	js_expect ( p, ")" );
	js_expect ( p, "{" );

	while ( !p.at.failed && !js_mark ( p, "}" ) ) {
		int32_t one = js_node ( p, node_kind::CASE );

		if ( js_word ( p, "case" ) ) {
			p.at.at++;
			tree_kid ( *p.at.out, one, js_expression ( p ) );
		} else if ( js_word ( p, "default" ) ) {
			p.at.at++;
			tree_kid ( *p.at.out, one, -1 );
		} else {
			return js_fail ( p, "expected 'case' or 'default'" );
		}

		js_expect ( p, ":" );

		while ( !p.at.failed && !js_mark ( p, "}" ) && !js_word ( p, "case" ) && !js_word ( p, "default" ) && parser_peek ( p.at, 0 ).kind != token_kind::END )
			js_statement ( p, one );

		tree_kid ( *p.at.out, made, one );
	}

	js_expect ( p, "}" );

	return made;
}

int32_t script::js_try ( js_parser& p ) {
	int32_t made = js_node ( p, node_kind::TRY );
	bool handled = false;

	p.at.at++;
	tree_kid ( *p.at.out, made, js_block ( p ) );

	if ( js_word ( p, "catch" ) ) {
		int32_t one = js_node ( p, node_kind::HANDLER );

		p.at.at++;
		handled = true;

		if ( js_take ( p, "(" ) ) {
			const token& name = parser_peek ( p.at, 0 );

			if ( name.kind != token_kind::NAME || js_reserved ( name.text.get ( ) ) )
				return js_fail ( p, "destructuring in catch is not supported yet" );

			tree_kid ( *p.at.out, one, js_name ( p, name.text.get ( ) ) );
			p.at.at++;
			js_expect ( p, ")" );
		} else {
			tree_kid ( *p.at.out, one, -1 );
		}

		tree_kid ( *p.at.out, one, js_block ( p ) );
		tree_kid ( *p.at.out, made, one );
	}

	if ( js_word ( p, "finally" ) ) {
		p.at.at++;
		p.at.out->nodes [ made ].whole = 1;
		tree_kid ( *p.at.out, made, js_block ( p ) );
		handled = true;
	}

	if ( !handled )
		return js_fail ( p, "Missing catch or finally after try" );

	return made;
}

void script::js_statement ( js_parser& p, int32_t block ) {
	if ( ++p.at.depth > parser_depth_limit ) {
		js_fail ( p, "too much nesting" );

		return;
	}

	int32_t made = -1;

	if ( js_mark ( p, "{" ) ) {
		made = js_block ( p );
	} else if ( js_take ( p, ";" ) ) {
		p.at.depth--;

		return;
	} else if ( js_word ( p, "let" ) || js_word ( p, "const" ) || js_word ( p, "var" ) ) {
		js_declaration ( p, block, false );
		p.at.depth--;

		return;
	} else if ( js_word ( p, "function" ) && ( parser_peek ( p.at, 1 ).kind == token_kind::NAME || ( parser_peek ( p.at, 1 ).kind == token_kind::MARK && parser_peek ( p.at, 1 ).text.is ( "*" ) && parser_peek ( p.at, 2 ).kind == token_kind::NAME ) ) ) {
		made = js_function ( p, false, false );
	} else if ( js_word ( p, "async" ) && parser_peek ( p.at, 1 ).text.is ( "function" ) && parser_peek ( p.at, 1 ).line == parser_peek ( p.at, 0 ).line && ( parser_peek ( p.at, 2 ).kind == token_kind::NAME || ( parser_peek ( p.at, 2 ).kind == token_kind::MARK && parser_peek ( p.at, 2 ).text.is ( "*" ) && parser_peek ( p.at, 3 ).kind == token_kind::NAME ) ) ) {
		p.at.at++;
		made = js_async ( p, js_function ( p, false, false ) );
	} else if ( js_word ( p, "class" ) ) {
		made = js_class ( p, true );

		for ( int32_t one : p.pending_lets )
			tree_kid ( *p.at.out, block, one );

		p.pending_lets.clear ( );
	} else if ( js_word ( p, "if" ) ) {
		made = js_node ( p, node_kind::IF );
		p.at.at++;
		js_expect ( p, "(" );
		tree_kid ( *p.at.out, made, js_expression ( p ) );
		js_expect ( p, ")" );

		int32_t yes = js_node ( p, node_kind::BLOCK );

		js_statement ( p, yes );
		tree_kid ( *p.at.out, made, yes );

		if ( js_word ( p, "else" ) ) {
			int32_t no = js_node ( p, node_kind::BLOCK );

			p.at.at++;
			js_statement ( p, no );
			tree_kid ( *p.at.out, made, no );
		}
	} else if ( js_word ( p, "while" ) ) {
		made = js_node ( p, node_kind::WHILE );
		p.at.at++;
		js_expect ( p, "(" );
		tree_kid ( *p.at.out, made, js_expression ( p ) );
		js_expect ( p, ")" );

		int32_t body = js_node ( p, node_kind::BLOCK );

		js_statement ( p, body );
		tree_kid ( *p.at.out, made, body );
	} else if ( js_word ( p, "do" ) ) {
		base::writer hidden;
		int32_t declare = js_node ( p, node_kind::LET );

		hidden.add ( "(first " ).number ( p.hidden++ ).add ( ")" );
		p.at.out->nodes [ declare ].text = base::text ( hidden.get ( ) );
		tree_kid ( *p.at.out, declare, js_node ( p, node_kind::TRUE_VALUE ) );
		tree_kid ( *p.at.out, block, declare );
		p.at.at++;

		int32_t body = js_node ( p, node_kind::BLOCK );
		int32_t reset = js_node ( p, node_kind::ASSIGN );
		int32_t reset_statement = js_node ( p, node_kind::EXPRESSION );

		tree_kid ( *p.at.out, reset, js_name ( p, hidden.get ( ) ) );
		tree_kid ( *p.at.out, reset, js_node ( p, node_kind::FALSE_VALUE ) );
		tree_kid ( *p.at.out, reset_statement, reset );
		tree_kid ( *p.at.out, body, reset_statement );
		js_statement ( p, body );

		if ( !js_word ( p, "while" ) ) {
			js_fail ( p, "expected 'while'" );

			return;
		}

		p.at.at++;
		js_expect ( p, "(" );

		int32_t either = js_node ( p, node_kind::OR );

		tree_kid ( *p.at.out, either, js_name ( p, hidden.get ( ) ) );
		tree_kid ( *p.at.out, either, js_expression ( p ) );
		js_expect ( p, ")" );
		js_take ( p, ";" );
		made = js_node ( p, node_kind::WHILE );
		tree_kid ( *p.at.out, made, either );
		tree_kid ( *p.at.out, made, body );
	} else if ( js_word ( p, "for" ) ) {
		made = js_for ( p );
	} else if ( js_word ( p, "switch" ) ) {
		made = js_switch ( p );
	} else if ( js_word ( p, "try" ) ) {
		made = js_try ( p );
	} else if ( js_word ( p, "throw" ) ) {
		made = js_node ( p, node_kind::RAISE );
		p.at.at++;

		if ( parser_peek ( p.at, 0 ).line > parser_peek ( p.at, -1 ).line ) {
			js_fail ( p, "Illegal newline after throw" );

			return;
		}

		tree_kid ( *p.at.out, made, js_expression ( p ) );
		js_end ( p );
	} else if ( js_word ( p, "return" ) ) {
		made = js_node ( p, node_kind::RETURN );
		p.at.at++;

		if ( !js_mark ( p, ";" ) && !js_mark ( p, "}" ) && parser_peek ( p.at, 0 ).kind != token_kind::END && parser_peek ( p.at, 0 ).line == parser_peek ( p.at, -1 ).line )
			tree_kid ( *p.at.out, made, js_expression ( p ) );

		js_end ( p );
	} else if ( js_word ( p, "break" ) || js_word ( p, "continue" ) ) {
		made = js_node ( p, js_word ( p, "break" ) ? node_kind::BREAK : node_kind::CONTINUE );
		p.at.at++;

		if ( parser_peek ( p.at, 0 ).kind == token_kind::NAME && parser_peek ( p.at, 0 ).line == parser_peek ( p.at, -1 ).line && !js_reserved ( parser_peek ( p.at, 0 ).text.get ( ) ) ) {
			p.at.out->nodes [ made ].text = parser_peek ( p.at, 0 ).text;
			p.at.at++;
		}

		js_end ( p );
	} else if ( js_word ( p, "import" ) || js_word ( p, "export" ) ) {
		js_fail ( p, "modules are not supported; use slate and app, which are always there" );

		return;
	} else if ( parser_peek ( p.at, 0 ).kind == token_kind::NAME && parser_peek ( p.at, 1 ).kind == token_kind::MARK && parser_peek ( p.at, 1 ).text.is ( ":" ) && !js_reserved ( parser_peek ( p.at, 0 ).text.get ( ) ) ) {
		made = js_node ( p, node_kind::LABEL );
		p.at.out->nodes [ made ].text = parser_peek ( p.at, 0 ).text;
		p.at.at += 2;

		int32_t inner = js_node ( p, node_kind::BLOCK );

		p.at.out->nodes [ inner ].whole = 9;
		js_statement ( p, inner );
		tree_kid ( *p.at.out, made, inner );
	} else {
		made = js_node ( p, node_kind::EXPRESSION );
		tree_kid ( *p.at.out, made, js_expression ( p ) );
		js_end ( p );
	}

	if ( made >= 0 )
		tree_kid ( *p.at.out, block, made );

	for ( int32_t one : p.trailing )
		tree_kid ( *p.at.out, block, one );

	p.trailing.clear ( );
	p.at.depth--;
}

bool script::js_parse ( const char* source, tree& out, base::writer& error ) {
	return js_parse_with ( source, out, error, false );
}

bool script::js_line_break ( js_parser& p ) {
	if ( !p.split_lines || ( !js_mark ( p, "[" ) && !js_mark ( p, "(" ) ) )
		return false;

	return parser_peek ( p.at, 0 ).line > parser_peek ( p.at, -1 ).line;
}

bool script::js_parse_with ( const char* source, tree& out, base::writer& error, bool split_lines ) {
	js_parser p;

	p.at.out = &out;
	p.at.error = &error;
	p.split_lines = split_lines;

	if ( !js_tokens ( source, p.at.tokens, error ) )
		return false;

	out.root = tree_add ( out, node_kind::PROGRAM, 1, 1 );

	while ( !p.at.failed && parser_peek ( p.at, 0 ).kind != token_kind::END )
		js_statement ( p, out.root );

	return !p.at.failed;
}