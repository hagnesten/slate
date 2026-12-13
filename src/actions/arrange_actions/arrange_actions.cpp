#include "actions/arrange_actions/arrange_actions.h"
#include "actions/property_actions/property_actions.h"
#include "actions/layer_actions/layer_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void actions::arrange_shift_keys ( comp::layer& on, double by ) {
	for ( comp::property& each : on.properties )
		for ( comp::keyframe& key : each.keys )
			key.time += by;

	for ( comp::mask& shape : on.masks )
		for ( comp::property& each : shape.properties )
			for ( comp::keyframe& key : each.keys )
				key.time += by;

	for ( comp::effect& made : on.effects )
		for ( comp::property& each : made.properties )
			for ( comp::keyframe& key : each.keys )
				key.time += by;
}

void actions::arrange_unique ( const char* wanted, base::writer& out ) {
	out.add ( wanted );

	for ( int32_t copy = 2; comp::project_find ( out.get ( ) ); copy++ ) {
		out.clear ( );
		out.add ( wanted ).add ( " " ).number ( copy );
	}
}

bool actions::layer_split ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !found )
		return false;

	double at = base::json_number ( args, "time", in->time );

	if ( at <= found->in_point || at >= found->out_point ) {
		error.add ( "the split time must fall inside the layer, between " ).fixed ( found->in_point, 3 ).add ( " and " ).fixed ( found->out_point, 3 ).add ( " seconds" );

		return false;
	}

	int32_t index = comp::composition_index ( *in, found->id );
	comp::layer later = *found;
	base::writer name;

	name.add ( later.name.get ( ) ).add ( " 2" );
	later.name = base::text ( name.get ( ) );
	later.id = comp::project_id ( );
	later.in_point = at;
	found->out_point = at;
	in->layers.emplace ( );

	for ( int32_t i = in->layers.count ( ) - 1; i > index; i-- )
		in->layers [ i ] = in->layers [ i - 1 ];

	in->layers [ index ] = later;
	comp::project_now.selected = later.id;
	describe_layer ( in->layers [ index ], index, result );
	base::json_put ( result, "split_at", at );

	return true;
}

bool actions::layer_trim ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;
	const char* side = base::json_text ( args, "side", "" );

	if ( !found )
		return false;

	double at = base::json_number ( args, "time", in->time );
	bool start = base::equal ( side, "in" );

	if ( !start && !base::equal ( side, "out" ) ) {
		error.add ( "side must be in or out" );

		return false;
	}

	if ( ( start && at >= found->out_point ) || ( !start && at <= found->in_point ) || at < 0.0 || at > in->duration ) {
		error.add ( "that would leave the layer with no length" );

		return false;
	}

	if ( start )
		found->in_point = at;
	else
		found->out_point = at;

	describe_layer ( *found, comp::composition_index ( *in, found->id ), result );

	return true;
}

bool actions::layer_slide ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !found )
		return false;

	double by = base::json_find ( args, "to" ) ? base::json_number ( args, "to", 0.0 ) - found->in_point : base::json_number ( args, "by", 0.0 );

	if ( found->in_point + by >= in->duration || found->out_point + by <= 0.0 ) {
		error.add ( "that would move the layer outside the composition" );

		return false;
	}

	found->start += by;
	found->in_point += by;
	found->out_point += by;
	arrange_shift_keys ( *found, by );
	describe_layer ( *found, comp::composition_index ( *in, found->id ), result );
	base::json_put ( result, "moved_by", by );

	return true;
}

bool actions::layer_center ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;
	const char* axis = base::json_text ( args, "axis", "both" );

	if ( !found )
		return false;

	comp::property* position = comp::layer_property ( *found, "position" );
	float value [ 4 ] = { };

	if ( !base::equal ( axis, "both" ) && !base::equal ( axis, "across" ) && !base::equal ( axis, "down" ) ) {
		error.add ( "axis must be both, across or down" );

		return false;
	}

	comp::property_at ( *position, in->time, value );

	if ( !base::equal ( axis, "down" ) )
		value [ 0 ] = static_cast < float > ( in->width ) * 0.5f;

	if ( !base::equal ( axis, "across" ) )
		value [ 1 ] = static_cast < float > ( in->height ) * 0.5f;

	if ( position->keys.empty ( ) )
		comp::property_set ( *position, value );
	else
		comp::property_set_key ( *position, in->time, value );

	args_put_values ( result, "position", value, 2 );

	return true;
}

bool actions::layer_fit ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;
	const char* mode = base::json_text ( args, "mode", "contain" );

	if ( !found )
		return false;

	if ( found->width < 1.0f || found->height < 1.0f ) {
		error.add ( "this layer has no fixed size to fit; it works on solids, pictures, movies, shapes and nested compositions" );

		return false;
	}

	float across = static_cast < float > ( in->width ) / found->width * 100.0f;
	float down = static_cast < float > ( in->height ) / found->height * 100.0f;
	float scale [ 4 ] = { across, down, 100.0f, 0.0f };
	float middle [ 4 ] = { static_cast < float > ( in->width ) * 0.5f, static_cast < float > ( in->height ) * 0.5f, 0.0f, 0.0f };

	if ( base::equal ( mode, "contain" ) )
		scale [ 0 ] = scale [ 1 ] = base::least ( across, down );
	else if ( base::equal ( mode, "cover" ) )
		scale [ 0 ] = scale [ 1 ] = base::most ( across, down );
	else if ( base::equal ( mode, "width" ) )
		scale [ 1 ] = across;
	else if ( base::equal ( mode, "height" ) )
		scale [ 0 ] = down;
	else if ( !base::equal ( mode, "stretch" ) ) {
		error.add ( "mode must be contain, cover, width, height or stretch" );

		return false;
	}

	comp::property_set ( *comp::layer_property ( *found, "scale" ), scale );
	comp::property_set ( *comp::layer_property ( *found, "position" ), middle );
	args_put_values ( result, "scale", scale, 2 );

	return true;
}

bool actions::layer_precompose ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;
	base::writer wanted;
	base::writer name;

	if ( !found )
		return false;

	wanted.add ( found->name.get ( ) ).add ( " comp" );
	arrange_unique ( base::json_text ( args, "name", wanted.get ( ) ), name );

	uint64_t outer_id = in->id;
	uint64_t layer_id = found->id;
	comp::composition inner;

	inner.id = comp::project_id ( );
	inner.name = base::text ( name.get ( ) );
	inner.width = in->width;
	inner.height = in->height;
	inner.rate = in->rate;
	inner.duration = in->duration;
	inner.background [ 3 ] = 0.0f;
	inner.shutter = in->shutter;
	inner.blur_samples = in->blur_samples;
	inner.layers.push ( *found );
	inner.layers [ 0 ].id = comp::project_id ( );
	inner.layers [ 0 ].parent = 0;
	inner.layers [ 0 ].matte = 0;
	comp::project_now.comps.push ( inner );
	in = comp::project_comp ( outer_id );
	found = comp::composition_layer ( *in, layer_id );

	comp::layer nested = comp::layer_make ( comp::layer_kind::NESTED, name.get ( ), static_cast < float > ( in->width ), static_cast < float > ( in->height ), in->duration );
	float middle [ 4 ] = { static_cast < float > ( in->width ) * 0.5f, static_cast < float > ( in->height ) * 0.5f, 0.0f, 0.0f };

	nested.id = layer_id;
	nested.source = inner.id;
	nested.in_point = found->in_point;
	nested.out_point = found->out_point;
	nested.parent = found->parent;
	nested.blend = found->blend;
	comp::property_set ( *comp::layer_property ( nested, "position" ), middle );
	*found = nested;
	describe_layer ( *found, comp::composition_index ( *in, layer_id ), result );
	base::json_put ( result, "composition", name.get ( ) );

	return true;
}

bool actions::layer_sequence ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );

	if ( !in )
		return false;

	double overlap = base::json_number ( args, "overlap", 0.0 );
	double at = base::json_number ( args, "from", 0.0 );
	int32_t placed = 0;

	if ( overlap < 0.0 ) {
		error.add ( "overlap cannot be negative" );

		return false;
	}

	for ( int32_t i = in->layers.count ( ) - 1; i >= 0; i-- ) {
		comp::layer& each = in->layers [ i ];
		double length = each.out_point - each.in_point;
		double by = at - each.in_point;

		if ( each.locked )
			continue;

		each.start += by;
		each.in_point += by;
		each.out_point += by;
		arrange_shift_keys ( each, by );
		at += base::most ( length - overlap, 1.0 / in->rate );
		placed++;
	}

	base::json_put ( result, "placed", static_cast < double > ( placed ) );
	base::json_put ( result, "ends_at", at + overlap );

	return true;
}

bool actions::comp_duplicate ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* found = args_comp ( args, error );
	base::writer wanted;
	base::writer name;

	if ( !found )
		return false;

	wanted.add ( found->name.get ( ) ).add ( " copy" );
	arrange_unique ( base::json_text ( args, "name", wanted.get ( ) ), name );

	comp::composition copy = *found;

	copy.id = comp::project_id ( );
	copy.name = base::text ( name.get ( ) );

	for ( comp::layer& each : copy.layers ) {
		uint64_t old = each.id;

		each.id = comp::project_id ( );

		for ( comp::layer& other : copy.layers ) {
			if ( other.parent == old )
				other.parent = each.id;

			if ( other.matte == old )
				other.matte = each.id;
		}

		for ( comp::exposed& control : copy.controls )
			if ( control.layer == old )
				control.layer = each.id;
	}

	comp::project_now.comps.push ( copy );
	comp::project_now.active = copy.id;
	comp::project_now.selected = 0;
	describe_comp ( comp::project_now.comps.back ( ), result );

	return true;
}

bool actions::key_shift ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	comp::property* on = args_property ( args, error, in );

	if ( !on )
		return false;

	double by = base::json_number ( args, "by", 0.0 );

	if ( on->keys.empty ( ) || on->keys [ 0 ].time + by < 0.0 || on->keys.back ( ).time + by > in->duration ) {
		error.add ( on->keys.empty ( ) ? "this property has no keyframes" : "that would move keyframes outside the composition" );

		return false;
	}

	for ( comp::keyframe& key : on->keys )
		key.time += by;

	base::json_put ( result, "keys", static_cast < double > ( on->keys.count ( ) ) );
	base::json_put ( result, "first", on->keys [ 0 ].time );
	base::json_put ( result, "last", on->keys.back ( ).time );

	return true;
}

bool actions::key_scale ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	comp::property* on = args_property ( args, error, in );

	if ( !on )
		return false;

	double factor = base::json_number ( args, "factor", 1.0 );

	if ( on->keys.count ( ) < 2 || factor <= 0.0 || on->keys [ 0 ].time + ( on->keys.back ( ).time - on->keys [ 0 ].time ) * factor > in->duration ) {
		error.add ( on->keys.count ( ) < 2 ? "this property needs at least two keyframes" : "factor must be above 0 and keep the keyframes inside the composition" );

		return false;
	}

	double first = on->keys [ 0 ].time;

	for ( comp::keyframe& key : on->keys )
		key.time = first + ( key.time - first ) * factor;

	base::json_put ( result, "first", first );
	base::json_put ( result, "last", on->keys.back ( ).time );

	return true;
}

bool actions::key_reverse ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	comp::property* on = args_property ( args, error, in );

	if ( !on )
		return false;

	if ( on->keys.count ( ) < 2 ) {
		error.add ( "this property needs at least two keyframes" );

		return false;
	}

	int32_t count = on->keys.count ( );

	for ( int32_t i = 0; i < count / 2; i++ ) {
		comp::keyframe& early = on->keys [ i ];
		comp::keyframe& late = on->keys [ count - 1 - i ];

		for ( int32_t c = 0; c < 4; c++ ) {
			float kept = early.value [ c ];

			early.value [ c ] = late.value [ c ];
			late.value [ c ] = kept;
		}
	}

	base::json_put ( result, "keys", static_cast < double > ( count ) );

	return true;
}

bool actions::key_ease ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	comp::property* on = args_property ( args, error, in );
	const char* ease = base::json_text ( args, "ease", "ease" );

	if ( !on )
		return false;

	if ( on->keys.empty ( ) || ( !base::equal ( ease, "ease" ) && !base::equal ( ease, "linear" ) && !base::equal ( ease, "hold" ) ) ) {
		error.add ( on->keys.empty ( ) ? "this property has no keyframes" : "ease must be ease, linear or hold" );

		return false;
	}

	for ( comp::keyframe& key : on->keys ) {
		key.mode_in = comp::key_mode_from ( ease );
		key.mode_out = comp::key_mode_from ( ease );
		key.speed_in = 0.0f;
		key.speed_out = 0.0f;
	}

	base::json_put ( result, "keys", static_cast < double > ( on->keys.count ( ) ) );
	base::json_put ( result, "ease", ease );

	return true;
}

bool actions::shape_trim ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	const char* const names [ 3 ] = { "trim_start", "trim_end", "trim_offset" };
	const float starts [ 3 ] = { 0.0f, 100.0f, 0.0f };

	if ( !on )
		return false;

	if ( on->kind != comp::layer_kind::SHAPE ) {
		error.add ( "'" ).add ( on->name.get ( ) ).add ( "' is not a shape layer; trimming works on shapes and drawn paths" );

		return false;
	}

	if ( base::json_flag ( args, "remove", false ) ) {
		for ( const char* name : names )
			for ( int32_t i = on->properties.count ( ) - 1; i >= 0; i-- )
				if ( on->properties [ i ].name.is ( name ) )
					on->properties.remove_at ( i );

		base::json_put ( result, "layer", on->name.get ( ) );
		base::json_put ( result, "trimmed", false );

		return true;
	}

	double seconds = base::json_number ( args, "draw_seconds", 0.0 );

	if ( seconds < 0.0 || seconds > on->out_point - on->in_point ) {
		error.add ( "'draw_seconds' cannot be negative or longer than the layer" );

		return false;
	}

	for ( int32_t i = 0; i < 3; i++ ) {
		comp::property* held = comp::layer_property ( *on, names [ i ] );
		float value [ 4 ] = { starts [ i ], 0.0f, 0.0f, 0.0f };

		if ( !held ) {
			on->properties.push ( comp::property_make ( names [ i ], 1, starts [ i ] ) );
			held = &on->properties.back ( );
		}

		if ( !base::json_find ( args, names [ i ] + 5 ) )
			continue;

		value [ 0 ] = static_cast < float > ( base::json_number ( args, names [ i ] + 5, static_cast < double > ( starts [ i ] ) ) );

		if ( held->keys.empty ( ) )
			comp::property_set ( *held, value );
		else
			comp::property_set_key ( *held, in->time, value );
	}

	if ( seconds > 0.0 ) {
		comp::property* end = comp::layer_property ( *on, "trim_end" );
		float none [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		float full [ 4 ] = { 100.0f, 0.0f, 0.0f, 0.0f };

		end->keys.clear ( );
		comp::property_set_key ( *end, on->in_point, none );

		comp::keyframe& last = comp::property_set_key ( *end, on->in_point + seconds, full );

		last.mode_in = comp::key_mode_from ( "ease" );
		last.mode_out = comp::key_mode_from ( "ease" );
	}

	base::json_put ( result, "layer", on->name.get ( ) );
	base::json_put ( result, "trimmed", true );
	base::json_put ( result, "draws_on", seconds > 0.0 );

	return true;
}

bool actions::shape_repeat ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	const char* const names [ 4 ] = { "repeat_copies", "repeat_offset", "repeat_rotation", "repeat_scale" };
	const char* const keys [ 4 ] = { "copies", "offset", "rotation", "scale" };
	const int32_t sizes [ 4 ] = { 1, 2, 1, 1 };
	const float starts [ 4 ] = { 3.0f, 0.0f, 0.0f, 100.0f };

	if ( !on )
		return false;

	if ( on->kind != comp::layer_kind::SHAPE ) {
		error.add ( "'" ).add ( on->name.get ( ) ).add ( "' is not a shape layer; the repeater works on shapes and drawn paths" );

		return false;
	}

	if ( base::json_flag ( args, "remove", false ) ) {
		for ( const char* name : names )
			for ( int32_t i = on->properties.count ( ) - 1; i >= 0; i-- )
				if ( on->properties [ i ].name.is ( name ) )
					on->properties.remove_at ( i );

		base::json_put ( result, "layer", on->name.get ( ) );
		base::json_put ( result, "repeated", false );

		return true;
	}

	for ( int32_t i = 0; i < 4; i++ ) {
		comp::property* held = comp::layer_property ( *on, names [ i ] );
		float value [ 4 ] = { starts [ i ], i == 1 ? 0.0f : 0.0f, 0.0f, 0.0f };
		const base::json* given = base::json_find ( args, keys [ i ] );
		int32_t count = 0;

		if ( !held ) {
			on->properties.push ( comp::property_make ( names [ i ], sizes [ i ], starts [ i ], i == 1 ? 0.0f : 0.0f ) );
			held = &on->properties.back ( );

			if ( i == 1 ) {
				float apart [ 4 ] = { on->width * 1.2f, 0.0f, 0.0f, 0.0f };

				comp::property_set ( *held, apart );
			}
		}

		if ( !given )
			continue;

		if ( given->kind == base::json_kind::NUMBER ) {
			value [ 0 ] = static_cast < float > ( given->number );
			count = 1;
		} else if ( !args_values ( given->string.get ( ), value, count ) || count > sizes [ i ] ) {
			error.add ( "'" ).add ( keys [ i ] ).add ( i == 1 ? "' takes two numbers such as 120,0" : "' takes a number" );

			return false;
		}

		if ( i == 0 && ( value [ 0 ] < 1.0f || value [ 0 ] > 500.0f ) ) {
			error.add ( "copies must be 1 to 500" );

			return false;
		}

		if ( held->keys.empty ( ) )
			comp::property_set ( *held, value );
		else
			comp::property_set_key ( *held, in->time, value );
	}

	base::json_put ( result, "layer", on->name.get ( ) );
	base::json_put ( result, "repeated", true );

	return true;
}

void actions::arrange_actions_add ( ) {
	action& again = registry_add ( "shape_repeat", "Repeater", "Layer", "Draws copies of a shape, each moved, turned and scaled a step further than the last. Adds repeat_copies, repeat_offset, repeat_rotation and repeat_scale to keyframe.", shape_repeat, true );

	with_text ( again, "comp", false, "Composition name; the open one when left out" );
	with_text ( again, "layer", false, "Shape layer; the selected layer when left out" );
	with_number ( again, "copies", false, "How many in all, 1 to 500; 3 when left out" );
	with_text ( again, "offset", false, "Step between copies as x,y in pixels" );
	with_number ( again, "rotation", false, "Extra turn per copy in degrees, around the layer's own center" );
	with_number ( again, "scale", false, "Size of each copy relative to the one before, in percent" );
	with_flag ( again, "remove", false, "true takes the repeater off again" );

	action& trim_path = registry_add ( "shape_trim", "Trim path", "Layer", "Shows only part of a shape's outline, so lines can draw themselves on. Adds trim_start, trim_end and trim_offset to keyframe.", shape_trim, true );

	with_text ( trim_path, "comp", false, "Composition name; the open one when left out" );
	with_text ( trim_path, "layer", false, "Shape layer; the selected layer when left out" );
	with_number ( trim_path, "start", false, "Where the visible part begins, in percent of the outline" );
	with_number ( trim_path, "end", false, "Where it ends, in percent" );
	with_number ( trim_path, "offset", false, "Slides the visible part around a closed shape, in percent" );
	with_number ( trim_path, "draw_seconds", false, "Keyframes the outline to draw itself on over this many seconds from the layer's start" );
	with_flag ( trim_path, "remove", false, "true takes the trim off again" );

	action& split = registry_add ( "layer_split", "Split layer", "Layer", "Cuts a layer in two at a time; the later half becomes its own layer above.", layer_split, true );

	with_text ( split, "comp", false, "Composition name; the open one when left out" );
	with_text ( split, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_number ( split, "time", false, "Where to cut, in seconds; the playhead when left out" );
	with_keys ( split, "Ctrl+Shift+D" );

	action& trim = registry_add ( "layer_trim", "Trim layer", "Layer", "Moves a layer's in or out point to a time, without moving its contents.", layer_trim, true );

	with_text ( trim, "comp", false, "Composition name; the open one when left out" );
	with_text ( trim, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( trim, "side", true, "in or out" );
	with_number ( trim, "time", false, "New in or out point in seconds; the playhead when left out" );

	action& slide = registry_add ( "layer_slide", "Move layer in time", "Layer", "Moves a whole layer earlier or later, with its keyframes.", layer_slide, true );

	with_text ( slide, "comp", false, "Composition name; the open one when left out" );
	with_text ( slide, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_number ( slide, "by", false, "Seconds to move by; negative moves earlier" );
	with_number ( slide, "to", false, "Or the time its in point should land on" );

	action& center = registry_add ( "layer_center", "Center in view", "Layer", "Puts a layer in the middle of the composition.", layer_center, true );

	with_text ( center, "comp", false, "Composition name; the open one when left out" );
	with_text ( center, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( center, "axis", false, "both, across or down" );
	with_keys ( center, "Ctrl+Home" );

	action& fit = registry_add ( "layer_fit", "Fit to composition", "Layer", "Scales and centers a layer so it fits or fills the frame.", layer_fit, true );

	with_text ( fit, "comp", false, "Composition name; the open one when left out" );
	with_text ( fit, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( fit, "mode", false, "contain, cover, width, height or stretch; contain when left out" );

	action& nest = registry_add ( "layer_precompose", "Pre-compose", "Layer", "Moves a layer into a new composition of its own and leaves that composition in its place.", layer_precompose, true );

	with_text ( nest, "comp", false, "Composition name; the open one when left out" );
	with_text ( nest, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( nest, "name", false, "Name for the new composition" );
	with_keys ( nest, "Ctrl+Shift+C" );

	action& sequence = registry_add ( "layer_sequence", "Sequence layers", "Layer", "Lines the layers up one after another in time, bottom layer first, with an optional overlap.", layer_sequence, true );

	with_text ( sequence, "comp", false, "Composition name; the open one when left out" );
	with_number ( sequence, "overlap", false, "Seconds each layer overlaps the one before it" );
	with_number ( sequence, "from", false, "Time the first layer starts at" );

	action& twin = registry_add ( "comp_duplicate", "Duplicate composition", "Composition", "Copies a composition with all its layers and opens the copy.", comp_duplicate, true );

	with_text ( twin, "comp", false, "Composition name; the open one when left out" );
	with_text ( twin, "name", false, "Name for the copy" );

	action& shift = registry_add ( "key_shift", "Move keyframes", "Animation", "Moves every keyframe of a property earlier or later by the same amount.", key_shift, true );

	with_text ( shift, "comp", false, "Composition name; the open one when left out" );
	with_text ( shift, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( shift, "property", true, "Property name" );
	with_number ( shift, "by", true, "Seconds to move by; negative moves earlier" );

	action& scale = registry_add ( "key_scale", "Stretch keyframes", "Animation", "Spreads a property's keyframes out or squeezes them together, keeping the first in place.", key_scale, true );

	with_text ( scale, "comp", false, "Composition name; the open one when left out" );
	with_text ( scale, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( scale, "property", true, "Property name" );
	with_number ( scale, "factor", true, "2 makes the animation twice as long, 0.5 half as long" );

	action& reverse = registry_add ( "key_reverse", "Time-reverse keyframes", "Animation", "Swaps a property's keyframe values end for end so the animation plays backward.", key_reverse, true );

	with_text ( reverse, "comp", false, "Composition name; the open one when left out" );
	with_text ( reverse, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( reverse, "property", true, "Property name" );

	action& ease = registry_add ( "key_ease", "Ease keyframes", "Animation", "Sets every keyframe of a property to ease, linear or hold.", key_ease, true );

	with_text ( ease, "comp", false, "Composition name; the open one when left out" );
	with_text ( ease, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( ease, "property", true, "Property name" );
	with_text ( ease, "ease", false, "ease, linear or hold; ease when left out" );
	with_keys ( ease, "F9" );
}