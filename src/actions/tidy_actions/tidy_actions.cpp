#include "actions/tidy_actions/tidy_actions.h"
#include "actions/arrange_actions/arrange_actions.h"
#include "actions/property_actions/property_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "anim/expressions/run/run.h"
#include "comp/snap/snap.h"
#include "comp/handles/handles.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

actions::tidy_state actions::tidy_now;

float actions::tidy_chance ( uint32_t seed, uint32_t index ) {
	uint32_t mixed = seed * 2246822519u + index * 374761393u + 668265263u;

	mixed = ( mixed ^ ( mixed >> 13 ) ) * 1274126177u;
	mixed ^= mixed >> 16;

	return static_cast < float > ( mixed & 0xFFFFFF ) / 8388608.0f - 1.0f;
}

bool actions::layer_rename ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;
	const char* name = base::json_text ( args, "name", "" );

	if ( !found )
		return false;

	if ( !name [ 0 ] || base::length ( name ) > 120 ) {
		error.add ( "give the layer a name of 1 to 120 letters" );

		return false;
	}

	found->name = base::text ( name );
	describe_layer ( *found, comp::composition_index ( *in, found->id ), result );

	return true;
}

bool actions::layer_align ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;
	const char* edge = base::json_text ( args, "edge", "center" );
	float place [ 4 ] = { };

	if ( !found )
		return false;

	comp::property* position = comp::layer_property ( *found, "position" );

	if ( !position ) {
		error.add ( "that layer has no position to align" );

		return false;
	}

	comp::property_at ( *position, in->time, place );

	float box [ 4 ] = { };
	float wide = static_cast < float > ( in->width );
	float tall = static_cast < float > ( in->height );
	float shift_x = 0.0f;
	float shift_y = 0.0f;

	comp::layer_bounds ( *in, *found, in->time, box );

	if ( base::equal ( edge, "left" ) )
		shift_x = -box [ 0 ];
	else if ( base::equal ( edge, "right" ) )
		shift_x = wide - box [ 2 ];
	else if ( base::equal ( edge, "top" ) )
		shift_y = -box [ 1 ];
	else if ( base::equal ( edge, "bottom" ) )
		shift_y = tall - box [ 3 ];
	else if ( base::equal ( edge, "middle" ) )
		shift_y = tall * 0.5f - ( box [ 1 ] + box [ 3 ] ) * 0.5f;
	else if ( base::equal ( edge, "center" ) )
		shift_x = wide * 0.5f - ( box [ 0 ] + box [ 2 ] ) * 0.5f;
	else {
		error.add ( "edge must be left, right, top, bottom, center (across) or middle (up and down)" );

		return false;
	}

	float from_x = 0.0f;
	float from_y = 0.0f;
	float to_x = 0.0f;
	float to_y = 0.0f;

	comp::handle_to_parent ( *in, *found, in->time, box [ 0 ], box [ 1 ], from_x, from_y );
	comp::handle_to_parent ( *in, *found, in->time, box [ 0 ] + shift_x, box [ 1 ] + shift_y, to_x, to_y );
	place [ 0 ] = base::round ( ( place [ 0 ] + to_x - from_x ) * 1000.0f ) / 1000.0f;
	place [ 1 ] = base::round ( ( place [ 1 ] + to_y - from_y ) * 1000.0f ) / 1000.0f;

	if ( position->keys.empty ( ) )
		comp::property_set ( *position, place );
	else
		comp::property_set_key ( *position, in->time, place );

	args_put_values ( result, "position", place, 2 );
	base::json_put ( result, "layer", found->name.get ( ) );

	return true;
}

bool actions::layer_distribute ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	const char* axis = base::json_text ( args, "axis", "across" );
	base::list < comp::property* > spots;
	float first [ 4 ] = { };
	float last [ 4 ] = { };

	if ( !in )
		return false;

	int32_t part = base::equal ( axis, "down" ) ? 1 : 0;

	if ( part == 0 && !base::equal ( axis, "across" ) ) {
		error.add ( "axis must be across or down" );

		return false;
	}

	for ( comp::layer& each : in->layers ) {
		comp::property* position = comp::layer_property ( each, "position" );

		if ( each.shown && !each.locked && position && each.kind != comp::layer_kind::ADJUSTMENT && each.kind != comp::layer_kind::CAMERA && each.kind != comp::layer_kind::LIGHT && each.kind != comp::layer_kind::AUDIO )
			spots.push ( position );
	}

	if ( spots.count ( ) < 3 ) {
		error.add ( "distributing needs at least three visible, unlocked layers" );

		return false;
	}

	for ( int32_t i = 0; i < spots.count ( ); i++ ) {
		for ( int32_t k = i + 1; k < spots.count ( ); k++ ) {
			float a [ 4 ] = { };
			float b [ 4 ] = { };

			comp::property_at ( *spots [ i ], in->time, a );
			comp::property_at ( *spots [ k ], in->time, b );

			if ( b [ part ] < a [ part ] ) {
				comp::property* swap = spots [ i ];

				spots [ i ] = spots [ k ];
				spots [ k ] = swap;
			}
		}
	}

	comp::property_at ( *spots [ 0 ], in->time, first );
	comp::property_at ( *spots.back ( ), in->time, last );

	for ( int32_t i = 1; i + 1 < spots.count ( ); i++ ) {
		float place [ 4 ] = { };

		comp::property_at ( *spots [ i ], in->time, place );
		place [ part ] = first [ part ] + ( last [ part ] - first [ part ] ) * static_cast < float > ( i ) / static_cast < float > ( spots.count ( ) - 1 );

		if ( spots [ i ]->keys.empty ( ) )
			comp::property_set ( *spots [ i ], place );
		else
			comp::property_set_key ( *spots [ i ], in->time, place );
	}

	base::json_put ( result, "layers", static_cast < double > ( spots.count ( ) ) );
	base::json_put ( result, "gap", static_cast < double > ( ( last [ part ] - first [ part ] ) / static_cast < float > ( spots.count ( ) - 1 ) ) );

	return true;
}

bool actions::layer_solo_only ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;
	int32_t others = 0;

	if ( !found )
		return false;

	for ( const comp::layer& each : in->layers )
		others += each.solo && each.id != found->id ? 1 : 0;

	bool on = !found->solo || others > 0;

	for ( comp::layer& each : in->layers )
		each.solo = on && each.id == found->id;

	base::json_put ( result, "layer", found->name.get ( ) );
	base::json_put ( result, "solo", on );

	return true;
}

bool actions::layer_guide ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !found )
		return false;

	found->guide = base::json_flag ( args, "on", !found->guide );
	base::json_put ( result, "layer", found->name.get ( ) );
	base::json_put ( result, "guide", found->guide );

	return true;
}

bool actions::layer_unlock_all ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	int32_t changed = 0;

	if ( !in )
		return false;

	for ( comp::layer& each : in->layers ) {
		changed += each.locked ? 1 : 0;
		each.locked = false;
	}

	base::json_put ( result, "unlocked", static_cast < double > ( changed ) );

	return true;
}

bool actions::layer_show_all ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	int32_t changed = 0;

	if ( !in )
		return false;

	for ( comp::layer& each : in->layers ) {
		changed += !each.shown || each.solo ? 1 : 0;
		each.shown = true;
		each.solo = false;
	}

	base::json_put ( result, "changed", static_cast < double > ( changed ) );

	return true;
}

bool actions::layer_flip ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;
	const char* axis = base::json_text ( args, "axis", "across" );

	if ( !found )
		return false;

	comp::property* scale = comp::layer_property ( *found, "scale" );
	int32_t part = base::equal ( axis, "down" ) ? 1 : 0;

	if ( !scale || ( part == 0 && !base::equal ( axis, "across" ) ) ) {
		error.add ( "axis must be across or down, on a layer that has a scale" );

		return false;
	}

	scale->value [ part ] = -scale->value [ part ];

	for ( comp::keyframe& key : scale->keys )
		key.value [ part ] = -key.value [ part ];

	args_put_values ( result, "scale", scale->value, 2 );
	base::json_put ( result, "layer", found->name.get ( ) );

	return true;
}

bool actions::layer_reset ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;
	const char* const names [ 4 ] = { "position", "scale", "rotation", "opacity" };
	int32_t cleared = 0;

	if ( !found )
		return false;

	for ( int32_t i = 0; i < 4; i++ ) {
		comp::property* each = comp::layer_property ( *found, names [ i ] );
		float fresh [ 4 ] = { static_cast < float > ( in->width ) * 0.5f, static_cast < float > ( in->height ) * 0.5f, 0.0f, 0.0f };

		if ( !each )
			continue;

		if ( i == 1 )
			fresh [ 0 ] = fresh [ 1 ] = fresh [ 2 ] = 100.0f;

		if ( i == 2 )
			fresh [ 0 ] = fresh [ 1 ] = 0.0f;

		if ( i == 3 )
			fresh [ 0 ] = 100.0f;

		cleared += each->keys.count ( );
		each->keys.clear ( );
		each->expression = base::text ( );
		comp::property_set ( *each, fresh );
	}

	describe_layer ( *found, comp::composition_index ( *in, found->id ), result );
	base::json_put ( result, "keys_removed", static_cast < double > ( cleared ) );

	return true;
}

bool actions::layer_fill_time ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !found )
		return false;

	found->in_point = 0.0;
	found->out_point = in->duration;
	describe_layer ( *found, comp::composition_index ( *in, found->id ), result );

	return true;
}

bool actions::layer_select_step ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	const char* way = base::json_text ( args, "to", "next" );

	if ( !in )
		return false;

	if ( in->layers.empty ( ) || ( !base::equal ( way, "next" ) && !base::equal ( way, "previous" ) ) ) {
		error.add ( "to must be next or previous, in a composition that has layers" );

		return false;
	}

	int32_t count = in->layers.count ( );
	int32_t at = comp::composition_index ( *in, comp::project_now.selected );
	int32_t step = base::equal ( way, "next" ) ? 1 : -1;
	int32_t picked = at < 0 ? ( step > 0 ? 0 : count - 1 ) : ( at + step + count ) % count;

	comp::project_now.selected = in->layers [ picked ].id;
	describe_layer ( in->layers [ picked ], picked, result );

	return true;
}

bool actions::layer_reverse_order ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );

	if ( !in )
		return false;

	for ( int32_t i = 0; i < in->layers.count ( ) / 2; i++ ) {
		comp::layer swap = in->layers [ i ];

		in->layers [ i ] = in->layers [ in->layers.count ( ) - 1 - i ];
		in->layers [ in->layers.count ( ) - 1 - i ] = swap;
	}

	base::json_put ( result, "layers", static_cast < double > ( in->layers.count ( ) ) );

	return true;
}

bool actions::comp_fit ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	double end = 0.0;

	if ( !in )
		return false;

	for ( const comp::layer& each : in->layers )
		end = base::most ( end, each.out_point );

	if ( end < 1.0 / in->rate ) {
		error.add ( "there are no layers to fit the length to" );

		return false;
	}

	in->duration = end;
	in->time = base::least ( in->time, end );
	describe_comp ( *in, result );

	return true;
}

bool actions::comp_trim ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );

	if ( !in )
		return false;

	double from = base::json_number ( args, "from", 0.0 );
	double to = base::json_number ( args, "to", in->duration );
	base::list < comp::layer > kept;
	int32_t dropped = 0;

	if ( from < 0.0 || to > in->duration + 0.0001 || to - from < 1.0 / in->rate ) {
		error.add ( "'from' and 'to' must lie inside the composition with 'to' after 'from'" );

		return false;
	}

	for ( const comp::layer& each : in->layers ) {
		if ( each.out_point <= from || each.in_point >= to ) {
			dropped++;

			continue;
		}

		comp::layer& moved = kept.push ( each );

		moved.start -= from;
		moved.in_point = base::most ( each.in_point, from ) - from;
		moved.out_point = base::least ( each.out_point, to ) - from;
		arrange_shift_keys ( moved, -from );
	}

	for ( comp::layer& each : kept ) {
		bool parent_kept = false;
		bool matte_kept = false;

		for ( const comp::layer& other : kept ) {
			parent_kept = parent_kept || other.id == each.parent;
			matte_kept = matte_kept || other.id == each.matte;
		}

		each.parent = parent_kept ? each.parent : 0;
		each.matte = matte_kept ? each.matte : 0;
	}

	in->layers = kept;

	for ( int32_t i = in->markers.count ( ) - 1; i >= 0; i-- ) {
		in->markers [ i ].time -= from;

		if ( in->markers [ i ].time < 0.0 || in->markers [ i ].time > to - from )
			in->markers.remove_at ( i );
	}

	in->duration = to - from;
	in->time = base::clamp ( in->time - from, 0.0, in->duration );
	describe_comp ( *in, result );
	base::json_put ( result, "layers_removed", static_cast < double > ( dropped ) );

	return true;
}

bool actions::comp_resize ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );

	if ( !in )
		return false;

	int32_t wide = static_cast < int32_t > ( base::json_number ( args, "width", static_cast < double > ( in->width ) ) );
	int32_t tall = static_cast < int32_t > ( base::json_number ( args, "height", static_cast < double > ( in->height ) ) );
	float shift [ 2 ] = { static_cast < float > ( wide - in->width ) * 0.5f, static_cast < float > ( tall - in->height ) * 0.5f };

	if ( wide < 1 || tall < 1 || wide > 16384 || tall > 16384 ) {
		error.add ( "width and height must be 1 to 16384 pixels" );

		return false;
	}

	for ( comp::layer& each : in->layers ) {
		comp::property* position = comp::layer_property ( each, "position" );

		if ( !position || each.parent != 0 )
			continue;

		for ( int32_t c = 0; c < 2; c++ ) {
			position->value [ c ] += shift [ c ];

			for ( comp::keyframe& key : position->keys )
				key.value [ c ] += shift [ c ];
		}
	}

	in->width = wide;
	in->height = tall;
	describe_comp ( *in, result );

	return true;
}

bool actions::key_copy ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	const comp::property* on = args_property ( args, error, in );

	if ( !on )
		return false;

	if ( on->keys.empty ( ) ) {
		error.add ( "'" ).add ( on->name.get ( ) ).add ( "' has no keyframes to copy" );

		return false;
	}

	tidy_now.keys = on->keys;
	tidy_now.size = on->size;
	base::json_put ( result, "copied", static_cast < double > ( on->keys.count ( ) ) );
	base::json_put ( result, "property", on->name.get ( ) );

	return true;
}

bool actions::key_paste ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	comp::property* on = args_property ( args, error, in );

	if ( !on )
		return false;

	if ( tidy_now.keys.empty ( ) || tidy_now.size != on->size ) {
		error.add ( "nothing fits: copy keyframes first with key_copy, from a property with the same number of values" );

		return false;
	}

	double at = base::json_number ( args, "time", in->time );
	double first = tidy_now.keys [ 0 ].time;

	for ( const comp::keyframe& each : tidy_now.keys ) {
		comp::keyframe& made = comp::property_set_key ( *on, at + each.time - first, each.value );
		double time = made.time;

		made = each;
		made.time = time;
	}

	base::json_put ( result, "pasted", static_cast < double > ( tidy_now.keys.count ( ) ) );
	base::json_put ( result, "keys", static_cast < double > ( on->keys.count ( ) ) );

	return true;
}

bool actions::key_snap ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;
	int32_t moved = 0;

	if ( !found )
		return false;

	for ( comp::property& each : found->properties ) {
		for ( comp::keyframe& key : each.keys ) {
			double snapped = static_cast < double > ( static_cast < int64_t > ( key.time * in->rate + ( key.time < 0.0 ? -0.5 : 0.5 ) ) ) / in->rate;

			moved += snapped != key.time ? 1 : 0;
			key.time = snapped;
		}
	}

	base::json_put ( result, "layer", found->name.get ( ) );
	base::json_put ( result, "moved", static_cast < double > ( moved ) );

	return true;
}

bool actions::key_wiggle ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	comp::property* on = args_property ( args, error, in );

	if ( !on )
		return false;

	double amount = base::json_number ( args, "amount", 20.0 );
	double often = base::json_number ( args, "per_second", 4.0 );
	double from = base::json_number ( args, "from", 0.0 );
	double to = base::json_number ( args, "to", in->duration );
	uint32_t seed = static_cast < uint32_t > ( base::json_number ( args, "seed", 1.0 ) );
	base::list < comp::keyframe > made;

	if ( often < 0.1 || often > 60.0 || to <= from || from < 0.0 || ( to - from ) * often > 5000.0 ) {
		error.add ( "per_second must be 0.1 to 60, 'to' after 'from', and no more than 5000 keyframes in all" );

		return false;
	}

	for ( int32_t i = 0; from + static_cast < double > ( i ) / often <= to + 0.0001; i++ ) {
		comp::keyframe& key = made.emplace ( );

		key.time = from + static_cast < double > ( i ) / often;
		comp::property_at ( *on, key.time, key.value );

		for ( int32_t c = 0; c < on->size; c++ )
			key.value [ c ] += tidy_chance ( seed + static_cast < uint32_t > ( c ) * 977u, static_cast < uint32_t > ( i ) ) * static_cast < float > ( amount );
	}

	for ( const comp::keyframe& key : made )
		comp::property_set_key ( *on, key.time, key.value );

	base::json_put ( result, "property", on->name.get ( ) );
	base::json_put ( result, "added", static_cast < double > ( made.count ( ) ) );
	base::json_put ( result, "keys", static_cast < double > ( on->keys.count ( ) ) );

	return true;
}

bool actions::key_repeat ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	comp::property* on = args_property ( args, error, in );

	if ( !on )
		return false;

	int32_t times = static_cast < int32_t > ( base::json_number ( args, "times", 2.0 ) );
	base::list < comp::keyframe > pattern = on->keys;

	if ( pattern.count ( ) < 2 || times < 1 || times > 500 ) {
		error.add ( "repeating needs at least two keyframes on the property, and times from 1 to 500" );

		return false;
	}

	double length = pattern.back ( ).time - pattern [ 0 ].time;

	for ( int32_t round = 1; round <= times; round++ ) {
		for ( int32_t i = 1; i < pattern.count ( ); i++ ) {
			comp::keyframe& made = comp::property_set_key ( *on, pattern [ i ].time + length * round, pattern [ i ].value );
			double time = made.time;

			made = pattern [ i ];
			made.time = time;
		}
	}

	base::json_put ( result, "property", on->name.get ( ) );
	base::json_put ( result, "keys", static_cast < double > ( on->keys.count ( ) ) );
	base::json_put ( result, "ends_at", pattern.back ( ).time + length * times );

	return true;
}

bool actions::expression_bake ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	comp::property* on = args_property ( args, error, in );

	if ( !on )
		return false;

	comp::layer* owner = args_layer ( *in, args, error );
	base::list < comp::keyframe > made;

	if ( !owner || on->expression.empty ( ) ) {
		error.add ( "'" ).add ( on->name.get ( ) ).add ( "' has no expression to bake" );

		return false;
	}

	int32_t first = static_cast < int32_t > ( base::most ( owner->in_point, 0.0 ) * in->rate + 0.5 );
	int32_t last = static_cast < int32_t > ( base::least ( owner->out_point, in->duration ) * in->rate + 0.5 );

	if ( last - first > 20000 ) {
		error.add ( "that would make more than 20000 keyframes; shorten the layer first" );

		return false;
	}

	for ( int32_t frame = first; frame <= last; frame++ ) {
		comp::keyframe& key = made.emplace ( );

		key.time = static_cast < double > ( frame ) / in->rate;
		anim::property_value ( *in, *owner, *on, key.time, key.value );
	}

	on->expression = base::text ( );
	on->keys = made;
	base::json_put ( result, "property", on->name.get ( ) );
	base::json_put ( result, "keys", static_cast < double > ( made.count ( ) ) );

	return true;
}

bool actions::marker_move ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );

	if ( !in )
		return false;

	double from = base::json_number ( args, "from", in->time );
	double to = base::json_number ( args, "to", -1.0 );
	int32_t found = -1;

	for ( int32_t i = 0; i < in->markers.count ( ); i++ )
		if ( base::absolute ( static_cast < float > ( in->markers [ i ].time - from ) ) < static_cast < float > ( 0.5 / in->rate ) )
			found = i;

	if ( found < 0 || to < 0.0 || to > in->duration ) {
		error.add ( "there must be a marker at 'from', and 'to' must lie inside the composition" );

		return false;
	}

	in->markers [ found ].time = to;

	for ( int32_t i = 0; i < in->markers.count ( ); i++ ) {
		for ( int32_t k = i + 1; k < in->markers.count ( ); k++ ) {
			if ( in->markers [ k ].time >= in->markers [ i ].time )
				continue;

			double time = in->markers [ i ].time;
			base::text words = in->markers [ i ].words;

			in->markers [ i ].time = in->markers [ k ].time;
			in->markers [ i ].words = in->markers [ k ].words;
			in->markers [ k ].time = time;
			in->markers [ k ].words = words;
		}
	}

	base::json_put ( result, "moved_to", to );
	base::json_put ( result, "markers", static_cast < double > ( in->markers.count ( ) ) );

	return true;
}

bool actions::comp_work_area ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );

	if ( !in )
		return false;

	if ( base::json_flag ( args, "clear", false ) ) {
		in->work_from = 0.0;
		in->work_to = -1.0;
	} else {
		double from = base::json_number ( args, "from", comp::composition_work_start ( *in ) );
		double to = base::json_number ( args, "to", comp::composition_work_end ( *in ) );

		if ( from < 0.0 || to > in->duration + 0.0001 || to - from < 0.5 / in->rate ) {
			error.add ( "the work area must lie inside the composition and last at least a frame" );

			return false;
		}

		in->work_from = from;
		in->work_to = to;
	}

	base::json_put ( result, "from", comp::composition_work_start ( *in ) );
	base::json_put ( result, "to", comp::composition_work_end ( *in ) );
	base::json_put ( result, "whole", in->work_to <= in->work_from );

	return true;
}

void actions::tidy_actions_add ( ) {
	action& work = registry_add ( "comp_work_area", "Set work area", "Composition", "Limits playback and new renders to a stretch of the composition, or clears it so they cover the whole length.", comp_work_area, true );

	with_text ( work, "comp", false, "Composition name; the open one when left out" );
	with_number ( work, "from", false, "Start in seconds; the current start when left out" );
	with_number ( work, "to", false, "End in seconds; the current end when left out" );
	with_flag ( work, "clear", false, "true clears the work area" );

	action& rename = registry_add ( "layer_rename", "Rename layer", "Layer", "Gives a layer a new name.", layer_rename, true );

	with_text ( rename, "comp", false, "Composition name; the open one when left out" );
	with_text ( rename, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( rename, "name", true, "The new name" );

	action& align = registry_add ( "layer_align", "Align to frame", "Layer", "Moves a layer against an edge of the frame, or to its center line.", layer_align, true );

	with_text ( align, "comp", false, "Composition name; the open one when left out" );
	with_text ( align, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( align, "edge", false, "left, right, top, bottom, center (across) or middle (up and down); center when left out" );

	action& spread = registry_add ( "layer_distribute", "Distribute layers", "Layer", "Spaces the visible layers evenly between the two outermost ones.", layer_distribute, true );

	with_text ( spread, "comp", false, "Composition name; the open one when left out" );
	with_text ( spread, "axis", false, "across or down; across when left out" );

	action& only = registry_add ( "layer_solo_only", "Solo this layer only", "Layer", "Shows one layer alone; run it again to bring the others back.", layer_solo_only, true );

	with_text ( only, "comp", false, "Composition name; the open one when left out" );
	with_text ( only, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	action& guide = registry_add ( "layer_guide", "Guide layer", "Layer", "Marks a layer as a guide, or clears the mark: it shows while you work but is left out of renders and of compositions that nest this one.", layer_guide, true );

	with_text ( guide, "comp", false, "Composition name; the open one when left out" );
	with_text ( guide, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_flag ( guide, "on", false, "true or false; switches when left out" );
	with_text ( registry_add ( "layer_unlock_all", "Unlock all layers", "Layer", "Unlocks every layer in the composition.", layer_unlock_all, true ), "comp", false, "Composition name; the open one when left out" );
	with_text ( registry_add ( "layer_show_all", "Show all layers", "Layer", "Turns every layer on and clears every solo.", layer_show_all, true ), "comp", false, "Composition name; the open one when left out" );

	action& flip = registry_add ( "layer_flip", "Flip layer", "Layer", "Mirrors a layer left to right, or top to bottom.", layer_flip, true );

	with_text ( flip, "comp", false, "Composition name; the open one when left out" );
	with_text ( flip, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( flip, "axis", false, "across or down; across when left out" );

	action& reset = registry_add ( "layer_reset", "Reset transform", "Layer", "Puts a layer back in the middle at full size, upright and solid, and removes the keyframes on those properties.", layer_reset, true );

	with_text ( reset, "comp", false, "Composition name; the open one when left out" );
	with_text ( reset, "layer", false, "Layer name or its number from the top; the selected layer when left out" );

	action& fill = registry_add ( "layer_fill_time", "Stretch to composition length", "Layer", "Makes a layer start at the beginning of the composition and end at its end.", layer_fill_time, true );

	with_text ( fill, "comp", false, "Composition name; the open one when left out" );
	with_text ( fill, "layer", false, "Layer name or its number from the top; the selected layer when left out" );

	action& step = registry_add ( "layer_select_step", "Select next layer", "Layer", "Moves the selection to the layer below or above.", layer_select_step, false );

	with_text ( step, "comp", false, "Composition name; the open one when left out" );
	with_text ( step, "to", false, "next (the layer below) or previous; next when left out" );
	with_text ( registry_add ( "layer_reverse_order", "Reverse layer order", "Layer", "Turns the stack of layers upside down.", layer_reverse_order, true ), "comp", false, "Composition name; the open one when left out" );
	with_text ( registry_add ( "comp_fit", "Trim composition to layers", "Composition", "Sets the composition's length to where its last layer ends.", comp_fit, true ), "comp", false, "Composition name; the open one when left out" );

	action& trim = registry_add ( "comp_trim", "Trim composition to range", "Composition", "Keeps only a stretch of time: everything moves so the range starts at zero, and layers outside it are removed.", comp_trim, true );

	with_text ( trim, "comp", false, "Composition name; the open one when left out" );
	with_number ( trim, "from", false, "Start of the range in seconds; 0 when left out" );
	with_number ( trim, "to", false, "End of the range in seconds; the composition's end when left out" );

	action& resize = registry_add ( "comp_resize", "Resize composition", "Composition", "Changes the frame size and keeps every layer where it was relative to the center.", comp_resize, true );

	with_text ( resize, "comp", false, "Composition name; the open one when left out" );
	with_number ( resize, "width", false, "New width in pixels" );
	with_number ( resize, "height", false, "New height in pixels" );

	action& copy = registry_add ( "key_copy", "Copy keyframes", "Animation", "Copies every keyframe of a property so it can be pasted elsewhere.", key_copy, false );

	with_text ( copy, "comp", false, "Composition name; the open one when left out" );
	with_text ( copy, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( copy, "property", true, "Property name, such as position" );

	action& paste = registry_add ( "key_paste", "Paste keyframes", "Animation", "Pastes the copied keyframes onto a property, starting at a time.", key_paste, true );

	with_text ( paste, "comp", false, "Composition name; the open one when left out" );
	with_text ( paste, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( paste, "property", true, "Property name, such as position" );
	with_number ( paste, "time", false, "Where the first keyframe lands, in seconds; the playhead when left out" );

	action& snap = registry_add ( "key_snap", "Snap keyframes to frames", "Animation", "Moves every keyframe of a layer onto the nearest whole frame.", key_snap, true );

	with_text ( snap, "comp", false, "Composition name; the open one when left out" );
	with_text ( snap, "layer", false, "Layer name or its number from the top; the selected layer when left out" );

	action& wiggle = registry_add ( "key_wiggle", "Wiggle with keyframes", "Animation", "Adds keyframes that jitter a property around its current path.", key_wiggle, true );

	with_text ( wiggle, "comp", false, "Composition name; the open one when left out" );
	with_text ( wiggle, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( wiggle, "property", true, "Property name, such as position" );
	with_number ( wiggle, "amount", false, "Largest jitter, in the property's own units; 20 when left out" );
	with_number ( wiggle, "per_second", false, "Keyframes per second; 4 when left out" );
	with_number ( wiggle, "from", false, "Start time in seconds" );
	with_number ( wiggle, "to", false, "End time in seconds" );
	with_number ( wiggle, "seed", false, "Picks a different jitter" );

	action& repeat = registry_add ( "key_repeat", "Repeat keyframes", "Animation", "Repeats a property's keyframes end to end, to loop a move.", key_repeat, true );

	with_text ( repeat, "comp", false, "Composition name; the open one when left out" );
	with_text ( repeat, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( repeat, "property", true, "Property name, such as position" );
	with_number ( repeat, "times", false, "How many more times to play the pattern; 2 when left out" );

	action& bake = registry_add ( "expression_bake", "Bake expression to keyframes", "Animation", "Replaces a property's expression with one keyframe per frame holding what it worked out.", expression_bake, true );

	with_text ( bake, "comp", false, "Composition name; the open one when left out" );
	with_text ( bake, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( bake, "property", true, "Property name, such as position" );

	action& shift = registry_add ( "marker_move", "Move marker", "Composition", "Moves a marker from one time to another.", marker_move, true );

	with_text ( shift, "comp", false, "Composition name; the open one when left out" );
	with_number ( shift, "from", false, "Time of the marker; the playhead when left out" );
	with_number ( shift, "to", true, "Where it goes, in seconds" );
}