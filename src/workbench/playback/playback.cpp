#include "workbench/playback/playback.h"
#include "comp/project/project.h"
#include "comp/mix/mix.h"
#include "host/speaker/speaker.h"
#include "base/math/math.h"

workbench::playback_state workbench::playback_now;

void workbench::playback_set ( bool playing ) {
	comp::composition* open = comp::project_comp ( comp::project_now.active );

	playback_now.playing = playing && open != nullptr;
	playback_now.last = -1.0;
	playback_now.fed = -1.0;
	host::speaker_stop ( );

	if ( playback_now.playing && ( open->time >= comp::composition_work_end ( *open ) - 0.5 / open->rate || open->time < comp::composition_work_start ( *open ) ) )
		open->time = comp::composition_work_start ( *open );
}

void workbench::playback_feed ( const comp::composition& open ) {
	double rate = static_cast < double > ( comp::footage_rate );
	media::sound mixed;

	if ( !host::speaker_now.allowed || playback_now.muted || !comp::mix_heard ( open ) || !host::speaker_open ( comp::footage_rate ) )
		return;

	if ( playback_now.fed < open.time - 0.02 || playback_now.fed > open.time + 0.6 ) {
		host::speaker_stop ( );
		playback_now.fed = open.time;
	}

	double until = base::least ( open.time + 0.2, open.duration );
	int32_t wanted = base::least ( static_cast < int32_t > ( ( until - playback_now.fed ) * rate ), host::speaker_room ( ) );

	if ( wanted <= 0 )
		return;

	comp::mix_range ( open, playback_now.fed, playback_now.fed + static_cast < double > ( wanted ) / rate, mixed );
	host::speaker_write ( mixed.samples.data ( ), media::sound_frames ( mixed ) );
	playback_now.fed += static_cast < double > ( media::sound_frames ( mixed ) ) / rate;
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

	double start = comp::composition_work_start ( *open );
	double span = comp::composition_work_end ( *open ) - start;

	if ( open->time >= start + span && span > 0.0 )
		open->time = start + ( open->time - start ) - span * static_cast < double > ( static_cast < int64_t > ( ( open->time - start ) / span ) );

	playback_feed ( *open );

	return true;
}