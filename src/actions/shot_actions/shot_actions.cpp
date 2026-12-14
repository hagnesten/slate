#include "actions/shot_actions/shot_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "actions/listen_actions/listen_actions.h"
#include "comp/project/project.h"
#include "comp/footage/footage.h"
#include "comp/source_cuts/source_cuts.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

comp::footage* actions::shot_movie ( const base::json& args, double& sensitivity, base::writer& error ) {
	const char* name = base::json_text ( args, "footage", "" );
	comp::footage* found = comp::project_find_footage ( name );

	sensitivity = base::json_number ( args, "sensitivity", 50.0 );

	if ( !found ) {
		error.add ( "no footage '" ).add ( name ).add ( "'; import it first with footage_import" );

		return nullptr;
	}

	if ( found->film.frames.count ( ) < 2 || found->film.stills || found->film.rate <= 0.0 ) {
		error.add ( "'" ).add ( found->name.get ( ) ).add ( "' is not a movie" );

		return nullptr;
	}

	if ( sensitivity < 0.0 || sensitivity > 100.0 ) {
		error.add ( "sensitivity must be 0 to 100" );

		return nullptr;
	}

	if ( !comp::source_cuts_find ( *found, sensitivity ) ) {
		error.add ( "could not read the frames of '" ).add ( found->name.get ( ) ).add ( "'" );

		return nullptr;
	}

	return found;
}

bool actions::footage_scenes ( const base::json& args, base::json& result, base::writer& error ) {
	double sensitivity = 50.0;
	comp::footage* found = shot_movie ( args, sensitivity, error );

	if ( !found )
		return false;

	comp::composition* marked = nullptr;

	if ( base::json_flag ( args, "markers", false ) && !( marked = args_comp ( args, error ) ) )
		return false;

	base::json& times = base::json_set ( result, "cuts" );
	base::json& shots = base::json_set ( result, "shots" );
	double start = 0.0;
	double length = static_cast < double > ( found->film.frames.count ( ) ) / found->film.rate;
	int32_t count = found->cuts.count ( );

	times.kind = base::json_kind::ARRAY;
	shots.kind = base::json_kind::ARRAY;

	for ( int32_t i = 0; i <= count; i++ ) {
		double end = i < count ? found->cuts [ i ] : length;
		base::json& shot = base::json_add ( shots );

		shot.kind = base::json_kind::OBJECT;
		base::json_put ( shot, "start", start );
		base::json_put ( shot, "end", end );

		if ( i < count ) {
			base::json& at = base::json_add ( times );

			at.kind = base::json_kind::NUMBER;
			at.number = end;

			if ( marked && end <= marked->duration )
				listen_mark ( *marked, end, "Cut" );
		}

		start = end;
	}

	base::json_put ( result, "footage", found->name.get ( ) );
	base::json_put ( result, "count", static_cast < double > ( count + 1 ) );

	return true;
}

bool actions::footage_span ( const base::json& args, base::json& result, base::writer& error ) {
	double sensitivity = 50.0;
	comp::footage* found = shot_movie ( args, sensitivity, error );

	if ( !found )
		return false;

	double length = static_cast < double > ( found->film.frames.count ( ) ) / found->film.rate;
	double time = base::json_number ( args, "time", 0.0 );

	if ( time < 0.0 || time >= length ) {
		error.add ( "time must be inside the movie, 0 to " ).fixed ( length, 3 ).add ( " seconds" );

		return false;
	}

	double previous = 0.0;
	double next = 0.0;
	double after = comp::source_cuts_clean ( *found, time, previous, next );

	base::json_put ( result, "footage", found->name.get ( ) );
	base::json_put ( result, "time", time );
	base::json_put ( result, "shot_start", previous );
	base::json_put ( result, "shot_end", next );
	base::json_put ( result, "clean_before", time - previous );
	base::json_put ( result, "clean_after", after );

	return true;
}

bool actions::layer_cuts ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;
	double sensitivity = base::json_number ( args, "sensitivity", 50.0 );

	if ( !found )
		return false;

	comp::footage* source = found->kind == comp::layer_kind::FOOTAGE ? comp::project_footage ( found->source ) : nullptr;

	if ( !source || source->film.frames.count ( ) < 2 || source->film.stills ) {
		error.add ( "'" ).add ( found->name.get ( ) ).add ( "' is not a movie layer" );

		return false;
	}

	if ( sensitivity < 0.0 || sensitivity > 100.0 ) {
		error.add ( "sensitivity must be 0 to 100" );

		return false;
	}

	if ( !comp::source_cuts_find ( *source, sensitivity ) ) {
		error.add ( "could not read the frames of '" ).add ( source->name.get ( ) ).add ( "'" );

		return false;
	}

	base::list < double > inside;

	comp::source_cuts_in_layer ( *in, *found, inside );

	base::json& times = base::json_set ( result, "cuts" );

	times.kind = base::json_kind::ARRAY;

	for ( double each : inside ) {
		base::json& at = base::json_add ( times );

		at.kind = base::json_kind::NUMBER;
		at.number = each;
	}

	base::json_put ( result, "layer", found->name.get ( ) );
	base::json_put ( result, "clean", inside.empty ( ) );

	if ( !inside.empty ( ) ) {
		base::writer warning;

		warning.add ( "'" ).add ( found->name.get ( ) ).add ( "' shows a cut from its source at " ).fixed ( inside [ 0 ], 3 ).add ( " s" );

		if ( inside.count ( ) > 1 )
			warning.add ( " and " ).number ( inside.count ( ) - 1 ).add ( " more" );

		base::json_put ( result, "warning", warning.get ( ) );
	}

	return true;
}

void actions::shot_actions_add ( ) {
	action& scenes = registry_add ( "footage_scenes", "Scene edit detection", "File", "Finds the cuts between shots in a movie and lists each shot's start and end, optionally as markers on a composition.", footage_scenes, true );

	with_text ( scenes, "footage", true, "Footage name, path or id:<number>" );
	with_number ( scenes, "sensitivity", false, "0 finds only hard cuts, 100 finds soft changes too; 50 when left out" );
	with_flag ( scenes, "markers", false, "true puts a marker at each cut on the composition" );
	with_text ( scenes, "comp", false, "Composition for the markers; the open one when left out" );

	action& span = registry_add ( "footage_span", "Clean span of a shot", "File", "Says how long a movie runs from a time before the next cut inside it, and since the last one, so a clip can be used without a hidden cut showing.", footage_span, false );

	with_text ( span, "footage", true, "Footage name, path or id:<number>" );
	with_number ( span, "time", true, "Time in the movie, in seconds" );
	with_number ( span, "sensitivity", false, "0 finds only hard cuts, 100 finds soft changes too; 50 when left out" );

	action& cuts = registry_add ( "layer_cuts", "Find hidden cuts in a layer", "Layer", "Lists where a movie layer shows a cut from inside its source, in composition time, so a clip that jumps shots mid-way can be trimmed or replaced. The timeline marks them on the layer bar.", layer_cuts, false );

	with_text ( cuts, "comp", false, "Composition name; the open one when left out" );
	with_text ( cuts, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_number ( cuts, "sensitivity", false, "0 finds only hard cuts, 100 finds soft changes too; 50 when left out" );
}