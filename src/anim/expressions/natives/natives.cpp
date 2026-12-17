#include "anim/expressions/natives/natives.h"
#include "anim/expressions/run/run.h"
#include "script/js_builtins/js_builtins.h"
#include "comp/project/project.h"
#include "comp/compose/compose.h"
#include "comp/letters/letters.h"
#include "comp/parts/parts.h"
#include "fx/catalog/catalog.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const char* const anim::native_names [ static_cast < int32_t > ( native::COUNT ) ] = { "__ae_add", "__ae_sub", "__ae_mul", "__ae_div", "__ae_mod", "__ae_neg", "__ae_value", "__ae_raw", "__ae_keys", "__ae_has", "__ae_layer", "__ae_layer_info", "__ae_comp", "__ae_comp_info", "__ae_space", "__ae_noise", "__ae_random", "__ae_seed", "__ae_wiggle", "__ae_posterize", "__ae_effect", "__ae_effect_info", "__ae_mask", "__ae_mask_info", "__ae_markers", "__ae_sample", "__ae_rect", "__ae_text", "__ae_footage", "__ae_now", "__ae_path" };

bool anim::native_value_of ( script::machine& m, const script::value& one, script::value& out ) {
	script::value key = script::make_text ( *m.memory, "valueOf" );
	script::value method;

	out = one;

	if ( !script::js_get ( m, one, key, method ) )
		return false;

	if ( method.type != script::kind::FUNCTION && method.type != script::kind::NATIVE )
		return true;

	return script::js_invoke ( m, method, &one, nullptr, 0, out );
}

bool anim::native_scalar ( const script::value& one ) {
	return one.type == script::kind::INT || one.type == script::kind::REAL || one.type == script::kind::BOOL;
}

bool anim::native_vector ( script::machine& m, const script::value& one, base::list < script::value >& out, bool& vector ) {
	out.clear ( );
	vector = false;

	if ( native_scalar ( one ) ) {
		out.push ( one );

		return true;
	}

	if ( one.type == script::kind::LIST ) {
		vector = true;

		for ( const script::value& each : one.ref->items )
			out.push ( native_scalar ( each ) ? each : script::js_number_value ( script::js_number ( each ) ) );

		return true;
	}

	if ( one.type != script::kind::MAP && one.type != script::kind::INSTANCE )
		return false;

	script::value plain;

	if ( !native_value_of ( m, one, plain ) )
		return false;

	if ( plain.type == script::kind::MAP || plain.type == script::kind::INSTANCE )
		return false;

	return native_vector ( m, plain, out, vector );
}

bool anim::native_math ( script::machine& m, native which, script::value* args, int32_t count, script::value& out ) {
	const script::op hows [ 5 ] = { script::op::ADD, script::op::SUBTRACT, script::op::MULTIPLY, script::op::DIVIDE, script::op::REMAINDER };
	script::value a = count > 0 ? args [ 0 ] : script::make_undefined ( );
	script::value b = count > 1 ? args [ 1 ] : script::make_undefined ( );
	base::list < script::value > left;
	base::list < script::value > right;
	bool left_vector = false;
	bool right_vector = false;

	if ( which == native::NEGATE ) {
		if ( a.type != script::kind::LIST && a.type != script::kind::MAP && a.type != script::kind::INSTANCE )
			return script::js_unary ( m, script::op::NEGATE, a, out );

		if ( !native_vector ( m, a, left, left_vector ) ) {
			if ( m.failed )
				return false;

			return script::js_unary ( m, script::op::NEGATE, a, out );
		}

		if ( !left_vector )
			return script::js_unary ( m, script::op::NEGATE, left [ 0 ], out );

		out = script::make_list ( *m.memory );

		for ( const script::value& each : left ) {
			script::value turned;

			if ( !script::js_unary ( m, script::op::NEGATE, each, turned ) )
				return false;

			out.ref->items.push ( turned );
		}

		return true;
	}

	script::op how = hows [ static_cast < int32_t > ( which ) ];

	if ( ( native_scalar ( a ) && native_scalar ( b ) ) || a.type == script::kind::TEXT || b.type == script::kind::TEXT )
		return script::js_binary ( m, how, a, b, out );

	if ( !native_vector ( m, a, left, left_vector ) || !native_vector ( m, b, right, right_vector ) ) {
		if ( m.failed )
			return false;

		return script::js_binary ( m, how, a, b, out );
	}

	if ( !left_vector && !right_vector )
		return script::js_binary ( m, how, left [ 0 ], right [ 0 ], out );

	int32_t size = base::most ( left.count ( ), right.count ( ) );
	bool spread = how == script::op::MULTIPLY || how == script::op::DIVIDE || how == script::op::REMAINDER;

	out = script::make_list ( *m.memory );

	for ( int32_t i = 0; i < size; i++ ) {
		script::value x = spread && left.count ( ) == 1 ? left [ 0 ] : i < left.count ( ) ? left [ i ] : script::make_int ( 0 );
		script::value y = spread && right.count ( ) == 1 ? right [ 0 ] : i < right.count ( ) ? right [ i ] : script::make_int ( 0 );
		script::value made;

		if ( !script::js_binary ( m, how, x, y, made ) )
			return false;

		out.ref->items.push ( made );
	}

	return true;
}

void anim::native_put ( script::machine& m, script::value& map, const char* key, const script::value& item ) {
	script::map_put ( *m.memory, *map.ref, key, item );
}

script::value anim::native_text ( script::machine& m, const char* text ) {
	return script::make_text ( *m.memory, text ? text : "" );
}

const comp::composition* anim::native_comp ( script::machine& m, const script::value& id ) {
	const expression_scope& scope = engine_scope ( );
	uint64_t want = static_cast < uint64_t > ( script::js_number ( id ) );

	if ( scope.comp && scope.comp->id == want )
		return scope.comp;

	const comp::composition* found = comp::project_comp ( want );

	if ( !found )
		script::vm_raise ( m, "Error", "the composition no longer exists" );

	return found;
}

const comp::layer* anim::native_layer ( script::machine& m, const comp::composition& in, const script::value& id ) {
	const expression_scope& scope = engine_scope ( );
	uint64_t want = static_cast < uint64_t > ( script::js_number ( id ) );

	if ( scope.layer && &in == scope.comp && scope.layer->id == want )
		return scope.layer;

	const comp::layer* found = comp::compose_layer ( in, want );

	if ( !found )
		script::vm_raise ( m, "Error", "the layer no longer exists" );

	return found;
}

const comp::property* anim::native_property ( script::machine& m, const comp::layer& on, const script::value& path ) {
	const expression_scope& scope = engine_scope ( );
	base::writer name;

	script::js_string ( m, path, name );

	if ( &on == scope.layer && scope.prop && scope.path.is ( name.size ( ) ? name.get ( ) : "" ) )
		return scope.prop;

	const comp::property* found = comp::layer_property ( on, name.size ( ) ? name.get ( ) : "" );

	if ( !found ) {
		base::writer text;

		text.add ( "the layer has no property '" ).add ( name.size ( ) ? name.get ( ) : "" ).add ( "'" );
		script::vm_raise ( m, "Error", text.get ( ) );
	}

	return found;
}

bool anim::native_value ( script::machine& m, script::value* args, int32_t count, bool raw, script::value& out ) {
	const expression_scope& scope = engine_scope ( );

	if ( count < 3 )
		return script::vm_raise ( m, "TypeError", "a property needs its composition, layer and name" );

	const comp::composition* in = native_comp ( m, args [ 0 ] );
	const comp::layer* on = in ? native_layer ( m, *in, args [ 1 ] ) : nullptr;

	if ( !on )
		return false;

	double time = count > 3 && args [ 3 ].type != script::kind::UNDEFINED ? script::js_number ( args [ 3 ] ) : scope.time;

	if ( args [ 2 ].type == script::kind::TEXT && args [ 2 ].ref->text.is ( "text" ) ) {
		bool self = on == scope.layer && scope.words;

		if ( raw || self || on->words_expression.empty ( ) ) {
			out = native_text ( m, on->words.get ( ) );

			return true;
		}

		base::text words;
		base::text error;

		if ( !expression_text_at ( *in, *on, on->words_expression.get ( ), time, words, error, scope.depth + 1 ) )
			return script::vm_raise ( m, "Error", error.get ( ) );

		out = native_text ( m, words.get ( ) );

		return true;
	}

	const comp::property* which = native_property ( m, *on, args [ 2 ] );
	float now [ 4 ] = { };

	if ( !which )
		return false;

	bool self = which == scope.prop;

	comp::property_at ( *which, time, now );

	if ( !raw && !self && !which->expression.empty ( ) ) {
		float start [ 4 ] = { now [ 0 ], now [ 1 ], now [ 2 ], now [ 3 ] };
		base::text error;

		if ( !expression_run ( *in, *on, *which, time, start, now, error, scope.depth + 1 ) )
			return script::vm_raise ( m, "Error", error.get ( ) );
	}

	out = engine_numbers ( now, which->size );

	return true;
}

bool anim::native_find_layer ( script::machine& m, script::value* args, int32_t count, script::value& out ) {
	const comp::composition* in = count > 1 ? native_comp ( m, args [ 0 ] ) : nullptr;

	if ( !in )
		return count > 1 ? false : script::vm_raise ( m, "TypeError", "layer() needs a name or a number" );

	if ( args [ 1 ].type == script::kind::TEXT ) {
		for ( const comp::layer& each : in->layers ) {
			if ( each.name.is ( args [ 1 ].ref->text.get ( ) ? args [ 1 ].ref->text.get ( ) : "" ) ) {
				out = script::js_number_value ( static_cast < double > ( each.id ) );

				return true;
			}
		}

		base::writer text;

		text.add ( "there is no layer '" ).add ( args [ 1 ].ref->text.get ( ) ? args [ 1 ].ref->text.get ( ) : "" ).add ( "'" );

		return script::vm_raise ( m, "Error", text.get ( ) );
	}

	double number = script::js_number ( args [ 1 ] );
	int32_t at = static_cast < int32_t > ( number ) - 1;

	if ( number != number || at < 0 || at >= in->layers.count ( ) || static_cast < double > ( at + 1 ) != number )
		return script::vm_raise ( m, "Error", "there is no layer with that number" );

	out = script::js_number_value ( static_cast < double > ( in->layers [ at ].id ) );

	return true;
}

bool anim::native_layer_info ( script::machine& m, script::value* args, int32_t count, script::value& out ) {
	const comp::composition* in = count > 1 ? native_comp ( m, args [ 0 ] ) : nullptr;
	const comp::layer* on = in ? native_layer ( m, *in, args [ 1 ] ) : nullptr;

	if ( !on )
		return false;

	const expression_scope& scope = engine_scope ( );
	bool sounding = on->kind == comp::layer_kind::AUDIO;

	if ( on->kind == comp::layer_kind::FOOTAGE ) {
		const comp::footage* source = comp::project_footage ( on->source );

		sounding = source && source->heard_rate > 0;
	}

	out = script::make_map ( *m.memory );
	native_put ( m, out, "name", native_text ( m, on->name.get ( ) ) );
	native_put ( m, out, "index", script::make_int ( comp::composition_index ( *in, on->id ) + 1 ) );
	native_put ( m, out, "width", script::js_number_value ( on->width ) );
	native_put ( m, out, "height", script::js_number_value ( on->height ) );
	native_put ( m, out, "inPoint", script::js_number_value ( on->in_point ) );
	native_put ( m, out, "outPoint", script::js_number_value ( on->out_point ) );
	native_put ( m, out, "startTime", script::js_number_value ( on->start ) );
	native_put ( m, out, "parent", script::js_number_value ( static_cast < double > ( on->parent ) ) );
	native_put ( m, out, "kind", native_text ( m, comp::layer_kind_names [ static_cast < int32_t > ( on->kind ) ] ) );
	native_put ( m, out, "hasVideo", script::make_bool ( on->kind != comp::layer_kind::AUDIO ) );
	native_put ( m, out, "hasAudio", script::make_bool ( sounding ) );
	native_put ( m, out, "enabled", script::make_bool ( on->shown ) );
	native_put ( m, out, "active", script::make_bool ( comp::layer_live ( *on, scope.time ) ) );
	native_put ( m, out, "audioActive", script::make_bool ( sounding && !on->muted && comp::layer_live ( *on, scope.time ) ) );
	native_put ( m, out, "source", script::js_number_value ( static_cast < double > ( on->source ) ) );
	native_put ( m, out, "threeD", script::make_bool ( on->deep ) );
	native_put ( m, out, "stretch", script::js_number_value ( on->stretch ) );

	return true;
}

bool anim::native_comp_info ( script::machine& m, script::value* args, int32_t count, script::value& out ) {
	const comp::composition* in = nullptr;

	if ( count > 0 && args [ 0 ].type == script::kind::TEXT ) {
		in = comp::project_find ( args [ 0 ].ref->text.get ( ) ? args [ 0 ].ref->text.get ( ) : "" );

		if ( !in ) {
			base::writer text;

			text.add ( "there is no composition '" ).add ( args [ 0 ].ref->text.get ( ) ? args [ 0 ].ref->text.get ( ) : "" ).add ( "'" );

			return script::vm_raise ( m, "Error", text.get ( ) );
		}
	} else {
		in = count > 0 ? native_comp ( m, args [ 0 ] ) : nullptr;
	}

	if ( !in )
		return count > 0 ? false : script::vm_raise ( m, "TypeError", "comp() needs a name" );

	script::value background = script::make_list ( *m.memory );

	for ( int32_t i = 0; i < 4; i++ )
		background.ref->items.push ( engine_number ( in->background [ i ] ) );

	out = script::make_map ( *m.memory );
	native_put ( m, out, "id", script::js_number_value ( static_cast < double > ( in->id ) ) );
	native_put ( m, out, "name", native_text ( m, in->name.get ( ) ) );
	native_put ( m, out, "width", script::make_int ( in->width ) );
	native_put ( m, out, "height", script::make_int ( in->height ) );
	native_put ( m, out, "duration", script::js_number_value ( in->duration ) );
	native_put ( m, out, "frameDuration", script::js_number_value ( in->rate > 0.0 ? 1.0 / in->rate : 0.0 ) );
	native_put ( m, out, "frameRate", script::js_number_value ( in->rate ) );
	native_put ( m, out, "numLayers", script::make_int ( in->layers.count ( ) ) );
	native_put ( m, out, "bgColor", background );
	native_put ( m, out, "shutterAngle", script::js_number_value ( in->shutter ) );
	native_put ( m, out, "shutterPhase", script::js_number_value ( -in->shutter * 0.5 ) );
	native_put ( m, out, "workAreaStart", script::js_number_value ( comp::composition_work_start ( *in ) ) );
	native_put ( m, out, "workAreaDuration", script::js_number_value ( comp::composition_work_end ( *in ) - comp::composition_work_start ( *in ) ) );

	return true;
}

bool anim::native_space ( script::machine& m, script::value* args, int32_t count, script::value& out ) {
	const expression_scope& scope = engine_scope ( );
	const comp::composition* in = count > 3 ? native_comp ( m, args [ 0 ] ) : nullptr;
	const comp::layer* on = in ? native_layer ( m, *in, args [ 1 ] ) : nullptr;
	base::list < script::value > point;
	bool vector = false;

	if ( !on )
		return count > 3 ? false : script::vm_raise ( m, "TypeError", "toComp and fromComp take a point such as [x, y]" );

	if ( !native_vector ( m, args [ 3 ], point, vector ) || point.count ( ) < 2 )
		return m.failed ? false : script::vm_raise ( m, "TypeError", "toComp and fromComp take a point such as [x, y]" );

	int32_t kind = static_cast < int32_t > ( script::js_number ( args [ 2 ] ) );
	double time = count > 4 && args [ 4 ].type != script::kind::UNDEFINED ? script::js_number ( args [ 4 ] ) : scope.time;
	draw::affine place = comp::layer_place ( *in, *on, time );
	bool outward = kind == 0 || kind == 2 || kind == 4 || kind == 6;
	bool direction = kind >= 4;
	draw::affine used = place;
	float x = 0.0f;
	float y = 0.0f;

	if ( direction ) {
		used.x = 0.0f;
		used.y = 0.0f;
	}

	if ( !outward ) {
		draw::affine back;

		if ( !draw::affine_invert ( used, back ) )
			return script::vm_raise ( m, "Error", "the layer is scaled to nothing" );

		used = back;
	}

	draw::affine_apply ( used, static_cast < float > ( script::js_number ( point [ 0 ] ) ), static_cast < float > ( script::js_number ( point [ 1 ] ) ), x, y );
	out = script::make_list ( *m.memory );
	out.ref->items.push ( engine_number ( x ) );
	out.ref->items.push ( engine_number ( y ) );

	for ( int32_t i = 2; i < point.count ( ); i++ )
		out.ref->items.push ( point [ i ] );

	return true;
}

double anim::native_noise ( double x, double y, double z ) {
	double cell [ 3 ] = { base::floor_wide ( x ), base::floor_wide ( y ), base::floor_wide ( z ) };
	double part [ 3 ] = { x - cell [ 0 ], y - cell [ 1 ], z - cell [ 2 ] };
	double fade [ 3 ];
	double total = 0.0;

	for ( int32_t i = 0; i < 3; i++ )
		fade [ i ] = part [ i ] * part [ i ] * ( 3.0 - 2.0 * part [ i ] );

	for ( int32_t corner = 0; corner < 8; corner++ ) {
		uint32_t hash = 0x9E3779B9u;
		double weight = 1.0;

		for ( int32_t i = 0; i < 3; i++ ) {
			bool high = ( corner >> i & 1 ) != 0;
			uint32_t at = static_cast < uint32_t > ( static_cast < int64_t > ( cell [ i ] ) ) + ( high ? 1u : 0u );

			hash = ( hash ^ at * ( 374761393u + static_cast < uint32_t > ( i ) * 668265263u ) ) * 2246822519u;
			hash ^= hash >> 15;
			weight *= high ? fade [ i ] : 1.0 - fade [ i ];
		}

		hash = ( hash ^ ( hash >> 13 ) ) * 1274126177u;
		hash ^= hash >> 16;
		total += weight * ( static_cast < double > ( hash & 0xFFFFFF ) / 8388608.0 - 1.0 );
	}

	return total;
}

bool anim::native_random ( script::machine& m, script::value* args, int32_t count, script::value& out ) {
	expression_scope& scope = engine_scope ( );
	uint32_t frame = scope.timeless || !scope.comp ? 0u : static_cast < uint32_t > ( static_cast < int64_t > ( scope.time * scope.comp->rate + 0.5 ) );
	uint32_t mixed = ( scope.seed * 2246822519u + frame * 374761393u + scope.draws++ * 668265263u + static_cast < uint32_t > ( scope.layer ? scope.layer->id : 0 ) * 3266489917u ) ^ 0x85EBCA6Bu;

	mixed = ( mixed ^ ( mixed >> 13 ) ) * 1274126177u;
	mixed ^= mixed >> 16;
	out = script::make_real ( static_cast < double > ( mixed & 0xFFFFFF ) / 16777216.0 );

	return true;
}

bool anim::native_wiggle ( script::machine& m, script::value* args, int32_t count, script::value& out ) {
	const expression_scope& scope = engine_scope ( );

	if ( count < 8 )
		return script::vm_raise ( m, "TypeError", "wiggle needs a frequency and an amount" );

	const comp::composition* in = native_comp ( m, args [ 0 ] );
	const comp::layer* on = in ? native_layer ( m, *in, args [ 1 ] ) : nullptr;

	if ( !on )
		return false;

	base::writer path;

	script::js_string ( m, args [ 2 ], path );

	const comp::property* which = path.size ( ) && !base::equal ( path.get ( ), "text" ) ? native_property ( m, *on, args [ 2 ] ) : nullptr;

	if ( m.failed )
		return false;

	const char* name = which ? which->name.get ( ) : "text";
	uint32_t seed = static_cast < uint32_t > ( on->id ) * 7919u + scope.seed;
	double frequency = script::js_number ( args [ 3 ] );
	double amount = script::js_number ( args [ 4 ] );
	int32_t octaves = base::clamp ( static_cast < int32_t > ( script::js_number ( args [ 5 ] ) ), 1, 10 );
	double fall = script::js_number ( args [ 6 ] );
	double time = script::js_number ( args [ 7 ] );
	int32_t size = count > 8 ? base::clamp ( static_cast < int32_t > ( script::js_number ( args [ 8 ] ) ), 1, 4 ) : 1;

	for ( int32_t i = 0; name && name [ i ]; i++ )
		seed = seed * 31u + static_cast < uint8_t > ( name [ i ] );

	out = script::make_list ( *m.memory );

	for ( int32_t i = 0; i < size; i++ ) {
		double total = 0.0;
		double strength = amount;
		double pace = frequency;

		for ( int32_t k = 0; k < octaves; k++ ) {
			total += strength * run_noise ( time * pace, seed + static_cast < uint32_t > ( i ) * 101u + static_cast < uint32_t > ( k ) * 7741u );
			strength *= fall;
			pace *= 2.0;
		}

		out.ref->items.push ( script::make_real ( total ) );
	}

	return true;
}

bool anim::native_effect ( script::machine& m, script::value* args, int32_t count, bool info, script::value& out ) {
	const comp::composition* in = count > 2 ? native_comp ( m, args [ 0 ] ) : nullptr;
	const comp::layer* on = in ? native_layer ( m, *in, args [ 1 ] ) : nullptr;

	if ( !on )
		return count > 2 ? false : script::vm_raise ( m, "TypeError", "effect() needs a name or a number" );

	int32_t found = -1;
	base::writer wanted;

	script::js_string ( m, args [ 2 ], wanted );

	if ( args [ 2 ].type == script::kind::TEXT ) {
		for ( int32_t i = 0; i < on->effects.count ( ) && found < 0; i++ ) {
			const fx::kind* known = fx::catalog_find ( on->effects [ i ].kind.get ( ) );

			if ( base::equal_words ( on->effects [ i ].kind.get ( ), wanted.get ( ) ) || ( known && base::equal_words ( known->title, wanted.get ( ) ) ) )
				found = i;
		}
	} else {
		double number = script::js_number ( args [ 2 ] );

		if ( number >= 1.0 && number <= static_cast < double > ( on->effects.count ( ) ) )
			found = static_cast < int32_t > ( number ) - 1;
	}

	if ( found < 0 ) {
		base::writer text;

		text.add ( "the layer has no effect '" ).add ( args [ 2 ].type == script::kind::TEXT ? wanted.get ( ) : "with that number" ).add ( "'" );

		return script::vm_raise ( m, "Error", args [ 2 ].type == script::kind::TEXT ? text.get ( ) : "the layer has no effect with that number" );
	}

	const comp::effect& chosen = on->effects [ found ];
	const fx::kind* known = fx::catalog_find ( chosen.kind.get ( ) );

	if ( !info ) {
		if ( count < 4 || args [ 3 ].type == script::kind::UNDEFINED ) {
			out = script::make_int ( found + 1 );

			return true;
		}

		int32_t param = -1;
		base::writer name;

		script::js_string ( m, args [ 3 ], name );

		if ( args [ 3 ].type == script::kind::TEXT ) {
			for ( int32_t i = 0; i < chosen.properties.count ( ) && param < 0; i++ )
				if ( base::equal_words ( chosen.properties [ i ].name.get ( ), name.get ( ) ) )
					param = i;
		} else {
			double number = script::js_number ( args [ 3 ] );

			if ( number >= 1.0 && number <= static_cast < double > ( chosen.properties.count ( ) ) )
				param = static_cast < int32_t > ( number ) - 1;
		}

		if ( param < 0 ) {
			base::writer text;

			text.add ( "the effect has no setting '" ).add ( name.get ( ) ).add ( "'" );

			return script::vm_raise ( m, "Error", text.get ( ) );
		}

		base::writer path;

		path.add ( "fx" ).number ( found + 1 ).add ( "." ).add ( chosen.properties [ param ].name.get ( ) );
		out = native_text ( m, path.get ( ) );

		return true;
	}

	script::value params = script::make_list ( *m.memory );

	for ( const comp::property& each : chosen.properties )
		params.ref->items.push ( native_text ( m, each.name.get ( ) ) );

	out = script::make_map ( *m.memory );
	native_put ( m, out, "index", script::make_int ( found + 1 ) );
	native_put ( m, out, "name", native_text ( m, known ? known->title : chosen.kind.get ( ) ) );
	native_put ( m, out, "kind", native_text ( m, chosen.kind.get ( ) ) );
	native_put ( m, out, "active", script::make_bool ( chosen.on && !on->effects_off ) );
	native_put ( m, out, "params", params );

	return true;
}

bool anim::native_mask ( script::machine& m, script::value* args, int32_t count, bool info, script::value& out ) {
	const comp::composition* in = count > 2 ? native_comp ( m, args [ 0 ] ) : nullptr;
	const comp::layer* on = in ? native_layer ( m, *in, args [ 1 ] ) : nullptr;

	if ( !on )
		return count > 2 ? false : script::vm_raise ( m, "TypeError", "mask() needs a name or a number" );

	int32_t found = -1;
	base::writer wanted;

	script::js_string ( m, args [ 2 ], wanted );

	if ( args [ 2 ].type == script::kind::TEXT ) {
		for ( int32_t i = 0; i < on->masks.count ( ) && found < 0; i++ ) {
			base::writer numbered;

			numbered.add ( "Mask " ).number ( i + 1 );

			if ( on->masks [ i ].name.is ( wanted.get ( ) ) || base::equal_loose ( numbered.get ( ), wanted.get ( ) ) )
				found = i;
		}
	} else {
		double number = script::js_number ( args [ 2 ] );

		if ( number >= 1.0 && number <= static_cast < double > ( on->masks.count ( ) ) )
			found = static_cast < int32_t > ( number ) - 1;
	}

	if ( found < 0 ) {
		base::writer text;

		text.add ( "the layer has no mask '" ).add ( wanted.get ( ) ).add ( "'" );

		return script::vm_raise ( m, "Error", args [ 2 ].type == script::kind::TEXT ? text.get ( ) : "the layer has no mask with that number" );
	}

	if ( !info ) {
		out = script::make_int ( found + 1 );

		return true;
	}

	const comp::mask& chosen = on->masks [ found ];
	base::writer numbered;

	numbered.add ( "Mask " ).number ( found + 1 );
	out = script::make_map ( *m.memory );
	native_put ( m, out, "index", script::make_int ( found + 1 ) );
	native_put ( m, out, "name", native_text ( m, chosen.name.empty ( ) ? numbered.get ( ) : chosen.name.get ( ) ) );
	native_put ( m, out, "mode", native_text ( m, chosen.mode.get ( ) ) );
	native_put ( m, out, "inverted", script::make_bool ( chosen.inverted ) );
	native_put ( m, out, "form", native_text ( m, chosen.form.get ( ) ) );

	return true;
}

bool anim::native_markers ( script::machine& m, script::value* args, int32_t count, script::value& out ) {
	const comp::composition* in = count > 0 ? native_comp ( m, args [ 0 ] ) : nullptr;

	if ( !in )
		return count > 0 ? false : script::vm_raise ( m, "TypeError", "markers need a composition" );

	out = script::make_list ( *m.memory );

	if ( count > 1 && script::js_number ( args [ 1 ] ) != 0.0 ) {
		const comp::layer* on = native_layer ( m, *in, args [ 1 ] );

		return on != nullptr;
	}

	for ( const comp::marker& each : in->markers ) {
		script::value made = script::make_map ( *m.memory );

		native_put ( m, made, "time", script::js_number_value ( each.time ) );
		native_put ( m, made, "duration", script::make_int ( 0 ) );
		native_put ( m, made, "comment", native_text ( m, each.words.get ( ) ) );
		out.ref->items.push ( made );
	}

	return true;
}

bool anim::native_sample ( script::machine& m, script::value* args, int32_t count, script::value& out ) {
	const expression_scope& scope = engine_scope ( );
	const comp::composition* in = count > 2 ? native_comp ( m, args [ 0 ] ) : nullptr;
	const comp::layer* on = in ? native_layer ( m, *in, args [ 1 ] ) : nullptr;
	base::list < script::value > point;
	base::list < script::value > reach;
	bool vector = false;

	if ( !on )
		return count > 2 ? false : script::vm_raise ( m, "TypeError", "sampleImage needs a point such as [x, y]" );

	if ( !native_vector ( m, args [ 2 ], point, vector ) || point.count ( ) < 2 )
		return m.failed ? false : script::vm_raise ( m, "TypeError", "sampleImage needs a point such as [x, y]" );

	double rx = 0.5;
	double ry = 0.5;

	if ( count > 3 && args [ 3 ].type != script::kind::UNDEFINED && native_vector ( m, args [ 3 ], reach, vector ) ) {
		rx = script::js_number ( reach [ 0 ] );
		ry = reach.count ( ) > 1 ? script::js_number ( reach [ 1 ] ) : rx;
	}

	bool after = count <= 4 || args [ 4 ].type == script::kind::UNDEFINED || script::js_truthy ( args [ 4 ] );
	double time = count > 5 && args [ 5 ].type != script::kind::UNDEFINED ? script::js_number ( args [ 5 ] ) : scope.time;
	draw::canvas& picture = engine_now.sampled;
	bool cached = engine_now.sampled_layer == on->id && engine_now.sampled_comp == in->id && engine_now.sampled_time == time && engine_now.sampled_after == after && engine_now.sampled_stamp == comp::project_stamp && picture.width > 0;

	if ( !cached ) {
		comp::layer_picture ( *in, *on, time, picture, scope.depth + 1, after ? -1 : 0 );
		engine_now.sampled_layer = on->id;
		engine_now.sampled_comp = in->id;
		engine_now.sampled_time = time;
		engine_now.sampled_after = after;
		engine_now.sampled_stamp = comp::project_stamp;
	}

	draw::affine place = comp::layer_place ( *in, *on, time );
	float cx = 0.0f;
	float cy = 0.0f;
	float sx = base::root ( place.a * place.a + place.b * place.b );
	float sy = base::root ( place.c * place.c + place.d * place.d );
	double sums [ 4 ] = { };
	double weight = 0.0;

	draw::affine_apply ( place, static_cast < float > ( script::js_number ( point [ 0 ] ) ), static_cast < float > ( script::js_number ( point [ 1 ] ) ), cx, cy );

	double half_x = base::most ( rx * sx, 0.5 );
	double half_y = base::most ( ry * sy, 0.5 );
	int32_t x0 = static_cast < int32_t > ( base::floor_wide ( cx - half_x ) );
	int32_t x1 = static_cast < int32_t > ( base::floor_wide ( cx + half_x - 0.000001 ) );
	int32_t y0 = static_cast < int32_t > ( base::floor_wide ( cy - half_y ) );
	int32_t y1 = static_cast < int32_t > ( base::floor_wide ( cy + half_y - 0.000001 ) );

	for ( int32_t y = y0; y <= y1; y++ ) {
		for ( int32_t x = x0; x <= x1; x++ ) {
			weight += 1.0;

			if ( x < 0 || y < 0 || x >= picture.width || y >= picture.height )
				continue;

			const float* pixel = picture.rgba.data ( ) + ( static_cast < int64_t > ( y ) * picture.width + x ) * 4;

			for ( int32_t i = 0; i < 4; i++ )
				sums [ i ] += pixel [ i ];
		}
	}

	out = script::make_list ( *m.memory );

	double alpha = weight > 0.0 ? sums [ 3 ] / weight : 0.0;

	for ( int32_t i = 0; i < 3; i++ )
		out.ref->items.push ( script::make_real ( sums [ 3 ] > 0.0 ? sums [ i ] / sums [ 3 ] : 0.0 ) );

	out.ref->items.push ( script::make_real ( alpha ) );

	return true;
}

bool anim::native_rect ( script::machine& m, script::value* args, int32_t count, script::value& out ) {
	const expression_scope& scope = engine_scope ( );
	const comp::composition* in = count > 1 ? native_comp ( m, args [ 0 ] ) : nullptr;
	const comp::layer* on = in ? native_layer ( m, *in, args [ 1 ] ) : nullptr;

	if ( !on )
		return false;

	double time = count > 2 && args [ 2 ].type != script::kind::UNDEFINED ? script::js_number ( args [ 2 ] ) : scope.time;
	bool extents = count > 3 && script::js_truthy ( args [ 3 ] );
	draw::outline shape;
	bool outlined = false;
	float grow = 0.0f;

	if ( on->kind == comp::layer_kind::TEXT ) {
		comp::letters_style style;
		base::text words;

		comp::text_style ( *in, *on, time, style );
		comp::text_words ( *in, *on, time, words );
		comp::letters_outline ( words.get ( ), style, shape );
		outlined = true;
	} else if ( on->kind == comp::layer_kind::SHAPE ) {
		outlined = comp::layer_outline ( *in, *on, time, shape );
	}

	if ( extents && outlined ) {
		float width [ 4 ] = { };

		comp::layer_value ( *in, *on, "stroke_width", time, width );
		grow = width [ 0 ] * 0.5f;
	}

	float left = 0.0f;
	float top = 0.0f;
	float right = on->width;
	float bottom = on->height;

	if ( outlined ) {
		left = 1.0e30f;
		top = 1.0e30f;
		right = -1.0e30f;
		bottom = -1.0e30f;

		for ( int32_t i = 0; i < shape.xs.count ( ); i++ ) {
			left = base::least ( left, shape.xs [ i ] );
			right = base::most ( right, shape.xs [ i ] );
			top = base::least ( top, shape.ys [ i ] );
			bottom = base::most ( bottom, shape.ys [ i ] );
		}

		if ( shape.xs.empty ( ) ) {
			left = 0.0f;
			top = 0.0f;
			right = 0.0f;
			bottom = 0.0f;
		}
	}

	out = script::make_map ( *m.memory );
	native_put ( m, out, "top", engine_number ( top - grow ) );
	native_put ( m, out, "left", engine_number ( left - grow ) );
	native_put ( m, out, "width", engine_number ( right - left + grow * 2.0f ) );
	native_put ( m, out, "height", engine_number ( bottom - top + grow * 2.0f ) );

	return true;
}

bool anim::native_text_style ( script::machine& m, script::value* args, int32_t count, script::value& out ) {
	const expression_scope& scope = engine_scope ( );
	const comp::composition* in = count > 1 ? native_comp ( m, args [ 0 ] ) : nullptr;
	const comp::layer* on = in ? native_layer ( m, *in, args [ 1 ] ) : nullptr;

	if ( !on )
		return false;

	double time = count > 2 && args [ 2 ].type != script::kind::UNDEFINED ? script::js_number ( args [ 2 ] ) : scope.time;
	comp::letters_style style;
	float fill [ 4 ] = { on->color [ 0 ], on->color [ 1 ], on->color [ 2 ], on->color [ 3 ] };
	float stroke [ 4 ] = { };
	float stroke_width [ 4 ] = { };

	comp::text_style_plain ( *in, *on, time, style );
	comp::layer_value ( *in, *on, "fill", time, fill );
	comp::layer_value ( *in, *on, "stroke", time, stroke );
	comp::layer_value ( *in, *on, "stroke_width", time, stroke_width );
	out = script::make_map ( *m.memory );
	native_put ( m, out, "text", native_text ( m, on->words.get ( ) ) );
	native_put ( m, out, "font", native_text ( m, on->font.get ( ) ) );
	native_put ( m, out, "fontStyle", native_text ( m, on->font_style.empty ( ) ? ( on->bold ? "Bold" : "Regular" ) : on->font_style.get ( ) ) );
	native_put ( m, out, "fontSize", engine_number ( style.size ) );
	native_put ( m, out, "fillColor", engine_numbers ( fill, 3 ) );
	native_put ( m, out, "strokeColor", engine_numbers ( stroke, 3 ) );
	native_put ( m, out, "strokeWidth", engine_number ( stroke_width [ 0 ] ) );
	native_put ( m, out, "tracking", engine_number ( style.tracking ) );
	native_put ( m, out, "leading", engine_number ( style.leading ) );
	native_put ( m, out, "isFauxBold", script::make_bool ( on->bold ) );
	native_put ( m, out, "underline", script::make_bool ( on->underline ) );
	native_put ( m, out, "justification", native_text ( m, on->align.empty ( ) ? "center" : on->align.get ( ) ) );
	native_put ( m, out, "applyFill", script::make_bool ( fill [ 3 ] > 0.0f ) );
	native_put ( m, out, "applyStroke", script::make_bool ( stroke_width [ 0 ] > 0.0f ) );

	return true;
}

bool anim::native_footage ( script::machine& m, script::value* args, int32_t count, script::value& out ) {
	const comp::footage* found = nullptr;

	if ( count > 0 && args [ 0 ].type == script::kind::TEXT )
		found = comp::project_find_footage ( args [ 0 ].ref->text.get ( ) ? args [ 0 ].ref->text.get ( ) : "" );
	else if ( count > 0 )
		found = comp::project_footage ( static_cast < uint64_t > ( script::js_number ( args [ 0 ] ) ) );

	if ( !found ) {
		base::writer text;
		base::writer name;

		if ( count > 0 )
			script::js_string ( m, args [ 0 ], name );

		text.add ( "there is no footage '" ).add ( name.size ( ) ? name.get ( ) : "" ).add ( "'" );

		return script::vm_raise ( m, "Error", text.get ( ) );
	}

	bool moving = found->film.frames.count ( ) > 0;
	double rate = moving && found->film.rate > 0.0 ? found->film.rate : comp::footage_still_rate;

	out = script::make_map ( *m.memory );
	native_put ( m, out, "id", script::js_number_value ( static_cast < double > ( found->id ) ) );
	native_put ( m, out, "name", native_text ( m, found->name.get ( ) ) );
	native_put ( m, out, "width", script::make_int ( moving ? found->film.width : found->pixels.width ) );
	native_put ( m, out, "height", script::make_int ( moving ? found->film.height : found->pixels.height ) );
	native_put ( m, out, "duration", script::js_number_value ( comp::footage_length ( *found ) ) );
	native_put ( m, out, "frameDuration", script::js_number_value ( 1.0 / rate ) );
	native_put ( m, out, "path", native_text ( m, found->path.get ( ) ) );

	return true;
}

bool anim::native_path ( script::machine& m, script::value* args, int32_t count, script::value& out ) {
	const expression_scope& scope = engine_scope ( );
	const comp::composition* in = count > 2 ? native_comp ( m, args [ 0 ] ) : nullptr;
	const comp::layer* on = in ? native_layer ( m, *in, args [ 1 ] ) : nullptr;

	if ( !on )
		return count > 2 ? false : script::vm_raise ( m, "TypeError", "a path needs its layer" );

	double time = count > 3 && args [ 3 ].type != script::kind::UNDEFINED ? script::js_number ( args [ 3 ] ) : scope.time;
	int32_t index = static_cast < int32_t > ( script::js_number ( args [ 2 ] ) );
	comp::bezier shape;

	if ( index > 0 && index <= on->masks.count ( ) ) {
		const comp::mask& chosen = on->masks [ index - 1 ];

		comp::mask_path_at ( chosen, time, shape );

		if ( comp::bezier_count ( shape ) < 2 ) {
			float x = comp::mask_value ( chosen, "position", time, 0 );
			float y = comp::mask_value ( chosen, "position", time, 1 );
			float w = comp::mask_value ( chosen, "size", time, 0 );
			float h = comp::mask_value ( chosen, "size", time, 1 );
			bool round = chosen.form.is ( "ellipse" );
			float kx = round ? w * 0.5f * 0.5522848f : 0.0f;
			float ky = round ? h * 0.5f * 0.5522848f : 0.0f;
			float points [ 24 ] = { x, y - h * 0.5f, -kx, 0.0f, kx, 0.0f, x + w * 0.5f, y, 0.0f, -ky, 0.0f, ky, x, y + h * 0.5f, kx, 0.0f, -kx, 0.0f, x - w * 0.5f, y, 0.0f, ky, 0.0f, -ky };
			float corners [ 24 ] = { x - w * 0.5f, y - h * 0.5f, 0.0f, 0.0f, 0.0f, 0.0f, x + w * 0.5f, y - h * 0.5f, 0.0f, 0.0f, 0.0f, 0.0f, x + w * 0.5f, y + h * 0.5f, 0.0f, 0.0f, 0.0f, 0.0f, x - w * 0.5f, y + h * 0.5f, 0.0f, 0.0f, 0.0f, 0.0f };

			shape.values.clear ( );
			shape.closed = true;

			for ( int32_t i = 0; i < 24; i++ )
				shape.values.push ( round ? points [ i ] : corners [ i ] );
		}
	} else if ( index == 0 && on->kind == comp::layer_kind::SHAPE ) {
		comp::path_at ( on->path, on->path_keys, time, shape );
	} else {
		return script::vm_raise ( m, "Error", "the layer has no path there" );
	}

	script::value points = script::make_list ( *m.memory );
	script::value ins = script::make_list ( *m.memory );
	script::value outs = script::make_list ( *m.memory );

	for ( int32_t i = 0; i < comp::bezier_count ( shape ); i++ ) {
		const float* v = shape.values.data ( ) + i * 6;

		points.ref->items.push ( engine_numbers ( v, 2 ) );
		ins.ref->items.push ( engine_numbers ( v + 2, 2 ) );
		outs.ref->items.push ( engine_numbers ( v + 4, 2 ) );
	}

	out = script::make_map ( *m.memory );
	native_put ( m, out, "points", points );
	native_put ( m, out, "inTangents", ins );
	native_put ( m, out, "outTangents", outs );
	native_put ( m, out, "closed", script::make_bool ( shape.closed ) );

	return true;
}

bool anim::native_call ( script::machine& m, int32_t code, script::value* args, int32_t count, script::value& out ) {
	native which = static_cast < native > ( code );

	if ( engine_now.scopes.empty ( ) )
		return script::vm_raise ( m, "Error", "this is only available inside expressions" );

	if ( which <= native::NEGATE )
		return native_math ( m, which, args, count, out );

	expression_scope& scope = engine_scope ( );

	switch ( which ) {
		case native::VALUE:
			return native_value ( m, args, count, false, out );
		case native::RAW:
			return native_value ( m, args, count, true, out );
		case native::KEYS: {
			const comp::composition* in = count > 2 ? native_comp ( m, args [ 0 ] ) : nullptr;
			const comp::layer* on = in ? native_layer ( m, *in, args [ 1 ] ) : nullptr;

			out = script::make_list ( *m.memory );

			if ( !on || ( args [ 2 ].type == script::kind::TEXT && args [ 2 ].ref->text.is ( "text" ) ) )
				return on != nullptr || count <= 2;

			const comp::property* which_property = native_property ( m, *on, args [ 2 ] );

			if ( !which_property )
				return false;

			for ( const comp::keyframe& each : which_property->keys ) {
				script::value pair = script::make_list ( *m.memory );

				pair.ref->items.push ( script::js_number_value ( each.time ) );
				pair.ref->items.push ( engine_numbers ( each.value, which_property->size ) );
				out.ref->items.push ( pair );
			}

			return true;
		}
		case native::HAS: {
			const comp::composition* in = count > 2 ? native_comp ( m, args [ 0 ] ) : nullptr;
			const comp::layer* on = in ? native_layer ( m, *in, args [ 1 ] ) : nullptr;

			if ( !on )
				return false;

			base::writer path;

			script::js_string ( m, args [ 2 ], path );

			const comp::property* found = path.size ( ) ? comp::layer_property ( *on, path.get ( ) ) : nullptr;

			if ( base::equal ( path.size ( ) ? path.get ( ) : "", "text" ) )
				out = script::make_int ( on->kind == comp::layer_kind::TEXT ? -1 : 0 );
			else
				out = script::make_int ( found ? found->size : 0 );

			return true;
		}
		case native::LAYER:
			return native_find_layer ( m, args, count, out );
		case native::LAYER_INFO:
			return native_layer_info ( m, args, count, out );
		case native::COMP:
		case native::COMP_INFO:
			return native_comp_info ( m, args, count, out );
		case native::SPACE:
			return native_space ( m, args, count, out );
		case native::NOISE: {
			base::list < script::value > point;
			bool vector = false;

			if ( count < 1 || !native_vector ( m, args [ 0 ], point, vector ) || point.empty ( ) )
				return m.failed ? false : script::vm_raise ( m, "TypeError", "noise needs a number or an array" );

			if ( point.count ( ) == 1 )
				out = script::make_real ( run_noise ( script::js_number ( point [ 0 ] ), 17 ) );
			else
				out = script::make_real ( native_noise ( script::js_number ( point [ 0 ] ), script::js_number ( point [ 1 ] ), point.count ( ) > 2 ? script::js_number ( point [ 2 ] ) : 0.0 ) );

			return true;
		}
		case native::RANDOM:
			return native_random ( m, args, count, out );
		case native::SEED:
			scope.seed = static_cast < uint32_t > ( static_cast < int64_t > ( count > 0 ? script::js_number ( args [ 0 ] ) : 0.0 ) );
			scope.timeless = count > 1 && script::js_truthy ( args [ 1 ] );
			scope.draws = 0;
			return true;
		case native::WIGGLE:
			return native_wiggle ( m, args, count, out );
		case native::POSTERIZE: {
			double rate = count > 0 ? script::js_number ( args [ 0 ] ) : 0.0;

			if ( rate > 0.0 )
				scope.time = base::floor_wide ( scope.time * rate + 0.000001 ) / rate;

			out = script::js_number_value ( scope.time );

			return true;
		}
		case native::EFFECT:
			return native_effect ( m, args, count, false, out );
		case native::EFFECT_INFO:
			return native_effect ( m, args, count, true, out );
		case native::MASK:
			return native_mask ( m, args, count, false, out );
		case native::MASK_INFO:
			return native_mask ( m, args, count, true, out );
		case native::MARKERS:
			return native_markers ( m, args, count, out );
		case native::SAMPLE:
			return native_sample ( m, args, count, out );
		case native::RECT:
			return native_rect ( m, args, count, out );
		case native::TEXT:
			return native_text_style ( m, args, count, out );
		case native::FOOTAGE:
			return native_footage ( m, args, count, out );
		case native::NOW:
			out = script::make_map ( *m.memory );
			native_put ( m, out, "time", script::js_number_value ( scope.time ) );
			native_put ( m, out, "path", native_text ( m, scope.path.get ( ) ) );
			native_put ( m, out, "words", script::make_bool ( scope.words ) );
			native_put ( m, out, "depth", script::make_int ( scope.depth ) );
			return true;
		case native::PATH:
			return native_path ( m, args, count, out );
		default:
			break;
	}

	return script::vm_raise ( m, "Error", "unknown expression function" );
}