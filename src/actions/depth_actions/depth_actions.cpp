#include "actions/depth_actions/depth_actions.h"
#include "actions/layer_actions/layer_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "comp/project/project.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool actions::layer_3d ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !found )
		return false;

	if ( found->kind == comp::layer_kind::CAMERA || found->kind == comp::layer_kind::AUDIO || found->kind == comp::layer_kind::ADJUSTMENT ) {
		error.add ( "cameras, sounds and adjustment layers have no depth to switch" );

		return false;
	}

	found->deep = base::json_flag ( args, "on", !found->deep );

	if ( found->deep && !comp::layer_property ( *found, "rotation_x" ) ) {
		found->properties.push ( comp::property_make ( "rotation_x", 1, 0.0f ) );
		found->properties.push ( comp::property_make ( "rotation_y", 1, 0.0f ) );
	}

	describe_layer ( *found, comp::composition_index ( *in, found->id ), result );
	base::json_put ( result, "three_d", found->deep );

	return true;
}

bool actions::layer_add_camera ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	base::writer made_name;
	int32_t cameras = 1;

	if ( !in )
		return false;

	for ( const comp::layer& each : in->layers )
		cameras += each.kind == comp::layer_kind::CAMERA ? 1 : 0;

	made_name.add ( "Camera " ).number ( cameras );

	float zoom = static_cast < float > ( base::json_number ( args, "zoom", static_cast < double > ( in->width ) * 1.3889 ) );

	if ( zoom < 1.0f || zoom > 1000000.0f ) {
		error.add ( "zoom is the distance from the camera to the picture plane in pixels, 1 or more" );

		return false;
	}

	comp::layer made = comp::layer_make ( comp::layer_kind::CAMERA, base::json_text ( args, "name", made_name.get ( ) ), 0.0f, 0.0f, in->duration );
	float place [ 4 ] = { static_cast < float > ( in->width ) * 0.5f, static_cast < float > ( in->height ) * 0.5f, -zoom, 0.0f };

	made.deep = true;
	made.properties.push ( comp::property_make ( "zoom", 1, zoom ) );

	comp::layer& put = layer_put_top ( *in, made );

	comp::property_set ( *comp::layer_property ( put, "position" ), place );
	describe_layer ( put, 0, result );
	base::json_put ( result, "zoom", static_cast < double > ( zoom ) );

	return true;
}

void actions::depth_actions_add ( ) {
	action& deep = registry_add ( "layer_3d", "3D layer", "Layer", "Gives a layer depth: a third position value and rotation around the X and Y axes, seen in perspective.", layer_3d, true );

	with_text ( deep, "comp", false, "Composition name; the open one when left out" );
	with_text ( deep, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_flag ( deep, "on", false, "true makes it 3D, false flat again; switches when left out" );

	action& camera = registry_add ( "layer_add_camera", "New camera", "Layer", "Adds a camera that 3D layers are seen through; move it or change its zoom to fly through the scene.", layer_add_camera, true );

	with_text ( camera, "comp", false, "Composition name; the open one when left out" );
	with_text ( camera, "name", false, "Layer name" );
	with_number ( camera, "zoom", false, "Distance from the camera to the picture plane in pixels; a 50 mm lens when left out" );
	with_keys ( camera, "Ctrl+Alt+Shift+C" );
}