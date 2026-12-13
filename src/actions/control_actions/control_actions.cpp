#include "actions/control_actions/control_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

comp::exposed* actions::control_find ( comp::composition& in, const char* label ) {
	for ( comp::exposed& each : in.controls )
		if ( base::equal_loose ( each.label.get ( ), label ) )
			return &each;

	return nullptr;
}

void actions::control_describe ( const comp::composition& in, const comp::exposed& which, base::json& out ) {
	const comp::layer* on = nullptr;

	for ( const comp::layer& each : in.layers )
		if ( each.id == which.layer )
			on = &each;

	base::json_put ( out, "label", which.label.get ( ) );

	if ( which.property.is ( "background" ) ) {
		base::json_put ( out, "kind", "color" );
		args_put_values ( out, "value", in.background, 4 );

		return;
	}

	if ( on )
		base::json_put ( out, "layer", on->name.get ( ) );

	if ( which.property.is ( "text" ) ) {
		base::json_put ( out, "kind", "text" );
		base::json_put ( out, "value", on ? on->words.get ( ) : "" );

		return;
	}

	if ( which.property.is ( "color" ) ) {
		base::json_put ( out, "kind", "color" );
		args_put_values ( out, "value", on ? on->color : in.background, 4 );

		return;
	}

	const comp::property* found = on ? comp::layer_property ( *on, which.property.get ( ) ) : nullptr;
	float now [ 4 ] = { };

	if ( found )
		comp::property_at ( *found, in.time, now );

	base::json_put ( out, "kind", found && found->size == 4 ? "color" : found && found->size > 1 ? "point" : "number" );
	base::json_put ( out, "property", which.property.get ( ) );
	args_put_values ( out, "value", now, found ? found->size : 1 );
}

bool actions::control_add ( comp::composition& in, const char* label, uint64_t layer, const char* property ) {
	if ( control_find ( in, label ) || in.controls.count ( ) >= 64 )
		return false;

	comp::exposed& made = in.controls.emplace ( );

	made.label = base::text ( label );
	made.layer = layer;
	made.property = base::text ( property );

	return true;
}

void actions::control_template ( comp::composition& in, const char* title, const char* subtitle, const char* accent, const char* backdrop ) {
	float wanted [ 4 ] = { };
	int32_t count = 0;
	bool colored = args_values ( accent, wanted, count ) && count >= 3;

	const char* const words [ 2 ] = { title, subtitle };
	const char* const labels [ 2 ] = { "Title", "Subtitle" };

	for ( int32_t w = 0; w < 2; w++ )
		for ( const comp::layer& each : in.layers )
			if ( each.kind == comp::layer_kind::TEXT && each.words.is ( words [ w ] ) && control_add ( in, labels [ w ], each.id, "text" ) )
				break;

	for ( const comp::layer& each : in.layers ) {
		const comp::property* fill = comp::layer_property ( each, "fill" );
		const float* tint = fill && each.kind != comp::layer_kind::TEXT ? fill->value : each.color;
		bool near = colored && ( fill ? each.kind == comp::layer_kind::SHAPE : each.kind == comp::layer_kind::SOLID );

		for ( int32_t c = 0; c < 3 && near; c++ )
			near = base::absolute ( tint [ c ] - wanted [ c ] ) < 0.01f;

		if ( near && control_add ( in, "Accent", each.id, fill ? "fill" : "color" ) )
			break;
	}

	for ( int32_t l = 0; colored && !control_find ( in, "Accent" ) && l < in.layers.count ( ); l++ )
		control_effect_color ( in, in.layers [ l ], wanted, "Accent" );

	for ( const comp::layer& each : in.layers ) {
		const comp::property* stroke = colored && !control_find ( in, "Accent" ) ? comp::layer_property ( each, "stroke" ) : nullptr;
		bool near = stroke && stroke->size == 4;

		for ( int32_t c = 0; c < 3 && near; c++ )
			near = base::absolute ( stroke->value [ c ] - wanted [ c ] ) < 0.01f;

		if ( near && control_add ( in, "Accent", each.id, "stroke" ) )
			break;
	}

	float behind [ 4 ] = { };

	if ( args_values ( backdrop, behind, count ) && count >= 3 ) {
		for ( const comp::layer& each : in.layers ) {
			bool near = each.kind == comp::layer_kind::SOLID;

			for ( int32_t c = 0; c < 3 && near; c++ )
				near = base::absolute ( each.color [ c ] - behind [ c ] ) < 0.01f;

			if ( near && control_add ( in, "Background", each.id, "color" ) )
				break;
		}

		for ( int32_t l = 0; !control_find ( in, "Background" ) && l < in.layers.count ( ); l++ )
			control_effect_color ( in, in.layers [ l ], behind, "Background" );
	}

	control_add ( in, "Background", 0, "background" );

	if ( !control_find ( in, "Accent" ) )
		control_fallback ( in );
}

bool actions::control_effect_color ( comp::composition& in, const comp::layer& on, const float* wanted, const char* label ) {
	for ( int32_t e = 0; e < on.effects.count ( ); e++ ) {
		for ( const comp::property& setting : on.effects [ e ].properties ) {
			bool near = setting.size == 4;

			for ( int32_t c = 0; c < 3 && near; c++ )
				near = base::absolute ( setting.value [ c ] - wanted [ c ] ) < 0.01f;

			base::writer path;

			path.add ( "fx" ).number ( e + 1 ).add ( "." ).add ( setting.name.get ( ) );

			if ( near && control_add ( in, label, on.id, path.get ( ) ) )
				return true;
		}
	}

	return false;
}

void actions::control_fallback ( comp::composition& in ) {
	for ( const comp::layer& each : in.layers ) {
		for ( int32_t e = 0; e < each.effects.count ( ); e++ ) {
			for ( const comp::property& setting : each.effects [ e ].properties ) {
				if ( setting.size != 1 || setting.name.empty ( ) )
					continue;

				base::writer path;
				base::writer label;
				const char* name = setting.name.get ( );

				path.add ( "fx" ).number ( e + 1 ).add ( "." ).add ( name );
				label.letter ( base::upper ( name [ 0 ] ) );

				for ( int32_t i = 1; name [ i ]; i++ )
					label.letter ( name [ i ] == '_' ? ' ' : name [ i ] );

				if ( control_add ( in, label.get ( ), each.id, path.get ( ) ) )
					return;
			}
		}
	}

	for ( const comp::layer& each : in.layers ) {
		bool shape = each.kind == comp::layer_kind::SHAPE && comp::layer_property ( each, "fill" );

		if ( ( each.kind == comp::layer_kind::SOLID || shape ) && control_add ( in, "Accent", each.id, shape ? "fill" : "color" ) )
			return;
	}
}

bool actions::comp_expose ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );

	if ( !in )
		return false;

	const char* property = base::json_text ( args, "property", "" );
	bool background = base::equal ( property, "background" );
	comp::layer* on = background ? nullptr : args_layer ( *in, args, error );

	if ( !background && !on )
		return false;

	if ( !background && !base::equal ( property, "text" ) && !base::equal ( property, "color" ) && !comp::layer_property ( *on, property ) ) {
		error.add ( "layer '" ).add ( on->name.get ( ) ).add ( "' has no property '" ).add ( property ).add ( "'" );

		return false;
	}

	if ( on && base::equal ( property, "text" ) && on->kind != comp::layer_kind::TEXT ) {
		error.add ( "only text layers have text to expose" );

		return false;
	}

	const char* label = base::json_text ( args, "label", background ? "Background" : property );

	if ( !label [ 0 ] || base::length ( label ) > 60 || !control_add ( *in, label, on ? on->id : 0, property ) ) {
		error.add ( "the label must be 1 to 60 letters and not already used, and a composition holds up to 64 controls" );

		return false;
	}

	control_describe ( *in, in->controls.back ( ), result );
	base::json_put ( result, "controls", static_cast < double > ( in->controls.count ( ) ) );

	return true;
}

bool actions::comp_unexpose ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );

	if ( !in )
		return false;

	const char* label = base::json_text ( args, "label", "" );

	for ( int32_t i = 0; i < in->controls.count ( ); i++ ) {
		if ( base::equal_loose ( in->controls [ i ].label.get ( ), label ) ) {
			in->controls.remove_at ( i );
			base::json_put ( result, "controls", static_cast < double > ( in->controls.count ( ) ) );

			return true;
		}
	}

	error.add ( "no control '" ).add ( label ).add ( "'" );

	return false;
}

bool actions::comp_controls ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );

	if ( !in )
		return false;

	base::json& list = base::json_set ( result, "controls" );

	list.kind = base::json_kind::ARRAY;

	for ( const comp::exposed& each : in->controls )
		control_describe ( *in, each, base::json_add ( list ) );

	return true;
}

bool actions::comp_control_set ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );

	if ( !in )
		return false;

	comp::exposed* which = control_find ( *in, base::json_text ( args, "label", "" ) );
	const char* value = base::json_text ( args, "value", "" );
	float given [ 4 ] = { };
	int32_t count = 0;

	if ( !which ) {
		error.add ( "no control '" ).add ( base::json_text ( args, "label", "" ) ).add ( "'; comp_controls lists them" );

		return false;
	}

	comp::layer* on = comp::composition_layer ( *in, which->layer );

	if ( which->property.is ( "background" ) ) {
		if ( !args_values ( value, given, count ) || count < 3 ) {
			error.add ( "the background takes a color such as #1b2330" );

			return false;
		}

		for ( int32_t c = 0; c < count; c++ )
			in->background [ c ] = given [ c ];
	} else if ( which->property.is ( "text" ) ) {
		if ( !on || base::find ( value, "\n" ) >= 0 ) {
			error.add ( "the control's layer is gone, or the text has a line break" );

			return false;
		}

		on->words = base::text ( value );
	} else if ( which->property.is ( "color" ) ) {
		if ( !on || !args_values ( value, given, count ) || count < 3 ) {
			error.add ( "the control's layer is gone, or the value is not a color such as #e6c34a" );

			return false;
		}

		for ( int32_t c = 0; c < count; c++ )
			on->color [ c ] = given [ c ];
	} else {
		comp::property* found = on ? comp::layer_property ( *on, which->property.get ( ) ) : nullptr;

		if ( !found || !args_values ( value, given, count ) || count > found->size ) {
			error.add ( "the control's layer is gone, or the value does not fit it" );

			return false;
		}

		float full [ 4 ] = { };

		comp::property_at ( *found, in->time, full );

		for ( int32_t c = 0; c < count; c++ )
			full [ c ] = given [ c ];

		if ( found->keys.empty ( ) )
			comp::property_set ( *found, full );
		else
			comp::property_set_key ( *found, in->time, full );
	}

	control_describe ( *in, *which, result );

	return true;
}

void actions::control_actions_add ( ) {
	action& expose = registry_add ( "comp_expose", "Expose control", "Composition", "Adds a property, a text layer's words or the background to the composition's controls, so it can be changed from one place without opening the layers, as templates do.", comp_expose, true );

	with_text ( expose, "comp", false, "Composition name; the open one when left out" );
	with_text ( expose, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( expose, "property", true, "Property name, text for a text layer's words, color for the layer's color, or background" );
	with_text ( expose, "label", false, "Name shown for the control; the property's name when left out" );

	action& hide = registry_add ( "comp_unexpose", "Remove control", "Composition", "Takes a control off the composition's list; the property itself stays.", comp_unexpose, true );

	with_text ( hide, "comp", false, "Composition name; the open one when left out" );
	with_text ( hide, "label", true, "Control name" );

	with_text ( registry_add ( "comp_controls", "List controls", "Composition", "Lists the composition's exposed controls with their kinds and current values.", comp_controls, false ), "comp", false, "Composition name; the open one when left out" );

	action& set = registry_add ( "comp_control_set", "Set control", "Composition", "Changes one of the composition's exposed controls: new words, a color, a number or a point.", comp_control_set, true );

	with_text ( set, "comp", false, "Composition name; the open one when left out" );
	with_text ( set, "label", true, "Control name from comp_controls" );
	with_text ( set, "value", true, "New words, a color such as #e6c34a, a number, or numbers separated by commas" );
}