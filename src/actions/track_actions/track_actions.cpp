#include "actions/track_actions/track_actions.h"
#include "actions/layer_actions/layer_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "comp/compose/compose.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void actions::track_light ( const draw::canvas& frame, base::list < float >& out ) {
	out.resize ( frame.width * frame.height );

	for ( int32_t i = 0; i < frame.width * frame.height; i++ )
		out [ i ] = base::root ( base::most ( frame.rgba [ i * 4 ] * 0.2126f + frame.rgba [ i * 4 + 1 ] * 0.7152f + frame.rgba [ i * 4 + 2 ] * 0.0722f, 0.0f ) );
}

float actions::track_match ( const base::list < float >& before, const base::list < float >& after, int32_t width, int32_t height, float from_x, float from_y, int32_t reach, int32_t search, float& to_x, float& to_y ) {
	return track_match_near ( before, after, width, height, from_x, from_y, from_x, from_y, reach, search, to_x, to_y );
}

float actions::track_match_near ( const base::list < float >& before, const base::list < float >& after, int32_t width, int32_t height, float from_x, float from_y, float guess_x, float guess_y, int32_t reach, int32_t search, float& to_x, float& to_y ) {
	int32_t center_x = static_cast < int32_t > ( from_x + 0.5f );
	int32_t center_y = static_cast < int32_t > ( from_y + 0.5f );
	int32_t offset_x = static_cast < int32_t > ( guess_x + 0.5f ) - center_x;
	int32_t offset_y = static_cast < int32_t > ( guess_y + 0.5f ) - center_y;
	int32_t span = search * 2 + 1;
	base::list < float > scores;
	float best = 1.0e30f;
	float worst = 0.0f;
	int32_t best_x = 0;
	int32_t best_y = 0;
	float spread = 0.0f;
	float middle = 0.0f;
	int32_t count = 0;

	scores.resize ( span * span );

	for ( int32_t v = -reach; v <= reach; v++ )
		for ( int32_t h = -reach; h <= reach; h++ ) {
			int32_t x = base::clamp ( center_x + h, 0, width - 1 );
			int32_t y = base::clamp ( center_y + v, 0, height - 1 );

			middle += before [ y * width + x ];
			count++;
		}

	middle /= static_cast < float > ( count );

	for ( int32_t v = -reach; v <= reach; v++ )
		for ( int32_t h = -reach; h <= reach; h++ ) {
			int32_t x = base::clamp ( center_x + h, 0, width - 1 );
			int32_t y = base::clamp ( center_y + v, 0, height - 1 );

			spread += base::absolute ( before [ y * width + x ] - middle );
		}

	for ( int32_t dy = -search; dy <= search; dy++ )
		for ( int32_t dx = -search; dx <= search; dx++ ) {
			float sum = 0.0f;

			for ( int32_t v = -reach; v <= reach; v++ )
				for ( int32_t h = -reach; h <= reach; h++ ) {
					int32_t x = base::clamp ( center_x + h, 0, width - 1 );
					int32_t y = base::clamp ( center_y + v, 0, height - 1 );
					int32_t x2 = base::clamp ( center_x + h + dx + offset_x, 0, width - 1 );
					int32_t y2 = base::clamp ( center_y + v + dy + offset_y, 0, height - 1 );

					sum += base::absolute ( before [ y * width + x ] - after [ y2 * width + x2 ] );
				}

			scores [ ( dy + search ) * span + dx + search ] = sum;
			worst = base::most ( worst, sum );

			if ( sum < best || ( sum == best && dx * dx + dy * dy < best_x * best_x + best_y * best_y ) ) {
				best = sum;
				best_x = dx;
				best_y = dy;
			}
		}

	float fine_x = 0.0f;
	float fine_y = 0.0f;

	if ( best_x > -search && best_x < search ) {
		float left = scores [ ( best_y + search ) * span + best_x + search - 1 ];
		float right = scores [ ( best_y + search ) * span + best_x + search + 1 ];
		float bend = left + right - 2.0f * best;

		if ( bend > 0.00001f && left < 1.0e29f && right < 1.0e29f )
			fine_x = base::clamp ( ( left - right ) / ( 2.0f * bend ), -0.5f, 0.5f );
	}

	if ( best_y > -search && best_y < search ) {
		float above = scores [ ( best_y + search - 1 ) * span + best_x + search ];
		float below = scores [ ( best_y + search + 1 ) * span + best_x + search ];
		float bend = above + below - 2.0f * best;

		if ( bend > 0.00001f && above < 1.0e29f && below < 1.0e29f )
			fine_y = base::clamp ( ( above - below ) / ( 2.0f * bend ), -0.5f, 0.5f );
	}

	to_x = from_x + static_cast < float > ( best_x + offset_x ) + fine_x;
	to_y = from_y + static_cast < float > ( best_y + offset_y ) + fine_y;

	return spread > 0.0001f ? base::clamp ( 1.0f - best / spread, 0.0f, 1.0f ) : 0.0f;
}

bool actions::track_point ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );

	if ( !in )
		return false;

	const char* direction = base::json_text ( args, "direction", "forward" );
	bool back = base::equal ( direction, "backward" );

	if ( !back && !base::equal ( direction, "forward" ) ) {
		error.add ( "direction must be forward or backward" );

		return false;
	}

	double from = base::json_number ( args, "from", in->time );
	double to = base::json_number ( args, "to", back ? 0.0 : in->duration );
	float x = static_cast < float > ( base::json_number ( args, "x", static_cast < double > ( in->width ) * 0.5 ) );
	float y = static_cast < float > ( base::json_number ( args, "y", static_cast < double > ( in->height ) * 0.5 ) );
	int32_t reach = static_cast < int32_t > ( base::json_number ( args, "size", 24.0 ) ) / 2;
	int32_t search = static_cast < int32_t > ( base::json_number ( args, "search", 32.0 ) );
	base::writer made_name;
	int32_t tracks = 1;

	if ( from < 0.0 || to < 0.0 || from > in->duration + 0.0001 || to > in->duration + 0.0001 || ( back ? to >= from : to <= from ) || x < 0.0f || y < 0.0f || x >= static_cast < float > ( in->width ) || y >= static_cast < float > ( in->height ) || reach < 2 || reach > 128 || search < 1 || search > 256 ) {
		error.add ( "the point must lie inside the frame, 'to' after 'from' (before it when tracking backward) inside the composition, size 4 to 256 and search 1 to 256 pixels" );

		return false;
	}

	for ( const comp::layer& each : in->layers )
		tracks += each.kind == comp::layer_kind::EMPTY && base::starts ( each.name.get ( ), "Track " ) ? 1 : 0;

	made_name.add ( "Track " ).number ( tracks );

	const char* name = base::json_text ( args, "name", made_name.get ( ) );
	int32_t first = static_cast < int32_t > ( from * in->rate + 0.5 );
	int32_t last = base::least ( static_cast < int32_t > ( to * in->rate + 0.5 ), static_cast < int32_t > ( in->duration * in->rate - 0.0001 ) );
	int32_t step = back ? -1 : 1;
	comp::layer target = comp::layer_make ( comp::layer_kind::EMPTY, name, 100.0f, 100.0f, in->duration );
	comp::property* path = comp::layer_property ( target, "position" );
	draw::canvas frame;
	base::list < float > before;
	base::list < float > after;
	float sure = 0.0f;
	float least_sure = 1.0f;
	int32_t steps = 0;
	float place [ 4 ] = { x, y, 0.0f, 0.0f };
	float second [ 2 ] = { static_cast < float > ( base::json_number ( args, "x2", -1.0 ) ), static_cast < float > ( base::json_number ( args, "y2", -1.0 ) ) };
	bool pair = second [ 0 ] >= 0.0f && second [ 1 ] >= 0.0f;
	float reach_x = second [ 0 ] - x;
	float reach_y = second [ 1 ] - y;
	float span = base::root ( reach_x * reach_x + reach_y * reach_y );
	float heading = base::angle_of ( reach_y, reach_x );
	comp::property* turn = comp::layer_property ( target, "rotation" );
	comp::property* grow = comp::layer_property ( target, "scale" );

	if ( pair && ( second [ 0 ] >= static_cast < float > ( in->width ) || second [ 1 ] >= static_cast < float > ( in->height ) || span < static_cast < float > ( reach ) ) ) {
		error.add ( "the second point must lie inside the frame and at least half a patch away from the first" );

		return false;
	}

	comp::compose_frame ( *in, static_cast < double > ( first ) / in->rate, frame );
	track_light ( frame, before );
	comp::property_set_key ( *path, static_cast < double > ( first ) / in->rate, place );

	if ( pair ) {
		float level [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		float size [ 4 ] = { 100.0f, 100.0f, 100.0f, 0.0f };

		comp::property_set_key ( *turn, static_cast < double > ( first ) / in->rate, level );
		comp::property_set_key ( *grow, static_cast < double > ( first ) / in->rate, size );
	}

	for ( int32_t at = first + step; ( back ? at >= last && at >= 0 : at <= last ) && static_cast < double > ( at ) / in->rate <= in->duration; at += step ) {
		float next_x = place [ 0 ];
		float next_y = place [ 1 ];

		comp::compose_frame ( *in, static_cast < double > ( at ) / in->rate, frame );
		track_light ( frame, after );

		float match = track_match ( before, after, frame.width, frame.height, place [ 0 ], place [ 1 ], reach, search, next_x, next_y );

		place [ 0 ] = base::clamp ( next_x, 0.0f, static_cast < float > ( in->width - 1 ) );
		place [ 1 ] = base::clamp ( next_y, 0.0f, static_cast < float > ( in->height - 1 ) );
		comp::property_set_key ( *path, static_cast < double > ( at ) / in->rate, place );

		if ( pair ) {
			float other_x = second [ 0 ];
			float other_y = second [ 1 ];

			match = base::least ( match, track_match ( before, after, frame.width, frame.height, second [ 0 ], second [ 1 ], reach, search, other_x, other_y ) );
			second [ 0 ] = base::clamp ( other_x, 0.0f, static_cast < float > ( in->width - 1 ) );
			second [ 1 ] = base::clamp ( other_y, 0.0f, static_cast < float > ( in->height - 1 ) );

			float dx = second [ 0 ] - place [ 0 ];
			float dy = second [ 1 ] - place [ 1 ];
			float angle = ( base::angle_of ( dy, dx ) - heading ) * 180.0f / base::pi;
			float level [ 4 ] = { angle - 360.0f * base::round ( angle / 360.0f ), 0.0f, 0.0f, 0.0f };
			float ratio = base::root ( dx * dx + dy * dy ) / span * 100.0f;
			float size [ 4 ] = { ratio, ratio, 100.0f, 0.0f };

			comp::property_set_key ( *turn, static_cast < double > ( at ) / in->rate, level );
			comp::property_set_key ( *grow, static_cast < double > ( at ) / in->rate, size );
		}

		sure += match;
		least_sure = base::least ( least_sure, match );
		steps++;
		before = static_cast < base::list < float >&& > ( after );
	}

	comp::property turned = *turn;
	comp::property grown = *grow;

	in = args_comp ( args, error );

	comp::layer& put = layer_put_top ( *in, target );

	*comp::layer_property ( put, "position" ) = *path;
	*comp::layer_property ( put, "rotation" ) = turned;
	*comp::layer_property ( put, "scale" ) = grown;
	describe_layer ( put, 0, result );
	base::json_put ( result, "frames", static_cast < double > ( steps + 1 ) );
	base::json_put ( result, "confidence", static_cast < double > ( steps > 0 ? sure / static_cast < float > ( steps ) : 1.0f ) );
	base::json_put ( result, "weakest", static_cast < double > ( steps > 0 ? least_sure : 1.0f ) );
	args_put_values ( result, "ends_at", place, 2 );

	return true;
}

bool actions::track_stabilize ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;
	const char* key = base::json_text ( args, "track", "" );

	if ( !found )
		return false;

	comp::layer* track = comp::composition_find ( *in, key );
	const comp::property* path = track ? comp::layer_property ( *track, "position" ) : nullptr;

	if ( !path || path->keys.count ( ) < 2 || track == found ) {
		error.add ( "no track '" ).add ( key ).add ( "' with motion; make one with track_point" );

		return false;
	}

	comp::property* position = comp::layer_property ( *found, "position" );
	comp::property moved = *position;
	float start [ 4 ] = { };
	const comp::property* turn = comp::layer_property ( *track, "rotation" );
	const comp::property* grow = comp::layer_property ( *track, "scale" );

	if ( turn && grow && turn->keys.count ( ) >= 2 ) {
		comp::property* anchor = comp::layer_property ( *found, "anchor" );
		comp::property* spin = comp::layer_property ( *found, "rotation" );
		comp::property* size = comp::layer_property ( *found, "scale" );
		float rest_place [ 4 ] = { };
		float rest_anchor [ 4 ] = { };
		comp::property new_anchor = *anchor;
		comp::property new_spin = *spin;
		comp::property new_size = *size;

		comp::property_at ( *position, path->keys [ 0 ].time, rest_place );
		comp::property_at ( *anchor, path->keys [ 0 ].time, rest_anchor );
		new_anchor.keys.clear ( );
		new_spin.keys.clear ( );
		new_size.keys.clear ( );

		for ( const comp::keyframe& each : path->keys ) {
			float pin [ 4 ] = { each.value [ 0 ] - rest_place [ 0 ] + rest_anchor [ 0 ], each.value [ 1 ] - rest_place [ 1 ] + rest_anchor [ 1 ], rest_anchor [ 2 ], 0.0f };
			float angle [ 4 ] = { };
			float ratio [ 4 ] = { };

			comp::property_at ( *turn, each.time, angle );
			comp::property_at ( *grow, each.time, ratio );

			float back [ 4 ] = { -angle [ 0 ], 0.0f, 0.0f, 0.0f };
			float undo = ratio [ 0 ] > 0.001f ? 10000.0f / ratio [ 0 ] : 100.0f;
			float shrink [ 4 ] = { undo, undo, 100.0f, 0.0f };

			comp::property_set_key ( new_anchor, each.time, pin );
			comp::property_set_key ( new_spin, each.time, back );
			comp::property_set_key ( new_size, each.time, shrink );
		}

		*anchor = new_anchor;
		*spin = new_spin;
		*size = new_size;
		moved.keys.clear ( );

		for ( const comp::keyframe& each : path->keys ) {
			float hold [ 4 ] = { path->keys [ 0 ].value [ 0 ], path->keys [ 0 ].value [ 1 ], rest_place [ 2 ], 0.0f };

			comp::property_set_key ( moved, each.time, hold );
		}

		*position = moved;
		base::json_put ( result, "layer", found->name.get ( ) );
		base::json_put ( result, "keys", static_cast < double > ( position->keys.count ( ) ) );
		base::json_put ( result, "rotation", true );

		return true;
	}

	moved.keys.clear ( );
	comp::property_at ( *position, path->keys [ 0 ].time, start );

	for ( const comp::keyframe& each : path->keys ) {
		float own [ 4 ] = { };

		comp::property_at ( *position, each.time, own );
		own [ 0 ] += path->keys [ 0 ].value [ 0 ] - each.value [ 0 ];
		own [ 1 ] += path->keys [ 0 ].value [ 1 ] - each.value [ 1 ];
		comp::property_set_key ( moved, each.time, own );
	}

	*position = moved;
	base::json_put ( result, "layer", found->name.get ( ) );
	base::json_put ( result, "keys", static_cast < double > ( position->keys.count ( ) ) );

	return true;
}

bool actions::track_attach ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;
	const char* key = base::json_text ( args, "track", "" );

	if ( !found )
		return false;

	comp::layer* track = comp::composition_find ( *in, key );
	const comp::property* path = track ? comp::layer_property ( *track, "position" ) : nullptr;

	if ( !path || path->keys.empty ( ) || track == found ) {
		error.add ( "no track '" ).add ( key ).add ( "'; make one with track_point" );

		return false;
	}

	comp::property* position = comp::layer_property ( *found, "position" );
	float own [ 4 ] = { };
	float anchor [ 4 ] = { };

	comp::property_at ( *position, path->keys [ 0 ].time, own );
	comp::property_at ( *comp::layer_property ( *track, "anchor" ), 0.0, anchor );
	own [ 0 ] += anchor [ 0 ] - path->keys [ 0 ].value [ 0 ];
	own [ 1 ] += anchor [ 1 ] - path->keys [ 0 ].value [ 1 ];
	position->keys.clear ( );
	comp::property_set ( *position, own );
	found->parent = track->id;
	base::json_put ( result, "layer", found->name.get ( ) );
	base::json_put ( result, "follows", track->name.get ( ) );

	return true;
}

void actions::track_actions_add ( ) {
	action& point = registry_add ( "track_point", "Track point", "Animation", "Follows a spot in the picture from frame to frame and records its path on a new null layer.", track_point, true );

	with_text ( point, "comp", false, "Composition name; the open one when left out" );
	with_number ( point, "x", false, "Starting point across, in pixels; the center when left out" );
	with_number ( point, "y", false, "Starting point down, in pixels" );
	with_number ( point, "from", false, "Start time in seconds; the playhead when left out" );
	with_number ( point, "to", false, "End time in seconds; the end of the composition when left out, or its start when tracking backward" );
	with_text ( point, "direction", false, "forward (later frames) or backward (earlier frames); forward when left out" );
	with_number ( point, "size", false, "Size of the patch to follow, in pixels; 24 when left out" );
	with_number ( point, "search", false, "How far the spot may move between frames, in pixels; 32 when left out" );
	with_number ( point, "x2", false, "A second spot across, to track rotation and scale as well" );
	with_number ( point, "y2", false, "The second spot down" );
	with_text ( point, "name", false, "Name for the track layer" );

	action& steady = registry_add ( "track_stabilize", "Stabilize with track", "Animation", "Moves a layer against a tracked path so the tracked spot stays still.", track_stabilize, true );

	with_text ( steady, "comp", false, "Composition name; the open one when left out" );
	with_text ( steady, "layer", false, "Layer to steady; the selected layer when left out" );
	with_text ( steady, "track", true, "Track layer made by track_point" );

	action& attach = registry_add ( "track_attach", "Attach to track", "Animation", "Makes a layer follow a tracked path while keeping where it sits on the first tracked frame.", track_attach, true );

	with_text ( attach, "comp", false, "Composition name; the open one when left out" );
	with_text ( attach, "layer", false, "Layer that should follow; the selected layer when left out" );
	with_text ( attach, "track", true, "Track layer made by track_point" );
}