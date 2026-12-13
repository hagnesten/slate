#include "proof/scene_proof/scene_proof.h"
#include "comp/compose/compose.h"
#include "comp/project/project.h"
#include "actions/script/script.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

float proof::scene_bright ( const draw::canvas& frame ) {
	double total = 0.0;

	for ( int32_t i = 0; i < frame.width * frame.height; i++ )
		total += frame.rgba [ i * 4 ] + frame.rgba [ i * 4 + 1 ] + frame.rgba [ i * 4 + 2 ];

	return static_cast < float > ( total / static_cast < double > ( frame.width * frame.height * 3 ) );
}

int32_t proof::scene_soft ( const draw::canvas& frame, float low, float high ) {
	int32_t count = 0;

	for ( int32_t i = 0; i < frame.width * frame.height; i++ )
		if ( frame.rgba [ i * 4 + 1 ] > low && frame.rgba [ i * 4 + 1 ] < high )
			count++;

	return count;
}

bool proof::scene_frame ( const char* script, double time, draw::canvas& out ) {
	base::writer said;

	comp::project_reset ( );

	if ( actions::script_run ( script, said ) != 0 )
		return false;

	comp::composition* open = comp::project_comp ( comp::project_now.active );

	if ( !open )
		return false;

	comp::compose_frame ( *open, time, out );

	return true;
}

bool proof::scenes_sort_shadow_focus_and_extrude ( ) {
	draw::canvas frame;
	draw::canvas other;
	base::writer said;
	const char* pair = "comp_create name=S width=200 height=200\nlayer_add_solid name=Near color=#00ff00 width=100 height=100\nlayer_3d\nproperty_set property=position value=100,100,0\nlayer_add_solid name=Far color=#ff0000 width=100 height=100\nlayer_3d\nproperty_set property=position value=100,100,200";
	bool sorted = scene_frame ( pair, 0.0, frame ) && frame.rgba [ ( 100 * 200 + 100 ) * 4 + 1 ] > 0.9f && frame.rgba [ ( 100 * 200 + 100 ) * 4 ] < 0.05f;
	const char* shade = "comp_create name=S width=200 height=200\nlayer_add_solid name=Wall color=#ffffff width=200 height=200\nlayer_3d\nlayer_add_solid name=Card color=#ffffff width=60 height=60\nlayer_3d\nproperty_set property=position value=100,100,-50\nlayer_material casts_shadows=true\nlayer_add_light ambient=0\nproperty_set property=position value=-100,100,-400\nlight_set shadows=%s";
	base::writer lit_script;
	base::writer dark_script;
	const char* at = shade;

	while ( *at ) {
		if ( at [ 0 ] == '%' && at [ 1 ] == 's' ) {
			lit_script.add ( "false" );
			dark_script.add ( "true" );
			at += 2;

			continue;
		}

		lit_script.letter ( *at );
		dark_script.letter ( *at );
		at++;
	}

	bool lit = scene_frame ( lit_script.get ( ), 0.0, other );
	bool dark = scene_frame ( dark_script.get ( ), 0.0, frame );
	bool shadowed = lit && dark && frame.rgba [ ( 100 * 200 + 150 ) * 4 ] < other.rgba [ ( 100 * 200 + 150 ) * 4 ] * 0.2f && other.rgba [ ( 100 * 200 + 150 ) * 4 ] > 0.3f && base::absolute ( frame.rgba [ ( 100 * 200 + 190 ) * 4 ] - other.rgba [ ( 100 * 200 + 190 ) * 4 ] ) < 0.001f;
	const char* slab = "comp_create name=S width=200 height=200\nlayer_add_solid name=Box color=#00ff00 width=60 height=60\nlayer_3d\nproperty_set property=rotation_y value=50\nlayer_add_light ambient=30\nproperty_set property=position value=100,100,-400";
	int32_t thin = 0;
	int32_t thick = 0;
	bool flat_made = scene_frame ( slab, 0.0, other );

	for ( int32_t i = 0; flat_made && i < 200 * 200; i++ )
		thin += other.rgba [ i * 4 + 3 ] > 0.0f && ( other.rgba [ i * 4 ] + other.rgba [ i * 4 + 1 ] + other.rgba [ i * 4 + 2 ] ) > 0.01f ? 1 : 0;

	base::writer slab_deep;

	slab_deep.add ( slab ).add ( "\nlayer_material layer=Box extrusion=80 side_color=#00ff00" );

	bool deep_made = scene_frame ( slab_deep.get ( ), 0.0, frame );

	for ( int32_t i = 0; deep_made && i < 200 * 200; i++ )
		thick += ( frame.rgba [ i * 4 ] + frame.rgba [ i * 4 + 1 ] + frame.rgba [ i * 4 + 2 ] ) > 0.01f ? 1 : 0;

	bool extruded = flat_made && deep_made && thick > thin + 300;
	const char* focus = "comp_create name=S width=200 height=200\nlayer_add_solid name=Dot color=#00ff00 width=300 height=300\nlayer_3d\nproperty_set property=position value=100,100,600\nlayer_add_solid name=Spare color=#00ff00 width=10 height=10\nlayer_3d\nproperty_set property=position value=20,20,0\nlayer_add_camera";
	base::writer blurred;

	blurred.add ( focus ).add ( "\ncamera_focus distance=278 aperture=60" );

	bool sharp_made = scene_frame ( focus, 0.0, other );
	bool soft_made = scene_frame ( blurred.get ( ), 0.0, frame );
	bool focused = sharp_made && soft_made && scene_soft ( frame, 0.05f, 0.85f ) > scene_soft ( other, 0.05f, 0.85f ) + 100;
	const char* spot = "comp_create name=S width=200 height=200\nlayer_add_solid name=Wall color=#ffffff width=200 height=200\nlayer_3d\nlayer_add_light ambient=0\nproperty_set property=position value=100,100,-300\nlight_set kind=spot aim=100,100,0 cone_angle=20 cone_feather=0";
	bool spotted = scene_frame ( spot, 0.0, frame ) && frame.rgba [ ( 100 * 200 + 100 ) * 4 ] > 0.5f && frame.rgba [ ( 5 * 200 + 5 ) * 4 ] < 0.02f;

	comp::project_reset ( );

	bool refused = actions::script_run ( "comp_create name=R width=64 height=64\nlayer_add_solid name=Flat", said ) == 0 && actions::script_run ( "layer_material casts_shadows=true", said ) == 1 && actions::script_run ( "light_set kind=point", said ) == 1 && actions::script_run ( "camera_focus on=true", said ) == 1 && actions::script_run ( "layer_add_light\nlight_set kind=laser", said ) == 1;
	base::json saved;
	comp::layer back;
	comp::composition* open = comp::project_comp ( comp::project_now.active );
	bool kept = false;

	if ( open && actions::script_run ( "light_set kind=parallel shadows=true", said ) == 0 ) {
		comp::layer_write ( open->layers [ 0 ], saved );
		kept = comp::layer_read ( saved, back ) && back.light_kind == 2 && back.light_shadows;
	}

	comp::project_reset ( );

	return sorted && shadowed && extruded && focused && spotted && refused && kept;
}