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

float proof::solve_shake ( const comp::composition& in, const comp::layer& which ) {
	float total = 0.0f;
	draw::canvas before;
	draw::canvas after;

	comp::layer_picture ( in, which, 0.0, before, 0 );

	for ( int32_t f = 1; f < 15; f++ ) {
		comp::layer_picture ( in, which, static_cast < double > ( f ) / 10.0, after, 0 );

		for ( int32_t y = 60; y < 120; y++ )
			for ( int32_t x = 110; x < 210; x++ )
				total += base::absolute ( before.rgba [ ( y * 320 + x ) * 4 ] - after.rgba [ ( y * 320 + x ) * 4 ] );

		before = after;
	}

	return total;
}

bool proof::warp_stabilizer_calms_shake ( ) {
	base::writer out;
	base::writer script;
	uint32_t mixed = 7u;

	comp::project_reset ( );
	script.add ( "comp_create name=Texture width=420 height=260 rate=10 duration=1.5\nlayer_add_solid name=Paper width=420 height=260\nfx_fractal_noise size=14 contrast=350 evolution=20\ncomp_create name=Scene width=320 height=180 rate=10 duration=1.5\nlayer_add_comp source=Texture name=Card" );

	for ( int32_t f = 0; f < 15; f++ ) {
		mixed = mixed * 1664525u + 1013904223u;

		int32_t dx = static_cast < int32_t > ( mixed >> 28 ) - 8;

		mixed = mixed * 1664525u + 1013904223u;

		int32_t dy = static_cast < int32_t > ( mixed >> 28 ) - 8;

		script.add ( "\nkey_add property=position time=" ).fixed ( static_cast < double > ( f ) / 10.0, 1 ).add ( " value=" ).number ( 160 + dx / 2 ).add ( "," ).number ( 90 + dy / 2 );
	}

	script.add ( "\ncomp_create name=Shot width=320 height=180 rate=10 duration=1.5\nlayer_add_comp source=Scene name=Plate" );

	bool built = actions::script_run ( script.get ( ), out ) == 0;
	comp::composition* shot = comp::project_find ( "Shot" );
	const comp::layer* plate = shot ? comp::composition_find ( *shot, "Plate" ) : nullptr;

	if ( !built || !plate )
		return false;

	float shaking = solve_shake ( *shot, *plate );

	actions::script_run ( "stabilize_warp layer=Plate smoothness=1.5 from=0 to=1.4", out );
	shot = comp::project_find ( "Shot" );
	plate = comp::composition_find ( *shot, "Plate" );

	float calm = solve_shake ( *shot, *plate );
	int32_t refused = actions::script_run ( "stabilize_warp layer=Plate smoothness=99", out );

	comp::project_reset ( );

	return shaking > 0.0f && calm < shaking * 0.5f && refused == 1;
}

bool proof::two_point_track_steadies_a_turn ( ) {
	base::writer out;
	draw::canvas early;
	draw::canvas late;

	comp::project_reset ( );

	bool built = actions::script_run ( "comp_create name=Texture width=120 height=80 rate=10 duration=1\nlayer_add_solid name=Paper width=120 height=80\nfx_fractal_noise size=10 contrast=400 evolution=70\ncomp_create name=Scene width=320 height=180 rate=10 duration=1\nlayer_add_comp source=Texture name=Card\nkey_add property=position time=0 value=150,90\nkey_add property=position time=1 value=170,95\nkey_add property=rotation time=0 value=0\nkey_add property=rotation time=1 value=20\ncomp_create name=Shot width=320 height=180 rate=10 duration=1\nlayer_add_comp source=Scene name=Plate\ntrack_point x=125 y=80 x2=180 y2=100 size=20 search=16 from=0 to=0.9 name=Spin", out ) == 0;
	comp::composition* shot = comp::project_find ( "Shot" );
	const comp::layer* spin = shot ? comp::composition_find ( *shot, "Spin" ) : nullptr;

	if ( !built || !spin )
		return false;

	const comp::property* turn = comp::layer_property ( *spin, "rotation" );
	const comp::property* grow = comp::layer_property ( *spin, "scale" );
	bool turned = turn && grow && turn->keys.count ( ) == 10 && base::absolute ( turn->keys.back ( ).value [ 0 ] - 18.0f ) < 1.5f && base::absolute ( grow->keys.back ( ).value [ 0 ] - 100.0f ) < 3.0f;

	actions::script_run ( "track_stabilize layer=Plate track=Spin", out );
	shot = comp::project_find ( "Shot" );

	const comp::layer* plate = shot ? comp::composition_find ( *shot, "Plate" ) : nullptr;

	if ( !plate )
		return false;

	comp::layer_picture ( *shot, *plate, 0.0, early, 0 );
	comp::layer_picture ( *shot, *plate, 0.9, late, 0 );

	float drift = 0.0f;
	int32_t count = 0;

	for ( int32_t y = 72; y < 108; y++ ) {
		for ( int32_t x = 130; x < 170; x++ ) {
			drift += base::absolute ( early.rgba [ ( y * 320 + x ) * 4 ] - late.rgba [ ( y * 320 + x ) * 4 ] );
			count++;
		}
	}

	comp::project_reset ( );

	return turned && drift / static_cast < float > ( count ) < 0.06f;
}

bool proof::plane_track_follows_a_card ( ) {
	base::writer out;

	comp::project_reset ( );

	bool built = actions::script_run ( "comp_create name=Texture width=120 height=80 rate=10 duration=1\nlayer_add_solid name=Paper width=120 height=80\nfx_fractal_noise size=12 contrast=400 evolution=40\ncomp_create name=Scene width=320 height=180 rate=10 duration=1\nlayer_add_comp source=Texture name=Card\nkey_add property=position time=0 value=100,90\nkey_add property=position time=1 value=140,90\nkey_add property=scale time=0 value=100,100\nkey_add property=scale time=1 value=110,110\ncomp_create name=Shot width=320 height=180 rate=10 duration=1\nlayer_add_comp source=Scene name=Plate\nlayer_add_solid name=Screen color=#ffffff width=320 height=180\ntrack_plane layer=Plate corners=\"40,50; 160,50; 160,130; 40,130\" target=Screen from=0 to=1", out ) == 0;
	comp::composition* shot = comp::project_find ( "Shot" );
	const comp::layer* screen = shot ? comp::composition_find ( *shot, "Screen" ) : nullptr;

	if ( !built || !screen || screen->effects.count ( ) != 1 )
		return false;

	const comp::property* corner = nullptr;

	for ( const comp::property& each : screen->effects [ 0 ].properties )
		if ( each.name.is ( "bottom_right" ) )
			corner = &each;

	if ( !corner || corner->keys.count ( ) < 9 )
		return false;

	float x = corner->keys.back ( ).value [ 0 ] / 100.0f * 320.0f;
	float y = corner->keys.back ( ).value [ 1 ] / 100.0f * 180.0f;
	double ends = corner->keys.back ( ).time;
	float truth_x = 100.0f + 40.0f * static_cast < float > ( ends ) + 60.0f * ( 1.0f + 0.1f * static_cast < float > ( ends ) );
	float truth_y = 90.0f + 40.0f * ( 1.0f + 0.1f * static_cast < float > ( ends ) );
	int32_t refused = actions::script_run ( "track_plane layer=Plate corners=\"1,1; 2,2\"\ntrack_plane layer=Plate corners=\"40,50; 160,50; 160,130; 40,130\" target=Nothing", out );

	comp::project_reset ( );

	return base::absolute ( x - truth_x ) < 2.0f && base::absolute ( y - truth_y ) < 2.0f && refused == 2;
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