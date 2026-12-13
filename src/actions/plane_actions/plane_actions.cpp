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

void actions::plane_actions_add ( ) {
	action& plane = registry_add ( "track_plane", "Track plane", "Animation", "Follows a flat surface such as a screen, sign or wall through the shot from four corners and pins another layer onto it with a keyed corner pin.", track_plane, true );

	with_text ( plane, "comp", false, "Composition name; the open one when left out" );
	with_text ( plane, "layer", false, "Layer to track; the selected layer when left out" );
	with_text ( plane, "corners", true, "Four x,y corners of the surface in composition pixels, clockwise from the top left" );
	with_text ( plane, "target", false, "Layer to pin onto the surface; it gets a corner pin keyed on every frame" );
	with_number ( plane, "from", false, "Start of the shot in seconds; the layer's start when left out" );
	with_number ( plane, "to", false, "End of the shot; the layer's end when left out" );
}