#pragma once

#include "media/sound/clip/clip.h"

namespace proof {
	void beat_track ( media::sound& out, double tempo, double start, double seconds );

	bool beat_grid_reads_known_tempos ( );

	bool beat_tools_cut_snap_and_keep ( );
}