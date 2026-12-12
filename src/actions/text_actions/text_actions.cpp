#include "actions/text_actions/text_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

comp::property& actions::text_property ( comp::layer& on, const char* name, int32_t size, float first, float second ) {
	float value [ 4 ] = { first, second, 0.0f, 0.0f };

	for ( int32_t i = on.properties.count ( ) - 1; i >= 0; i-- )
		if ( on.properties [ i ].name.is ( name ) )
			on.properties.remove_at ( i );

	on.properties.push ( comp::property_make ( name, size, first, second ) );
	comp::property_set ( on.properties.back ( ), value );

	return on.properties.back ( );
}

bool actions::text_animate ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	const char* preset = base::json_text ( args, "preset", "type" );
	const char* side = base::json_text ( args, "at", "in" );
	const char* const names [ 6 ] = { "range_start", "range_end", "range_soft", "char_offset", "char_scale", "char_rotation" };

	if ( !on )
		return false;

	if ( on->kind != comp::layer_kind::TEXT ) {
		error.add ( "'" ).add ( on->name.get ( ) ).add ( "' is not a text layer" );

		return false;
	}

	if ( base::equal ( preset, "none" ) ) {
		for ( const char* name : names )
			for ( int32_t i = on->properties.count ( ) - 1; i >= 0; i-- )
				if ( on->properties [ i ].name.is ( name ) )
					on->properties.remove_at ( i );

		base::json_put ( result, "layer", on->name.get ( ) );
		base::json_put ( result, "animated", false );

		return true;
	}

	bool typed = base::equal ( preset, "type" );
	bool popped = base::equal ( preset, "pop" );
	bool risen = base::equal ( preset, "rise" );
	bool spun = base::equal ( preset, "spin" );
	bool entering = base::equal ( side, "in" );
	double seconds = base::json_number ( args, "seconds", 1.0 );

	if ( ( !typed && !popped && !risen && !spun ) || ( !entering && !base::equal ( side, "out" ) ) || seconds <= 0.0 || seconds > on->out_point - on->in_point ) {
		error.add ( "preset must be type, pop, rise, spin or none; 'at' in or out; and 'seconds' above 0 and no longer than the layer" );

		return false;
	}

	float soft = typed ? 0.0f : popped ? 30.0f : 40.0f;
	float hidden [ 4 ] = { -soft, 0.0f, 0.0f, 0.0f };
	float shown [ 4 ] = { 100.0f + soft, 0.0f, 0.0f, 0.0f };
	double from = entering ? on->in_point : on->out_point - seconds;

	text_property ( *on, "range_end", 1, 100.0f + soft * 2.0f, 0.0f );
	text_property ( *on, "range_soft", 1, soft, 0.0f );
	text_property ( *on, "char_offset", 2, 0.0f, risen ? 60.0f : 0.0f );
	text_property ( *on, "char_scale", 1, 0.0f, 0.0f );
	text_property ( *on, "char_rotation", 1, spun ? -180.0f : 0.0f, 0.0f );

	comp::property& start = text_property ( *on, "range_start", 1, entering ? hidden [ 0 ] : shown [ 0 ], 0.0f );

	comp::property_set_key ( start, from, entering ? hidden : shown );
	comp::property_set_key ( start, from + seconds, entering ? shown : hidden );
	base::json_put ( result, "layer", on->name.get ( ) );
	base::json_put ( result, "animated", true );
	base::json_put ( result, "preset", preset );
	base::json_put ( result, "from", from );
	base::json_put ( result, "to", from + seconds );

	return true;
}

void actions::text_actions_add ( ) {
	action& lively = registry_add ( "text_animate", "Animate text by letter", "Animation", "Brings a text layer in or out one letter at a time: typed, popped, risen or spun. The range and per-letter values it adds can be keyframed by hand afterward.", text_animate, true );

	with_text ( lively, "comp", false, "Composition name; the open one when left out" );
	with_text ( lively, "layer", false, "Text layer; the selected layer when left out" );
	with_text ( lively, "preset", false, "type, pop, rise or spin; none removes the animation; type when left out" );
	with_text ( lively, "at", false, "in for the layer's start, out for its end; in when left out" );
	with_number ( lively, "seconds", false, "Length of the animation; 1 when left out" );
}