#include "anim/expressions/parser/parser.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const anim::token& anim::parse_peek ( const parser& p ) {
	return ( *p.tokens ) [ p.at ];
}

bool anim::parse_is ( const parser& p, const char* mark ) {
	const token& next = parse_peek ( p );

	return ( next.kind == token_kind::MARK || next.kind == token_kind::NAME ) && next.text.is ( mark );
}

bool anim::parse_take ( parser& p, const char* mark ) {
	if ( !parse_is ( p, mark ) )
		return false;

	p.at++;

	return true;
}

int32_t anim::parse_fail ( parser& p, const char* what ) {
	if ( p.out->error.empty ( ) ) {
		base::writer said;
		const token& next = parse_peek ( p );

		said.add ( what );

		if ( next.kind == token_kind::END )
			said.add ( " at the end" );
		else if ( next.kind == token_kind::NUMBER )
			said.add ( " near a number" );
		else
			said.add ( " near '" ).add ( next.text.get ( ) ).add ( "'" );

		p.out->error = base::text ( said.get ( ) );
	}

	return -1;
}

int32_t anim::parse_node ( parser& p, node_kind kind ) {
	p.out->nodes.emplace ( );
	p.out->nodes.back ( ).kind = kind;

	return p.out->nodes.count ( ) - 1;
}

int32_t anim::parse_function ( parser& p, bool named ) {
	int32_t made = parse_node ( p, node_kind::FUNCTION );

	if ( named ) {
		const token& name = parse_peek ( p );

		if ( name.kind != token_kind::NAME )
			return parse_fail ( p, "a function name was expected" );

		p.out->nodes [ made ].name = name.text;
		p.at++;
	}

	if ( !parse_take ( p, "(" ) )
		return parse_fail ( p, "a ( was expected after function" );

	while ( !parse_is ( p, ")" ) ) {
		const token& name = parse_peek ( p );

		if ( name.kind != token_kind::NAME )
			return parse_fail ( p, "a parameter name was expected" );

		int32_t parameter = parse_node ( p, node_kind::NAME );

		p.out->nodes [ parameter ].name = name.text;
		p.out->nodes [ made ].items.push ( parameter );
		p.at++;

		if ( !parse_take ( p, "," ) )
			break;
	}

	if ( !parse_take ( p, ")" ) )
		return parse_fail ( p, "a closing ) is missing" );

	if ( !parse_is ( p, "{" ) )
		return parse_fail ( p, "a { was expected to start the function" );

	int32_t body = parse_block ( p, true );

	if ( body < 0 )
		return -1;

	p.out->nodes [ made ].a = body;

	return made;
}

int32_t anim::parse_object ( parser& p ) {
	int32_t made = parse_node ( p, node_kind::OBJECT );

	while ( !parse_is ( p, "}" ) ) {
		const token& key = parse_peek ( p );

		if ( key.kind != token_kind::NAME && key.kind != token_kind::STRING )
			return parse_fail ( p, "a key was expected in the object" );

		int32_t name = parse_node ( p, node_kind::STRING );

		p.out->nodes [ name ].name = key.text;
		p.at++;

		if ( !parse_take ( p, ":" ) )
			return parse_fail ( p, "a : was expected after the key" );

		int32_t item = parse_assign ( p );

		if ( item < 0 )
			return -1;

		p.out->nodes [ made ].items.push ( name );
		p.out->nodes [ made ].items.push ( item );

		if ( !parse_take ( p, "," ) )
			break;
	}

	if ( !parse_take ( p, "}" ) )
		return parse_fail ( p, "a closing } is missing" );

	return made;
}

int32_t anim::parse_primary ( parser& p ) {
	const token& next = parse_peek ( p );

	if ( next.kind == token_kind::NUMBER ) {
		int32_t made = parse_node ( p, node_kind::NUMBER );

		p.out->nodes [ made ].number = next.number;
		p.at++;

		return made;
	}

	if ( next.kind == token_kind::STRING ) {
		int32_t made = parse_node ( p, node_kind::STRING );

		p.out->nodes [ made ].name = next.text;
		p.at++;

		return made;
	}

	if ( parse_take ( p, "(" ) ) {
		int32_t inside = parse_assign ( p );

		if ( inside < 0 || !parse_take ( p, ")" ) )
			return parse_fail ( p, "a closing ) is missing" );

		return inside;
	}

	if ( parse_take ( p, "[" ) ) {
		int32_t made = parse_node ( p, node_kind::ARRAY );

		while ( !parse_is ( p, "]" ) ) {
			int32_t item = parse_assign ( p );

			if ( item < 0 )
				return -1;

			p.out->nodes [ made ].items.push ( item );

			if ( !parse_take ( p, "," ) )
				break;
		}

		if ( !parse_take ( p, "]" ) )
			return parse_fail ( p, "a closing ] is missing" );

		return made;
	}

	if ( parse_take ( p, "{" ) )
		return parse_object ( p );

	if ( parse_take ( p, "function" ) )
		return parse_function ( p, false );

	if ( next.kind == token_kind::NAME ) {
		int32_t made = parse_node ( p, node_kind::NAME );

		if ( next.text.is ( "true" ) || next.text.is ( "false" ) ) {
			p.out->nodes [ made ].kind = node_kind::NUMBER;
			p.out->nodes [ made ].number = next.text.is ( "true" ) ? 1.0 : 0.0;
		}

		p.out->nodes [ made ].name = next.text;
		p.at++;

		return made;
	}

	return parse_fail ( p, "a value was expected" );
}

int32_t anim::parse_postfix ( parser& p ) {
	int32_t left = parse_primary ( p );

	while ( left >= 0 ) {
		if ( parse_take ( p, "." ) ) {
			const token& name = parse_peek ( p );

			if ( name.kind != token_kind::NAME )
				return parse_fail ( p, "a name was expected after ." );

			int32_t made = parse_node ( p, node_kind::MEMBER );

			p.out->nodes [ made ].a = left;
			p.out->nodes [ made ].name = name.text;
			p.at++;
			left = made;
		} else if ( parse_peek ( p ).starts_line ) {
			break;
		} else if ( parse_take ( p, "(" ) ) {
			int32_t made = parse_node ( p, node_kind::CALL );

			p.out->nodes [ made ].a = left;

			while ( !parse_is ( p, ")" ) ) {
				int32_t item = parse_assign ( p );

				if ( item < 0 )
					return -1;

				p.out->nodes [ made ].items.push ( item );

				if ( !parse_take ( p, "," ) )
					break;
			}

			if ( !parse_take ( p, ")" ) )
				return parse_fail ( p, "a closing ) is missing" );

			left = made;
		} else if ( parse_take ( p, "[" ) ) {
			int32_t inside = parse_assign ( p );

			if ( inside < 0 || !parse_take ( p, "]" ) )
				return parse_fail ( p, "a closing ] is missing" );

			int32_t made = parse_node ( p, node_kind::INDEX );

			p.out->nodes [ made ].a = left;
			p.out->nodes [ made ].b = inside;
			left = made;
		} else {
			break;
		}
	}

	return left;
}

int32_t anim::parse_unary ( parser& p ) {
	const char* const marks [ 3 ] = { "-", "!", "+" };

	for ( int32_t i = 0; i < 3; i++ ) {
		if ( !parse_take ( p, marks [ i ] ) )
			continue;

		int32_t inside = parse_unary ( p );

		if ( inside < 0 )
			return -1;

		int32_t made = parse_node ( p, node_kind::UNARY );

		p.out->nodes [ made ].name = base::text ( marks [ i ] );
		p.out->nodes [ made ].a = inside;

		return made;
	}

	return parse_postfix ( p );
}

int32_t anim::parse_binary ( parser& p, int32_t level ) {
	const char* const marks [ 6 ] [ 5 ] = { { "||", nullptr }, { "&&", nullptr }, { "===", "!==", "==", "!=", nullptr }, { "<=", ">=", "<", ">", nullptr }, { "+", "-", nullptr }, { "*", "/", "%", nullptr } };

	if ( level >= 6 )
		return parse_unary ( p );

	int32_t left = parse_binary ( p, level + 1 );

	while ( left >= 0 ) {
		const char* found = nullptr;

		for ( int32_t i = 0; i < 5 && marks [ level ] [ i ] && !found; i++ )
			if ( parse_peek ( p ).kind == token_kind::MARK && parse_peek ( p ).text.is ( marks [ level ] [ i ] ) )
				found = marks [ level ] [ i ];

		if ( !found || ( level == 4 && parse_peek ( p ).starts_line ) )
			break;

		p.at++;

		int32_t right = parse_binary ( p, level + 1 );

		if ( right < 0 )
			return -1;

		int32_t made = parse_node ( p, node_kind::BINARY );

		p.out->nodes [ made ].name = base::text ( found );
		p.out->nodes [ made ].a = left;
		p.out->nodes [ made ].b = right;
		left = made;
	}

	return left;
}

int32_t anim::parse_ternary ( parser& p ) {
	int32_t test = parse_binary ( p, 0 );

	if ( test < 0 || !parse_take ( p, "?" ) )
		return test;

	int32_t yes = parse_assign ( p );

	if ( yes < 0 || !parse_take ( p, ":" ) )
		return parse_fail ( p, "a : is missing after ?" );

	int32_t no = parse_assign ( p );

	if ( no < 0 )
		return -1;

	int32_t made = parse_node ( p, node_kind::TERNARY );

	p.out->nodes [ made ].a = test;
	p.out->nodes [ made ].b = yes;
	p.out->nodes [ made ].c = no;

	return made;
}

int32_t anim::parse_assign ( parser& p ) {
	const char* const marks [ 5 ] = { "=", "+=", "-=", "*=", "/=" };

	if ( ++p.depth > 200 )
		return parse_fail ( p, "the expression is nested too deeply" );

	int32_t left = parse_ternary ( p );

	p.depth--;

	if ( left < 0 )
		return -1;

	for ( int32_t i = 0; i < 5; i++ ) {
		if ( !( parse_peek ( p ).kind == token_kind::MARK && parse_peek ( p ).text.is ( marks [ i ] ) ) )
			continue;

		if ( p.out->nodes [ left ].kind != node_kind::NAME && p.out->nodes [ left ].kind != node_kind::INDEX && p.out->nodes [ left ].kind != node_kind::MEMBER )
			return parse_fail ( p, "only a variable can be assigned to" );

		p.at++;

		int32_t right = parse_assign ( p );

		if ( right < 0 )
			return -1;

		int32_t made = parse_node ( p, node_kind::ASSIGN );

		p.out->nodes [ made ].name = base::text ( marks [ i ] );
		p.out->nodes [ made ].a = left;
		p.out->nodes [ made ].b = right;

		return made;
	}

	if ( ( parse_is ( p, "++" ) || parse_is ( p, "--" ) ) && p.out->nodes [ left ].kind == node_kind::NAME ) {
		int32_t one = parse_node ( p, node_kind::NUMBER );
		int32_t made = parse_node ( p, node_kind::ASSIGN );

		p.out->nodes [ one ].number = 1.0;
		p.out->nodes [ made ].name = base::text ( parse_is ( p, "++" ) ? "+=" : "-=" );
		p.out->nodes [ made ].a = left;
		p.out->nodes [ made ].b = one;
		p.at++;

		return made;
	}

	return left;
}

int32_t anim::parse_statement ( parser& p ) {
	if ( parse_is ( p, "{" ) )
		return parse_block ( p, true );

	if ( parse_take ( p, "function" ) )
		return parse_function ( p, true );

	if ( parse_take ( p, "return" ) ) {
		int32_t made = parse_node ( p, node_kind::RETURN );

		if ( !parse_is ( p, ";" ) && !parse_is ( p, "}" ) && parse_peek ( p ).kind != token_kind::END ) {
			int32_t value = parse_assign ( p );

			if ( value < 0 )
				return -1;

			p.out->nodes [ made ].a = value;
		}

		parse_take ( p, ";" );

		return made;
	}

	if ( parse_take ( p, "var" ) || parse_take ( p, "let" ) || parse_take ( p, "const" ) ) {
		int32_t group = parse_node ( p, node_kind::BLOCK );

		p.out->nodes [ group ].number = 1.0;

		for ( ;; ) {
			const token& name = parse_peek ( p );

			if ( name.kind != token_kind::NAME )
				return parse_fail ( p, "a variable name was expected" );

			int32_t made = parse_node ( p, node_kind::DECLARE );

			p.out->nodes [ made ].name = name.text;
			p.at++;

			if ( parse_take ( p, "=" ) ) {
				int32_t value = parse_assign ( p );

				if ( value < 0 )
					return -1;

				p.out->nodes [ made ].a = value;
			}

			p.out->nodes [ group ].items.push ( made );

			if ( !parse_take ( p, "," ) )
				break;
		}

		parse_take ( p, ";" );

		return group;
	}

	if ( parse_take ( p, "if" ) ) {
		if ( !parse_take ( p, "(" ) )
			return parse_fail ( p, "a ( was expected after if" );

		int32_t test = parse_assign ( p );

		if ( test < 0 || !parse_take ( p, ")" ) )
			return parse_fail ( p, "a closing ) is missing" );

		int32_t yes = parse_statement ( p );

		if ( yes < 0 )
			return -1;

		int32_t no = -1;

		if ( parse_take ( p, "else" ) ) {
			no = parse_statement ( p );

			if ( no < 0 )
				return -1;
		}

		int32_t made = parse_node ( p, node_kind::IF );

		p.out->nodes [ made ].a = test;
		p.out->nodes [ made ].b = yes;
		p.out->nodes [ made ].c = no;

		return made;
	}

	if ( parse_take ( p, "while" ) ) {
		if ( !parse_take ( p, "(" ) )
			return parse_fail ( p, "a ( was expected after while" );

		int32_t test = parse_assign ( p );

		if ( test < 0 || !parse_take ( p, ")" ) )
			return parse_fail ( p, "a closing ) is missing" );

		int32_t body = parse_statement ( p );

		if ( body < 0 )
			return -1;

		int32_t made = parse_node ( p, node_kind::WHILE );

		p.out->nodes [ made ].a = test;
		p.out->nodes [ made ].b = body;

		return made;
	}

	if ( parse_take ( p, "for" ) ) {
		if ( !parse_take ( p, "(" ) )
			return parse_fail ( p, "a ( was expected after for" );

		int32_t first = parse_is ( p, ";" ) ? -1 : parse_statement ( p );

		parse_take ( p, ";" );

		int32_t test = parse_is ( p, ";" ) ? -1 : parse_assign ( p );

		if ( !parse_take ( p, ";" ) )
			return parse_fail ( p, "a ; is missing in for" );

		int32_t step = parse_is ( p, ")" ) ? -1 : parse_assign ( p );

		if ( !parse_take ( p, ")" ) )
			return parse_fail ( p, "a closing ) is missing" );

		int32_t body = parse_statement ( p );

		if ( body < 0 || !p.out->error.empty ( ) )
			return -1;

		int32_t made = parse_node ( p, node_kind::FOR );

		p.out->nodes [ made ].a = first;
		p.out->nodes [ made ].b = test;
		p.out->nodes [ made ].c = step;
		p.out->nodes [ made ].d = body;

		return made;
	}

	int32_t made = parse_assign ( p );

	parse_take ( p, ";" );

	return made;
}

int32_t anim::parse_block ( parser& p, bool braces ) {
	int32_t made = parse_node ( p, node_kind::BLOCK );

	if ( braces )
		p.at++;

	while ( parse_peek ( p ).kind != token_kind::END && !( braces && parse_is ( p, "}" ) ) ) {
		if ( parse_take ( p, ";" ) )
			continue;

		int32_t each = parse_statement ( p );

		if ( each < 0 )
			return -1;

		p.out->nodes [ made ].items.push ( each );
	}

	if ( braces && !parse_take ( p, "}" ) )
		return parse_fail ( p, "a closing } is missing" );

	return made;
}

bool anim::parse_program ( const char* source, program& out ) {
	base::list < token > tokens;
	parser p;

	out = program { };

	if ( !lex ( source, tokens, out.error ) )
		return false;

	p.tokens = &tokens;
	p.out = &out;
	out.root = parse_block ( p, false );

	if ( out.root >= 0 && parse_peek ( p ).kind != token_kind::END )
		parse_fail ( p, "something unexpected was found" );

	if ( out.root >= 0 && out.nodes [ out.root ].items.empty ( ) && out.error.empty ( ) )
		out.error = base::text ( "the expression is empty" );

	return out.error.empty ( ) && out.root >= 0;
}