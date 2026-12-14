#pragma once

#include "draw/icons/icons.h"
#include "comp/composition/composition.h"

namespace workbench {
	constexpr float timeline_zoom_most = 64.0f;

	struct timeline_state {
		float down = 0.0f;
		float across = 0.0f;
		float zoom = 1.0f;
		double start = -1.0;
		draw::rect shown;
	};

	extern timeline_state timeline_now;

	void timeline_zoom ( draw::rect view, float fit );

	void timeline_ruler ( draw::rect area, float pixels_per_second, int32_t rate );

	void timeline_beats ( const comp::composition& open, draw::rect lined, draw::rect ruler, float pixels_per_second );

	void timeline_bar_lines ( const comp::composition& open, draw::rect lined, draw::rect lanes, float pixels_per_second );

	void timeline_cached ( const comp::composition& open, draw::rect ruler, float pixels_per_second );

	void timeline_playhead ( draw::rect ruler, draw::rect lanes, float x );

	draw::icon timeline_icon ( comp::layer_kind kind );

	void timeline_row ( comp::composition& in, int32_t index, draw::rect names, draw::rect lane, float pixels_per_second );

	void timeline_view ( draw::rect area );
}