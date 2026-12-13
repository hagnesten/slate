#include "actions/scene_actions/scene_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "comp/scene/scene.h"
#include "comp/project/project.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void actions::scene_value ( const comp::composition& in, comp::layer& on, const char* name, int32_t size, const float* values ) {
	comp::property* found = comp::layer_property ( on, name );

	if ( !found ) {
		on.properties.push ( comp::property_make ( name, size, values [ 0 ], size > 1 ? values [ 1 ] : 0.0f, size > 2 ? values [ 2 ] : 0.0f, size > 3 ? values [ 3 ] : 0.0f ) );

		return;
	}

	if ( found->keys.empty ( ) )
		comp::property_set ( *found, values );
	else
		comp::property_set_key ( *found, in.time, values );
}

bool actions::scene_number ( const base::json& args, const char* key, double low, double high, comp::composition& in, comp::layer& on, const char* name, base::writer& error ) {
	if ( !base::json_find ( args, key ) )
		return true;

	double value = base::json_number ( args, key, low );

	if ( value < low || value > high ) {
		error.add ( key ).add ( " must be between " ).fixed ( low, 0 ).add ( " and " ).fixed ( high, 0 );

		return false;
	}

	float values [ 4 ] = { static_cast < float > ( value ), 0.0f, 0.0f, 0.0f };

	scene_value ( in, on, name, 1, values );

	return true;
}

comp::layer* actions::scene_find ( comp::composition& in, const base::json& args, comp::layer_kind kind, base::writer& error ) {
	if ( base::json_find ( args, "layer" ) ) {
		comp::layer* named = args_layer ( in, args, error );

		if ( named && named->kind != kind ) {
			error.add ( "'" ).add ( named->name.get ( ) ).add ( kind == comp::layer_kind::LIGHT ? "' is not a light" : "' is not a camera" );

			return nullptr;
		}

		return named;
	}

	for ( comp::layer& each : in.layers )
		if ( each.kind == kind )
			return &each;

	error.add ( kind == comp::layer_kind::LIGHT ? "the composition has no light; add one with layer_add_light" : "the composition has no camera; add one with layer_add_camera" );

	return nullptr;
}

bool actions::layer_material ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	float side [ 4 ] = { };
	int32_t count = 0;

	if ( !on )
		return false;

	if ( !on->deep || on->kind == comp::layer_kind::CAMERA || on->kind == comp::layer_kind::LIGHT ) {
		error.add ( "'" ).add ( on->name.get ( ) ).add ( "' is not a 3D layer; turn on layer_3d first" );

		return false;
	}

	if ( base::json_find ( args, "side_color" ) && ( !args_values ( base::json_text ( args, "side_color", "" ), side, count ) || count < 3 ) ) {
		error.add ( "side_color must look like #808080" );

		return false;
	}

	if ( !scene_number ( args, "extrusion", 0.0, 10000.0, *in, *on, "extrusion", error ) )
		return false;

	if ( count >= 3 ) {
		side [ 3 ] = 1.0f;
		scene_value ( *in, *on, "side_color", 4, side );
	}

	on->casts_shadows = base::json_flag ( args, "casts_shadows", on->casts_shadows );
	on->accepts_shadows = base::json_flag ( args, "accepts_shadows", on->accepts_shadows );
	on->accepts_lights = base::json_flag ( args, "accepts_lights", on->accepts_lights );

	float thick [ 4 ] = { };
	const comp::property* extrusion = comp::layer_property ( *on, "extrusion" );

	if ( extrusion )
		comp::property_at ( *extrusion, in->time, thick );

	base::json_put ( result, "layer", on->name.get ( ) );
	base::json_put ( result, "casts_shadows", on->casts_shadows );
	base::json_put ( result, "accepts_shadows", on->accepts_shadows );
	base::json_put ( result, "accepts_lights", on->accepts_lights );
	base::json_put ( result, "extrusion", static_cast < double > ( thick [ 0 ] ) );

	return true;
}

bool actions::light_set ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? scene_find ( *in, args, comp::layer_kind::LIGHT, error ) : nullptr;
	const char* kind = base::json_text ( args, "kind", "" );
	float aim [ 4 ] = { };
	int32_t count = 0;
	int32_t picked = -1;

	if ( !on )
		return false;

	for ( int32_t i = 0; i < comp::light_kind_count; i++ )
		if ( base::equal_loose ( kind, comp::light_kind_names [ i ] ) )
			picked = i;

	if ( kind [ 0 ] && picked < 0 ) {
		error.add ( "kind must be point, spot, parallel or ambient" );

		return false;
	}

	if ( base::json_find ( args, "aim" ) && ( !args_values ( base::json_text ( args, "aim", "" ), aim, count ) || count < 2 ) ) {
		error.add ( "aim is the point the light looks at, such as 960,540,0" );

		return false;
	}

	if ( !scene_number ( args, "cone_angle", 1.0, 180.0, *in, *on, "cone_angle", error ) || !scene_number ( args, "cone_feather", 0.0, 100.0, *in, *on, "cone_feather", error ) || !scene_number ( args, "shadow_darkness", 0.0, 100.0, *in, *on, "shadow_darkness", error ) || !scene_number ( args, "shadow_diffusion", 0.0, 200.0, *in, *on, "shadow_diffusion", error ) )
		return false;

	if ( count >= 2 )
		scene_value ( *in, *on, "aim", 3, aim );

	if ( picked >= 0 )
		on->light_kind = picked;

	on->light_shadows = base::json_flag ( args, "shadows", on->light_shadows );
	base::json_put ( result, "light", on->name.get ( ) );
	base::json_put ( result, "kind", comp::light_kind_names [ base::clamp ( on->light_kind, 0, comp::light_kind_count - 1 ) ] );
	base::json_put ( result, "shadows", on->light_shadows );

	return true;
}

bool actions::camera_focus ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? scene_find ( *in, args, comp::layer_kind::CAMERA, error ) : nullptr;

	if ( !on )
		return false;

	if ( !scene_number ( args, "distance", 1.0, 1000000.0, *in, *on, "focus_distance", error ) || !scene_number ( args, "aperture", 0.0, 2000.0, *in, *on, "aperture", error ) )
		return false;

	bool given = base::json_find ( args, "distance" ) || base::json_find ( args, "aperture" );

	on->focus_blur = base::json_flag ( args, "on", given ? true : !on->focus_blur );

	if ( on->focus_blur && !comp::layer_property ( *on, "aperture" ) ) {
		float values [ 4 ] = { 25.0f, 0.0f, 0.0f, 0.0f };

		scene_value ( *in, *on, "aperture", 1, values );
	}

	if ( on->focus_blur && !comp::layer_property ( *on, "focus_distance" ) ) {
		float zoom [ 4 ] = { static_cast < float > ( in->width ) * 1.3889f, 0.0f, 0.0f, 0.0f };
		const comp::property* lens = comp::layer_property ( *on, "zoom" );

		if ( lens )
			comp::property_at ( *lens, in->time, zoom );

		scene_value ( *in, *on, "focus_distance", 1, zoom );
	}

	base::json_put ( result, "camera", on->name.get ( ) );
	base::json_put ( result, "depth_of_field", on->focus_blur );

	return true;
}

void actions::scene_actions_add ( ) {
	action& material = registry_add ( "layer_material", "3D material", "Layer", "Sets how a 3D layer takes part in the scene: whether it casts and accepts shadows and accepts lights, how deep it is extruded, and the color of its extruded sides.", layer_material, true );

	with_text ( material, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_flag ( material, "casts_shadows", false, "true lets lights with shadows cast this layer's shadow onto other 3D layers" );
	with_flag ( material, "accepts_shadows", false, "false keeps shadows off this layer" );
	with_flag ( material, "accepts_lights", false, "false shows the layer at full brightness whatever the lights" );
	with_number ( material, "extrusion", false, "Depth in pixels the layer's shape is extruded back into the scene; 0 is flat" );
	with_text ( material, "side_color", false, "Color of the extruded sides, such as #808080; the layer's own colors when left out" );

	action& light = registry_add ( "light_set", "Light options", "Layer", "Sets a light's kind (point, spot, parallel or ambient), where it aims, its cone, and whether it casts shadows and how dark and soft they are.", light_set, true );

	with_text ( light, "layer", false, "Light name; the first light when left out" );
	with_text ( light, "kind", false, "point, spot, parallel or ambient" );
	with_text ( light, "aim", false, "Point the light looks at for spot and parallel lights, such as 960,540,0" );
	with_number ( light, "cone_angle", false, "Spot cone angle in degrees, 1 to 180" );
	with_number ( light, "cone_feather", false, "Softness of the spot's edge in percent" );
	with_flag ( light, "shadows", false, "true casts shadows from layers that cast them" );
	with_number ( light, "shadow_darkness", false, "Shadow darkness in percent" );
	with_number ( light, "shadow_diffusion", false, "Shadow softness in pixels" );

	action& focus = registry_add ( "camera_focus", "Depth of field", "Layer", "Turns a camera's depth of field on or off and sets the distance in focus and the aperture; 3D layers nearer or farther than the focus distance blur.", camera_focus, true );

	with_text ( focus, "layer", false, "Camera name; the first camera when left out" );
	with_flag ( focus, "on", false, "true blurs out-of-focus layers; switches when nothing else is given" );
	with_number ( focus, "distance", false, "Distance from the camera in focus, in pixels" );
	with_number ( focus, "aperture", false, "Lens opening in pixels; larger blurs more" );
}