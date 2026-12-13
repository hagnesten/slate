#include "actions/plane_actions/plane_actions.h"
#include "actions/solve_actions/solve_actions.h"
#include "actions/track_actions/track_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "comp/compose/compose.h"
#include "comp/solve/solve.h"
#include "fx/catalog/catalog.h"
#include "base/middle/middle.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool actions::plane_inside ( const float* corners, float x, float y ) {
	bool inside = false;

	for ( int32_t i = 0, k = 3; i < 4; k = i++ ) {
		float ax = corners [ i * 2 ];
		float ay = corners [ i * 2 + 1 ];
		float bx = corners [ k * 2 ];
		float by = corners [ k * 2 + 1 ];

		if ( ( ay > y ) != ( by > y ) && x < ( bx - ax ) * ( y - ay ) / ( by - ay ) + ax )
			inside = !inside;
	}

	return inside;
}

bool actions::track_plane ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !on )
		return false;

	base::list < float > given;
	double from = base::json_number ( args, "from", base::most ( on->in_point, 0.0 ) );
	double to = base::json_number ( args, "to", base::least ( on->out_point, in->duration ) );
	const char* target_name = base::json_text ( args, "target", "" );
	int32_t first = static_cast < int32_t > ( from * in->rate + 0.5 );
	int32_t last = base::least ( static_cast < int32_t > ( to * in->rate + 0.5 ), static_cast < int32_t > ( in->duration * in->rate - 0.0001 ) );

	if ( !args_groups ( base::json_text ( args, "corners", "" ), 2, 4, given ) || given.count ( ) != 8 || last - first < 1 || last - first > 3000 ) {
		error.add ( "'corners' takes four x,y corners in composition pixels, clockwise from the top left, and the stretch must hold 2 to 3000 frames" );

		return false;
	}

	comp::layer* target = target_name [ 0 ] ? comp::composition_find ( *in, target_name ) : nullptr;

	if ( target_name [ 0 ] && ( !target || target == on ) ) {
		error.add ( "no other layer '" ).add ( target_name ).add ( "' to pin onto the plane" );

		return false;
	}

	comp::layer plain = *on;
	draw::canvas frame;
	base::list < float > reference;
	base::list < float > light;
	base::list < float > found;
	base::list < float > corners;
	int32_t frames = last - first + 1;

	plain.cutout = comp::roto { };
	comp::layer_picture ( *in, plain, static_cast < double > ( first ) / in->rate, frame, 0, 0 );
	track_light ( frame, reference );
	solve_corners ( reference, frame.width, frame.height, 24, 400, 10.0f, found );

	base::list < float > start;

	for ( int32_t i = 0; i < found.count ( ); i += 2 ) {
		if ( plane_inside ( given.data ( ), found [ i ] + 0.5f, found [ i + 1 ] + 0.5f ) ) {
			start.push ( found [ i ] + 0.5f );
			start.push ( found [ i + 1 ] + 0.5f );
		}

		if ( start.count ( ) >= 160 )
			break;
	}

	int32_t count = start.count ( ) / 2;

	if ( count < 8 ) {
		error.add ( "found only " ).number ( count ).add ( " trackable corners inside the plane; it needs at least 8" );

		return false;
	}

	base::list < float > now = start;
	base::list < uint8_t > alive;

	alive.resize ( count );

	for ( int32_t i = 0; i < count; i++ )
		alive [ i ] = 1;

	corners.resize ( frames * 8 );

	for ( int32_t i = 0; i < 8; i++ )
		corners [ i ] = given [ i ];

	float worst = 0.0f;

	for ( int32_t f = 1; f < frames; f++ ) {
		comp::layer_picture ( *in, plain, static_cast < double > ( first + f ) / in->rate, frame, 0, 0 );
		track_light ( frame, light );

		for ( int32_t p = 0; p < count; p++ ) {
			float next_x = now [ p * 2 ];
			float next_y = now [ p * 2 + 1 ];

			if ( !alive [ p ] )
				continue;

			float sure = track_match_near ( reference, light, frame.width, frame.height, start [ p * 2 ] - 0.5f, start [ p * 2 + 1 ] - 0.5f, now [ p * 2 ] - 0.5f, now [ p * 2 + 1 ] - 0.5f, 8, 12, next_x, next_y );

			now [ p * 2 ] = next_x + 0.5f;
			now [ p * 2 + 1 ] = next_y + 0.5f;
			alive [ p ] = sure > 0.5f ? 1 : 0;
		}

		double h [ 9 ];
		base::list < uint8_t > used = alive;

		for ( int32_t pass = 0; pass < 2; pass++ ) {
			if ( !comp::solve_homography ( start.data ( ), now.data ( ), used.data ( ), count, h ) ) {
				error.add ( "lost the plane at " ).fixed ( static_cast < double > ( first + f ) / in->rate, 2 ).add ( " seconds" );

				return false;
			}

			base::list < float > misses;
			base::list < float > sorted;

			for ( int32_t p = 0; p < count; p++ ) {
				float mx = 0.0f;
				float my = 0.0f;

				comp::solve_map ( h, start [ p * 2 ], start [ p * 2 + 1 ], mx, my );
				misses.push ( base::root ( ( mx - now [ p * 2 ] ) * ( mx - now [ p * 2 ] ) + ( my - now [ p * 2 + 1 ] ) * ( my - now [ p * 2 + 1 ] ) ) );

				if ( used [ p ] )
					sorted.push ( misses.back ( ) );
			}

			float limit = base::most ( base::middle_of ( sorted ) * 3.0f, 1.0f );

			for ( int32_t p = 0; p < count; p++ )
				used [ p ] = used [ p ] && misses [ p ] <= limit ? 1 : 0;

			if ( pass == 1 )
				worst = base::most ( worst, base::middle_of ( sorted ) );
		}

		for ( int32_t c = 0; c < 4; c++ )
			comp::solve_map ( h, given [ c * 2 ], given [ c * 2 + 1 ], corners [ f * 8 + c * 2 ], corners [ f * 8 + c * 2 + 1 ] );
	}

	in = args_comp ( args, error );
	target = target_name [ 0 ] ? comp::composition_find ( *in, target_name ) : nullptr;

	if ( target ) {
		const fx::kind* pin = fx::catalog_find ( "corner_pin" );
		const char* names [ 4 ] = { "top_left", "top_right", "bottom_right", "bottom_left" };

		if ( !pin )
			return false;

		comp::effect& made = target->effects.emplace ( );

		made = comp::effect_make ( *pin );

		for ( int32_t f = 0; f < frames; f++ ) {
			for ( int32_t c = 0; c < 4; c++ ) {
				float value [ 4 ] = { corners [ f * 8 + c * 2 ] / static_cast < float > ( in->width ) * 100.0f, corners [ f * 8 + c * 2 + 1 ] / static_cast < float > ( in->height ) * 100.0f, 0.0f, 0.0f };

				comp::property_set_key ( *comp::effect_property ( made, names [ c ] ), static_cast < double > ( first + f ) / in->rate, value );
			}
		}
	}

	base::json_put ( result, "layer", on->name.get ( ) );
	base::json_put ( result, "points", static_cast < double > ( count ) );
	base::json_put ( result, "frames", static_cast < double > ( frames ) );
	base::json_put ( result, "error", static_cast < double > ( worst ) );

	if ( target )
		base::json_put ( result, "pinned", target->name.get ( ) );

	args_put_values ( result, "ends_at", corners.data ( ) + ( frames - 1 ) * 8, 4 );

	return true;
}

bool actions::frame_motion ( const base::list < float >& before, const base::list < float >& after, int32_t width, int32_t height, double* h ) {
	base::list < float > found;
	base::list < float > start;
	base::list < float > end;
	base::list < uint8_t > used;

	solve_corners ( before, width, height, 32, 120, static_cast < float > ( base::most ( width, height ) ) / 20.0f, found );

	for ( int32_t i = 0; i < found.count ( ); i += 2 ) {
		float next_x = found [ i ];
		float next_y = found [ i + 1 ];
		float sure = track_match ( before, after, width, height, found [ i ], found [ i + 1 ], 8, 16, next_x, next_y );

		if ( sure < 0.5f )
			continue;

		start.push ( found [ i ] );
		start.push ( found [ i + 1 ] );
		end.push ( next_x );
		end.push ( next_y );
		used.push ( 1 );
	}

	if ( used.count ( ) < 8 )
		return false;

	for ( int32_t pass = 0; pass < 2; pass++ ) {
		if ( !comp::solve_homography ( start.data ( ), end.data ( ), used.data ( ), used.count ( ), h ) )
			return false;

		base::list < float > misses;
		base::list < float > sorted;

		for ( int32_t p = 0; p < used.count ( ); p++ ) {
			float mx = 0.0f;
			float my = 0.0f;

			comp::solve_map ( h, start [ p * 2 ], start [ p * 2 + 1 ], mx, my );
			misses.push ( base::root ( ( mx - end [ p * 2 ] ) * ( mx - end [ p * 2 ] ) + ( my - end [ p * 2 + 1 ] ) * ( my - end [ p * 2 + 1 ] ) ) );

			if ( used [ p ] )
				sorted.push ( misses.back ( ) );
		}

		float limit = base::most ( base::middle_of ( sorted ) * 3.0f, 1.0f );

		for ( int32_t p = 0; p < used.count ( ); p++ )
			used [ p ] = used [ p ] && misses [ p ] <= limit ? 1 : 0;
	}

	return true;
}

bool actions::stabilize_warp ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !on )
		return false;

	double smooth = base::json_number ( args, "smoothness", 1.0 );
	double from = base::json_number ( args, "from", base::most ( on->in_point, 0.0 ) );
	double to = base::json_number ( args, "to", base::least ( on->out_point, in->duration ) );
	int32_t first = static_cast < int32_t > ( from * in->rate + 0.5 );
	int32_t last = base::least ( static_cast < int32_t > ( to * in->rate + 0.5 ), static_cast < int32_t > ( in->duration * in->rate - 0.0001 ) );
	int32_t frames = last - first + 1;

	if ( smooth < 0.05 || smooth > 20.0 || frames < 3 || frames > 3000 ) {
		error.add ( "smoothness must be 0.05 to 20 seconds and the stretch 3 to 3000 frames" );

		return false;
	}

	comp::layer plain = *on;
	draw::canvas frame;
	base::list < float > before;
	base::list < float > after;
	base::list < float > path;
	float cx = static_cast < float > ( in->width ) * 0.5f;
	float cy = static_cast < float > ( in->height ) * 0.5f;
	float arm = static_cast < float > ( base::least ( in->width, in->height ) ) * 0.25f;
	int32_t lost = 0;

	plain.cutout = comp::roto { };
	path.resize ( frames * 4 );

	for ( int32_t i = 0; i < 4; i++ )
		path [ i ] = 0.0f;

	comp::layer_picture ( *in, plain, static_cast < double > ( first ) / in->rate, frame, 0, 0 );
	track_light ( frame, before );

	for ( int32_t f = 1; f < frames; f++ ) {
		double h [ 9 ];
		float mx = cx;
		float my = cy;
		float ax = cx + arm;
		float ay = cy;

		comp::layer_picture ( *in, plain, static_cast < double > ( first + f ) / in->rate, frame, 0, 0 );
		track_light ( frame, after );

		if ( frame_motion ( before, after, frame.width, frame.height, h ) ) {
			comp::solve_map ( h, cx, cy, mx, my );
			comp::solve_map ( h, cx + arm, cy, ax, ay );
		} else {
			lost++;
		}

		float turn = base::angle_of ( ay - my, ax - mx );
		float grow = base::root ( ( ax - mx ) * ( ax - mx ) + ( ay - my ) * ( ay - my ) ) / arm;

		path [ f * 4 ] = path [ ( f - 1 ) * 4 ] + ( mx - cx );
		path [ f * 4 + 1 ] = path [ ( f - 1 ) * 4 + 1 ] + ( my - cy );
		path [ f * 4 + 2 ] = path [ ( f - 1 ) * 4 + 2 ] + turn;
		path [ f * 4 + 3 ] = path [ ( f - 1 ) * 4 + 3 ] + base::logarithm ( base::most ( grow, 0.01f ) );
		before = static_cast < base::list < float >&& > ( after );
	}

	int32_t reach = base::most ( static_cast < int32_t > ( smooth * in->rate * 0.5 + 0.5 ), 1 );
	base::list < float > settled;
	float widest = 0.0f;

	settled.resize ( frames * 4 );

	for ( int32_t f = 0; f < frames; f++ ) {
		float sum [ 4 ] = { };
		float weight = 0.0f;

		for ( int32_t k = base::most ( f - reach, 0 ); k <= base::least ( f + reach, frames - 1 ); k++ ) {
			float w = 1.0f - base::absolute ( static_cast < float > ( k - f ) ) / static_cast < float > ( reach + 1 );

			for ( int32_t c = 0; c < 4; c++ )
				sum [ c ] += path [ k * 4 + c ] * w;

			weight += w;
		}

		for ( int32_t c = 0; c < 4; c++ )
			settled [ f * 4 + c ] = sum [ c ] / weight;

		widest = base::most ( widest, base::most ( base::absolute ( settled [ f * 4 ] - path [ f * 4 ] ) / cx, base::absolute ( settled [ f * 4 + 1 ] - path [ f * 4 + 1 ] ) / cy ) );
	}

	float zoom = base::json_flag ( args, "crop", true ) ? 1.0f + base::least ( widest * 1.1f, 0.25f ) : 1.0f;

	in = args_comp ( args, error );
	on = args_layer ( *in, args, error );

	comp::property* anchor = comp::layer_property ( *on, "anchor" );
	comp::property* position = comp::layer_property ( *on, "position" );
	comp::property* spin = comp::layer_property ( *on, "rotation" );
	comp::property* size = comp::layer_property ( *on, "scale" );
	float rest_anchor [ 4 ] = { };
	float rest_place [ 4 ] = { };

	comp::property_at ( *anchor, from, rest_anchor );
	comp::property_at ( *position, from, rest_place );
	anchor->keys.clear ( );
	position->keys.clear ( );
	spin->keys.clear ( );
	size->keys.clear ( );

	for ( int32_t f = 0; f < frames; f++ ) {
		double time = static_cast < double > ( first + f ) / in->rate;
		float pin [ 4 ] = { rest_anchor [ 0 ] + path [ f * 4 ], rest_anchor [ 1 ] + path [ f * 4 + 1 ], rest_anchor [ 2 ], 0.0f };
		float place [ 4 ] = { rest_place [ 0 ] + settled [ f * 4 ], rest_place [ 1 ] + settled [ f * 4 + 1 ], rest_place [ 2 ], 0.0f };
		float angle [ 4 ] = { ( settled [ f * 4 + 2 ] - path [ f * 4 + 2 ] ) * 180.0f / base::pi, 0.0f, 0.0f, 0.0f };
		float ratio = base::exponent ( settled [ f * 4 + 3 ] - path [ f * 4 + 3 ] ) * zoom * 100.0f;
		float scale [ 4 ] = { ratio, ratio, 100.0f, 0.0f };

		comp::property_set_key ( *anchor, time, pin );
		comp::property_set_key ( *position, time, place );
		comp::property_set_key ( *spin, time, angle );
		comp::property_set_key ( *size, time, scale );
	}

	base::json_put ( result, "layer", on->name.get ( ) );
	base::json_put ( result, "frames", static_cast < double > ( frames ) );
	base::json_put ( result, "lost", static_cast < double > ( lost ) );
	base::json_put ( result, "crop", static_cast < double > ( zoom * 100.0f ) );

	return true;
}

void actions::plane_actions_add ( ) {
	action& warp = registry_add ( "stabilize_warp", "Warp stabilizer", "Animation", "Measures how the whole picture shakes from frame to frame, smooths that path and keys the layer to follow the smooth one, zooming in just enough to hide the edges.", stabilize_warp, true );

	with_text ( warp, "comp", false, "Composition name; the open one when left out" );
	with_text ( warp, "layer", false, "Layer to steady; the selected layer when left out" );
	with_number ( warp, "smoothness", false, "Seconds the camera path is smoothed over, 0.05 to 20; 1 when left out" );
	with_number ( warp, "from", false, "Start of the shot in seconds; the layer's start when left out" );
	with_number ( warp, "to", false, "End of the shot; the layer's end when left out" );
	with_flag ( warp, "crop", false, "Zoom in to hide the moving edges; true when left out" );

	action& plane = registry_add ( "track_plane", "Track plane", "Animation", "Follows a flat surface such as a screen, sign or wall through the shot from four corners and pins another layer onto it with a keyed corner pin.", track_plane, true );

	with_text ( plane, "comp", false, "Composition name; the open one when left out" );
	with_text ( plane, "layer", false, "Layer to track; the selected layer when left out" );
	with_text ( plane, "corners", true, "Four x,y corners of the surface in composition pixels, clockwise from the top left" );
	with_text ( plane, "target", false, "Layer to pin onto the surface; it gets a corner pin keyed on every frame" );
	with_number ( plane, "from", false, "Start of the shot in seconds; the layer's start when left out" );
	with_number ( plane, "to", false, "End of the shot; the layer's end when left out" );
}