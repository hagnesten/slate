#include "actions/assist_actions/assist_actions.h"
#include "actions/property_actions/property_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool actions::key_smooth ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	comp::property* on = args_property ( args, error, in );

	if ( !on )
		return false;

	double strength = base::json_number ( args, "strength", 0.5 );
	int32_t passes = static_cast < int32_t > ( base::json_number ( args, "passes", 1.0 ) );
	double tolerance = base::json_number ( args, "tolerance", 0.0 );
	int32_t before = on->keys.count ( );

	if ( before < 3 || strength < 0.0 || strength > 1.0 || passes < 1 || passes > 50 || tolerance < 0.0 ) {
		error.add ( before < 3 ? "smoothing needs at least three keyframes on the property" : "strength must be 0 to 1, passes 1 to 50 and tolerance 0 or more" );

		return false;
	}

	for ( int32_t pass = 0; pass < passes; pass++ ) {
		base::list < comp::keyframe > was = on->keys;

		for ( int32_t i = 1; i + 1 < was.count ( ); i++ ) {
			double span = was [ i + 1 ].time - was [ i - 1 ].time;
			float along = span > 0.0 ? static_cast < float > ( ( was [ i ].time - was [ i - 1 ].time ) / span ) : 0.5f;

			for ( int32_t c = 0; c < on->size; c++ ) {
				float line = was [ i - 1 ].value [ c ] + ( was [ i + 1 ].value [ c ] - was [ i - 1 ].value [ c ] ) * along;

				on->keys [ i ].value [ c ] = was [ i ].value [ c ] + ( line - was [ i ].value [ c ] ) * static_cast < float > ( strength );
			}
		}
	}

	int32_t i = 1;

	while ( tolerance > 0.0 && i + 1 < on->keys.count ( ) ) {
		const comp::keyframe& early = on->keys [ i - 1 ];
		const comp::keyframe& late = on->keys [ i + 1 ];
		double span = late.time - early.time;
		float along = span > 0.0 ? static_cast < float > ( ( on->keys [ i ].time - early.time ) / span ) : 0.5f;
		bool near = true;

		for ( int32_t c = 0; c < on->size; c++ )
			if ( base::absolute ( early.value [ c ] + ( late.value [ c ] - early.value [ c ] ) * along - on->keys [ i ].value [ c ] ) > static_cast < float > ( tolerance ) )
				near = false;

		if ( near )
			on->keys.remove_at ( i );
		else
			i++;
	}

	base::json_put ( result, "property", on->name.get ( ) );
	base::json_put ( result, "keys_before", static_cast < double > ( before ) );
	base::json_put ( result, "keys", static_cast < double > ( on->keys.count ( ) ) );

	return true;
}

bool actions::key_exponential ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	comp::property* on = args_property ( args, error, in );

	if ( !on )
		return false;

	if ( on->keys.count ( ) < 2 ) {
		error.add ( "exponential scale needs at least two keyframes on the property" );

		return false;
	}

	comp::keyframe first = on->keys [ 0 ];
	comp::keyframe last = on->keys.back ( );

	for ( int32_t c = 0; c < on->size; c++ ) {
		if ( first.value [ c ] <= 0.0f || last.value [ c ] <= 0.0f ) {
			error.add ( "exponential scale needs the first and last keyframes above zero" );

			return false;
		}
	}

	int32_t from = static_cast < int32_t > ( first.time * in->rate + 0.5 );
	int32_t to = static_cast < int32_t > ( last.time * in->rate + 0.5 );

	if ( to - from < 2 || to - from > 20000 ) {
		error.add ( "the keyframes must lie 2 to 20000 frames apart" );

		return false;
	}

	base::list < comp::keyframe > made;

	for ( int32_t frame = from; frame <= to; frame++ ) {
		comp::keyframe& key = made.emplace ( );
		double time = frame == from ? first.time : frame == to ? last.time : static_cast < double > ( frame ) / in->rate;
		float along = static_cast < float > ( ( time - first.time ) / ( last.time - first.time ) );

		key = first;
		key.time = time;
		key.mode_in = comp::key_mode::LINEAR;
		key.mode_out = comp::key_mode::LINEAR;

		for ( int32_t c = 0; c < on->size; c++ )
			key.value [ c ] = frame == to ? last.value [ c ] : first.value [ c ] * base::power ( last.value [ c ] / first.value [ c ], along );
	}

	made [ 0 ].mode_in = first.mode_in;
	made.back ( ).mode_out = last.mode_out;
	on->keys = made;
	base::json_put ( result, "property", on->name.get ( ) );
	base::json_put ( result, "keys", static_cast < double > ( made.count ( ) ) );

	return true;
}

bool actions::motion_sketch ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* owner = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !owner )
		return false;

	comp::property* on = comp::layer_property ( *owner, "position" );
	const char* points = base::json_text ( args, "points", "" );
	double start = base::json_number ( args, "start", in->time );
	double speed = base::json_number ( args, "speed", 1.0 );
	base::list < comp::keyframe > made;
	base::list < float > numbers;

	if ( !on || speed < 0.05 || speed > 20.0 || start < 0.0 ) {
		error.add ( "the layer needs a position, speed must be 0.05 to 20 and start 0 or later" );

		return false;
	}

	if ( !args_groups ( points, 3, 5000, numbers ) ) {
		error.add ( "'points' takes up to 5000 x,y,seconds triples separated by semicolons" );

		return false;
	}

	for ( int32_t i = 0; i < numbers.count ( ); i += 3 ) {
		if ( numbers [ i + 2 ] < 0.0f ) {
			error.add ( "the seconds in 'points' cannot be below zero" );

			return false;
		}

		double time = start + static_cast < double > ( numbers [ i + 2 ] ) / speed;

		if ( !made.empty ( ) && time <= made.back ( ).time ) {
			error.add ( "the seconds in 'points' must keep rising" );

			return false;
		}

		comp::keyframe& key = made.emplace ( );

		key.time = time;
		comp::property_at ( *on, time, key.value );
		key.value [ 0 ] = numbers [ i ];
		key.value [ 1 ] = numbers [ i + 1 ];
	}

	if ( made.count ( ) < 2 || made.back ( ).time > in->duration ) {
		error.add ( made.count ( ) < 2 ? "'points' needs at least two x,y,seconds triples" : "the sketch runs past the end of the composition" );

		return false;
	}

	double from = made [ 0 ].time;
	double to = made.back ( ).time;
	int32_t k = 0;

	while ( k < on->keys.count ( ) ) {
		if ( on->keys [ k ].time >= from - 0.000001 && on->keys [ k ].time <= to + 0.000001 )
			on->keys.remove_at ( k );
		else
			k++;
	}

	for ( const comp::keyframe& key : made )
		comp::property_set_key ( *on, key.time, key.value );

	base::json_put ( result, "layer", owner->name.get ( ) );
	base::json_put ( result, "added", static_cast < double > ( made.count ( ) ) );
	base::json_put ( result, "from", from );
	base::json_put ( result, "to", to );

	return true;
}

bool actions::key_rove ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	comp::property* on = args_property ( args, error, in );

	if ( !on )
		return false;

	bool roving = base::json_flag ( args, "on", true );

	if ( on->keys.count ( ) < 3 ) {
		error.add ( "roving needs at least three keyframes: the first and last stay put and the ones between rove" );

		return false;
	}

	for ( int32_t i = 1; i + 1 < on->keys.count ( ); i++ )
		on->keys [ i ].roving = roving;

	int32_t moved = roving ? comp::property_rove ( *on ) : 0;

	base::json_put ( result, "property", on->name.get ( ) );
	base::json_put ( result, "roving", roving );
	base::json_put ( result, "moved", static_cast < double > ( moved ) );

	return true;
}

bool actions::key_shape ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	comp::property* on = args_property ( args, error, in );

	if ( !on )
		return false;

	double time = base::json_number ( args, "time", in->time );
	const char* side = base::json_text ( args, "side", "both" );
	int32_t index = comp::property_key_at ( *on, time );
	bool inward = base::equal ( side, "in" ) || base::equal ( side, "both" );
	bool outward = base::equal ( side, "out" ) || base::equal ( side, "both" );
	double influence = base::json_number ( args, "influence", 33.333 );
	double speed = base::json_number ( args, "speed", 0.0 );

	if ( index < 0 || ( !inward && !outward ) || influence < 0.1 || influence > 100.0 || speed < 0.0 ) {
		error.add ( "there must be a keyframe at 'time', side in, out or both, influence 0.1 to 100 and speed 0 or more" );

		return false;
	}

	comp::keyframe& key = on->keys [ index ];

	if ( inward ) {
		key.mode_in = comp::key_mode::BEZIER;
		key.influence_in = static_cast < float > ( influence );
		key.speed_in = static_cast < float > ( speed );
	}

	if ( outward ) {
		key.mode_out = comp::key_mode::BEZIER;
		key.influence_out = static_cast < float > ( influence );
		key.speed_out = static_cast < float > ( speed );
	}

	base::json_put ( result, "property", on->name.get ( ) );
	base::json_put ( result, "time", key.time );
	base::json_put ( result, "influence", influence );
	base::json_put ( result, "speed", speed );

	return true;
}

void actions::assist_actions_add ( ) {
	action& shape = registry_add ( "key_shape", "Keyframe velocity", "Animation", "Sets a keyframe's Bezier handles: how far each reaches toward the neighboring keyframe and the speed it leaves or arrives with, the same as dragging them in the speed graph.", key_shape, true );

	with_text ( shape, "comp", false, "Composition name; the open one when left out" );
	with_text ( shape, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( shape, "property", true, "Property name, such as position" );
	with_number ( shape, "time", false, "Time of the keyframe; the playhead when left out" );
	with_text ( shape, "side", false, "in, out or both; both when left out" );
	with_number ( shape, "influence", false, "Reach of the handle in percent of the gap to the next keyframe, 0.1 to 100; 33.3 when left out" );
	with_number ( shape, "speed", false, "Speed at the keyframe in the property's units a second; 0 eases to a stop" );

	action& rove = registry_add ( "key_rove", "Rove across time", "Animation", "Lets the keyframes between the first and last move in time so the property changes at an even speed, or pins them again.", key_rove, true );

	with_text ( rove, "comp", false, "Composition name; the open one when left out" );
	with_text ( rove, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( rove, "property", true, "Property name, such as position" );
	with_flag ( rove, "on", false, "true to rove, false to pin them in time again; true when left out" );

	action& smooth = registry_add ( "key_smooth", "Smoother", "Animation", "Eases the bumps out of a run of keyframes, and can drop the ones that no longer change the path.", key_smooth, true );

	with_text ( smooth, "comp", false, "Composition name; the open one when left out" );
	with_text ( smooth, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( smooth, "property", true, "Property name, such as position" );
	with_number ( smooth, "strength", false, "How far each keyframe moves toward its neighbors, 0 to 1; 0.5 when left out" );
	with_number ( smooth, "passes", false, "How many times to smooth, 1 to 50; 1 when left out" );
	with_number ( smooth, "tolerance", false, "Removes keyframes that sit within this distance of the line between their neighbors; 0 keeps them all" );

	action& grow = registry_add ( "key_exponential", "Exponential scale", "Animation", "Turns the move between the first and last keyframes into an even-feeling exponential one, with a keyframe on every frame.", key_exponential, true );

	with_text ( grow, "comp", false, "Composition name; the open one when left out" );
	with_text ( grow, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( grow, "property", true, "Property name, such as scale" );

	action& sketch = registry_add ( "motion_sketch", "Motion sketch", "Animation", "Records a drawn path as position keyframes, replacing the keyframes in the time it covers.", motion_sketch, true );

	with_text ( sketch, "comp", false, "Composition name; the open one when left out" );
	with_text ( sketch, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( sketch, "points", true, "x,y,seconds triples separated by semicolons, seconds counted from the start" );
	with_number ( sketch, "start", false, "Where the sketch begins, in seconds; the playhead when left out" );
	with_number ( sketch, "speed", false, "Playback speed of the sketch; 2 plays it twice as fast; 1 when left out" );
}