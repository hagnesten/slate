#include "actions/layer_actions/layer_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "comp/project/project.h"
#include "comp/letters/letters.h"
#include "draw/blend/blend.h"
#include "base/strings/strings.h"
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

comp::layer& actions::layer_put_top ( comp::composition& in, comp::layer& made ) {
	float middle [ 3 ] = { static_cast < float > ( in.width ) * 0.5f, static_cast < float > ( in.height ) * 0.5f, 0.0f };

	made.id = comp::project_id ( );
	comp::property_set ( *comp::layer_property ( made, "position" ), middle );
	in.layers.emplace ( );

	for ( int32_t i = in.layers.count ( ) - 1; i > 0; i-- )
		in.layers [ i ] = in.layers [ i - 1 ];

	in.layers [ 0 ] = made;
	comp::project_now.selected = made.id;

	return in.layers [ 0 ];
}

bool actions::layer_add_shape ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	base::writer made_name;
	float fill [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	float stroke [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	int32_t count = 0;

	if ( !in )
		return false;

	const char* form = base::json_text ( args, "shape", "rectangle" );
	const char* name = base::json_text ( args, "name", "" );
	float width = static_cast < float > ( base::json_number ( args, "width", 300.0 ) );
	float height = static_cast < float > ( base::json_number ( args, "height", width ) );
	float line = static_cast < float > ( base::json_number ( args, "stroke_width", base::json_find ( args, "stroke" ) ? 4.0 : 0.0 ) );

	if ( !base::equal ( form, "rectangle" ) && !base::equal ( form, "ellipse" ) && !base::equal ( form, "star" ) && !base::equal ( form, "polygon" ) ) {
		error.add ( "shape must be rectangle, ellipse, star or polygon" );

		return false;
	}

	if ( !args_values ( base::json_text ( args, "color", "#ffffff" ), fill, count ) || count < 3 || !args_values ( base::json_text ( args, "stroke", "#000000" ), stroke, count ) || count < 3 ) {
		error.add ( "color and stroke must look like #e6c34a" );

		return false;
	}

	if ( width <= 0.0f || height <= 0.0f || width > 30000.0f || height > 30000.0f || line < 0.0f ) {
		error.add ( "width and height must be between 1 and 30000, and stroke_width cannot be negative" );

		return false;
	}

	if ( !name [ 0 ] ) {
		made_name.letter ( base::upper ( form [ 0 ] ) ).add ( form + 1 ).add ( " " ).number ( in->layers.count ( ) + 1 );
		name = made_name.get ( );
	}

	comp::layer made = comp::layer_make ( comp::layer_kind::SHAPE, name, width, height, in->duration );
	float roundness = static_cast < float > ( base::json_number ( args, "roundness", 0.0 ) );
	float points = static_cast < float > ( base::clamp ( base::json_number ( args, "points", 5.0 ), 3.0, 128.0 ) );

	made.form = base::text ( form );
	comp::property_set ( *comp::layer_property ( made, "fill" ), fill );
	comp::property_set ( *comp::layer_property ( made, "stroke" ), stroke );
	comp::property_set ( *comp::layer_property ( made, "stroke_width" ), &line );
	comp::property_set ( *comp::layer_property ( made, "roundness" ), &roundness );
	comp::property_set ( *comp::layer_property ( made, "points" ), &points );
	describe_layer ( layer_put_top ( *in, made ), 0, result );

	return true;
}

bool actions::layer_add_text ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	float fill [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	int32_t count = 0;

	if ( !in )
		return false;

	const char* words = base::json_text ( args, "text", "" );
	const char* name = base::json_text ( args, "name", words );
	const char* align = base::json_text ( args, "align", "center" );
	float size = static_cast < float > ( base::json_number ( args, "size", 72.0 ) );

	if ( !words [ 0 ] ) {
		error.add ( "text cannot be empty" );

		return false;
	}

	if ( comp::letters_align_find ( align ) < 0 ) {
		error.add ( "align must be left, center, right, justify_left, justify_center, justify_right or justify_all" );

		return false;
	}

	if ( !args_values ( base::json_text ( args, "color", "#ffffff" ), fill, count ) || count < 3 || size <= 0.0f || size > 4000.0f ) {
		error.add ( "color must look like #e6c34a and size must be between 1 and 4000" );

		return false;
	}

	comp::layer made = comp::layer_make ( comp::layer_kind::TEXT, name, 0.0f, 0.0f, in->duration );

	made.words = args_lines ( words );
	made.align = base::text ( align );
	made.bold = base::json_flag ( args, "bold", false );
	comp::property_set ( *comp::layer_property ( made, "fill" ), fill );
	comp::property_set ( *comp::layer_property ( made, "font_size" ), &size );
	describe_layer ( layer_put_top ( *in, made ), 0, result );

	return true;
}

bool actions::blend_list ( const base::json& args, base::json& result, base::writer& error ) {
	base::json& modes = base::json_set ( result, "modes" );

	modes.kind = base::json_kind::ARRAY;

	for ( int32_t i = 0; i < draw::blend_count; i++ ) {
		base::json& made = base::json_add ( modes );

		made.kind = base::json_kind::STRING;
		made.string = base::text ( draw::blend_names [ i ] );
	}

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

	const char* matte = base::json_text ( args, "matte", "" );
	const char* matte_mode = base::json_text ( args, "matte_mode", found->matte_mode.empty ( ) ? "alpha" : found->matte_mode.get ( ) );

	if ( !base::equal ( matte_mode, "alpha" ) && !base::equal ( matte_mode, "alpha_inverted" ) && !base::equal ( matte_mode, "luma" ) && !base::equal ( matte_mode, "luma_inverted" ) ) {
		error.add ( "matte_mode must be alpha, alpha_inverted, luma or luma_inverted" );

		return false;
	}

	if ( base::json_find ( args, "matte" ) ) {
		comp::layer* source = matte [ 0 ] ? comp::composition_find ( *in, matte ) : nullptr;

		if ( matte [ 0 ] && ( !source || source == found ) ) {
			error.add ( "no layer '" ).add ( matte ).add ( "' to use as a matte" );

			return false;
		}

		found->matte = source ? source->id : 0;

		if ( source )
			source->shown = false;
	}

	found->matte_mode = base::text ( found->matte ? matte_mode : "" );

	const char* blend = base::json_text ( args, "blend", "" );
	const char* align = base::json_text ( args, "align", "" );
	const char* form = base::json_text ( args, "shape", "" );

	if ( blend [ 0 ] ) {
		int32_t mode = draw::blend_from ( blend );

		if ( mode < 0 ) {
			error.add ( "no blend mode '" ).add ( blend ).add ( "'; blend_list names them all" );

			return false;
		}

		found->blend = mode;
	}

	if ( ( base::json_find ( args, "text" ) || align [ 0 ] || base::json_find ( args, "bold" ) || base::json_find ( args, "underline" ) ) && found->kind != comp::layer_kind::TEXT ) {
		error.add ( "text, align, bold and underline only apply to text layers" );

		return false;
	}

	if ( form [ 0 ] && ( found->kind != comp::layer_kind::SHAPE || ( !base::equal ( form, "rectangle" ) && !base::equal ( form, "ellipse" ) && !base::equal ( form, "star" ) && !base::equal ( form, "polygon" ) ) ) ) {
		error.add ( "shape applies to shape layers and must be rectangle, ellipse, star or polygon" );

		return false;
	}

	if ( align [ 0 ] && comp::letters_align_find ( align ) < 0 ) {
		error.add ( "align must be left, center, right, justify_left, justify_center, justify_right or justify_all" );

		return false;
	}

	if ( base::json_find ( args, "text" ) )
		found->words = args_lines ( base::json_text ( args, "text", "" ) );

	if ( align [ 0 ] )
		found->align = base::text ( align );

	if ( form [ 0 ] )
		found->form = base::text ( form );

	found->bold = base::json_flag ( args, "bold", found->bold );
	found->underline = base::json_flag ( args, "underline", found->underline );
	found->start = base::json_number ( args, "start", found->start );
	found->blurred = base::json_flag ( args, "motion_blur", found->blurred );
	found->blended = base::json_flag ( args, "frame_blend", found->blended );
	found->flowed = base::json_flag ( args, "pixel_motion", found->flowed );
	found->oriented = base::json_flag ( args, "auto_orient", found->oriented );
	found->in_point = base::json_number ( args, "in", found->in_point );
	found->out_point = base::json_number ( args, "out", found->out_point );
	found->shown = base::json_flag ( args, "shown", found->shown );
	found->solo = base::json_flag ( args, "solo", found->solo );
	found->locked = base::json_flag ( args, "locked", found->locked );
	found->guide = base::json_flag ( args, "guide", found->guide );
	found->muted = base::json_flag ( args, "muted", found->muted );
	found->shy = base::json_flag ( args, "shy", found->shy );
	found->collapsed = base::json_flag ( args, "collapse", found->collapsed );
	found->effects_off = !base::json_flag ( args, "effects", !found->effects_off );
	found->preserve = base::json_flag ( args, "preserve_transparency", found->preserve );

	const char* quality = base::json_text ( args, "quality", "" );

	if ( quality [ 0 ] && !base::equal ( quality, "best" ) && !base::equal ( quality, "draft" ) ) {
		error.add ( "quality must be best or draft" );

		return false;
	}

	if ( quality [ 0 ] )
		found->draft = base::equal ( quality, "draft" );

	if ( base::json_find ( args, "label" ) ) {
		double label = base::json_number ( args, "label", -1.0 );

		if ( label < 0.0 || label > 16.0 || label != base::floor ( label ) ) {
			error.add ( "label must be a whole number from 0 (none) to 16" );

			return false;
		}

		found->label = static_cast < int32_t > ( label );
	}

	if ( base::json_find ( args, "adjustment" ) ) {
		bool wanted = base::json_flag ( args, "adjustment", false );

		if ( found->kind != comp::layer_kind::SOLID && found->kind != comp::layer_kind::ADJUSTMENT ) {
			error.add ( "only solid layers can become adjustment layers" );

			return false;
		}

		found->kind = wanted ? comp::layer_kind::ADJUSTMENT : comp::layer_kind::SOLID;
	}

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

	action& shape = registry_add ( "layer_add_shape", "New shape", "Layer", "Adds a shape layer: a rectangle, ellipse, star or polygon with a fill and an optional stroke.", layer_add_shape, true );

	with_text ( shape, "comp", false, "Composition name; the open one when left out" );
	with_text ( shape, "name", false, "Layer name" );
	with_text ( shape, "shape", false, "rectangle, ellipse, star or polygon" );
	with_number ( shape, "width", false, "Width in pixels; the outer diameter for stars and polygons" );
	with_number ( shape, "height", false, "Height in pixels; the width when left out" );
	with_text ( shape, "color", false, "Fill color, for example #e6c34a" );
	with_text ( shape, "stroke", false, "Stroke color; giving one turns the stroke on" );
	with_number ( shape, "stroke_width", false, "Stroke width in pixels" );
	with_number ( shape, "roundness", false, "Corner radius for rectangles" );
	with_number ( shape, "points", false, "Number of points for stars and sides for polygons" );

	action& text = registry_add ( "layer_add_text", "New text", "Layer", "Adds a text layer, centered. Use \\n in the text for a new line.", layer_add_text, true );

	with_text ( text, "comp", false, "Composition name; the open one when left out" );
	with_text ( text, "text", true, "The words" );
	with_text ( text, "name", false, "Layer name; the words when left out" );
	with_number ( text, "size", false, "Font size in pixels" );
	with_text ( text, "color", false, "Fill color, for example #ffffff" );
	with_text ( text, "align", false, "left, center or right; justify_left, justify_center, justify_right or justify_all for paragraph text" );
	with_flag ( text, "bold", false, "Use the bold face" );
	with_keys ( text, "Ctrl+Shift+T" );
	registry_add ( "blend_list", "List blend modes", "Layer", "Lists the names of all 38 blend modes.", blend_list, false );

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
	with_number ( set, "start", false, "Where the layer's own time zero sits in the composition, in seconds; moves sound and nested compositions in time" );
	with_flag ( set, "motion_blur", false, "Blur the layer along its movement, using the composition's shutter" );
	with_flag ( set, "frame_blend", false, "Blend neighboring frames of a slowed-down movie instead of repeating them" );
	with_flag ( set, "pixel_motion", false, "Build in-between frames of a retimed movie by moving pixels along their measured motion, instead of blending" );
	with_flag ( set, "auto_orient", false, "Turn the layer to face along its motion path, on top of its own rotation" );
	with_number ( set, "in", false, "In point in seconds" );
	with_number ( set, "out", false, "Out point in seconds" );
	with_flag ( set, "shown", false, "Whether the layer is visible" );
	with_flag ( set, "solo", false, "Show only solo layers" );
	with_flag ( set, "locked", false, "Protect the layer from edits in the interface" );
	with_flag ( set, "muted", false, "Silences the layer's own sound and leaves its picture alone" );
	with_flag ( set, "guide", false, "A guide layer shows while you work but is left out of renders and of compositions that nest this one" );
	with_flag ( set, "shy", false, "Hide the layer from the timeline while the composition hides shy layers; it still renders" );
	with_flag ( set, "collapse", false, "For a nested composition, render it at the size it is shown so scaling up stays sharp" );
	with_text ( set, "quality", false, "best or draft; draft places the layer with nearest-pixel sampling" );
	with_flag ( set, "effects", false, "false turns off every effect on the layer without removing them" );
	with_flag ( set, "preserve_transparency", false, "Draw the layer only where the layers below already have pixels" );
	with_number ( set, "label", false, "Label color, 0 for none or 1 to 16" );
	with_flag ( set, "adjustment", false, "Turn a solid into an adjustment layer whose effects change everything below it, or back" );
	with_text ( set, "parent", false, "Layer to follow; empty text removes the parent" );
	with_text ( set, "color", false, "Solid color, for example #e6c34a" );
	with_text ( set, "blend", false, "Blend mode, for example multiply or screen" );
	with_text ( set, "matte", false, "Layer whose shape cuts this one out; it is hidden for you. Empty text removes the matte" );
	with_text ( set, "matte_mode", false, "alpha, alpha_inverted, luma or luma_inverted" );
	with_text ( set, "text", false, "New words for a text layer" );
	with_text ( set, "align", false, "left, center or right, or justify_left, justify_center, justify_right or justify_all, for a text layer" );
	with_flag ( set, "bold", false, "Bold, for a text layer" );
	with_flag ( set, "underline", false, "Underline, for a text layer" );
	with_text ( set, "shape", false, "rectangle, ellipse, star or polygon, for a shape layer" );

	action& select = registry_add ( "layer_select", "Select layer", "Layer", "Selects a layer so the inspector shows it.", layer_select, false );

	with_text ( select, "comp", false, "Composition name; the open one when left out" );
	with_text ( select, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
}