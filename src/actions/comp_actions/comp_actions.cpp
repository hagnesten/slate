#include "actions/comp_actions/comp_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "comp/project/project.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool actions::comp_create ( const base::json& args, base::json& result, base::writer& error ) {
	const char* name = base::json_text ( args, "name", "" );
	double width = base::json_number ( args, "width", 1920.0 );
	double height = base::json_number ( args, "height", 1080.0 );
	double rate = base::json_number ( args, "rate", 24.0 );
	double duration = base::json_number ( args, "duration", 10.0 );
	base::writer made_name;

	if ( width < 1.0 || width > 30000.0 || height < 1.0 || height > 30000.0 ) {
		error.add ( "width and height must be between 1 and 30000 pixels" );

		return false;
	}

	if ( rate < 1.0 || rate > 999.0 || duration <= 0.0 || duration > 10800.0 ) {
		error.add ( "rate must be 1 to 999 frames per second and duration up to 3 hours" );

		return false;
	}

	if ( name [ 0 ] && comp::project_find ( name ) ) {
		error.add ( "a composition named '" ).add ( name ).add ( "' already exists" );

		return false;
	}

	if ( !name [ 0 ] ) {
		made_name.add ( "Comp " ).number ( comp::project_now.comps.count ( ) + 1 );
		name = made_name.get ( );
	}

	describe_comp ( comp::project_add ( name, static_cast < int32_t > ( width ), static_cast < int32_t > ( height ), rate, duration ), result );

	return true;
}

bool actions::comp_list ( const base::json& args, base::json& result, base::writer& error ) {
	base::json& comps = base::json_set ( result, "compositions" );

	comps.kind = base::json_kind::ARRAY;

	for ( const comp::composition& each : comp::project_now.comps )
		describe_comp ( each, base::json_add ( comps ) );

	return true;
}

bool actions::comp_remove ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* found = args_comp ( args, error );

	if ( !found )
		return false;

	base::json_put ( result, "removed", found->name.get ( ) );

	return comp::project_remove ( found->id );
}

bool actions::comp_set ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* found = args_comp ( args, error );
	const char* name = base::json_text ( args, "name", "" );
	const char* background = base::json_text ( args, "background", "" );

	if ( !found )
		return false;

	if ( name [ 0 ] ) {
		comp::composition* other = comp::project_find ( name );

		if ( other && other != found ) {
			error.add ( "a composition named '" ).add ( name ).add ( "' already exists" );

			return false;
		}

		found->name = base::text ( name );
	}

	if ( background [ 0 ] ) {
		float parts [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		int32_t count = 0;

		if ( !args_values ( background, parts, count ) || count < 3 ) {
			error.add ( "background must be a color such as #101820" );

			return false;
		}

		for ( int32_t i = 0; i < 4; i++ )
			found->background [ i ] = parts [ i ];
	}

	found->width = static_cast < int32_t > ( base::clamp ( base::json_number ( args, "width", found->width ), 1.0, 30000.0 ) );
	found->height = static_cast < int32_t > ( base::clamp ( base::json_number ( args, "height", found->height ), 1.0, 30000.0 ) );
	found->rate = base::clamp ( base::json_number ( args, "rate", found->rate ), 1.0, 999.0 );
	found->duration = base::clamp ( base::json_number ( args, "duration", found->duration ), 0.001, 10800.0 );
	found->shutter = base::clamp ( base::json_number ( args, "shutter", found->shutter ), 0.0, 720.0 );
	found->blur_samples = static_cast < int32_t > ( base::clamp ( base::json_number ( args, "blur_samples", static_cast < double > ( found->blur_samples ) ), 1.0, 64.0 ) );
	found->hide_shy = base::json_flag ( args, "hide_shy", found->hide_shy );
	found->blur_on = base::json_flag ( args, "motion_blur", found->blur_on );
	found->blend_on = base::json_flag ( args, "frame_blend", found->blend_on );
	describe_comp ( *found, result );

	return true;
}

bool actions::comp_open ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* found = args_comp ( args, error );

	if ( !found )
		return false;

	comp::project_now.active = found->id;
	describe_comp ( *found, result );

	return true;
}

bool actions::comp_time ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* found = args_comp ( args, error );

	if ( !found )
		return false;

	double frame = base::json_number ( args, "frame", -1.0 );
	double time = frame >= 0.0 ? frame / found->rate : base::json_number ( args, "time", found->time );

	found->time = base::clamp ( time, 0.0, found->duration );
	base::json_put ( result, "time", found->time );
	base::json_put ( result, "frame", static_cast < double > ( static_cast < int64_t > ( found->time * found->rate + 0.5 ) ) );

	return true;
}

bool actions::comp_step ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* found = args_comp ( args, error );

	if ( !found )
		return false;

	const char* to = base::json_text ( args, "to", "" );
	double frames = base::json_number ( args, "frames", 1.0 );
	double frame = static_cast < double > ( static_cast < int64_t > ( found->time * found->rate + 0.5 ) ) + frames;
	double last = static_cast < double > ( static_cast < int64_t > ( found->duration * found->rate + 0.5 ) ) - 1.0;

	if ( to [ 0 ] && !base::equal ( to, "start" ) && !base::equal ( to, "end" ) ) {
		error.add ( "'to' must be start or end" );

		return false;
	}

	if ( base::equal ( to, "start" ) )
		frame = 0.0;

	if ( base::equal ( to, "end" ) )
		frame = last;

	frame = base::clamp ( frame, 0.0, base::most ( last, 0.0 ) );
	found->time = frame / found->rate;
	base::json_put ( result, "time", found->time );
	base::json_put ( result, "frame", frame );

	return true;
}

void actions::comp_actions_add ( ) {
	action& create = registry_add ( "comp_create", "New composition", "Composition", "Creates a composition and opens it. Defaults: 1920 x 1080, 24 frames per second, 10 seconds.", comp_create, true );

	with_text ( create, "name", false, "Name; must be unique" );
	with_number ( create, "width", false, "Width in pixels" );
	with_number ( create, "height", false, "Height in pixels" );
	with_number ( create, "rate", false, "Frames per second" );
	with_number ( create, "duration", false, "Length in seconds" );
	with_keys ( create, "Ctrl+N" );
	registry_add ( "comp_list", "List compositions", "Composition", "Lists every composition in the project.", comp_list, false );
	with_text ( registry_add ( "comp_remove", "Delete composition", "Composition", "Deletes a composition and its layers.", comp_remove, true ), "comp", false, "Composition name; the open one when left out" );

	action& set = registry_add ( "comp_set", "Composition settings", "Composition", "Changes the name, size, rate, duration or background of a composition.", comp_set, true );

	with_text ( set, "comp", false, "Composition name; the open one when left out" );
	with_text ( set, "name", false, "New name" );
	with_number ( set, "width", false, "Width in pixels" );
	with_number ( set, "height", false, "Height in pixels" );
	with_number ( set, "rate", false, "Frames per second" );
	with_number ( set, "duration", false, "Length in seconds" );
	with_text ( set, "background", false, "Background color, for example #101820" );
	with_number ( set, "shutter", false, "Motion blur shutter angle in degrees, 0 to 720; 180 is the film look" );
	with_number ( set, "blur_samples", false, "Motion blur quality, 1 to 64 samples per frame" );
	with_flag ( set, "hide_shy", false, "Hide shy layers from the timeline; they still render" );
	with_flag ( set, "motion_blur", false, "Master switch for motion blur on the layers that ask for it" );
	with_flag ( set, "frame_blend", false, "Master switch for frame blending on the layers that ask for it" );
	with_keys ( set, "Ctrl+K" );
	with_text ( registry_add ( "comp_open", "Open composition", "Composition", "Makes a composition the one shown in the viewer and timeline.", comp_open, false ), "comp", true, "Composition name" );

	action& step = registry_add ( "comp_step", "Step frames", "Composition", "Moves the playhead by a number of frames, or to the start or end.", comp_step, false );

	with_text ( step, "comp", false, "Composition name; the open one when left out" );
	with_number ( step, "frames", false, "Frames to move; negative goes back; 1 when left out" );
	with_text ( step, "to", false, "start or end" );
	with_keys ( step, "Ctrl+Right" );

	action& time = registry_add ( "comp_time", "Go to time", "Composition", "Moves the playhead. Give seconds or a frame number.", comp_time, false );

	with_text ( time, "comp", false, "Composition name; the open one when left out" );
	with_number ( time, "time", false, "Time in seconds" );
	with_number ( time, "frame", false, "Frame number, starting at 0" );
}