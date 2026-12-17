#pragma once

#include "draw/icons/icons.h"
#include "comp/composition/composition.h"
#include "workbench/views/timeline_lines/timeline_lines.h"

namespace workbench {
	constexpr float timeline_zoom_most = 64.0f;

	struct timeline_spot {
		uint64_t layer = 0;
		draw::rect area;
	};

	struct timeline_property_spot {
		uint64_t layer = 0;
		base::text property;
		base::text reference;
		draw::rect area;
	};

	struct timeline_state {
		float down = 0.0f;
		float across = 0.0f;
		float zoom = 1.0f;
		float zoom_under = 0.0f;
		float zoom_seconds = 0.0f;
		double start = -1.0;
		draw::rect shown;
		base::list < uint64_t > open;
		bool modes = false;
		float scrub_x = 0.0f;
		base::list < timeline_spot > rows;
		base::list < timeline_spot > rows_before;
		uint64_t whip_from = 0;
		base::list < timeline_property_spot > properties;
		base::list < timeline_property_spot > properties_before;
		uint64_t express_from = 0;
		base::text express_property;
		base::list < timeline_line > lines;
		base::text only;
		base::list < float > places;
		base::list < uint64_t > placed;
		base::list < uint64_t > placed_before;
	};

	constexpr float timeline_names_width = 304.0f;

	extern timeline_state timeline_now;

	void timeline_zoom ( draw::rect view, float fit );

	void timeline_ruler ( draw::rect area, float pixels_per_second, int32_t rate );

	void timeline_beats ( const comp::composition& open, draw::rect lined, draw::rect ruler, float pixels_per_second );

	void timeline_bar_lines ( const comp::composition& open, draw::rect lined, draw::rect lanes, float pixels_per_second );

	void timeline_cached ( const comp::composition& open, draw::rect ruler, float pixels_per_second );

	void timeline_playhead ( draw::rect ruler, draw::rect lanes, float x );

	draw::icon timeline_icon ( comp::layer_kind kind );

	void timeline_row ( comp::composition& in, int32_t index, draw::rect names, draw::rect columns, draw::rect parent, draw::rect lane, float pixels_per_second );

	float timeline_left_width ( );

	float timeline_line_place ( const comp::composition& in, const timeline_line& line, float rest );

	void timeline_view ( draw::rect area );
}