#include "actions/layer_actions/layer_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "comp/project/project.h"
#include "base/math/math.h"

bool actions::layer_add_solid ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	int32_t count = 0;
	base::writer made_name;

	if ( !in )
		return false;

	const char* name = base::json_text ( args, "name", "" );
	const char* tint = base::json_text ( args, "color", "#ffffff" );
	float width = static_cast < float > ( base::json_number ( args, "width", in->width ) );
	float height = static_cast < float > ( base::json_number ( args, "height", in->height ) );

	if ( !args_values ( tint, color, count ) || count < 3 ) {
		error.add ( "color must look like #e6c34a" );

		return false;
	}

	if ( width < 1.0f || height < 1.0f || width > 30000.0f || height > 30000.0f ) {
		error.add ( "width and height must be between 1 and 30000 pixels" );

		return false;
	}

	if ( !name [ 0 ] ) {
		made_name.add ( "Solid " ).number ( in->layers.count ( ) + 1 );
		name = made_name.get ( );
	}

	comp::layer made = comp::layer_make ( comp::layer_kind::SOLID, name, width, height, in->duration );
	float middle [ 3 ] = { static_cast < float > ( in->width ) * 0.5f, static_cast < float > ( in->height ) * 0.5f, 0.0f };

	made.id = comp::project_id ( );
	comp::property_set ( *comp::layer_property ( made, "position" ), middle );

	for ( int32_t i = 0; i < 4; i++ )
		made.color [ i ] = color [ i ];

	in->layers.emplace ( );

	for ( int32_t i = in->layers.count ( ) - 1; i > 0; i-- )
		in->layers [ i ] = in->layers [ i - 1 ];

	in->layers [ 0 ] = made;
	comp::project_now.selected = made.id;
	describe_layer ( in->layers [ 0 ], 0, result );

	return true;
}

bool actions::layer_add_null ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	base::writer made_name;

	if ( !in )
		return false;

	const char* name = base::json_text ( args, "name", "" );

	if ( !name [ 0 ] ) {
		made_name.add ( "Null " ).number ( in->layers.count ( ) + 1 );
		name = made_name.get ( );
	}

	comp::layer made = comp::layer_make ( comp::layer_kind::EMPTY, name, 100.0f, 100.0f, in->duration );
	float middle [ 3 ] = { static_cast < float > ( in->width ) * 0.5f, static_cast < float > ( in->height ) * 0.5f, 0.0f };

	made.id = comp::project_id ( );
	comp::property_set ( *comp::layer_property ( made, "position" ), middle );
	in->layers.emplace ( );

	for ( int32_t i = in->layers.count ( ) - 1; i > 0; i-- )
		in->layers [ i ] = in->layers [ i - 1 ];

	in->layers [ 0 ] = made;
	comp::project_now.selected = made.id;
	describe_layer ( in->layers [ 0 ], 0, result );

	return true;
}

bool actions::layer_add_adjustment ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	base::writer made_name;

	if ( !in )
		return false;

	const char* name = base::json_text ( args, "name", "" );

	if ( !name [ 0 ] ) {
		made_name.add ( "Adjustment " ).number ( in->layers.count ( ) + 1 );
		name = made_name.get ( );
	}

	comp::layer made = comp::layer_make ( comp::layer_kind::ADJUSTMENT, name, static_cast < float > ( in->width ), static_cast < float > ( in->height ), in->duration );
	float middle [ 3 ] = { static_cast < float > ( in->width ) * 0.5f, static_cast < float > ( in->height ) * 0.5f, 0.0f };

	made.id = comp::project_id ( );
	comp::property_set ( *comp::layer_property ( made, "position" ), middle );
	in->layers.emplace ( );

	for ( int32_t i = in->layers.count ( ) - 1; i > 0; i-- )
		in->layers [ i ] = in->layers [ i - 1 ];

	in->layers [ 0 ] = made;
	comp::project_now.selected = made.id;
	describe_layer ( in->layers [ 0 ], 0, result );

	return true;
}

bool actions::layer_list ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );

	if ( !in )
		return false;

	base::json_put ( result, "comp", in->name.get ( ) );

	base::json& layers = base::json_set ( result, "layers" );

	layers.kind = base::json_kind::ARRAY;

	for ( int32_t i = 0; i < in->layers.count ( ); i++ )
		describe_layer ( in->layers [ i ], i, base::json_add ( layers ) );

	return true;
}

bool actions::layer_remove ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !found )
		return false;

	uint64_t id = found->id;

	base::json_put ( result, "removed", found->name.get ( ) );

	for ( comp::layer& each : in->layers )
		if ( each.parent == id )
			each.parent = 0;

	in->layers.remove_at ( comp::composition_index ( *in, id ) );

	if ( comp::project_now.selected == id )
		comp::project_now.selected = 0;

	return true;
}

bool actions::layer_duplicate ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !found )
		return false;

	int32_t at = comp::composition_index ( *in, found->id );
	comp::layer copy = *found;
	base::writer name;

	name.add ( copy.name.get ( ) ).add ( " 2" );
	copy.name = base::text ( name.get ( ) );
	copy.id = comp::project_id ( );
	in->layers.emplace ( );

	for ( int32_t i = in->layers.count ( ) - 1; i > at; i-- )
		in->layers [ i ] = in->layers [ i - 1 ];

	in->layers [ at ] = copy;
	comp::project_now.selected = copy.id;
	describe_layer ( in->layers [ at ], at, result );

	return true;
}

bool actions::layer_move ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !found )
		return false;

	int32_t to = static_cast < int32_t > ( base::json_number ( args, "to", 1.0 ) ) - 1;
	uint64_t id = found->id;

	if ( !comp::composition_move ( *in, id, to ) ) {
		error.add ( "'to' must be between 1 and " ).number ( in->layers.count ( ) );

		return false;
	}

	describe_layer ( in->layers [ to ], to, result );

	return true;
}

bool actions::layer_set ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !found )
		return false;

	const char* name = base::json_text ( args, "name", "" );
	const char* parent = base::json_text ( args, "parent", "" );
	const char* color = base::json_text ( args, "color", "" );

	if ( name [ 0 ] )
		found->name = base::text ( name );

	if ( base::json_find ( args, "parent" ) ) {
		comp::layer* other = parent [ 0 ] ? comp::composition_find ( *in, parent ) : nullptr;

		if ( parent [ 0 ] && ( !other || other == found ) ) {
			error.add ( "no layer '" ).add ( parent ).add ( "' to parent to" );

			return false;
		}

		for ( comp::layer* up = other; up && up->parent; up = comp::composition_layer ( *in, up->parent ) ) {
			if ( up->parent == found->id ) {
				error.add ( "that would make a parent loop" );

				return false;
			}
		}

		found->parent = other ? other->id : 0;
	}

	if ( color [ 0 ] ) {
		float parts [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		int32_t count = 0;

		if ( !args_values ( color, parts, count ) || count < 3 ) {
			error.add ( "color must look like #e6c34a" );

			return false;
		}

		for ( int32_t i = 0; i < 4; i++ )
			found->color [ i ] = parts [ i ];
	}

	found->in_point = base::json_number ( args, "in", found->in_point );
	found->out_point = base::json_number ( args, "out", found->out_point );
	found->shown = base::json_flag ( args, "shown", found->shown );
	found->solo = base::json_flag ( args, "solo", found->solo );
	found->locked = base::json_flag ( args, "locked", found->locked );

	if ( found->out_point <= found->in_point ) {
		error.add ( "'out' must be after 'in'" );

		return false;
	}

	describe_layer ( *found, comp::composition_index ( *in, found->id ), result );

	return true;
}

bool actions::layer_select ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !found )
		return false;

	comp::project_now.selected = found->id;
	describe_layer ( *found, comp::composition_index ( *in, found->id ), result );

	return true;
}

void actions::layer_actions_add ( ) {
	action& solid = registry_add ( "layer_add_solid", "New solid", "Layer", "Adds a solid color layer on top of the composition, centered.", layer_add_solid, true );

	with_text ( solid, "comp", false, "Composition name; the open one when left out" );
	with_text ( solid, "name", false, "Layer name" );
	with_text ( solid, "color", false, "Color, for example #e6c34a" );
	with_number ( solid, "width", false, "Width in pixels; the composition width when left out" );
	with_number ( solid, "height", false, "Height in pixels; the composition height when left out" );
	with_keys ( solid, "Ctrl+Y" );

	action& empty = registry_add ( "layer_add_null", "New null", "Layer", "Adds an invisible layer to parent other layers to.", layer_add_null, true );

	with_text ( empty, "comp", false, "Composition name; the open one when left out" );
	with_text ( empty, "name", false, "Layer name" );

	action& adjust = registry_add ( "layer_add_adjustment", "New adjustment layer", "Layer", "Adds a layer whose effects apply to everything below it.", layer_add_adjustment, true );

	with_text ( adjust, "comp", false, "Composition name; the open one when left out" );
	with_text ( adjust, "name", false, "Layer name" );
	with_text ( registry_add ( "layer_list", "List layers", "Layer", "Lists the layers of a composition from top to bottom.", layer_list, false ), "comp", false, "Composition name; the open one when left out" );

	action& remove = registry_add ( "layer_remove", "Delete layer", "Layer", "Deletes a layer. Layers parented to it are unparented.", layer_remove, true );

	with_text ( remove, "comp", false, "Composition name; the open one when left out" );
	with_text ( remove, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_keys ( remove, "Delete" );

	action& duplicate = registry_add ( "layer_duplicate", "Duplicate layer", "Layer", "Copies a layer with its keyframes and puts the copy above it.", layer_duplicate, true );

	with_text ( duplicate, "comp", false, "Composition name; the open one when left out" );
	with_text ( duplicate, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_keys ( duplicate, "Ctrl+D" );

	action& move = registry_add ( "layer_move", "Reorder layer", "Layer", "Moves a layer to another place in the stack.", layer_move, true );

	with_text ( move, "comp", false, "Composition name; the open one when left out" );
	with_text ( move, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_number ( move, "to", true, "New place, 1 is the top" );

	action& set = registry_add ( "layer_set", "Layer settings", "Layer", "Changes a layer's name, in and out points, switches, parent or color.", layer_set, true );

	with_text ( set, "comp", false, "Composition name; the open one when left out" );
	with_text ( set, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( set, "name", false, "New name" );
	with_number ( set, "in", false, "In point in seconds" );
	with_number ( set, "out", false, "Out point in seconds" );
	with_flag ( set, "shown", false, "Whether the layer is visible" );
	with_flag ( set, "solo", false, "Show only solo layers" );
	with_flag ( set, "locked", false, "Protect the layer from edits in the interface" );
	with_text ( set, "parent", false, "Layer to follow; empty text removes the parent" );
	with_text ( set, "color", false, "Solid color, for example #e6c34a" );

	action& select = registry_add ( "layer_select", "Select layer", "Layer", "Selects a layer so the inspector shows it.", layer_select, false );

	with_text ( select, "comp", false, "Composition name; the open one when left out" );
	with_text ( select, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
}