#include "anim/expressions/run/run.h"
#include "anim/expressions/faults/faults.h"
#include "script/js_builtins/js_builtins.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"
#include "base/unicode/unicode.h"

double anim::run_noise ( double at, uint32_t seed ) {
	double whole = base::floor ( static_cast < float > ( at ) );
	uint32_t cell = static_cast < uint32_t > ( static_cast < int64_t > ( whole ) );
	double part = at - whole;
	double fade = part * part * ( 3.0 - 2.0 * part );
	uint32_t a = ( cell * 374761393u + seed * 668265263u ) ^ 0x9E3779B9u;
	uint32_t b = ( ( cell + 1u ) * 374761393u + seed * 668265263u ) ^ 0x9E3779B9u;

	a = ( a ^ ( a >> 13 ) ) * 1274126177u;
	b = ( b ^ ( b >> 13 ) ) * 1274126177u;
	a ^= a >> 16;
	b ^= b >> 16;

	double first = static_cast < double > ( a & 0xFFFFFF ) / 8388608.0 - 1.0;
	double second = static_cast < double > ( b & 0xFFFFFF ) / 8388608.0 - 1.0;

	return first + ( second - first ) * fade;
}

const comp::property* anim::run_property ( const comp::layer& on, const char* name ) {
	if ( base::equal ( name, "anchorPoint" ) )
		name = "anchor";

	for ( const comp::property& each : on.properties )
		if ( base::equal ( each.name.get ( ), name ) )
			return &each;

	return nullptr;
}

void anim::expression_path ( const comp::layer& on, const comp::property& which, base::writer& out ) {
	for ( const comp::property& each : on.properties ) {
		if ( &each == &which ) {
			out.add ( which.name.get ( ) );

			return;
		}
	}

	for ( int32_t i = 0; i < on.effects.count ( ); i++ ) {
		for ( const comp::property& each : on.effects [ i ].properties ) {
			if ( &each == &which ) {
				out.add ( "fx" ).number ( i + 1 ).add ( "." ).add ( which.name.get ( ) );

				return;
			}
		}
	}

	for ( int32_t i = 0; i < on.masks.count ( ); i++ ) {
		for ( const comp::property& each : on.masks [ i ].properties ) {
			if ( &each == &which ) {
				out.add ( "mask" ).number ( i + 1 ).add ( "." ).add ( which.name.get ( ) );

				return;
			}
		}
	}

	out.add ( which.name.get ( ) );
}

bool anim::expression_check ( const char* source, base::text& error ) {
	if ( !engine_start ( ) ) {
		base::writer text;

		text.add ( "the expression engine could not start: " ).add ( engine_now.broken.get ( ) );
		error = base::text ( text.get ( ) );

		return false;
	}

	expression_chunk* chunk = engine_chunk ( source ? source : "" );

	if ( chunk->error.empty ( ) )
		return true;

	error = chunk->error;

	return false;
}

void anim::expression_forget ( ) {
	engine_stop ( );
}

bool anim::expression_numbers ( const script::value& result, const comp::property& which, const float* start, float* out, base::text& error ) {
	double parts [ 4 ] = { };
	int32_t size = 1;

	if ( result.type == script::kind::UNDEFINED || result.type == script::kind::NONE ) {
		error = base::text ( "the expression gives no value" );

		return false;
	}

	if ( result.type == script::kind::LIST ) {
		size = result.ref->items.count ( );

		for ( int32_t i = 0; i < size && i < 4; i++ )
			parts [ i ] = script::js_number ( result.ref->items [ i ] );
	} else {
		parts [ 0 ] = script::js_number ( result );
	}

	if ( size > 4 || ( size != which.size && !( size == 1 && which.size > 1 ) && !( size == 2 && which.size == 3 ) ) ) {
		base::writer said;

		said.add ( "the expression gives " ).number ( size ).add ( size == 1 ? " number but " : " numbers but " ).add ( which.name.get ( ) ).add ( " needs " ).number ( which.size );
		error = base::text ( said.get ( ) );

		return false;
	}

	for ( int32_t i = 0; i < size && i < 4; i++ ) {
		double made = parts [ i ];

		if ( made != made || made > 1.0e30 || made < -1.0e30 ) {
			error = base::text ( result.type == script::kind::TEXT ? "the expression gives text, not a number" : "the expression gives an invalid number (divide by zero?)" );

			return false;
		}
	}

	for ( int32_t i = 0; i < which.size; i++ )
		out [ i ] = static_cast < float > ( size == 1 ? parts [ 0 ] : i < size ? parts [ i ] : start [ i ] );

	return true;
}

bool anim::expression_run ( const comp::composition& in, const comp::layer& on, const comp::property& which, double time, const float* start, float* out, base::text& error, int32_t depth ) {
	expression_scope scope;
	base::writer path;
	script::value result;

	for ( int32_t i = 0; i < which.size; i++ )
		out [ i ] = start [ i ];

	expression_path ( on, which, path );
	scope.comp = &in;
	scope.layer = &on;
	scope.prop = &which;
	scope.path = base::text ( path.get ( ) );
	scope.time = time;
	scope.size = which.size;
	scope.depth = depth;

	for ( int32_t i = 0; i < which.size && i < 4; i++ )
		scope.start [ i ] = start [ i ];

	bool fine = engine_run ( scope, which.expression.get ( ), result, error ) && expression_numbers ( result, which, start, out, error );

	if ( !fine ) {
		for ( int32_t i = 0; i < which.size; i++ )
			out [ i ] = start [ i ];
	}

	engine_finish ( );

	return fine;
}

void anim::property_value ( const comp::composition& in, const comp::layer& on, const comp::property& which, double time, float* out, int32_t depth ) {
	float start [ 4 ] = { };
	base::text error;

	comp::property_at ( which, time, start );

	for ( int32_t i = 0; i < which.size; i++ )
		out [ i ] = start [ i ];

	if ( which.expression.empty ( ) )
		return;

	base::writer path;

	expression_path ( on, which, path );

	if ( expression_run ( in, on, which, time, start, out, error, depth ) )
		fault_clear ( on.id, path.get ( ) );
	else
		fault_note ( on.id, path.get ( ), error.get ( ), time );
}

bool anim::expression_try ( const comp::composition& in, const comp::layer& on, comp::property& which, const char* source, double time, float* out, base::text& error ) {
	base::text kept = which.expression;
	float start [ 4 ] = { };

	if ( !expression_check ( source, error ) )
		return false;

	which.expression = base::text ( source );
	comp::property_at ( which, time, start );

	bool fine = expression_run ( in, on, which, time, start, out, error, 0 );

	which.expression = kept;

	return fine;
}

bool anim::expression_text_at ( const comp::composition& in, const comp::layer& on, const char* source, double time, base::text& out, base::text& error, int32_t depth, text_override* style ) {
	expression_scope scope;
	script::value result;

	if ( style )
		*style = text_override ( );

	scope.comp = &in;
	scope.layer = &on;
	scope.path = base::text ( "text" );
	scope.time = time;
	scope.words = true;
	scope.depth = depth;

	bool fine = engine_run ( scope, source, result, error );

	if ( fine && style )
		*style = engine_now.style;

	if ( fine && ( result.type == script::kind::UNDEFINED || result.type == script::kind::NONE ) ) {
		error = base::text ( "the expression gives no text" );
		fine = false;
	}

	if ( fine ) {
		base::writer shown;

		script::js_string ( engine_now.m, result, shown );
		out = base::text ( shown.size ( ) ? shown.get ( ) : "" );
	}

	engine_finish ( );

	return fine;
}

bool anim::expression_text ( const comp::composition& in, const comp::layer& on, const char* source, double time, base::text& out, base::text& error ) {
	return expression_text_at ( in, on, source, time, out, error, 0 );
}

bool anim::expression_words ( const comp::composition& in, const comp::layer& on, double time, base::text& words, text_override& style ) {
	base::text error;

	style = text_override ( );
	words = on.words;

	if ( on.words_expression.empty ( ) )
		return false;

	if ( expression_text_at ( in, on, on.words_expression.get ( ), time, words, error, 0, &style ) ) {
		fault_clear ( on.id, "text" );

		if ( style.caps ) {
			base::writer shouted;
			const char* at = words.get ( ) ? words.get ( ) : "";

			while ( *at ) {
				uint32_t code = 0;
				int32_t used = base::next_code ( at, code );
				char bytes [ 4 ];

				at += used > 0 ? used : 1;
				shouted.add ( bytes, base::put_code ( base::unicode_case ( code, true ), bytes ) );
			}

			words = base::text ( shouted.size ( ) ? shouted.get ( ) : "" );
		}

		return true;
	}

	fault_note ( on.id, "text", error.get ( ), time );
	words = on.words;

	return false;
}