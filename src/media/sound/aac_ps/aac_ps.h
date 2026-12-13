#pragma once

#include "media/sound/aac_ps_state/aac_ps_state.h"

namespace media {
	void ps_hybrid_filter ( float ( *out ) [ 2 ], const float ( *in ) [ 2 ], const float* filter, int32_t stride, int32_t count );

	void ps_hybrid_two ( const float ( *in ) [ 2 ], float ( *out ) [ ps_slots ] [ 2 ], bool reverse );

	void ps_hybrid_analysis ( ps_state& ps, float x [ 2 ] [ 38 ] [ 64 ] );

	void ps_hybrid_synthesis ( float x [ 2 ] [ 38 ] [ 64 ], float in [ ps_max_bands ] [ ps_slots ] [ 2 ], bool is34 );

	void ps_decorrelation ( ps_state& ps );

	void ps_map_index ( int8_t* mapped, const int8_t* values, int32_t count, bool to34, bool full );

	void ps_map_values ( float* values, bool to34 );

	void ps_stereo ( ps_state& ps );

	void ps_apply ( ps_state& ps, float left [ 2 ] [ 38 ] [ 64 ], float right [ 2 ] [ 38 ] [ 64 ], int32_t top );
}