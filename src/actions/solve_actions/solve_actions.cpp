#include "actions/solve_actions/solve_actions.h"
#include "actions/track_actions/track_actions.h"
#include "actions/layer_actions/layer_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "comp/compose/compose.h"
#include "comp/solve/solve.h"
#include "comp/fill/fill.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void actions::solve_corners ( const base::list < float >& light, int32_t width, int32_t height, int32_t margin, int32_t wanted, float spacing, base::list < float >& out ) {
	base::list < double > sums;
	base::list < float > scores;
	base::list < int32_t > spots;
	int32_t stride = width + 1;
	float best = 0.0f;

	out.clear ( );
	sums.resize ( stride * ( height + 1 ) * 3 );

	for ( int32_t i = 0; i < sums.count ( ); i++ )
		sums [ i ] = 0.0;

	for ( int32_t y = 0; y < height; y++ ) {
		for ( int32_t x = 0; x < width; x++ ) {
			float gx = x > 0 && x + 1 < width ? ( light [ y * width + x + 1 ] - light [ y * width + x - 1 ] ) * 0.5f : 0.0f;
			float gy = y > 0 && y + 1 < height ? ( light [ ( y + 1 ) * width + x ] - light [ ( y - 1 ) * width + x ] ) * 0.5f : 0.0f;
			float terms [ 3 ] = { gx * gx, gx * gy, gy * gy };

			for ( int32_t k = 0; k < 3; k++ ) {
				int32_t at = ( ( y + 1 ) * stride + x + 1 ) * 3 + k;

				sums [ at ] = static_cast < double > ( terms [ k ] ) + sums [ at - 3 ] + sums [ at - stride * 3 ] - sums [ at - stride * 3 - 3 ];
			}
		}
	}

	for ( int32_t y = margin; y < height - margin; y += 2 ) {
		for ( int32_t x = margin; x < width - margin; x += 2 ) {
			double total [ 3 ];

			for ( int32_t k = 0; k < 3; k++ )
				total [ k ] = sums [ ( ( y + 4 ) * stride + x + 4 ) * 3 + k ] - sums [ ( ( y - 3 ) * stride + x + 4 ) * 3 + k ] - sums [ ( ( y + 4 ) * stride + x - 3 ) * 3 + k ] + sums [ ( ( y - 3 ) * stride + x - 3 ) * 3 + k ];

			float a = static_cast < float > ( total [ 0 ] );
			float b = static_cast < float > ( total [ 1 ] );
			float c = static_cast < float > ( total [ 2 ] );
			float half = ( a - c ) * 0.5f;
			float score = ( a + c ) * 0.5f - base::root ( half * half + b * b );

			if ( score <= 0.0f )
				continue;

			scores.push ( score );
			spots.push ( y * width + x );
			best = base::most ( best, score );
		}
	}

	for ( int32_t i = 0; i < scores.count ( ); i++ )
		if ( scores [ i ] < best * 0.02f )
			scores [ i ] = 0.0f;

	while ( out.count ( ) < wanted * 2 ) {
		int32_t pick = -1;

		for ( int32_t i = 0; i < scores.count ( ); i++ )
			if ( scores [ i ] > 0.0f && ( pick < 0 || scores [ i ] > scores [ pick ] ) )
				pick = i;

		if ( pick < 0 )
			break;

		float px = static_cast < float > ( spots [ pick ] % width );
		float py = static_cast < float > ( spots [ pick ] / width );

		out.push ( px );
		out.push ( py );

		for ( int32_t i = 0; i < scores.count ( ); i++ ) {
			float dx = static_cast < float > ( spots [ i ] % width ) - px;
			float dy = static_cast < float > ( spots [ i ] / width ) - py;

			if ( dx * dx + dy * dy < spacing * spacing )
				scores [ i ] = 0.0f;
		}
	}
}

bool actions::camera_track ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !on )
		return false;

	double from = base::json_number ( args, "from", base::most ( on->in_point, 0.0 ) );
	double to = base::json_number ( args, "to", base::least ( on->out_point, in->duration ) );
	int32_t wanted = static_cast < int32_t > ( base::json_number ( args, "points", 40.0 ) );
	float focal = static_cast < float > ( base::json_number ( args, "zoom", static_cast < double > ( in->width ) * 1.3889 ) );
	float depth = static_cast < float > ( base::json_number ( args, "depth", static_cast < double > ( focal ) ) );
	int32_t markers = static_cast < int32_t > ( base::json_number ( args, "markers", 8.0 ) );
	int32_t first = static_cast < int32_t > ( from * in->rate + 0.5 );
	int32_t last = base::least ( static_cast < int32_t > ( to * in->rate + 0.5 ), static_cast < int32_t > ( in->duration * in->rate - 0.0001 ) );

	if ( from < 0.0 || last - first < 2 || last - first > 3000 || wanted < 6 || wanted > 120 || focal < 1.0f || depth <= 0.0f || markers < 0 || markers > 64 ) {
		error.add ( "the stretch must hold 3 to 3000 frames, points 6 to 120, zoom and depth above 0 and markers 0 to 64" );

		return false;
	}

	comp::layer plain = *on;
	draw::canvas frame;
	base::list < float > before;
	base::list < float > after;
	base::list < float > corners;
	int32_t frames = last - first + 1;
	int32_t patch = 8;
	int32_t search = 12;

	plain.cutout = comp::roto { };
	comp::layer_picture ( *in, plain, static_cast < double > ( first ) / in->rate, frame, 0, 0 );
	track_light ( frame, before );
	solve_corners ( before, frame.width, frame.height, patch + search + 4, wanted, static_cast < float > ( base::most ( frame.width, frame.height ) ) / 24.0f, corners );

	int32_t count = corners.count ( ) / 2;
	base::list < float > path;
	base::list < uint8_t > alive;

	if ( count < 6 ) {
		error.add ( "found only " ).number ( count ).add ( " trackable corners; the picture needs more detail to solve a camera" );

		return false;
	}

	path.resize ( count * frames * 2 );
	alive.resize ( count * frames );

	for ( int32_t p = 0; p < count; p++ ) {
		path [ p * frames * 2 ] = corners [ p * 2 ] + 0.5f;
		path [ p * frames * 2 + 1 ] = corners [ p * 2 + 1 ] + 0.5f;
		alive [ p * frames ] = 1;
	}

	for ( int32_t f = 1; f < frames; f++ ) {
		comp::layer_picture ( *in, plain, static_cast < double > ( first + f ) / in->rate, frame, 0, 0 );
		track_light ( frame, after );

		for ( int32_t p = 0; p < count; p++ ) {
			int32_t was = ( p * frames + f - 1 ) * 2;
			float x = path [ was ];
			float y = path [ was + 1 ];
			float next_x = x;
			float next_y = y;

			alive [ p * frames + f ] = 0;

			if ( !alive [ p * frames + f - 1 ] )
				continue;

			float sure = track_match_near ( before, after, frame.width, frame.height, path [ p * frames * 2 ] - 0.5f, path [ p * frames * 2 + 1 ] - 0.5f, x - 0.5f, y - 0.5f, patch, search, next_x, next_y );
			bool inside = next_x > static_cast < float > ( patch + 2 ) && next_y > static_cast < float > ( patch + 2 ) && next_x < static_cast < float > ( frame.width - patch - 2 ) && next_y < static_cast < float > ( frame.height - patch - 2 );

			path [ was + 2 ] = next_x + 0.5f;
			path [ was + 3 ] = next_y + 0.5f;
			alive [ p * frames + f ] = sure > 0.5f && inside ? 1 : 0;
		}
	}

	int32_t every = base::most ( ( frames + 59 ) / 60, 1 );
	base::list < int32_t > picked;
	base::list < int32_t > kept;
	comp::solve_input input;
	comp::solve_result solved;

	for ( int32_t f = 0; f < frames; f += every )
		picked.push ( f );

	if ( picked.back ( ) != frames - 1 )
		picked.push ( frames - 1 );

	for ( int32_t p = 0; p < count; p++ ) {
		int32_t seen = 0;

		for ( int32_t f : picked )
			seen += alive [ p * frames + f ];

		if ( seen >= 3 )
			kept.push ( p );
	}

	if ( kept.count ( ) < 6 ) {
		error.add ( "only " ).number ( kept.count ( ) ).add ( " corners stayed in view long enough to solve a camera" );

		return false;
	}

	input.frames = picked.count ( );
	input.points = kept.count ( );
	input.width = static_cast < float > ( in->width );
	input.height = static_cast < float > ( in->height );
	input.focal = focal;
	input.depth = depth;

	for ( int32_t p : kept ) {
		for ( int32_t f : picked ) {
			input.seen.push ( path [ ( p * frames + f ) * 2 ] );
			input.seen.push ( path [ ( p * frames + f ) * 2 + 1 ] );
			input.present.push ( alive [ p * frames + f ] );
		}
	}

	for ( int32_t pass = 0; pass < 4; pass++ ) {
		if ( !comp::solve_camera ( input, solved ) ) {
			error.add ( "the camera could not be solved from these tracks" );

			return false;
		}

		base::list < float > misses;
		base::list < float > sorted;

		for ( int32_t p = 0; p < input.points; p++ ) {
			float total = 0.0f;
			int32_t seen = 0;

			for ( int32_t f = 0; f < input.frames; f++ ) {
				float u = 0.0f;
				float v = 0.0f;
				int32_t at = p * input.frames + f;

				if ( !input.present [ at ] )
					continue;

				if ( !comp::solve_project ( input, solved.cameras.data ( ) + f * 6, solved.places.data ( ) + p * 3, u, v ) ) {
					total += 10000.0f;
				} else {
					float du = u - input.seen [ at * 2 ];
					float dv = v - input.seen [ at * 2 + 1 ];

					total += du * du + dv * dv;
				}

				seen++;
			}

			misses.push ( base::root ( total / static_cast < float > ( base::most ( seen, 1 ) ) ) );
		}

		sorted = misses;
		comp::fill_middle ( sorted.data ( ), sorted.count ( ) );

		float limit = base::most ( sorted [ sorted.count ( ) / 2 ] * 3.0f, 1.0f );
		comp::solve_input trimmed = input;
		int32_t dropped = 0;

		trimmed.points = 0;
		trimmed.seen.clear ( );
		trimmed.present.clear ( );

		for ( int32_t p = 0; p < input.points; p++ ) {
			if ( misses [ p ] > limit && p > 0 ) {
				dropped++;

				continue;
			}

			for ( int32_t f = 0; f < input.frames; f++ ) {
				trimmed.seen.push ( input.seen [ ( p * input.frames + f ) * 2 ] );
				trimmed.seen.push ( input.seen [ ( p * input.frames + f ) * 2 + 1 ] );
				trimmed.present.push ( input.present [ p * input.frames + f ] );
			}

			trimmed.points++;
		}

		if ( dropped == 0 || trimmed.points < 6 )
			break;

		input = trimmed;
	}

	in = args_comp ( args, error );

	comp::layer made = comp::layer_make ( comp::layer_kind::CAMERA, base::json_text ( args, "name", "Track camera" ), 0.0f, 0.0f, in->duration );

	made.deep = true;
	made.properties.push ( comp::property_make ( "zoom", 1, focal ) );
	made.properties.push ( comp::property_make ( "rotation_x", 1, 0.0f ) );
	made.properties.push ( comp::property_make ( "rotation_y", 1, 0.0f ) );

	for ( int32_t i = 0; i < picked.count ( ); i++ ) {
		const float* camera = solved.cameras.data ( ) + i * 6;
		double time = static_cast < double > ( first + picked [ i ] ) / in->rate;
		float place [ 4 ] = { camera [ 0 ], camera [ 1 ], camera [ 2 ], 0.0f };
		float pan [ 4 ] = { camera [ 3 ], 0.0f, 0.0f, 0.0f };
		float tilt [ 4 ] = { camera [ 4 ], 0.0f, 0.0f, 0.0f };
		float roll [ 4 ] = { camera [ 5 ], 0.0f, 0.0f, 0.0f };

		comp::property_set_key ( *comp::layer_property ( made, "position" ), time, place );
		comp::property_set_key ( *comp::layer_property ( made, "rotation_y" ), time, pan );
		comp::property_set_key ( *comp::layer_property ( made, "rotation_x" ), time, tilt );
		comp::property_set_key ( *comp::layer_property ( made, "rotation" ), time, roll );
	}

	for ( int32_t i = 0; i < base::least ( markers, input.points ); i++ ) {
		base::writer name;
		int32_t pick = i * input.points / base::most ( base::least ( markers, input.points ), 1 );
		float place [ 4 ] = { solved.places [ pick * 3 ], solved.places [ pick * 3 + 1 ], solved.places [ pick * 3 + 2 ], 0.0f };

		name.add ( "Track point " ).number ( i + 1 );

		comp::layer marker = comp::layer_make ( comp::layer_kind::EMPTY, name.get ( ), 100.0f, 100.0f, in->duration );

		marker.deep = true;
		comp::property_set ( *comp::layer_property ( marker, "position" ), place );
		layer_put_top ( *in, marker );
	}

	comp::layer& put = layer_put_top ( *in, made );

	describe_layer ( put, 0, result );
	base::json_put ( result, "frames", static_cast < double > ( frames ) );
	base::json_put ( result, "solved_frames", static_cast < double > ( input.frames ) );
	base::json_put ( result, "points", static_cast < double > ( input.points ) );
	base::json_put ( result, "error", static_cast < double > ( solved.error ) );
	base::json_put ( result, "rounds", static_cast < double > ( solved.rounds ) );

	return true;
}

void actions::solve_actions_add ( ) {
	action& solve = registry_add ( "camera_track", "Track camera", "Animation", "Finds corners in a layer, follows them through the shot and solves the moving camera that filmed it: a camera layer with position, pan, tilt and roll on every solved frame, plus 3D track points to put things on.", camera_track, true );

	with_text ( solve, "comp", false, "Composition name; the open one when left out" );
	with_text ( solve, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_number ( solve, "from", false, "Start of the shot in seconds; the layer's start when left out" );
	with_number ( solve, "to", false, "End of the shot; the layer's end when left out" );
	with_number ( solve, "points", false, "How many corners to follow, 6 to 120; 40 when left out" );
	with_number ( solve, "zoom", false, "The lens as distance to the picture plane in pixels; the default camera's when left out" );
	with_number ( solve, "depth", false, "Distance to the first tracked corner, which sets the scale of the scene; the zoom when left out" );
	with_number ( solve, "markers", false, "How many 3D track points to add as nulls, 0 to 64; 8 when left out" );
	with_text ( solve, "name", false, "Name of the camera layer; Track camera when left out" );
}