#include "fx/catalog/catalog.h"
#include "fx/blurs/blurs.h"
#include "fx/colors/colors.h"
#include "fx/stylize/stylize.h"
#include "fx/distort/distort.h"
#include "fx/generate/generate.h"
#include "fx/grades/grades.h"
#include "fx/warps/warps.h"
#include "fx/patterns/patterns.h"
#include "fx/finishes/finishes.h"
#include "fx/looks/looks.h"
#include "fx/point_curves/point_curves.h"
#include "fx/joins/joins.h"
#include "fx/channels/channels.h"
#include "fx/scenes/scenes.h"
#include "fx/transitions/transitions.h"
#include "fx/sounds/sounds.h"
#include "fx/tones/tones.h"
#include "fx/perspective/perspective.h"
#include "fx/crafts/crafts.h"
#include "fx/voices/voices.h"
#include "fx/wipes/wipes.h"
#include "fx/keying/keying.h"
#include "fx/time/time.h"
#include "fx/simulate/simulate.h"
#include "fx/maps/maps.h"
#include "fx/strokes/strokes.h"
#include "fx/brushes/brushes.h"
#include "fx/extras/extras.h"
#include "fx/finals/finals.h"
#include "fx/color_shaders/color_shaders.h"
#include "fx/blur_shaders/blur_shaders.h"
#include "fx/tone_shaders/tone_shaders.h"
#include "fx/grade_shaders/grade_shaders.h"
#include "fx/channel_shaders/channel_shaders.h"
#include "fx/hue_shaders/hue_shaders.h"
#include "fx/stylize_shaders/stylize_shaders.h"
#include "fx/distort_shaders/distort_shaders.h"
#include "fx/warp_shaders/warp_shaders.h"
#include "fx/pattern_shaders/pattern_shaders.h"
#include "fx/finish_shaders/finish_shaders.h"
#include "fx/scene_shaders/scene_shaders.h"
#include "fx/wipe_shaders/wipe_shaders.h"
#include "fx/craft_shaders/craft_shaders.h"
#include "fx/extra_shaders/extra_shaders.h"
#include "fx/final_shaders/final_shaders.h"
#include "fx/table_shaders/table_shaders.h"
#include "fx/key_shaders/key_shaders.h"
#include "fx/brush_shaders/brush_shaders.h"
#include "fx/map_shaders/map_shaders.h"
#include "fx/time_shaders/time_shaders.h"
#include "fx/simulate_shaders/simulate_shaders.h"
#include "fx/union_shaders/union_shaders.h"
#include "fx/paint_shaders/paint_shaders.h"
#include "fx/matte_shaders/matte_shaders.h"
#include "fx/controls/controls.h"
#include "fx/grading/grading.h"
#include "fx/grading_shaders/grading_shaders.h"
#include "fx/channel_math/channel_math.h"
#include "fx/channel_math_shaders/channel_math_shaders.h"
#include "fx/grain_noise/grain_noise.h"
#include "fx/grain_noise_shaders/grain_noise_shaders.h"
#include "fx/utility/utility.h"
#include "fx/reveals/reveals.h"
#include "fx/conversions/conversions.h"
#include "fx/color_tools/color_tools.h"
#include "fx/directed_blurs/directed_blurs.h"
#include "fx/bends/bends.h"
#include "fx/benders/benders.h"
#include "fx/blobs/blobs.h"
#include "fx/upscales/upscales.h"
#include "fx/mask_warps/mask_warps.h"
#include "fx/shutters/shutters.h"
#include "fx/lettering/lettering.h"
#include "fx/scribbles/scribbles.h"
#include "fx/bolts/bolts.h"
#include "fx/generators/generators.h"
#include "fx/keys/keys.h"
#include "fx/stylings/stylings.h"
#include "fx/flips/flips.h"
#include "fx/turbulence/turbulence.h"
#include "fx/time_blurs/time_blurs.h"
#include "fx/worlds/worlds.h"
#include "fx/swarms/swarms.h"
#include "fx/depths/depths.h"
#include "fx/sound_tools/sound_tools.h"
#include "fx/spheres/spheres.h"
#include "fx/sphere_looks/sphere_looks.h"
#include "fx/lumetri/lumetri.h"
#include "base/strings/strings.h"

base::list < fx::kind > fx::catalog_now;

fx::kind& fx::catalog_add ( const char* name, const char* title, const char* group, const char* about, apply_type apply ) {
	kind& made = catalog_now.emplace ( );

	made.name = name;
	made.title = title;
	made.group = group;
	made.about = about;
	made.apply = apply;

	return made;
}

fx::kind& fx::with_number ( kind& on, const char* name, float start, float low, float high, const char* about ) {
	if ( on.param_count >= param_room )
		return on;

	param& made = on.params [ on.param_count++ ];

	made.name = name;
	made.size = 1;
	made.start [ 0 ] = start;
	made.low = low;
	made.high = high;
	made.about = about;
	made.pixels = about && base::find_loose ( about, "pixel" ) >= 0;

	return on;
}

fx::kind& fx::with_color ( kind& on, const char* name, uint32_t rgb, const char* about ) {
	if ( on.param_count >= param_room )
		return on;

	param& made = on.params [ on.param_count++ ];

	made.name = name;
	made.size = 4;
	made.start [ 0 ] = static_cast < float > ( ( rgb >> 16 ) & 255 ) / 255.0f;
	made.start [ 1 ] = static_cast < float > ( ( rgb >> 8 ) & 255 ) / 255.0f;
	made.start [ 2 ] = static_cast < float > ( rgb & 255 ) / 255.0f;
	made.start [ 3 ] = 1.0f;
	made.tint = true;
	made.about = about;

	return on;
}

fx::kind& fx::with_values ( kind& on, const char* name, const float* start, float low, float high, const char* about ) {
	if ( on.param_count >= param_room )
		return on;

	param& made = on.params [ on.param_count++ ];

	made.name = name;
	made.size = 4;

	for ( int32_t i = 0; i < 4; i++ )
		made.start [ i ] = start [ i ];

	made.low = low;
	made.high = high;
	made.about = about;

	return on;
}

fx::kind& fx::with_point ( kind& on, const char* name, float x, float y, const char* about ) {
	if ( on.param_count >= param_room )
		return on;

	param& made = on.params [ on.param_count++ ];

	made.name = name;
	made.size = 2;
	made.start [ 0 ] = x;
	made.start [ 1 ] = y;
	made.low = -100000.0f;
	made.high = 100000.0f;
	made.about = about;
	made.pixels = about && base::find_loose ( about, "pixel" ) >= 0;

	return on;
}

fx::kind& fx::with_shade ( kind& on, const char* source ) {
	on.shade = source;

	return on;
}

bool fx::shade_named ( const char* name, const char* source ) {
	for ( kind& each : catalog_now ) {
		if ( base::equal ( each.name, name ) ) {
			each.shade = source;

			return true;
		}
	}

	return false;
}

bool fx::prepare_named ( const char* name, prepare_type prepare ) {
	for ( kind& each : catalog_now ) {
		if ( base::equal ( each.name, name ) ) {
			each.prepare = prepare;

			return true;
		}
	}

	return false;
}

bool fx::rounds_named ( const char* name, round_type rounds ) {
	for ( kind& each : catalog_now ) {
		if ( base::equal ( each.name, name ) ) {
			each.rounds = rounds;

			return true;
		}
	}

	return false;
}

void fx::catalog_fill ( ) {
	if ( !catalog_now.empty ( ) )
		return;

	blurs_add ( );
	colors_add ( );
	stylize_add ( );
	distort_add ( );
	generate_add ( );
	grades_add ( );
	warps_add ( );
	patterns_add ( );
	finishes_add ( );
	looks_add ( );
	point_curves_add ( );
	joins_add ( );
	tones_add ( );
	perspective_add ( );
	crafts_add ( );
	voices_add ( );
	wipes_add ( );
	keying_add ( );
	time_add ( );
	simulate_add ( );
	maps_add ( );
	strokes_add ( );
	brushes_add ( );
	extras_add ( );
	finals_add ( );
	channels_add ( );
	scenes_add ( );
	transitions_add ( );
	sounds_add ( );
	controls_add ( );
	grading_add ( );
	channel_math_add ( );
	grain_noise_add ( );
	utility_add ( );
	reveals_add ( );
	conversions_add ( );
	color_tools_add ( );
	directed_blurs_add ( );
	bends_add ( );
	benders_add ( );
	blobs_add ( );
	upscales_add ( );
	mask_warps_add ( );
	shutters_add ( );
	lettering_add ( );
	scribbles_add ( );
	bolts_add ( );
	generators_add ( );
	keys_add ( );
	stylings_add ( );
	flips_add ( );
	turbulence_add ( );
	time_blurs_add ( );
	worlds_add ( );
	swarms_add ( );
	depths_add ( );
	sound_tools_add ( );
	spheres_add ( );
	sphere_looks_add ( );
	lumetri_add ( );
	color_shaders_add ( );
	blur_shaders_add ( );
	tone_shaders_add ( );
	grade_shaders_add ( );
	channel_shaders_add ( );
	hue_shaders_add ( );
	stylize_shaders_add ( );
	distort_shaders_add ( );
	warp_shaders_add ( );
	pattern_shaders_add ( );
	finish_shaders_add ( );
	scene_shaders_add ( );
	wipe_shaders_add ( );
	perspective_shaders_add ( );
	craft_shaders_add ( );
	extra_shaders_add ( );
	final_shaders_add ( );
	table_shaders_add ( );
	key_shaders_add ( );
	brush_shaders_add ( );
	map_shaders_add ( );
	time_shaders_add ( );
	simulate_shaders_add ( );
	union_shaders_add ( );
	paint_shaders_add ( );
	matte_shaders_add ( );
	grading_shaders_add ( );
	channel_math_shaders_add ( );
	grain_noise_shaders_add ( );
}

const fx::kind* fx::catalog_find ( const char* name ) {
	catalog_fill ( );

	for ( const kind& each : catalog_now )
		if ( base::equal_loose ( each.name, name ) )
			return &each;

	return nullptr;
}