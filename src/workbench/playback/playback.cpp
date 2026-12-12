#include "workbench/playback/playback.h"
#include "comp/project/project.h"

workbench::playback_state workbench::playback_now;

void workbench::playback_set ( bool playing ) {
	comp::composition* open = comp::project_comp ( comp::project_now.active );

	playback_now.playing = playing && open != nullptr;
	playback_now.last = -1.0;

	if ( playback_now.playing && open->time >= open->duration - 0.5 / open->rate )
		open->time = 0.0;
}

bool workbench::playback_step ( double now ) {
	comp::composition* open = comp::project_comp ( comp::project_now.active );

	if ( !playback_now.playing || !open ) {
		playback_now.playing = false;

		return false;
	}

	double passed = playback_now.last < 0.0 ? 0.0 : now - playback_now.last;

	playback_now.last = now;

	if ( passed < 0.0 || passed > 0.5 )
		passed = 0.0;

	open->time += passed;

	if ( open->time >= open->duration )
		open->time -= open->duration * static_cast < double > ( static_cast < int64_t > ( open->time / open->duration ) );

	return true;
}