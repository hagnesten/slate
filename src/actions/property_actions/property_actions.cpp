#include "actions/property_actions/property_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "actions/effect_actions/effect_actions.h"
#include "actions/mask_actions/mask_actions.h"
#include "comp/effect/effect.h"
#include "anim/expressions/run/run.h"
#include "anim/expressions/faults/faults.h"
#include "comp/project/project.h"
#include "base/strings/strings.h"

comp::property* actions::args_property ( const base::json& args, base::writer& error, comp::composition*& in ) {
	in = args_comp ( args, error );

	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !on )
		return nullptr;

	const char* name = base::json_text ( args, "property", "" );

	if ( base::json_find ( args, "effect" ) ) {
		comp::effect* within = args_effect ( *on, args, error );
		comp::property* setting = within ? comp::effect_property ( *within, name ) : nullptr;

		if ( within && !setting ) {
			error.add ( "effect '" ).add ( within->kind.get ( ) ).add ( "' has no setting '" ).add ( name ).add ( "'; it has:" );

			for ( const comp::property& each : within->properties )
				error.add ( " " ).add ( each.name.get ( ) );
		}

		return setting;
	}

	if ( base::json_find ( args, "mask" ) ) {
		comp::mask* within = args_mask ( *on, args, error );
		comp::property* setting = nullptr;

		for ( int32_t i = 0; within && i < within->properties.count ( ) && !setting; i++ )
			if ( within->properties [ i ].name.is ( name ) )
				setting = &within->properties [ i ];

		if ( within && !setting ) {
			error.add ( "mask '" ).add ( within->name.get ( ) ).add ( "' has no property '" ).add ( name ).add ( "'; it has:" );

			for ( const comp::property& each : within->properties )
				error.add ( " " ).add ( each.name.get ( ) );
		}

		return setting;
	}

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

		anim::property_value ( *in, *on, each, in->time, now );
		base::json_put ( made, "name", each.name.get ( ) );

		if ( !each.expression.empty ( ) )
			base::json_put ( made, "expression", each.expression.get ( ) );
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

	comp::layer* owner = args_layer ( *in, args, error );

	if ( owner )
		anim::property_value ( *in, *owner, *on, time, now );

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
	comp::property_rove ( *on );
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

	if ( !on->keys.empty ( ) ) {
		on->keys [ 0 ].roving = false;
		on->keys.back ( ).roving = false;
	}

	comp::property_rove ( *on );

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

		if ( key.roving )
			base::json_put ( made, "roving", true );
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

bool actions::expression_words ( const base::json& args, base::json& result, base::writer& error, bool clear ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* owner = in ? args_layer ( *in, args, error ) : nullptr;
	base::text source = args_lines ( base::json_text ( args, "expression", "" ) );
	base::text problem;
	base::text shown;

	if ( !owner )
		return false;

	if ( owner->kind != comp::layer_kind::TEXT ) {
		error.add ( "only text layers have a text source to drive" );

		return false;
	}

	if ( clear ) {
		base::json_put ( result, "had_expression", !owner->words_expression.empty ( ) );
		owner->words_expression = base::text ( );

		return true;
	}

	if ( !anim::expression_text ( *in, *owner, source.get ( ), in->time, shown, problem ) ) {
		error.add ( "the expression does not work: " ).add ( problem.get ( ) );

		return false;
	}

	owner->words_expression = source;
	base::json_put ( result, "value", shown.get ( ) );
	base::json_put ( result, "expression", source.get ( ) );

	return true;
}

bool actions::expression_set ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;

	if ( base::equal_loose ( base::json_text ( args, "property", "" ), "text" ) )
		return expression_words ( args, result, error, false );

	comp::property* on = args_property ( args, error, in );
	comp::layer* owner = in ? args_layer ( *in, args, error ) : nullptr;
	base::text source = args_lines ( base::json_text ( args, "expression", "" ) );
	base::text problem;
	float now [ 4 ] = { };

	if ( !on || !owner )
		return false;

	if ( !anim::expression_try ( *in, *owner, *on, source.get ( ), in->time, now, problem ) ) {
		error.add ( "the expression does not work: " ).add ( problem.get ( ) );

		return false;
	}

	on->expression = source;
	args_put_values ( result, "value", now, on->size );
	base::json_put ( result, "expression", source.get ( ) );

	return true;
}

bool actions::expression_clear ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;

	if ( base::equal_loose ( base::json_text ( args, "property", "" ), "text" ) )
		return expression_words ( args, result, error, true );

	comp::property* on = args_property ( args, error, in );

	if ( !on )
		return false;

	base::json_put ( result, "had_expression", !on->expression.empty ( ) );
	on->expression = base::text ( );

	return true;
}

bool actions::expression_list ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );

	if ( !in )
		return false;

	base::json& list = base::json_set ( result, "expressions" );

	list.kind = base::json_kind::ARRAY;

	for ( const comp::layer& layer : in->layers ) {
		for ( const comp::property& each : layer.properties ) {
			float start [ 4 ] = { };
			float now [ 4 ] = { };
			base::text problem;

			if ( each.expression.empty ( ) )
				continue;

			base::json& made = base::json_add ( list );

			comp::property_at ( each, in->time, start );
			base::json_put ( made, "layer", layer.name.get ( ) );
			base::json_put ( made, "property", each.name.get ( ) );
			base::json_put ( made, "expression", each.expression.get ( ) );

			if ( anim::expression_run ( *in, layer, each, in->time, start, now, problem, 0 ) )
				args_put_values ( made, "value", now, each.size );
			else
				base::json_put ( made, "error", problem.get ( ) );
		}

		for ( int32_t e = 0; e < layer.effects.count ( ) + layer.masks.count ( ); e++ ) {
			bool masked = e >= layer.effects.count ( );
			const base::list < comp::property >& owned = masked ? layer.masks [ e - layer.effects.count ( ) ].properties : layer.effects [ e ].properties;

			for ( const comp::property& each : owned ) {
				base::writer path;
				float start [ 4 ] = { };
				float now [ 4 ] = { };
				base::text problem;

				if ( each.expression.empty ( ) )
					continue;

				base::json& made = base::json_add ( list );

				path.add ( masked ? "mask" : "fx" ).number ( masked ? e - layer.effects.count ( ) + 1 : e + 1 ).add ( "." ).add ( each.name.get ( ) );
				comp::property_at ( each, in->time, start );
				base::json_put ( made, "layer", layer.name.get ( ) );
				base::json_put ( made, "property", path.get ( ) );
				base::json_put ( made, "expression", each.expression.get ( ) );

				if ( anim::expression_run ( *in, layer, each, in->time, start, now, problem, 0 ) )
					args_put_values ( made, "value", now, each.size );
				else
					base::json_put ( made, "error", problem.get ( ) );
			}
		}

		if ( !layer.words_expression.empty ( ) ) {
			base::json& made = base::json_add ( list );
			base::text shown;
			base::text problem;

			base::json_put ( made, "layer", layer.name.get ( ) );
			base::json_put ( made, "property", "text" );
			base::json_put ( made, "expression", layer.words_expression.get ( ) );

			if ( anim::expression_text ( *in, layer, layer.words_expression.get ( ), in->time, shown, problem ) )
				base::json_put ( made, "value", shown.get ( ) );
			else
				base::json_put ( made, "error", problem.get ( ) );
		}
	}

	return true;
}

bool actions::expression_errors ( const base::json& args, base::json& result, base::writer& error ) {
	base::json& list = base::json_set ( result, "errors" );

	for ( const anim::expression_fault& each : anim::faults_now.faults ) {
		base::json& made = base::json_add ( list );
		const comp::layer* owner = nullptr;

		for ( const comp::composition& in : comp::project_now.comps )
			for ( const comp::layer& layer : in.layers )
				if ( layer.id == each.layer )
					owner = &layer;

		base::json_put ( made, "layer", owner ? owner->name.get ( ) : "" );
		base::json_put ( made, "property", each.property.get ( ) );
		base::json_put ( made, "error", each.message.get ( ) );
		base::json_put ( made, "time", each.time );
	}

	base::json_put ( result, "count", static_cast < double > ( anim::faults_now.faults.count ( ) ) );

	return true;
}

bool actions::expression_eval ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	comp::property* on = args_property ( args, error, in );
	comp::layer* owner = in ? args_layer ( *in, args, error ) : nullptr;
	base::text source = args_lines ( base::json_text ( args, "expression", "" ) );
	base::text problem;
	float now [ 4 ] = { };

	if ( !on || !owner )
		return false;

	double time = base::json_number ( args, "time", in->time );

	if ( !anim::expression_try ( *in, *owner, *on, source.get ( ), time, now, problem ) ) {
		error.add ( "the expression does not work: " ).add ( problem.get ( ) );

		return false;
	}

	base::json_put ( result, "time", time );
	args_put_values ( result, "value", now, on->size );

	return true;
}

void actions::property_actions_add ( ) {
	action& express = registry_add ( "expression_set", "Set expression", "Animation", "Drives a property with an expression, such as wiggle(2, 30) or thisComp.layer(\"Rig\").transform.position. It is checked first and refused if it does not work.", expression_set, true );

	with_text ( express, "comp", false, "Composition name; the open one when left out" );
	with_text ( express, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( express, "property", true, "Property name" );
	with_text ( express, "expression", true, "The expression; \\n starts a new line" );

	action& unexpress = registry_add ( "expression_clear", "Remove expression", "Animation", "Removes the expression from a property, leaving its keyframes and value.", expression_clear, true );

	with_text ( unexpress, "comp", false, "Composition name; the open one when left out" );
	with_text ( unexpress, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( unexpress, "property", true, "Property name" );
	with_text ( registry_add ( "expression_list", "List expressions", "Animation", "Lists every expression in a composition with its current value or its error.", expression_list, false ), "comp", false, "Composition name; the open one when left out" );

	registry_add ( "expression_errors", "Expression errors", "Animation", "Lists the expressions that failed when Slate last drew them, with the layer, the property and the error, so a broken expression is never silent.", expression_errors, false );

	action& trial = registry_add ( "expression_eval", "Try expression", "Animation", "Evaluates an expression against a property without changing anything, and returns the value.", expression_eval, false );

	with_text ( trial, "comp", false, "Composition name; the open one when left out" );
	with_text ( trial, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( trial, "property", true, "Property the expression would drive" );
	with_text ( trial, "expression", true, "The expression" );
	with_number ( trial, "time", false, "Time in seconds; the playhead when left out" );

	action& list = registry_add ( "property_list", "List properties", "Animation", "Lists a layer's properties with their values at the playhead.", property_list, false );

	with_text ( list, "comp", false, "Composition name; the open one when left out" );
	with_text ( list, "layer", false, "Layer name or its number from the top; the selected layer when left out" );

	action& get = registry_add ( "property_get", "Read property", "Animation", "Reads a property's value at a time.", property_get, false );

	with_text ( get, "comp", false, "Composition name; the open one when left out" );
	with_text ( get, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( get, "property", true, "anchor, position, scale, rotation or opacity" );
	with_text ( get, "effect", false, "Effect name or number when the property belongs to one of the layer's effects" );
	with_text ( get, "mask", false, "Mask name or number when the property belongs to one of the layer's masks" );
	with_number ( get, "time", false, "Time in seconds; the playhead when left out" );

	action& set = registry_add ( "property_set", "Set property", "Animation", "Sets a property. If it has keyframes, this adds or changes the keyframe at the playhead.", property_set, true );

	with_text ( set, "comp", false, "Composition name; the open one when left out" );
	with_text ( set, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( set, "property", true, "anchor, position, scale, rotation or opacity" );
	with_text ( set, "effect", false, "Effect name or number when the property belongs to one of the layer's effects" );
	with_text ( set, "mask", false, "Mask name or number when the property belongs to one of the layer's masks" );
	with_text ( set, "value", true, "Numbers separated by commas, for example 960,540" );

	action& add = registry_add ( "key_add", "Add keyframe", "Animation", "Adds or changes a keyframe. Without a value it keys the current value.", key_add, true );

	with_text ( add, "comp", false, "Composition name; the open one when left out" );
	with_text ( add, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( add, "property", true, "anchor, position, scale, rotation or opacity" );
	with_text ( add, "effect", false, "Effect name or number when the property belongs to one of the layer's effects" );
	with_text ( add, "mask", false, "Mask name or number when the property belongs to one of the layer's masks" );
	with_number ( add, "time", false, "Time in seconds; the playhead when left out" );
	with_text ( add, "value", false, "Numbers separated by commas" );
	with_text ( add, "ease", false, "linear, ease or hold" );

	action& remove = registry_add ( "key_remove", "Remove keyframe", "Animation", "Removes the keyframe at a time.", key_remove, true );

	with_text ( remove, "comp", false, "Composition name; the open one when left out" );
	with_text ( remove, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( remove, "property", true, "Property name" );
	with_text ( remove, "effect", false, "Effect name or number when the property belongs to one of the layer's effects" );
	with_text ( remove, "mask", false, "Mask name or number when the property belongs to one of the layer's masks" );
	with_number ( remove, "time", false, "Time in seconds; the playhead when left out" );

	action& keys = registry_add ( "key_list", "List keyframes", "Animation", "Lists a property's keyframes in time order.", key_list, false );

	with_text ( keys, "comp", false, "Composition name; the open one when left out" );
	with_text ( keys, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( keys, "property", true, "Property name" );
	with_text ( keys, "effect", false, "Effect name or number when the property belongs to one of the layer's effects" );
	with_text ( keys, "mask", false, "Mask name or number when the property belongs to one of the layer's masks" );

	action& clear = registry_add ( "key_clear", "Remove all keyframes", "Animation", "Removes every keyframe from a property and keeps the value at the playhead.", key_clear, true );

	with_text ( clear, "comp", false, "Composition name; the open one when left out" );
	with_text ( clear, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( clear, "property", true, "Property name" );
	with_text ( clear, "effect", false, "Effect name or number when the property belongs to one of the layer's effects" );
	with_text ( clear, "mask", false, "Mask name or number when the property belongs to one of the layer's masks" );
}