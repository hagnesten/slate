#include "actions/effect_actions/effect_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "comp/effect/effect.h"
#include "comp/property/property.h"
#include "fx/catalog/catalog.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

base::list < base::text > actions::effect_names;

comp::effect* actions::args_effect ( comp::layer& on, const base::json& args, base::writer& error ) {
	const char* key = base::json_text ( args, "effect", "" );
	int64_t number = 0;

	if ( base::parse_whole ( key, number ) && number >= 1 && number <= on.effects.count ( ) )
		return &on.effects [ static_cast < int32_t > ( number - 1 ) ];

	for ( comp::effect& each : on.effects )
		if ( each.kind.is ( key ) )
			return &each;

	if ( !key [ 0 ] && on.effects.count ( ) == 1 )
		return &on.effects [ 0 ];

	error.add ( "layer '" ).add ( on.name.get ( ) ).add ( "' has no effect '" ).add ( key ).add ( "'; it has " ).number ( on.effects.count ( ) );

	return nullptr;
}

bool actions::effect_fill ( comp::effect& into, const fx::kind& known, const base::json& args, double time, base::writer& error ) {
	for ( int32_t k = 0; k < args.keys.count ( ); k++ ) {
		const char* key = args.keys [ k ].get ( );
		const base::json& given = args.items [ k ];
		const fx::param* wanted = nullptr;
		float value [ 4 ] = { };
		int32_t count = 0;

		if ( base::equal ( key, "comp" ) || base::equal ( key, "layer" ) || base::equal ( key, "effect" ) || base::equal ( key, "on" ) )
			continue;

		for ( int32_t i = 0; i < known.param_count; i++ )
			if ( base::equal ( known.params [ i ].name, key ) )
				wanted = &known.params [ i ];

		if ( !wanted ) {
			error.add ( known.title ).add ( " has no setting '" ).add ( key ).add ( "'; it has:" );

			for ( int32_t i = 0; i < known.param_count; i++ )
				error.add ( " " ).add ( known.params [ i ].name );

			return false;
		}

		comp::property* target = comp::effect_property ( into, key );

		if ( !target )
			continue;

		comp::property_at ( *target, time, value );

		if ( given.kind == base::json_kind::NUMBER ) {
			value [ 0 ] = static_cast < float > ( given.number );
			count = 1;
		} else if ( given.kind == base::json_kind::FLAG ) {
			value [ 0 ] = given.flag ? 1.0f : 0.0f;
			count = 1;
		} else {
			float parts [ 4 ] = { };

			if ( !args_values ( given.string.get ( ), parts, count ) || count > wanted->size ) {
				error.add ( "'" ).add ( key ).add ( "' takes " ).add ( wanted->size == 4 ? "a color such as #e6c34a" : wanted->size == 2 ? "two numbers such as 50,50" : "a number" );

				return false;
			}

			for ( int32_t i = 0; i < count; i++ )
				value [ i ] = parts [ i ];
		}

		if ( wanted->size == 1 )
			value [ 0 ] = base::clamp ( value [ 0 ], wanted->low, wanted->high );

		if ( target->keys.empty ( ) )
			comp::property_set ( *target, value );
		else
			comp::property_set_key ( *target, time, value );
	}

	return true;
}

void actions::describe_effect ( const comp::effect& from, int32_t index, double time, base::json& out ) {
	const fx::kind* known = fx::catalog_find ( from.kind.get ( ) );

	base::json_put ( out, "index", static_cast < double > ( index + 1 ) );
	base::json_put ( out, "effect", from.kind.get ( ) );
	base::json_put ( out, "title", known ? known->title : from.kind.get ( ) );
	base::json_put ( out, "on", from.on );

	for ( const comp::property& each : from.properties ) {
		float now [ 4 ] = { };

		comp::property_at ( each, time, now );

		if ( each.size == 1 )
			base::json_put ( out, each.name.get ( ), static_cast < double > ( now [ 0 ] ) );
		else
			args_put_values ( out, each.name.get ( ), now, each.size );
	}
}

bool actions::effect_put ( const fx::kind& known, const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !on )
		return false;

	comp::effect made = comp::effect_make ( known );

	if ( !effect_fill ( made, known, args, in->time, error ) )
		return false;

	on->effects.push ( made );
	describe_effect ( on->effects.back ( ), on->effects.count ( ) - 1, in->time, result );

	return true;
}

bool actions::effect_add ( const base::json& args, base::json& result, base::writer& error ) {
	const char* key = base::json_text ( args, "effect", "" );
	const fx::kind* known = fx::catalog_find ( key );

	if ( !known ) {
		error.add ( "no effect named '" ).add ( key ).add ( "'; effect_kinds lists them" );

		return false;
	}

	return effect_put ( *known, args, result, error );
}

bool actions::effect_add_named ( const base::json& args, base::json& result, base::writer& error ) {
	const fx::kind* known = registry_running ? fx::catalog_find ( registry_running->name + 3 ) : nullptr;

	if ( !known ) {
		error.add ( "that effect is not in the catalog" );

		return false;
	}

	return effect_put ( *known, args, result, error );
}

bool actions::effect_set ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	comp::effect* found = on ? args_effect ( *on, args, error ) : nullptr;

	if ( !found )
		return false;

	const fx::kind* known = fx::catalog_find ( found->kind.get ( ) );

	if ( !known || !effect_fill ( *found, *known, args, in->time, error ) )
		return false;

	found->on = base::json_flag ( args, "on", found->on );

	for ( int32_t i = 0; i < on->effects.count ( ); i++ )
		if ( &on->effects [ i ] == found )
			describe_effect ( *found, i, in->time, result );

	return true;
}

bool actions::effect_remove ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	comp::effect* found = on ? args_effect ( *on, args, error ) : nullptr;

	if ( !found )
		return false;

	base::json_put ( result, "removed", found->kind.get ( ) );

	for ( int32_t i = 0; i < on->effects.count ( ); i++ ) {
		if ( &on->effects [ i ] != found )
			continue;

		on->effects.remove_at ( i );

		break;
	}

	base::json_put ( result, "effects", static_cast < double > ( on->effects.count ( ) ) );

	return true;
}

bool actions::effect_reset ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	comp::effect* found = on ? args_effect ( *on, args, error ) : nullptr;

	if ( !found )
		return false;

	const fx::kind* known = fx::catalog_find ( found->kind.get ( ) );

	if ( !known ) {
		error.add ( "the effect " ).add ( found->kind.get ( ) ).add ( " is not known, so it has no defaults" );

		return false;
	}

	comp::effect fresh = comp::effect_make ( *known );
	int32_t changed = 0;

	for ( comp::property& each : found->properties ) {
		const comp::property* start = comp::effect_property ( fresh, each.name.get ( ) );

		if ( !start )
			continue;

		if ( each.keys.empty ( ) )
			comp::property_set ( each, start->value );
		else
			comp::property_set_key ( each, in->time, start->value );

		changed++;
	}

	base::json_put ( result, "effect", found->kind.get ( ) );
	base::json_put ( result, "reset", static_cast < double > ( changed ) );

	return true;
}

bool actions::effect_move ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	comp::effect* found = on ? args_effect ( *on, args, error ) : nullptr;

	if ( !found )
		return false;

	int32_t to = static_cast < int32_t > ( base::json_number ( args, "to", 1.0 ) ) - 1;
	int32_t from = 0;

	for ( int32_t i = 0; i < on->effects.count ( ); i++ )
		if ( &on->effects [ i ] == found )
			from = i;

	if ( to < 0 || to >= on->effects.count ( ) ) {
		error.add ( "'to' must be between 1 and " ).number ( on->effects.count ( ) );

		return false;
	}

	comp::effect moved = on->effects [ from ];
	int32_t step = to > from ? 1 : -1;

	for ( int32_t i = from; i != to; i += step )
		on->effects [ i ] = on->effects [ i + step ];

	on->effects [ to ] = moved;
	describe_effect ( on->effects [ to ], to, in->time, result );

	return true;
}

bool actions::effect_list ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !on )
		return false;

	base::json_put ( result, "layer", on->name.get ( ) );

	base::json& list = base::json_set ( result, "effects" );

	list.kind = base::json_kind::ARRAY;

	for ( int32_t i = 0; i < on->effects.count ( ); i++ )
		describe_effect ( on->effects [ i ], i, in->time, base::json_add ( list ) );

	return true;
}

bool actions::effect_kinds ( const base::json& args, base::json& result, base::writer& error ) {
	const char* group = base::json_text ( args, "group", "" );
	base::json& list = base::json_set ( result, "effects" );

	fx::catalog_fill ( );
	list.kind = base::json_kind::ARRAY;

	for ( const fx::kind& each : fx::catalog_now ) {
		if ( group [ 0 ] && !base::equal_loose ( group, each.group ) )
			continue;

		base::json& made = base::json_add ( list );
		base::writer settings;

		for ( int32_t i = 0; i < each.param_count; i++ )
			settings.add ( i > 0 ? ", " : "" ).add ( each.params [ i ].name );

		base::json_put ( made, "effect", each.name );
		base::json_put ( made, "title", each.title );
		base::json_put ( made, "group", each.group );
		base::json_put ( made, "about", each.about );
		base::json_put ( made, "settings", settings.get ( ) );
		base::json_put ( made, "gpu", each.shade != nullptr );
	}

	return true;
}

void actions::effect_actions_add ( ) {
	action& add = registry_add ( "effect_add", "Add effect", "Effect", "Adds an effect to a layer by name. Any setting of that effect can be given as an extra argument, such as radius=20.", effect_add, true );

	with_text ( add, "comp", false, "Composition name; the open one when left out" );
	with_text ( add, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( add, "effect", true, "Effect name, for example gaussian_blur; effect_kinds lists them" );
	add.open = true;

	action& set = registry_add ( "effect_set", "Effect settings", "Effect", "Changes the settings of an effect on a layer, or turns it on or off. Give settings as extra arguments, such as radius=40.", effect_set, true );

	with_text ( set, "comp", false, "Composition name; the open one when left out" );
	with_text ( set, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( set, "effect", false, "Effect name or its number in the layer's list; may be left out when the layer has one effect" );
	with_flag ( set, "on", false, "Whether the effect is applied" );
	set.open = true;

	action& remove = registry_add ( "effect_remove", "Remove effect", "Effect", "Removes an effect from a layer.", effect_remove, true );

	with_text ( remove, "comp", false, "Composition name; the open one when left out" );
	with_text ( remove, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( remove, "effect", false, "Effect name or number; may be left out when the layer has one effect" );

	action& reset = registry_add ( "effect_reset", "Reset effect", "Effect", "Puts every setting of an effect back to its default. Settings with keyframes get a key with the default at the playhead; expressions stay.", effect_reset, true );

	with_text ( reset, "comp", false, "Composition name; the open one when left out" );
	with_text ( reset, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( reset, "effect", false, "Effect name or number; may be left out when the layer has one effect" );

	action& move = registry_add ( "effect_move", "Reorder effect", "Effect", "Moves an effect earlier or later in a layer's list; effects apply from first to last.", effect_move, true );

	with_text ( move, "comp", false, "Composition name; the open one when left out" );
	with_text ( move, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( move, "effect", false, "Effect name or number" );
	with_number ( move, "to", true, "New place, 1 is first" );

	action& list = registry_add ( "effect_list", "List effects", "Effect", "Lists the effects on a layer with their settings at the playhead.", effect_list, false );

	with_text ( list, "comp", false, "Composition name; the open one when left out" );
	with_text ( list, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( registry_add ( "effect_kinds", "List available effects", "Effect", "Lists every effect Slate has, with its group, what it does and its settings.", effect_kinds, false ), "group", false, "Only this group: Blur, Color, Keying, Stylize, Distort or Generate" );
	fx::catalog_fill ( );
	effect_names.clear ( );

	for ( const fx::kind& each : fx::catalog_now ) {
		base::writer name;

		effect_names.push ( base::text ( name.add ( "fx_" ).add ( each.name ).get ( ) ) );
	}

	for ( int32_t k = 0; k < fx::catalog_now.count ( ); k++ ) {
		const fx::kind& each = fx::catalog_now [ k ];
		action& made = registry_add ( effect_names [ k ].get ( ), each.title, "Effect", each.about, effect_add_named, true );

		made.group = each.group;
		with_text ( made, "comp", false, "Composition name; the open one when left out" );
		with_text ( made, "layer", false, "Layer name or its number from the top; the selected layer when left out" );

		for ( int32_t i = 0; i < each.param_count; i++ ) {
			if ( each.params [ i ].size == 1 )
				with_number ( made, each.params [ i ].name, false, each.params [ i ].about );
			else
				with_text ( made, each.params [ i ].name, false, each.params [ i ].about );
		}
	}
}