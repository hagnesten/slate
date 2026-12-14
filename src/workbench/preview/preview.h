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

	struct preview_slice {
		bool active = false;
		uint64_t comp = 0;
		uint64_t key = 0;
		double time = 0.0;
		float draft = 1.0f;
		int32_t next = -1;
		int32_t layers = 0;
		double spent = 0.0;
		bool final = false;
		draw::canvas building;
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
		bool moving = false;
		float adaptive = 1.0f;
		double cost = 0.0;
		double full_cost = 0.0;
		double moved_at = -1.0;
		int32_t last_w = 0;
		int32_t last_h = 0;
		preview_slice slice;
		bool live = false;
		int32_t resolution = 0;
	};

	constexpr double preview_slice_budget = 0.0004;

	constexpr double preview_adapt_slow = 0.0012;

	constexpr double preview_adapt_quick = 0.0003;

	constexpr float preview_adapt_least = 0.125f;

	constexpr double preview_settle = 0.2;

	void preview_motion ( bool moving, double now );

	bool preview_slicing ( const comp::composition& open, bool final );

	void preview_adapt ( double cost );

	bool preview_slice_run ( const comp::composition& open, double time, draw::canvas& out, double& shown_time );

	float preview_adapt_scale ( double cost );

	extern preview_state preview_now;

	int64_t preview_index ( const comp::composition& open, double time );

	uint64_t preview_key ( );

	int64_t preview_bytes ( );

	preview_frame* preview_find ( const comp::composition& open, int64_t frame, int32_t width, int32_t height );

	void preview_trim ( );

	void preview_store ( const comp::composition& open, int64_t frame, const draw::canvas& picture, int32_t width, int32_t height );

	void preview_show ( const preview_frame& cached, draw::surface& target, draw::rect area );

	void preview_show_scaled ( const preview_frame& cached, draw::surface& target, draw::rect area );

	float preview_draft ( const comp::composition& open );

	void preview_compose ( const comp::composition& open, double time, draw::canvas& out );

	int32_t preview_cached ( const comp::composition& open, int64_t first, int64_t last );

	void preview_clear ( );
}