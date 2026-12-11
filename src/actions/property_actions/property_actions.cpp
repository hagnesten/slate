#include "actions/property_actions/property_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"

comp::property* actions::args_property ( const base::json& args, base::writer& error, comp::composition*& in ) {
	in = args_comp ( args, error );

	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !on )
		return nullptr;

	const char* name = base::json_text ( args, "property", "" );
	comp::property* found = comp::layer_property ( *on, name );

	if ( !found ) {
		error.add ( "layer '" ).add ( on->name.get ( ) ).add ( "' has no property '" ).add ( name ).add ( "'; it has:" );

		for ( const comp::property& each : on->properties )
			error.add ( " " ).add ( each.name.get ( ) );
	}

	return found;
}

bool actions::args_fill ( const comp::property& on, const base::json& args, float* out, base::writer& error ) {
	int32_t count = 0;
	float given [ 4 ] = { };

	comp::property_at ( on, 0.0, out );

	if ( !args_values ( base::json_text ( args, "value", "" ), given, count ) || count > on.size ) {
		error.add ( "'value' for " ).add ( on.name.get ( ) ).add ( " takes up to " ).number ( on.size ).add ( " numbers separated by commas" );

		return false;
	}

	for ( int32_t i = 0; i < on.size; i++ )
		out [ i ] = i < count ? given [ i ] : on.value [ i ];

	if ( count == 1 && on.size == 3 && on.name.is ( "scale" ) ) {
		out [ 1 ] = given [ 0 ];
		out [ 2 ] = given [ 0 ];
	}

	return true;
}

bool actions::property_list ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !on )
		return false;

	base::json& list = base::json_set ( result, "properties" );

	list.kind = base::json_kind::ARRAY;

	for ( const comp::property& each : on->properties ) {
		base::json& made = base::json_add ( list );
		float now [ 4 ] = { };

		comp::property_at ( each, in->time, now );
		base::json_put ( made, "name", each.name.get ( ) );
		args_put_values ( made, "value", now, each.size );
		base::json_put ( made, "keys", static_cast < double > ( each.keys.count ( ) ) );
	}

	return true;
}

bool actions::property_get ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	comp::property* on = args_property ( args, error, in );
	float now [ 4 ] = { };

	if ( !on )
		return false;

	double time = base::json_number ( args, "time", in->time );

	comp::property_at ( *on, time, now );
	base::json_put ( result, "time", time );
	args_put_values ( result, "value", now, on->size );
	base::json_put ( result, "keys", static_cast < double > ( on->keys.count ( ) ) );

	return true;
}

bool actions::property_set ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	comp::property* on = args_property ( args, error, in );
	float value [ 4 ] = { };

	if ( !on || !args_fill ( *on, args, value, error ) )
		return false;

	if ( on->keys.empty ( ) )
		comp::property_set ( *on, value );
	else
		comp::property_set_key ( *on, in->time, value );

	args_put_values ( result, "value", value, on->size );
	base::json_put ( result, "keyed", !on->keys.empty ( ) );

	return true;
}

bool actions::key_add ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	comp::property* on = args_property ( args, error, in );
	float value [ 4 ] = { };

	if ( !on )
		return false;

	double time = base::json_number ( args, "time", in->time );
	const char* ease = base::json_text ( args, "ease", "linear" );

	if ( base::json_find ( args, "value" ) ) {
		if ( !args_fill ( *on, args, value, error ) )
			return false;
	} else {
		comp::property_at ( *on, time, value );
	}

	if ( time < 0.0 || time > in->duration ) {
		error.add ( "time must be within the composition, 0 to " ).fixed ( in->duration, 3 ).add ( " seconds" );

		return false;
	}

	comp::keyframe& key = comp::property_set_key ( *on, time, value );

	key.mode_in = comp::key_mode_from ( ease );
	key.mode_out = comp::key_mode_from ( ease );
	key.speed_in = 0.0f;
	key.speed_out = 0.0f;
	base::json_put ( result, "time", time );
	args_put_values ( result, "value", value, on->size );
	base::json_put ( result, "keys", static_cast < double > ( on->keys.count ( ) ) );

	return true;
}

bool actions::key_remove ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	comp::property* on = args_property ( args, error, in );

	if ( !on )
		return false;

	double time = base::json_number ( args, "time", in->time );

	if ( !comp::property_remove_key ( *on, time ) ) {
		error.add ( "no keyframe at " ).fixed ( time, 3 ).add ( " seconds" );

		return false;
	}

	base::json_put ( result, "keys", static_cast < double > ( on->keys.count ( ) ) );

	return true;
}

bool actions::key_list ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	comp::property* on = args_property ( args, error, in );

	if ( !on )
		return false;

	base::json& list = base::json_set ( result, "keys" );

	list.kind = base::json_kind::ARRAY;

	for ( const comp::keyframe& key : on->keys ) {
		base::json& made = base::json_add ( list );

		base::json_put ( made, "time", key.time );
		args_put_values ( made, "value", key.value, on->size );
		base::json_put ( made, "in", comp::key_mode_name ( key.mode_in ) );
		base::json_put ( made, "out", comp::key_mode_name ( key.mode_out ) );
	}

	return true;
}

bool actions::key_clear ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	comp::property* on = args_property ( args, error, in );
	float now [ 4 ] = { };

	if ( !on )
		return false;

	comp::property_at ( *on, in->time, now );
	base::json_put ( result, "removed", static_cast < double > ( on->keys.count ( ) ) );
	on->keys.clear ( );
	comp::property_set ( *on, now );

	return true;
}

void actions::property_actions_add ( ) {
	action& list = registry_add ( "property_list", "List properties", "Animation", "Lists a layer's properties with their values at the playhead.", property_list, false );

	with_text ( list, "comp", false, "Composition name; the open one when left out" );
	with_text ( list, "layer", false, "Layer name or its number from the top; the selected layer when left out" );

	action& get = registry_add ( "property_get", "Read property", "Animation", "Reads a property's value at a time.", property_get, false );

	with_text ( get, "comp", false, "Composition name; the open one when left out" );
	with_text ( get, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( get, "property", true, "anchor, position, scale, rotation or opacity" );
	with_number ( get, "time", false, "Time in seconds; the playhead when left out" );

	action& set = registry_add ( "property_set", "Set property", "Animation", "Sets a property. If it has keyframes, this adds or changes the keyframe at the playhead.", property_set, true );

	with_text ( set, "comp", false, "Composition name; the open one when left out" );
	with_text ( set, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( set, "property", true, "anchor, position, scale, rotation or opacity" );
	with_text ( set, "value", true, "Numbers separated by commas, for example 960,540" );

	action& add = registry_add ( "key_add", "Add keyframe", "Animation", "Adds or changes a keyframe. Without a value it keys the current value.", key_add, true );

	with_text ( add, "comp", false, "Composition name; the open one when left out" );
	with_text ( add, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( add, "property", true, "anchor, position, scale, rotation or opacity" );
	with_number ( add, "time", false, "Time in seconds; the playhead when left out" );
	with_text ( add, "value", false, "Numbers separated by commas" );
	with_text ( add, "ease", false, "linear, ease or hold" );

	action& remove = registry_add ( "key_remove", "Remove keyframe", "Animation", "Removes the keyframe at a time.", key_remove, true );

	with_text ( remove, "comp", false, "Composition name; the open one when left out" );
	with_text ( remove, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( remove, "property", true, "Property name" );
	with_number ( remove, "time", false, "Time in seconds; the playhead when left out" );

	action& keys = registry_add ( "key_list", "List keyframes", "Animation", "Lists a property's keyframes in time order.", key_list, false );

	with_text ( keys, "comp", false, "Composition name; the open one when left out" );
	with_text ( keys, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( keys, "property", true, "Property name" );

	action& clear = registry_add ( "key_clear", "Remove all keyframes", "Animation", "Removes every keyframe from a property and keeps the value at the playhead.", key_clear, true );

	with_text ( clear, "comp", false, "Composition name; the open one when left out" );
	with_text ( clear, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( clear, "property", true, "Property name" );
}