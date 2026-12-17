#include "anim/expressions/engine/engine.h"
#include "anim/expressions/natives/natives.h"
#include "anim/expressions/library/library.h"
#include "anim/expressions/rewrite/rewrite.h"
#include "script/js_parser/js_parser.h"
#include "script/js_builtins/js_builtins.h"
#include "script/js_prelude/js_prelude.h"
#include "script/compiler/compiler.h"
#include "script/collect/collect.h"
#include "script/jit/jit_run/jit_run.h"
#include "script/jit/jit_memory/jit_memory.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

anim::expression_engine anim::engine_now;

const char* const anim::engine_key_names [ engine_key_count ] = { "time", "value", "thisComp", "thisLayer", "thisProperty", "__c", "__l", "__p", "__n" };

const char* const anim::engine_class_names [ engine_class_count ] = { "Comp", "Layer", "Property", "TextProperty", "TextStyle" };

bool anim::engine_start ( ) {
	expression_engine& e = engine_now;

	if ( e.started )
		return e.broken.empty ( );

	e.started = true;
	script::js_host_now.names = native_names;
	script::js_host_now.count = static_cast < int32_t > ( native::COUNT );
	script::js_host_now.call = native_call;

	script::tree prelude;
	script::tree library;
	base::writer problem;

	prelude.file = base::text ( "(prelude)" );
	library.file = base::text ( "(expressions)" );
	e.code.dialect = script::style::JAVASCRIPT;

	if ( !script::js_parse ( script::js_prelude_source, prelude, problem ) || !script::js_parse ( expression_library_source, library, problem ) || !script::compile_program ( library, e.code, "(expressions)", "", problem, &prelude ) ) {
		e.broken = base::text ( problem.size ( ) ? problem.get ( ) : "the expression library could not be read" );

		return false;
	}

	script::object* globals = script::heap_new ( e.memory, script::kind::MAP );

	for ( int32_t i = 0; i < engine_key_count; i++ ) {
		e.keys [ i ] = script::make_text ( e.memory, engine_key_names [ i ] );

		if ( i < 5 )
			script::map_put ( *globals, e.keys [ i ], script::make_undefined ( ) );
	}

	e.m.output = &e.output;
	e.m.step_limit = 200000000;
	e.m.jit = script::jit_now.on && script::jit_available ( );

	if ( !script::vm_start ( e.m, e.code, e.memory, globals ) ) {
		e.broken = base::text ( e.m.error.size ( ) ? e.m.error.get ( ) : "the expression library failed to start" );

		return false;
	}

	e.m.stack.clear ( );
	e.m.last = script::make_undefined ( );
	script::map_put ( e.memory, *globals, "slate", script::make_undefined ( ) );
	script::map_put ( e.memory, *globals, "app", script::make_undefined ( ) );

	for ( int32_t i = 0; i < engine_class_count; i++ ) {
		script::value made = script::map_get ( *globals, engine_class_names [ i ] );

		e.classes [ i ] = script::js_prototype ( e.m, made );
	}

	const char* lists [ 2 ] = { "__ae_layer_words", "__ae_property_words" };

	for ( int32_t i = 0; i < 2; i++ ) {
		script::value found = script::map_get ( *globals, lists [ i ] );
		base::list < base::text >& into = i == 0 ? e.layer_words : e.property_words;

		if ( found.type != script::kind::LIST )
			continue;

		for ( const script::value& each : found.ref->items )
			if ( each.type == script::kind::TEXT )
				into.push ( each.ref->text );
	}

	e.collect_at = base::most ( engine_collect_least, e.memory.bytes * 2 );
	e.collect_objects = base::most ( engine_collect_objects, e.memory.all.count ( ) * 2 );

	return true;
}

void anim::engine_stop ( ) {
	expression_engine& e = engine_now;

	if ( !e.scopes.empty ( ) )
		return;

	script::jit_release ( e.m );

	for ( expression_chunk* each : e.chunks )
		delete each;

	e.chunks.clear ( );
	e.layer_words.clear ( );
	e.property_words.clear ( );
	e.m = script::machine ( );
	script::heap_clear ( e.memory );
	script::heap_clear ( e.code.constants );
	e.code.protos.clear ( );
	e.code.files.clear ( );
	e.output.clear ( );
	e.broken = base::text ( );
	e.started = false;
	e.sampled.width = 0;
	e.sampled.height = 0;
	e.sampled.rgba.clear ( );

	for ( int32_t i = 0; i < engine_key_count; i++ )
		e.keys [ i ] = script::value ( );

	for ( int32_t i = 0; i < engine_class_count; i++ )
		e.classes [ i ] = script::value ( );
}

anim::expression_scope& anim::engine_scope ( ) {
	return engine_now.scopes.back ( );
}

bool anim::engine_known_global ( const char* name ) {
	expression_engine& e = engine_now;

	if ( !e.m.globals || !name )
		return false;

	if ( script::map_find_text ( *e.m.globals, name ) >= 0 )
		return true;

	for ( int32_t i = 0; i < static_cast < int32_t > ( native::COUNT ); i++ )
		if ( base::equal ( native_names [ i ], name ) )
			return true;

	if ( script::map_find_text ( *e.m.natives, name ) >= 0 )
		return true;

	return script::js_global ( e.m, name ).type != script::kind::NONE;
}

bool anim::engine_word ( const base::list < base::text >& words, const char* name ) {
	for ( const base::text& each : words )
		if ( each.is ( name ) )
			return true;

	return false;
}

const char* anim::engine_font ( const char* name ) {
	for ( const base::text* each : engine_now.fonts )
		if ( each->is ( name ) )
			return each->get ( );

	base::text* made = new base::text ( name );

	engine_now.fonts.push ( made );

	return made->get ( );
}

void anim::engine_error_text ( const char* raw, base::text& out ) {
	base::writer made;
	const char* text = raw ? raw : "";
	int32_t end = base::find ( text, "\n" );
	int32_t line = 0;
	int32_t at = 0;

	if ( end < 0 )
		end = static_cast < int32_t > ( base::length ( text ) );

	if ( base::starts ( text, "expression:" ) )
		at = 11;

	int32_t digits = at;

	while ( digits < end && text [ digits ] >= '0' && text [ digits ] <= '9' ) {
		line = line * 10 + ( text [ digits ] - '0' );
		digits++;
	}

	if ( digits > at && text [ digits ] == ':' ) {
		at = digits + 1;

		while ( at < end && text [ at ] >= '0' && text [ at ] <= '9' )
			at++;

		if ( at < end && text [ at ] == ':' )
			at++;

		while ( at < end && text [ at ] == ' ' )
			at++;
	} else {
		at = 0;
		line = 0;

		int32_t called = base::find ( text, " at expression:" );

		if ( called >= 0 ) {
			for ( int32_t i = called + 15; text [ i ] >= '0' && text [ i ] <= '9'; i++ )
				line = line * 10 + ( text [ i ] - '0' );
		}

		int32_t colon = base::find ( text, ": " );

		if ( colon >= 0 && colon < end && base::find ( text, "(" ) == 0 )
			at = colon + 2;
	}

	if ( line > 0 )
		made.add ( "line " ).number ( line ).add ( ": " );

	if ( end - at > 7 && base::starts ( text + at, "Error: " ) )
		at += 7;

	made.add ( text + at, end - at );
	out = base::text ( made.get ( ) );
}

anim::expression_chunk* anim::engine_chunk ( const char* source ) {
	expression_engine& e = engine_now;

	for ( expression_chunk* each : e.chunks )
		if ( each->source.is ( source ) )
			return each;

	expression_chunk* made = new expression_chunk;
	script::tree parsed;
	base::writer problem;

	made->source = base::text ( source );
	parsed.file = base::text ( "expression" );
	e.chunks.push ( made );

	if ( !script::js_parse_with ( source, parsed, problem, true ) ) {
		base::writer placed;

		placed.add ( "expression:" ).add ( problem.get ( ) );
		engine_error_text ( placed.get ( ), made->error );

		return made;
	}

	if ( parsed.root < 0 || parsed.nodes [ parsed.root ].kids.empty ( ) ) {
		made->error = base::text ( "the expression is empty" );

		return made;
	}

	rewrite_expression ( parsed );

	base::list < int32_t > statements = parsed.nodes [ parsed.root ].kids;
	int32_t body = script::tree_add ( parsed, script::node_kind::BLOCK, 1, 1 );
	int32_t function = script::tree_add ( parsed, script::node_kind::FUNCTION, 1, 1 );
	int32_t proto = -1;

	parsed.nodes [ body ].kids = statements;
	parsed.nodes [ function ].text = base::text ( "expression" );
	script::tree_kid ( parsed, function, body );

	if ( !script::compile_more ( parsed, function, e.code, problem, proto ) ) {
		engine_error_text ( problem.get ( ), made->error );

		return made;
	}

	made->function.type = script::kind::FUNCTION;
	made->function.ref = script::heap_new ( e.memory, script::kind::FUNCTION );
	made->function.ref->proto = proto;

	return made;
}

script::value anim::engine_handle ( int32_t kind, const expression_scope& scope ) {
	expression_engine& e = engine_now;
	script::value made = script::make_map ( e.memory );
	bool words = kind == 2 && scope.words;

	made.ref->held = e.classes [ words ? 3 : kind ];
	script::map_put ( *made.ref, e.keys [ 5 ], script::js_number_value ( static_cast < double > ( scope.comp ? scope.comp->id : 0 ) ) );

	if ( kind >= 1 )
		script::map_put ( *made.ref, e.keys [ 6 ], script::js_number_value ( static_cast < double > ( scope.layer ? scope.layer->id : 0 ) ) );

	if ( kind == 2 )
		script::map_put ( *made.ref, e.keys [ 7 ], script::make_text ( e.memory, words ? "text" : scope.path.get ( ) ? scope.path.get ( ) : "" ) );

	return made;
}

script::value anim::engine_number ( float value ) {
	double wide = static_cast < double > ( value );

	if ( value != value || wide == base::floor_wide ( wide ) || wide > 1.0e15 || wide < -1.0e15 )
		return script::js_number_value ( wide );

	double magnitude = wide < 0.0 ? -wide : wide;
	double scale = 1.0;
	int32_t digits = 0;

	while ( magnitude * scale < 1.0e6 && digits < 40 ) {
		scale *= 10.0;
		digits++;
	}

	for ( int32_t extra = 0; extra < 3; extra++ ) {
		double rounded = base::floor_wide ( wide * scale + 0.5 ) / scale;

		if ( static_cast < float > ( rounded ) == value )
			return script::js_number_value ( rounded );

		scale *= 10.0;
	}

	return script::js_number_value ( wide );
}

script::value anim::engine_numbers ( const float* values, int32_t size ) {
	if ( size <= 1 )
		return engine_number ( values [ 0 ] );

	script::value made = script::make_list ( engine_now.memory );

	for ( int32_t i = 0; i < size; i++ )
		made.ref->items.push ( engine_number ( values [ i ] ) );

	return made;
}

void anim::engine_recover ( int32_t stack, int32_t frames, int32_t handlers, int32_t opened ) {
	script::machine& m = engine_now.m;

	while ( m.frames.count ( ) > frames ) {
		script::vm_close ( m, m.frames.back ( ).base );
		m.frames.pop ( );
	}

	if ( m.open_ups.count ( ) > opened )
		script::vm_close ( m, stack );

	m.stack.resize ( stack );
	m.handlers.resize ( handlers );
	m.failed = false;
	m.fatal = false;
	m.error.clear ( );
	m.thrown = script::make_undefined ( );
}

double anim::engine_style_number ( const script::object& data, const char* key, double otherwise, bool& found ) {
	int32_t at = script::map_find_text ( data, key );

	found = at >= 0 && data.items [ at ].type != script::kind::UNDEFINED;

	return found ? script::js_number ( data.items [ at ] ) : otherwise;
}

void anim::engine_style_color ( const script::object& data, const char* key, float* out, bool& found ) {
	int32_t at = script::map_find_text ( data, key );

	found = at >= 0 && data.items [ at ].type == script::kind::LIST;

	if ( !found )
		return;

	const script::object& list = *data.items [ at ].ref;

	for ( int32_t i = 0; i < 3; i++ )
		out [ i ] = i < list.items.count ( ) ? static_cast < float > ( script::js_number ( list.items [ i ] ) ) : 0.0f;
}

void anim::engine_style_read ( const script::value& style, text_override& out, script::value& words ) {
	out = text_override ( );
	words = script::make_undefined ( );

	int32_t data_at = script::map_find_text ( *style.ref, "__d" );
	int32_t words_at = script::map_find_text ( *style.ref, "__t" );

	if ( words_at >= 0 )
		words = style.ref->items [ words_at ];

	if ( data_at < 0 || style.ref->items [ data_at ].type != script::kind::MAP )
		return;

	const script::object& data = *style.ref->items [ data_at ].ref;
	bool found = false;

	out.active = true;
	out.size = static_cast < float > ( engine_style_number ( data, "fontSize", 0.0, out.sized ) );
	out.stroke_width = static_cast < float > ( engine_style_number ( data, "strokeWidth", 0.0, out.widened ) );
	out.tracking = static_cast < float > ( engine_style_number ( data, "tracking", 0.0, out.tracked ) );
	out.leading = static_cast < float > ( engine_style_number ( data, "leading", 0.0, out.spaced ) );
	engine_style_color ( data, "fillColor", out.fill, out.filled );
	engine_style_color ( data, "strokeColor", out.stroke, out.stroked );
	out.bold = engine_style_number ( data, "isFauxBold", 0.0, out.bolded ) != 0.0;
	out.caps = engine_style_number ( data, "isAllCaps", 0.0, found ) != 0.0;
	out.underline = engine_style_number ( data, "underline", 0.0, out.lined ) != 0.0;
	out.fill_off = engine_style_number ( data, "applyFill", 1.0, found ) == 0.0;
	out.stroke_off = engine_style_number ( data, "applyStroke", 1.0, found ) == 0.0 && found;

	int32_t font_at = script::map_find_text ( data, "font" );
	int32_t justify_at = script::map_find_text ( data, "justification" );

	if ( font_at >= 0 && data.items [ font_at ].type == script::kind::TEXT )
		out.font = data.items [ font_at ].ref->text;

	if ( justify_at >= 0 && data.items [ justify_at ].type == script::kind::TEXT )
		out.justify = data.items [ justify_at ].ref->text;

	if ( words.type == script::kind::UNDEFINED ) {
		int32_t text_at = script::map_find_text ( data, "text" );

		if ( text_at >= 0 )
			words = data.items [ text_at ];
	}
}

bool anim::engine_run ( const expression_scope& scope, const char* source, script::value& result, base::text& error ) {
	expression_engine& e = engine_now;

	if ( !engine_start ( ) ) {
		base::writer text;

		text.add ( "the expression engine could not start: " ).add ( e.broken.get ( ) );
		error = base::text ( text.get ( ) );

		return false;
	}

	if ( scope.depth > engine_depth_most || e.scopes.count ( ) > engine_depth_most ) {
		error = base::text ( "expressions refer to each other in a loop" );

		return false;
	}

	expression_chunk* chunk = engine_chunk ( source );

	if ( !chunk->error.empty ( ) ) {
		error = chunk->error;

		return false;
	}

	script::machine& m = e.m;
	bool outer = e.scopes.empty ( );
	script::value saved [ 5 ];
	script::value last = m.last;
	int32_t stack = m.stack.count ( );
	int32_t frames = m.frames.count ( );
	int32_t handlers = m.handlers.count ( );
	int32_t opened = m.open_ups.count ( );

	for ( int32_t i = 0; i < 5; i++ ) {
		int32_t at = script::map_find ( *m.globals, e.keys [ i ] );

		saved [ i ] = at >= 0 ? m.globals->items [ at ] : script::make_undefined ( );
	}

	e.scopes.push ( scope );
	e.runs++;

	if ( outer ) {
		m.steps = 0;
		m.step_limit = engine_steps;
		e.output.clear ( );
	}

	script::value start = scope.words ? script::make_text ( e.memory, scope.layer ? scope.layer->words.get ( ) : "" ) : engine_numbers ( scope.start, scope.size );

	script::map_put ( *m.globals, e.keys [ 0 ], script::js_number_value ( scope.time ) );
	script::map_put ( *m.globals, e.keys [ 1 ], start );
	script::map_put ( *m.globals, e.keys [ 2 ], engine_handle ( 0, scope ) );
	script::map_put ( *m.globals, e.keys [ 3 ], engine_handle ( 1, scope ) );
	script::map_put ( *m.globals, e.keys [ 4 ], engine_handle ( 2, scope ) );
	m.last = script::make_undefined ( );
	m.stack.push ( chunk->function );

	bool ran = script::vm_call ( m, 0, false ) && ( m.frames.count ( ) <= frames || script::vm_run ( m ) );

	if ( scope.words )
		e.style = text_override ( );

	if ( ran ) {
		result = m.last;
		m.stack.resize ( stack );

		if ( scope.words && result.type == script::kind::MAP && result.ref->held.ref == e.classes [ 4 ].ref ) {
			script::value words;

			engine_style_read ( result, e.style, words );
			result = words.type == script::kind::UNDEFINED ? script::make_text ( e.memory, scope.layer ? scope.layer->words.get ( ) : "" ) : words;
		}

		if ( !scope.words && ( result.type == script::kind::MAP || result.type == script::kind::INSTANCE ) ) {
			script::value plain;

			ran = native_value_of ( m, result, plain );
			result = plain;
		}

		if ( ran && ( result.type == script::kind::MAP || result.type == script::kind::INSTANCE ) ) {
			script::value plain;

			ran = script::js_primitive ( m, result, scope.words, plain );
			result = plain;
		}
	}

	if ( !ran ) {
		if ( m.fatal && m.steps > m.step_limit )
			error = base::text ( "the expression runs for too long" );
		else
			engine_error_text ( m.error.size ( ) ? m.error.get ( ) : "the expression failed", error );

		engine_recover ( stack, frames, handlers, opened );
	}

	for ( int32_t i = 0; i < 5; i++ )
		script::map_put ( *m.globals, e.keys [ i ], saved [ i ] );

	m.last = last;
	e.scopes.pop ( );

	return ran;
}

void anim::engine_finish ( ) {
	expression_engine& e = engine_now;

	if ( !e.started || !e.scopes.empty ( ) || ( e.memory.bytes < e.collect_at && e.memory.all.count ( ) < e.collect_objects ) )
		return;

	if ( e.chunks.count ( ) > engine_chunk_most ) {
		engine_stop ( );

		return;
	}

	base::list < script::value > roots;

	for ( const expression_chunk* each : e.chunks )
		roots.push ( each->function );

	for ( int32_t i = 0; i < engine_key_count; i++ )
		roots.push ( e.keys [ i ] );

	for ( int32_t i = 0; i < engine_class_count; i++ )
		roots.push ( e.classes [ i ] );

	script::collect_garbage ( e.m, roots );
	e.collections++;
	e.collect_at = base::most ( engine_collect_least, e.memory.bytes * 2 );
	e.collect_objects = base::most ( engine_collect_objects, e.memory.all.count ( ) * 2 );
}