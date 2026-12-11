#pragma once

#include "base/types/types.h"

namespace proof {
	bool checksums_match_published_values ( );

	bool deflate_round_trips ( );

	bool inflate_rejects_damage ( );

	bool png_round_trips ( );

	bool fonts_load_and_rasterize ( );

	bool gif_frames_parse_back ( );
}