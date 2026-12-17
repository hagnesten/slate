#include "anim/expressions/rewrite/rewrite.h"
#include "base/strings/strings.h"

bool anim::rewrite_has ( const base::list < base::text >& names, const char* name ) {
	for ( const base::text& each : names )
		if ( each.is ( name ) )
			return true;

	return false;
}

void anim::rewrite_add ( base::list < base::text >& names, const char* name ) {
	if ( name && name [ 0 ] && !rewrite_has ( names, name ) )
		names.push ( base::text ( name ) );
}

void anim::rewrite_targets ( const script::tree& source, int32_t at, base::list < base::text >& out ) {
	if ( at < 0 )
		return;

	const script::node& made = source.nodes [ at ];

	if ( made.kind == script::node_kind::NAME ) {
		rewrite_add ( out, made.text.get ( ) );

		return;
	}

	if ( made.kind == script::node_kind::LIST || made.kind == script::node_kind::SPREAD ) {
		for ( int32_t kid : made.kids )
			rewrite_targets ( source, kid, out );

		return;
	}

	if ( made.kind == script::node_kind::ASSIGN && !made.kids.empty ( ) ) {
		rewrite_targets ( source, made.kids [ 0 ], out );

		return;
	}

	if ( made.kind == script::node_kind::MAP )
		for ( int32_t i = 1; i < made.kids.count ( ); i += 2 )
			rewrite_targets ( source, made.kids [ i ], out );
}

void anim::rewrite_collect ( const script::tree& source, int32_t at, rewrite_names& out ) {
	if ( at < 0 )
		return;

	const script::node& made = source.nodes [ at ];

	switch ( made.kind ) {
		case script::node_kind::LET:
			rewrite_add ( out.declared, made.text.get ( ) );
			break;
		case script::node_kind::FUNCTION:
			rewrite_add ( out.declared, made.text.get ( ) );

			for ( int32_t i = 0; i + 1 < made.kids.count ( ); i++ )
				if ( made.kids [ i ] >= 0 )
					rewrite_add ( out.declared, source.nodes [ made.kids [ i ] ].text.get ( ) );

			break;
		case script::node_kind::HANDLER:
			if ( !made.kids.empty ( ) && made.kids [ 0 ] >= 0 )
				rewrite_add ( out.declared, source.nodes [ made.kids [ 0 ] ].text.get ( ) );

			break;
		case script::node_kind::FOR_IN:
			rewrite_add ( out.declared, made.text.get ( ) );

			if ( made.kids.count ( ) > 2 )
				rewrite_targets ( source, made.kids [ 2 ], made.whole % 16 == 5 ? out.declared : out.assigned );

			break;
		case script::node_kind::ASSIGN:
			if ( !made.kids.empty ( ) && made.kids [ 0 ] >= 0 ) {
				script::node_kind target = source.nodes [ made.kids [ 0 ] ].kind;

				if ( target == script::node_kind::NAME || target == script::node_kind::LIST || target == script::node_kind::MAP )
					rewrite_targets ( source, made.kids [ 0 ], out.assigned );
			}

			break;
		default:
			break;
	}

	for ( int32_t kid : made.kids )
		rewrite_collect ( source, kid, out );
}

int32_t anim::rewrite_name ( script::tree& source, const char* name, int32_t near ) {
	int32_t line = near >= 0 ? source.nodes [ near ].line : 1;
	int32_t column = near >= 0 ? source.nodes [ near ].column : 1;
	int32_t made = script::tree_add ( source, script::node_kind::NAME, line, column );

	source.nodes [ made ].text = base::text ( name );

	return made;
}

int32_t anim::rewrite_copy ( script::tree& source, int32_t at ) {
	if ( at < 0 )
		return -1;

	script::node kept = source.nodes [ at ];
	int32_t made = script::tree_add ( source, kept.kind, kept.line, kept.column );

	source.nodes [ made ].how = kept.how;
	source.nodes [ made ].whole = kept.whole;
	source.nodes [ made ].real = kept.real;
	source.nodes [ made ].text = kept.text;

	for ( int32_t kid : kept.kids ) {
		int32_t copied = rewrite_copy ( source, kid );

		source.nodes [ made ].kids.push ( copied );
	}

	return made;
}

bool anim::rewrite_simple ( const script::tree& source, int32_t at ) {
	if ( at < 0 )
		return false;

	const script::node& made = source.nodes [ at ];

	switch ( made.kind ) {
		case script::node_kind::NAME:
		case script::node_kind::THIS:
		case script::node_kind::INT:
		case script::node_kind::REAL:
		case script::node_kind::TEXT:
			return true;
		case script::node_kind::MEMBER:
			return made.whole == 0 && !made.kids.empty ( ) && rewrite_simple ( source, made.kids [ 0 ] );
		case script::node_kind::INDEX:
			return made.whole == 0 && made.kids.count ( ) == 2 && rewrite_simple ( source, made.kids [ 0 ] ) && rewrite_simple ( source, made.kids [ 1 ] );
		default:
			return false;
	}
}

bool anim::rewrite_number ( const script::tree& source, int32_t at ) {
	return at >= 0 && ( source.nodes [ at ].kind == script::node_kind::INT || source.nodes [ at ].kind == script::node_kind::REAL );
}

bool anim::rewrite_step ( const script::tree& source, int32_t at ) {
	return at >= 0 && source.nodes [ at ].kind == script::node_kind::INT && source.nodes [ at ].text.is ( "\x01inc" );
}

const char* anim::rewrite_math_name ( script::op how ) {
	switch ( how ) {
		case script::op::ADD:
			return "__ae_add";
		case script::op::SUBTRACT:
			return "__ae_sub";
		case script::op::MULTIPLY:
			return "__ae_mul";
		case script::op::DIVIDE:
			return "__ae_div";
		case script::op::REMAINDER:
			return "__ae_mod";
		default:
			return nullptr;
	}
}

void anim::rewrite_call ( script::tree& source, int32_t at, const char* callee, int32_t first, int32_t second ) {
	int32_t named = rewrite_name ( source, callee, at );

	source.nodes [ at ].kind = script::node_kind::CALL;
	source.nodes [ at ].how = script::op::NONE;
	source.nodes [ at ].whole = 0;
	source.nodes [ at ].kids.clear ( );
	source.nodes [ at ].kids.push ( named );
	source.nodes [ at ].kids.push ( first );

	if ( second >= 0 )
		source.nodes [ at ].kids.push ( second );
}

void anim::rewrite_walk ( script::tree& source, int32_t at, const rewrite_names& names, bool binding ) {
	if ( at < 0 )
		return;

	script::node_kind kind = source.nodes [ at ].kind;
	base::list < int32_t > kids = source.nodes [ at ].kids;

	switch ( kind ) {
		case script::node_kind::NAME: {
			if ( binding )
				return;

			const char* name = source.nodes [ at ].text.get ( );
			const expression_engine& e = engine_now;

			if ( !name || rewrite_has ( names.declared, name ) || rewrite_has ( names.assigned, name ) || engine_known_global ( name ) )
				return;

			const char* owner = engine_word ( e.property_words, name ) ? "thisProperty" : engine_word ( e.layer_words, name ) ? "thisLayer" : nullptr;

			if ( !owner )
				return;

			int32_t object = rewrite_name ( source, owner, at );

			source.nodes [ at ].kind = script::node_kind::MEMBER;
			source.nodes [ at ].whole = 0;
			source.nodes [ at ].kids.clear ( );
			source.nodes [ at ].kids.push ( object );

			return;
		}
		case script::node_kind::FUNCTION:
			for ( int32_t i = 0; i + 1 < kids.count ( ); i++ )
				if ( kids [ i ] >= 0 )
					for ( int32_t inner : source.nodes [ kids [ i ] ].kids )
						rewrite_walk ( source, inner, names, false );

			if ( !kids.empty ( ) )
				rewrite_walk ( source, kids.back ( ), names, false );

			return;
		case script::node_kind::HANDLER:
			for ( int32_t i = 1; i < kids.count ( ); i++ )
				rewrite_walk ( source, kids [ i ], names, false );

			return;
		case script::node_kind::FOR_IN:
			for ( int32_t i = 0; i < kids.count ( ); i++ )
				rewrite_walk ( source, kids [ i ], names, i == 2 );

			return;
		case script::node_kind::LIST:
		case script::node_kind::SPREAD:
			for ( int32_t kid : kids )
				rewrite_walk ( source, kid, names, binding );

			return;
		case script::node_kind::MAP:
			for ( int32_t i = 0; i < kids.count ( ); i++ )
				if ( kids [ i ] >= 0 && !( i % 2 == 0 && source.nodes [ kids [ i ] ].kind == script::node_kind::TEXT ) )
					rewrite_walk ( source, kids [ i ], names, binding && i % 2 == 1 );

			return;
		case script::node_kind::ASSIGN: {
			if ( binding ) {
				if ( !kids.empty ( ) )
					rewrite_walk ( source, kids [ 0 ], names, true );

				for ( int32_t i = 1; i < kids.count ( ); i++ )
					rewrite_walk ( source, kids [ i ], names, false );

				return;
			}

			int32_t target = kids.empty ( ) ? -1 : kids [ 0 ];
			script::node_kind shape = target >= 0 ? source.nodes [ target ].kind : script::node_kind::NONE_VALUE;
			bool pattern = shape == script::node_kind::NAME || shape == script::node_kind::LIST || shape == script::node_kind::MAP;

			for ( int32_t i = 0; i < kids.count ( ); i++ )
				rewrite_walk ( source, kids [ i ], names, i == 0 && pattern );

			const char* math = rewrite_math_name ( source.nodes [ at ].how );

			if ( !math || kids.count ( ) < 2 || rewrite_step ( source, kids [ 1 ] ) || !rewrite_simple ( source, target ) )
				return;

			int32_t copied = rewrite_copy ( source, target );
			int32_t call = script::tree_add ( source, script::node_kind::CALL, source.nodes [ at ].line, source.nodes [ at ].column );

			rewrite_call ( source, call, math, copied, kids [ 1 ] );
			source.nodes [ at ].how = script::op::NONE;
			source.nodes [ at ].kids [ 1 ] = call;

			return;
		}
		default:
			break;
	}

	for ( int32_t kid : kids )
		rewrite_walk ( source, kid, names, false );

	if ( kind == script::node_kind::BINARY && kids.count ( ) == 2 ) {
		const char* math = rewrite_math_name ( source.nodes [ at ].how );

		if ( !math || rewrite_step ( source, kids [ 1 ] ) || ( rewrite_number ( source, kids [ 0 ] ) && rewrite_number ( source, kids [ 1 ] ) ) )
			return;

		rewrite_call ( source, at, math, kids [ 0 ], kids [ 1 ] );

		return;
	}

	if ( kind == script::node_kind::UNARY && kids.count ( ) == 1 && source.nodes [ at ].how == script::op::NEGATE && !rewrite_number ( source, kids [ 0 ] ) )
		rewrite_call ( source, at, "__ae_neg", kids [ 0 ], -1 );
}

void anim::rewrite_expression ( script::tree& source ) {
	rewrite_names names;
	base::list < int32_t > statements = source.nodes [ source.root ].kids;
	base::list < int32_t > ordered;

	rewrite_collect ( source, source.root, names );

	for ( const base::text& each : names.assigned ) {
		if ( rewrite_has ( names.declared, each.get ( ) ) )
			continue;

		int32_t line = script::tree_add ( source, script::node_kind::LET, 1, 1 );

		source.nodes [ line ].text = each;
		source.nodes [ line ].whole = 2;

		if ( engine_known_global ( each.get ( ) ) ) {
			int32_t owner = rewrite_name ( source, "globalThis", -1 );
			int32_t read = script::tree_add ( source, script::node_kind::MEMBER, 1, 1 );

			source.nodes [ read ].text = each;
			source.nodes [ read ].kids.push ( owner );
			source.nodes [ line ].kids.push ( read );
		}

		ordered.push ( line );
	}

	for ( int32_t kid : statements )
		if ( kid >= 0 && source.nodes [ kid ].kind == script::node_kind::FUNCTION )
			ordered.push ( kid );

	for ( int32_t kid : statements )
		if ( kid >= 0 && source.nodes [ kid ].kind != script::node_kind::FUNCTION )
			ordered.push ( kid );

	source.nodes [ source.root ].kids = ordered;

	for ( int32_t kid : ordered )
		rewrite_walk ( source, kid, names, false );
}