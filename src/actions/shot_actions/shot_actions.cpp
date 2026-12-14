#include "actions/shot_actions/shot_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "actions/listen_actions/listen_actions.h"
#include "comp/project/project.h"
#include "comp/footage/footage.h"
#include "media/video/scene_cuts/scene_cuts.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool actions::footage_scenes ( const base::json& args, base::json& result, base::writer& error ) {
	const char* name = base::json_text ( args, "footage", "" );
	comp::footage* found = comp::project_find_footage ( name );
	double sensitivity = base::json_number ( args, "sensitivity", 50.0 );

	if ( !found ) {
		error.add ( "no footage '" ).add ( name ).add ( "'; import it first with footage_import" );

		return false;
	}

	if ( found->film.frames.count ( ) < 2 || found->film.stills || found->film.rate <= 0.0 ) {
		error.add ( "'" ).add ( name ).add ( "' is not a movie" );

		return false;
	}

	if ( sensitivity < 0.0 || sensitivity > 100.0 ) {
		error.add ( "sensitivity must be 0 to 100" );

		return false;
	}

	comp::composition* marked = nullptr;

	if ( base::json_flag ( args, "markers", false ) && !( marked = args_comp ( args, error ) ) )
		return false;

	base::list < float > distances;
	base::list < int32_t > cuts;
	media::scene_probe before;
	media::scene_probe now;
	media::picture image;
	int32_t frames = found->film.frames.count ( );
	double rate = found->film.rate;

	for ( int32_t i = 0; i < frames; i++ ) {
		bool rough = false;

		if ( !comp::footage_picture ( *found, i, image, rough ) ) {
			distances.push ( 0.0f );

			continue;
		}

		media::scene_probe_of ( image, now );
		distances.push ( i == 0 ? 0.0f : media::scene_distance ( before, now ) );
		before = now;
	}

	media::scene_cuts ( distances, rate, sensitivity, cuts );

	base::json& times = base::json_set ( result, "cuts" );
	base::json& shots = base::json_set ( result, "shots" );
	double start = 0.0;

	times.kind = base::json_kind::ARRAY;
	shots.kind = base::json_kind::ARRAY;

	for ( int32_t i = 0; i <= cuts.count ( ); i++ ) {
		double end = i < cuts.count ( ) ? static_cast < double > ( cuts [ i ] ) / rate : static_cast < double > ( frames ) / rate;
		base::json& shot = base::json_add ( shots );

		shot.kind = base::json_kind::OBJECT;
		base::json_put ( shot, "start", start );
		base::json_put ( shot, "end", end );

		if ( i < cuts.count ( ) ) {
			base::json& at = base::json_add ( times );

			at.kind = base::json_kind::NUMBER;
			at.number = end;

			if ( marked && end <= marked->duration )
				listen_mark ( *marked, end, "Cut" );
		}

		start = end;
	}

	base::json_put ( result, "footage", found->name.get ( ) );
	base::json_put ( result, "count", static_cast < double > ( cuts.count ( ) + 1 ) );

	return true;
}

void actions::shot_actions_add ( ) {
	action& scenes = registry_add ( "footage_scenes", "Scene edit detection", "File", "Finds the cuts between shots in a movie and lists each shot's start and end, optionally as markers on a composition.", footage_scenes, true );

	with_text ( scenes, "footage", true, "Footage name, path or id:<number>" );
	with_number ( scenes, "sensitivity", false, "0 finds only hard cuts, 100 finds soft changes too; 50 when left out" );
	with_flag ( scenes, "markers", false, "true puts a marker at each cut on the composition" );
	with_text ( scenes, "comp", false, "Composition for the markers; the open one when left out" );
}