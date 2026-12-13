#include "proof/solve_proof/solve_proof.h"
#include "comp/project/project.h"
#include "comp/compose/compose.h"
#include "actions/script/script.h"
#include "base/writer/writer.h"
#include "host/files/files.h"
#include "base/math/math.h"

void proof::solve_truth ( int32_t frame, float* camera ) {
	float f = static_cast < float > ( frame );

	camera [ 0 ] = 640.0f + 6.0f * f;
	camera [ 1 ] = 360.0f - 2.0f * f;
	camera [ 2 ] = -1777.92f + 10.0f * f;
	camera [ 3 ] = 0.25f * f;
	camera [ 4 ] = -0.1f * f;
	camera [ 5 ] = 0.04f * f;
}

bool proof::camera_solver_recovers_a_known_move ( ) {
	comp::solve_input input;
	comp::solve_result solved;
	float places [ 16 * 3 ];
	uint32_t mixed = 12345u;

	input.frames = 16;
	input.points = 16;
	input.width = 1280.0f;
	input.height = 720.0f;
	input.focal = 1777.92f;

	for ( int32_t p = 0; p < 16; p++ ) {
		for ( int32_t c = 0; c < 3; c++ ) {
			mixed = mixed * 1664525u + 1013904223u;

			float chance = static_cast < float > ( mixed >> 8 ) / 16777216.0f;
			float low [ 3 ] = { 200.0f, 100.0f, 600.0f };
			float span [ 3 ] = { 880.0f, 520.0f, 2000.0f };

			places [ p * 3 + c ] = low [ c ] + chance * span [ c ];
		}
	}

	for ( int32_t p = 0; p < 16; p++ ) {
		for ( int32_t f = 0; f < 16; f++ ) {
			float camera [ 6 ];
			float u = 0.0f;
			float v = 0.0f;

			solve_truth ( f, camera );

			bool front = comp::solve_project ( input, camera, places + p * 3, u, v );

			input.seen.push ( u );
			input.seen.push ( v );
			input.present.push ( front ? 1 : 0 );
		}
	}

	float dx = places [ 0 ] - 640.0f;
	float dy = places [ 1 ] - 360.0f;
	float dz = places [ 2 ] + 1777.92f;

	input.depth = base::root ( dx * dx + dy * dy + dz * dz );

	if ( !comp::solve_camera ( input, solved ) || solved.error > 0.05f )
		return false;

	for ( int32_t f = 0; f < 16; f++ ) {
		float camera [ 6 ];

		solve_truth ( f, camera );

		for ( int32_t c = 0; c < 6; c++ )
			if ( base::absolute ( solved.cameras [ f * 6 + c ] - camera [ c ] ) > ( c < 3 ? 1.0f : 0.02f ) )
				return false;
	}

	for ( int32_t i = 0; i < 16 * 3; i++ )
		if ( base::absolute ( solved.places [ i ] - places [ i ] ) > 2.0f )
			return false;

	return true;
}

bool proof::camera_track_solves_a_rendered_scene ( ) {
	base::writer out;

	comp::project_reset ( );

	bool built = actions::script_run ( "comp_create name=World width=640 height=360 rate=10 duration=2\nlayer_add_solid name=Back width=640 height=360\nfx_fractal_noise size=30 contrast=400 evolution=10\nlayer_3d on=true\nproperty_set property=position value=320,180,600\nlayer_add_solid name=Mid width=200 height=200\nfx_fractal_noise size=24 contrast=400 evolution=120\nlayer_3d on=true\nproperty_set property=position value=200,200,200\nlayer_add_solid name=Near width=160 height=160\nfx_fractal_noise size=20 contrast=400 evolution=240\nlayer_3d on=true\nproperty_set property=position value=460,150,-200\nlayer_add_camera\nkey_add property=position time=0 value=320,180,-888.896\nkey_add property=position time=2 value=380,170,-860\nkey_add property=rotation_y time=0 value=0\nkey_add property=rotation_y time=2 value=2\ncomp_create name=Match width=640 height=360 rate=10 duration=2\nlayer_add_comp source=World name=Plate\ncamera_track from=0 to=2 points=30 markers=4", out ) == 0;
	comp::composition* match = comp::project_find ( "Match" );
	const comp::layer* camera = match ? comp::composition_find ( *match, "Track camera" ) : nullptr;

	if ( !built || !camera )
		return false;

	const comp::property* pan = comp::layer_property ( *camera, "rotation_y" );
	const comp::property* place = comp::layer_property ( *camera, "position" );
	int32_t markers = 0;

	for ( const comp::layer& each : match->layers )
		markers += each.kind == comp::layer_kind::EMPTY && each.deep ? 1 : 0;

	bool keyed = pan && place && pan->keys.count ( ) == 20 && place->keys.count ( ) == 20;
	bool turned = keyed && base::absolute ( pan->keys.back ( ).value [ 0 ] - 1.9f ) < 0.5f && place->keys.back ( ).value [ 0 ] > place->keys [ 0 ].value [ 0 ] + 20.0f;
	int32_t refused = actions::script_run ( "camera_track from=0 to=0.1\ncamera_track points=2", out );

	comp::project_reset ( );

	return keyed && turned && markers == 4 && refused == 2;
}