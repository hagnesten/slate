#pragma once

#include "draw/surface/surface.h"
#include "draw/canvas/canvas.h"
#include "comp/composition/composition.h"

namespace workbench {
	constexpr int64_t preview_budget_start = 2048;

	struct preview_frame {
		uint64_t comp = 0;
		int64_t frame = 0;
		uint64_t key = 0;
		int32_t width = 0;
		int32_t height = 0;
		uint64_t used = 0;
		base::list < uint32_t > pixels;
	};

	struct preview_state {
		base::list < preview_frame > frames;
		int64_t budget_mb = preview_budget_start;
		uint64_t clock = 0;
		bool region = false;
		int32_t region_x = 0;
		int32_t region_y = 0;
		int32_t region_w = 0;
		int32_t region_h = 0;
		bool proxies = false;
		int32_t view_w = 0;
		int32_t view_h = 0;
		draw::canvas scratch;
		bool drafts = true;
	};

	extern preview_state preview_now;

	int64_t preview_index ( const comp::composition& open, double time );

	uint64_t preview_key ( );

	int64_t preview_bytes ( );

	preview_frame* preview_find ( const comp::composition& open, int64_t frame, int32_t width, int32_t height );

	void preview_trim ( );

	void preview_store ( const comp::composition& open, int64_t frame, const draw::canvas& picture, int32_t width, int32_t height );

	void preview_show ( const preview_frame& cached, draw::surface& target, draw::rect area );

	float preview_draft ( const comp::composition& open );

	void preview_compose ( const comp::composition& open, double time, draw::canvas& out );

	int32_t preview_cached ( const comp::composition& open, int64_t first, int64_t last );

	void preview_clear ( );
}