#include "actions/curve_actions/curve_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "fx/point_curves/point_curves.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const char* const actions::curve_channels [ 4 ] = { "master", "red", "green", "blue" };

int32_t actions::curve_channel ( const char* name ) {
	for ( int32_t i = 0; i < 4; i++ )
		if ( base::equal_loose ( curve_channels [ i ], name ) )
			return i;

	return base::equal_loose ( name, "rgb" ) || base::equal_loose ( name, "all" ) ? 0 : -1;
}

comp::effect* actions::curve_effect ( comp::layer& on, bool make ) {
	const fx::kind* known = fx::catalog_find ( "point_curves" );

	for ( comp::effect& each : on.effects )
		if ( each.kind.is ( "point_curves" ) )
			return &each;

	if ( !make || !known )
		return nullptr;

	on.effects.push ( comp::effect_make ( *known ) );

	return &on.effects.back ( );
}

void actions::curve_read ( const comp::effect& from, int32_t channel, double time, float* pairs ) {
	const fx::kind* known = fx::catalog_find ( "point_curves" );

	for ( int32_t half = 0; half < 2; half++ ) {
		float value [ 4 ] = { -1.0f, 0.0f, -1.0f, 0.0f };

		for ( const comp::property& each : from.properties )
			if ( known && each.name.is ( known->params [ channel * 2 + half ].name ) )
				comp::property_at ( each, time, value );

		for ( int32_t k = 0; k < 4; k++ )
			pairs [ half * 4 + k ] = value [ k ];
	}
}

void actions::curve_write ( comp::effect& into, int32_t channel, double time, const float* pairs ) {
	const fx::kind* known = fx::catalog_find ( "point_curves" );

	for ( int32_t half = 0; half < 2 && known; half++ ) {
		comp::property* found = comp::effect_property ( into, known->params [ channel * 2 + half ].name );

		if ( !found )
			continue;

		if ( found->keys.empty ( ) )
			comp::property_set ( *found, pairs + half * 4 );
		else
			comp::property_set_key ( *found, time, pairs + half * 4 );
	}
}

bool actions::curves_set ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	int32_t channel = curve_channel ( base::json_text ( args, "channel", "master" ) );
	const char* text = base::json_text ( args, "points", "" );
	float pairs [ fx::curve_points * 2 ] = { -1.0f, 0.0f, -1.0f, 0.0f, -1.0f, 0.0f, -1.0f, 0.0f };
	int32_t count = 0;

	if ( !on )
		return false;

	if ( channel < 0 ) {
		error.add ( "channel must be master, red, green or blue" );

		return false;
	}

	for ( int32_t at = 0; text [ at ]; ) {
		while ( text [ at ] == ' ' )
			at++;

		int32_t end = at;
		base::writer piece;
		float point [ 4 ] = { };
		int32_t got = 0;

		while ( text [ end ] && text [ end ] != ' ' )
			end++;

		if ( end == at )
			break;

		piece.add ( text + at, end - at );

		if ( count >= fx::curve_points || !args_values ( piece.get ( ), point, got ) || got != 2 || point [ 0 ] < 0.0f || point [ 0 ] > 100.0f || point [ 1 ] < 0.0f || point [ 1 ] > 100.0f ) {
			error.add ( "points are up to four input,output pairs from 0 to 100 separated by spaces, such as \"25,15 75,90\"" );

			return false;
		}

		pairs [ count * 2 ] = point [ 0 ];
		pairs [ count * 2 + 1 ] = point [ 1 ];
		count++;
		at = end;
	}

	comp::effect* curve = curve_effect ( *on, true );

	if ( !curve ) {
		error.add ( "the point curves effect is missing" );

		return false;
	}

	curve_write ( *curve, channel, in->time, pairs );
	base::json_put ( result, "layer", on->name.get ( ) );
	base::json_put ( result, "channel", curve_channels [ channel ] );
	base::json_put ( result, "points", static_cast < double > ( count ) );

	return true;
}

bool actions::curves_reset ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	const char* name = base::json_text ( args, "channel", "all" );
	int32_t channel = base::equal_loose ( name, "all" ) ? -1 : curve_channel ( name );
	const float unused [ fx::curve_points * 2 ] = { -1.0f, 0.0f, -1.0f, 0.0f, -1.0f, 0.0f, -1.0f, 0.0f };

	if ( !on )
		return false;

	comp::effect* curve = curve_effect ( *on, false );

	if ( !curve || ( channel < 0 && !base::equal_loose ( name, "all" ) ) ) {
		error.add ( "the layer has no point curves, or channel is not all, master, red, green or blue" );

		return false;
	}

	for ( int32_t c = 0; c < 4; c++ )
		if ( channel < 0 || c == channel )
			curve_write ( *curve, c, in->time, unused );

	base::json_put ( result, "layer", on->name.get ( ) );
	base::json_put ( result, "channel", channel < 0 ? "all" : curve_channels [ channel ] );

	return true;
}

void actions::curve_actions_add ( ) {
	action& set = registry_add ( "curves_set", "Set curve points", "Effect", "Sets the points of a layer's point curves for all channels or one, adding the effect when the layer has none. Each point maps an input tone to an output tone, in percent.", curves_set, true );

	with_text ( set, "comp", false, "Composition name; the open one when left out" );
	with_text ( set, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( set, "channel", false, "master, red, green or blue; master when left out" );
	with_text ( set, "points", true, "Up to four input,output pairs from 0 to 100, such as \"25,15 75,90\"; the curve also runs through 0,0 and 100,100 unless a point sits on those ends" );

	action& reset = registry_add ( "curves_reset", "Reset curves", "Effect", "Straightens a layer's point curves again, for one channel or all of them.", curves_reset, true );

	with_text ( reset, "comp", false, "Composition name; the open one when left out" );
	with_text ( reset, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( reset, "channel", false, "all, master, red, green or blue; all when left out" );
}