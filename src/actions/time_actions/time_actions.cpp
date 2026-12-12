#include "actions/time_actions/time_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "comp/compose/compose.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void actions::describe_time ( const comp::composition& in, const comp::layer& from, base::json& out ) {
	base::json_put ( out, "layer", from.name.get ( ) );
	base::json_put ( out, "stretch", from.stretch );
	base::json_put ( out, "reversed", from.reversed );
	base::json_put ( out, "remapped", comp::layer_property ( from, "time_remap" ) != nullptr );
	base::json_put ( out, "in", from.in_point );
	base::json_put ( out, "out", from.out_point );
	base::json_put ( out, "source_seconds", comp::layer_source_length ( from ) );
	base::json_put ( out, "source_time_at_in", comp::layer_time ( in, from, from.in_point ) );
	base::json_put ( out, "source_time_at_out", comp::layer_time ( in, from, from.out_point ) );
}

bool actions::layer_stretch ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;
	double stretch = base::json_number ( args, "stretch", 100.0 );

	if ( !found )
		return false;

	if ( stretch < 1.0 || stretch > 100000.0 ) {
		error.add ( "stretch is a percentage from 1 to 100000; 200 plays at half speed and 50 at double speed" );

		return false;
	}

	found->out_point = base::clamp ( found->in_point + ( found->out_point - found->in_point ) * stretch / found->stretch, found->in_point + 1.0 / in->rate, in->duration );
	found->stretch = stretch;
	describe_time ( *in, *found, result );

	return true;
}

bool actions::layer_reverse ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !found )
		return false;

	if ( comp::layer_source_length ( *found ) <= 0.0 ) {
		error.add ( "only movies, sounds and nested compositions can play backward" );

		return false;
	}

	found->reversed = base::json_flag ( args, "on", !found->reversed );
	describe_time ( *in, *found, result );

	return true;
}

bool actions::layer_remap ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !found )
		return false;

	bool has = comp::layer_property ( *found, "time_remap" ) != nullptr;
	bool wanted = base::json_flag ( args, "on", !has );

	if ( wanted && comp::layer_source_length ( *found ) <= 0.0 ) {
		error.add ( "only movies, sounds and nested compositions have time to remap" );

		return false;
	}

	if ( wanted && !has ) {
		float first [ 4 ] = { static_cast < float > ( comp::layer_time ( *in, *found, found->in_point ) ), 0.0f, 0.0f, 0.0f };
		float last [ 4 ] = { static_cast < float > ( comp::layer_time ( *in, *found, found->out_point ) ), 0.0f, 0.0f, 0.0f };
		comp::property made = comp::property_make ( "time_remap", 1, first [ 0 ] );

		comp::property_set_key ( made, found->in_point, first );
		comp::property_set_key ( made, found->out_point, last );
		found->properties.push ( made );
	}

	for ( int32_t i = found->properties.count ( ) - 1; i >= 0 && !wanted; i-- )
		if ( found->properties [ i ].name.is ( "time_remap" ) )
			found->properties.remove_at ( i );

	describe_time ( *in, *found, result );

	return true;
}

bool actions::layer_freeze ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !found )
		return false;

	if ( comp::layer_source_length ( *found ) <= 0.0 ) {
		error.add ( "only movies, sounds and nested compositions can be frozen" );

		return false;
	}

	double at = base::json_number ( args, "time", in->time );
	float held [ 4 ] = { static_cast < float > ( comp::layer_time ( *in, *found, at ) ), 0.0f, 0.0f, 0.0f };

	for ( int32_t i = found->properties.count ( ) - 1; i >= 0; i-- )
		if ( found->properties [ i ].name.is ( "time_remap" ) )
			found->properties.remove_at ( i );

	found->properties.push ( comp::property_make ( "time_remap", 1, held [ 0 ] ) );
	describe_time ( *in, *found, result );
	base::json_put ( result, "frozen_at", static_cast < double > ( held [ 0 ] ) );

	return true;
}

void actions::time_actions_add ( ) {
	action& stretch = registry_add ( "layer_stretch", "Time stretch", "Layer", "Slows a movie, sound or nested composition down or speeds it up, and resizes the layer to match.", layer_stretch, true );

	with_text ( stretch, "comp", false, "Composition name; the open one when left out" );
	with_text ( stretch, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_number ( stretch, "stretch", true, "Length in percent of normal: 200 is half speed, 50 is double speed" );

	action& reverse = registry_add ( "layer_reverse", "Time-reverse layer", "Layer", "Plays a movie, sound or nested composition backward.", layer_reverse, true );

	with_text ( reverse, "comp", false, "Composition name; the open one when left out" );
	with_text ( reverse, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_flag ( reverse, "on", false, "true plays backward, false forward; switches when left out" );
	with_keys ( reverse, "Ctrl+Alt+R" );

	action& remap = registry_add ( "layer_remap", "Time remapping", "Layer", "Gives a layer a time_remap property, in seconds of its source, so its speed can be keyframed.", layer_remap, true );

	with_text ( remap, "comp", false, "Composition name; the open one when left out" );
	with_text ( remap, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_flag ( remap, "on", false, "true turns remapping on, false removes it; switches when left out" );
	with_keys ( remap, "Ctrl+Alt+T" );

	action& freeze = registry_add ( "layer_freeze", "Freeze frame", "Layer", "Holds a movie or nested composition on the frame it shows at one moment.", layer_freeze, true );

	with_text ( freeze, "comp", false, "Composition name; the open one when left out" );
	with_text ( freeze, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_number ( freeze, "time", false, "Composition time whose frame is held; the playhead when left out" );
}