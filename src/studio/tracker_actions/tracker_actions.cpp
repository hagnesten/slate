#include "studio/tracker_actions/tracker_actions.h"
#include "workbench/views/tracker/tracker.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "base/writer/writer.h"

bool studio::tracker_set ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = actions::args_comp ( args, error );

	if ( !in )
		return false;

	workbench::tracker_state next = workbench::tracker_now;

	if ( base::json_find ( args, "x" ) || base::json_find ( args, "y" ) ) {
		next.x = static_cast < float > ( base::json_number ( args, "x", next.x ) );
		next.y = static_cast < float > ( base::json_number ( args, "y", next.y ) );
		next.point_set = true;
	}

	next.size = static_cast < float > ( base::json_number ( args, "size", next.size ) );
	next.search = static_cast < float > ( base::json_number ( args, "search", next.search ) );

	if ( next.point_set && ( next.x < 0.0f || next.y < 0.0f || next.x >= static_cast < float > ( in->width ) || next.y >= static_cast < float > ( in->height ) ) ) {
		error.add ( "the point must lie inside the composition" );

		return false;
	}

	if ( next.size < 4.0f || next.size > 256.0f || next.search < 1.0f || next.search > 256.0f ) {
		error.add ( "size must be 4 to 256 and search 1 to 256 pixels" );

		return false;
	}

	if ( base::json_flag ( args, "clear", false ) )
		next.point_set = false;

	if ( base::json_find ( args, "track" ) ) {
		const comp::layer* track = comp::composition_find ( *in, base::json_text ( args, "track", "" ) );

		if ( !track || !workbench::tracker_is_track ( *track ) ) {
			error.add ( "no track layer named " ).add ( base::json_text ( args, "track", "" ) );

			return false;
		}

		next.track = track->id;
	}

	if ( base::json_find ( args, "target" ) ) {
		const comp::layer* aim = comp::composition_find ( *in, base::json_text ( args, "target", "" ) );

		if ( !aim || workbench::tracker_is_track ( *aim ) ) {
			error.add ( "no layer named " ).add ( base::json_text ( args, "target", "" ) ).add ( " that is not a track" );

			return false;
		}

		next.target = aim->id;
	}

	workbench::tracker_now = next;
	base::json_put ( result, "point_set", next.point_set );
	base::json_put ( result, "x", static_cast < double > ( next.x ) );
	base::json_put ( result, "y", static_cast < double > ( next.y ) );
	base::json_put ( result, "size", static_cast < double > ( next.size ) );
	base::json_put ( result, "search", static_cast < double > ( next.search ) );

	return true;
}

void studio::tracker_actions_add ( ) {
	actions::action& set = actions::registry_add ( "tracker_set", "Tracker panel point", "Animation", "Sets the Tracker panel's point, patch size, search reach, track and target, the same as picking them in the panel; the viewer shows the patch and search boxes around the point.", tracker_set, false );

	actions::with_text ( set, "comp", false, "Composition name; the open one when left out" );
	actions::with_number ( set, "x", false, "Point across, in composition pixels" );
	actions::with_number ( set, "y", false, "Point down, in composition pixels" );
	actions::with_number ( set, "size", false, "Patch size in pixels, 4 to 256" );
	actions::with_number ( set, "search", false, "Search reach in pixels, 1 to 256" );
	actions::with_flag ( set, "clear", false, "true forgets the point" );
	actions::with_text ( set, "track", false, "The track layer the panel's Attach and Stabilize use" );
	actions::with_text ( set, "target", false, "The layer the panel's Attach and Stabilize change" );
}