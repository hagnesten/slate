#include "actions/puppet_actions/puppet_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "comp/compose/compose.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

int32_t actions::puppet_find ( const comp::layer& on, const base::json& args ) {
	const base::json* given = base::json_find ( args, "pin" );
	double number = 0.0;

	if ( !given )
		return on.pins.count ( ) - 1;

	if ( given->kind == base::json_kind::NUMBER )
		number = given->number;
	else if ( given->kind == base::json_kind::STRING && !base::parse_number ( given->string.get ( ), number ) ) {
		for ( int32_t i = 0; i < on.pins.count ( ); i++ )
			if ( on.pins [ i ].name.is ( given->string.get ( ) ) )
				return i;

		return -1;
	}

	int32_t index = static_cast < int32_t > ( number ) - 1;

	return index >= 0 && index < on.pins.count ( ) ? index : -1;
}

bool actions::puppet_pin ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	float at [ 4 ] = { };
	int32_t count = 0;

	if ( !on )
		return false;

	if ( on->kind == comp::layer_kind::CAMERA || on->kind == comp::layer_kind::LIGHT || on->kind == comp::layer_kind::AUDIO || on->kind == comp::layer_kind::EMPTY ) {
		error.add ( "'" ).add ( on->name.get ( ) ).add ( "' has no picture to bend" );

		return false;
	}

	if ( !args_values ( base::json_text ( args, "at", "" ), at, count ) || count != 2 || on->pins.count ( ) >= comp::puppet_most ) {
		error.add ( "'at' takes x,y in the layer's own pixels, and a layer holds up to 64 pins" );

		return false;
	}

	base::writer name;
	int32_t number = on->pins.count ( ) + 1;

	name.add ( "pin_" ).number ( number );

	while ( comp::layer_property ( *on, name.get ( ) ) ) {
		name.clear ( );
		name.add ( "pin_" ).number ( ++number );
	}

	comp::puppet_pin& made = on->pins.emplace ( );

	made.name = base::text ( name.get ( ) );
	made.rest [ 0 ] = at [ 0 ];
	made.rest [ 1 ] = at [ 1 ];
	on->properties.push ( comp::property_make ( name.get ( ), 2, at [ 0 ], at [ 1 ] ) );
	base::json_put ( result, "pin", name.get ( ) );
	args_put_values ( result, "at", at, 2 );
	base::json_put ( result, "pins", static_cast < double > ( on->pins.count ( ) ) );

	return true;
}

bool actions::puppet_move ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	float to [ 4 ] = { };
	int32_t count = 0;

	if ( !on )
		return false;

	int32_t index = puppet_find ( *on, args );
	comp::property* pin = index >= 0 ? comp::layer_property ( *on, on->pins [ index ].name.get ( ) ) : nullptr;
	double time = base::json_number ( args, "time", in->time );

	if ( !pin || !args_values ( base::json_text ( args, "to", "" ), to, count ) || count != 2 || time < 0.0 || time > in->duration ) {
		error.add ( "give a pin by number or name, 'to' as x,y in the layer's own pixels, and a time inside the composition" );

		return false;
	}

	comp::property_set_key ( *pin, time, to );
	base::json_put ( result, "pin", pin->name.get ( ) );
	base::json_put ( result, "time", time );
	args_put_values ( result, "to", to, 2 );
	base::json_put ( result, "keys", static_cast < double > ( pin->keys.count ( ) ) );

	return true;
}

bool actions::puppet_list ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !on )
		return false;

	base::json& list = base::json_set ( result, "pins" );

	list.kind = base::json_kind::ARRAY;

	for ( int32_t i = 0; i < on->pins.count ( ); i++ ) {
		base::json& made = base::json_add ( list );
		float now [ 4 ] = { on->pins [ i ].rest [ 0 ], on->pins [ i ].rest [ 1 ], 0.0f, 0.0f };
		const comp::property* pin = comp::layer_property ( *on, on->pins [ i ].name.get ( ) );

		comp::layer_value ( *in, *on, on->pins [ i ].name.get ( ), in->time, now );
		base::json_put ( made, "index", static_cast < double > ( i + 1 ) );
		base::json_put ( made, "name", on->pins [ i ].name.get ( ) );
		args_put_values ( made, "rest", on->pins [ i ].rest, 2 );
		args_put_values ( made, "now", now, 2 );
		base::json_put ( made, "keys", static_cast < double > ( pin ? pin->keys.count ( ) : 0 ) );
	}

	return true;
}

bool actions::puppet_remove ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !on )
		return false;

	int32_t index = puppet_find ( *on, args );

	if ( index < 0 ) {
		error.add ( "'" ).add ( on->name.get ( ) ).add ( "' has " ).number ( on->pins.count ( ) ).add ( " pins; give one by number from 1 or by name" );

		return false;
	}

	for ( int32_t i = 0; i < on->properties.count ( ); i++ ) {
		if ( on->properties [ i ].name.is ( on->pins [ index ].name.get ( ) ) ) {
			on->properties.remove_at ( i );

			break;
		}
	}

	on->pins.remove_at ( index );
	base::json_put ( result, "pins", static_cast < double > ( on->pins.count ( ) ) );

	return true;
}

bool actions::puppet_clear ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !on )
		return false;

	base::json_put ( result, "removed", static_cast < double > ( on->pins.count ( ) ) );

	while ( !on->pins.empty ( ) ) {
		for ( int32_t i = 0; i < on->properties.count ( ); i++ ) {
			if ( on->properties [ i ].name.is ( on->pins.back ( ).name.get ( ) ) ) {
				on->properties.remove_at ( i );

				break;
			}
		}

		on->pins.remove_at ( on->pins.count ( ) - 1 );
	}

	return true;
}

void actions::puppet_actions_add ( ) {
	action& pin = registry_add ( "puppet_pin", "Add puppet pin", "Animation", "Pins a point of a layer so the picture can be bent by moving its pins, like a puppet.", puppet_pin, true );

	with_text ( pin, "comp", false, "Composition name; the open one when left out" );
	with_text ( pin, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( pin, "at", true, "x,y in the layer's own pixels" );

	action& move = registry_add ( "puppet_move", "Move puppet pin", "Animation", "Moves a puppet pin and keyframes it, bending the layer around its other pins.", puppet_move, true );

	with_text ( move, "comp", false, "Composition name; the open one when left out" );
	with_text ( move, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( move, "pin", false, "Pin number from 1 or its name; the last pin when left out" );
	with_text ( move, "to", true, "x,y in the layer's own pixels" );
	with_number ( move, "time", false, "When, in seconds; the playhead when left out" );

	action& list = registry_add ( "puppet_list", "List puppet pins", "Animation", "Lists a layer's puppet pins with where they rest and where they are now.", puppet_list, false );

	with_text ( list, "comp", false, "Composition name; the open one when left out" );
	with_text ( list, "layer", false, "Layer name or its number from the top; the selected layer when left out" );

	action& remove = registry_add ( "puppet_remove", "Remove puppet pin", "Animation", "Removes one puppet pin and its keyframes.", puppet_remove, true );

	with_text ( remove, "comp", false, "Composition name; the open one when left out" );
	with_text ( remove, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( remove, "pin", false, "Pin number from 1 or its name; the last pin when left out" );

	action& clear = registry_add ( "puppet_clear", "Remove all puppet pins", "Animation", "Removes every puppet pin from a layer so it is no longer bent.", puppet_clear, true );

	with_text ( clear, "comp", false, "Composition name; the open one when left out" );
	with_text ( clear, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
}