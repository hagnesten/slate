#pragma once

#include "draw/surface/surface.h"
#include "draw/canvas/canvas.h"
#include "comp/composition/composition.h"
#include "comp/look/look.h"
#include "comp/handles/handles.h"
#include "anim/expressions/faults/faults.h"

namespace workbench {
	enum class viewer_channel : int32_t {
		RGB,
		RED,
		GREEN,
		BLUE,
		ALPHA,
		STRAIGHT,
		COUNT
	};

	struct viewer_state {
		draw::canvas frame;
		uint64_t shown = 0;
		uint64_t stamp = 0;
		double time = -1.0;
		bool angles = false;
		bool rough = false;
		float zoom = 0.0f;
		float center_x = -1.0f;
		float center_y = -1.0f;
		viewer_channel channel = viewer_channel::RGB;
		float exposure = 0.0f;
		bool boundary = false;
		bool rulers = false;
		bool guides_shown = true;
		bool grid = false;
		bool thirds = false;
		bool safe = false;
		float grid_step = 100.0f;
		base::list < float > guides_x;
		base::list < float > guides_y;
		draw::canvas snapshot;
		bool snapshot_shown = false;
		draw::canvas display;
		draw::rect canvas;
		float scale = 1.0f;
		int32_t dragging_guide = -1;
		bool dragging_across = false;
		float pan_from_x = 0.0f;
		float pan_from_y = 0.0f;
		int32_t layout = 1;
		int32_t fault_index = 0;
		int32_t pane = 0;
		comp::look_kind views [ 4 ] = { comp::look_kind::ACTIVE, comp::look_kind::TOP, comp::look_kind::FRONT, comp::look_kind::RIGHT };
		draw::canvas sides [ 4 ];
		uint64_t side_stamps [ 4 ] = { };
		double side_times [ 4 ] = { -1.0, -1.0, -1.0, -1.0 };
		uint64_t side_shown [ 4 ] = { };
		comp::handle_kind grabbed = comp::handle_kind::NONE;
		uint64_t grabbed_layer = 0;
		float grab_x = 0.0f;
		float grab_y = 0.0f;
		bool grab_marked = false;
		comp::grip grab_start;
		int32_t tool = 0;
		int32_t mask_held = -1;
		int32_t point_held = -1;
		int32_t part_held = 0;
		int32_t mask_active = -1;
		int32_t point_active = -1;
		bool point_marked = false;
		int32_t path_held = -1;
		int32_t path_part = 0;
		int32_t path_active = -1;
		bool path_marked = false;
		bool snap = false;
		float snap_x = -1.0f;
		float snap_y = -1.0f;
		float grab_box [ 4 ] = { };
		float path_from [ 2 ] = { };
		float path_start [ 2 ] = { };
	};

	constexpr int32_t viewer_zoom_count = 14;

	extern const float viewer_zoom_levels [ viewer_zoom_count ];

	extern const char* const viewer_channel_names [ static_cast < int32_t > ( viewer_channel::COUNT ) ];

	extern viewer_state viewer_now;

	draw::rect viewer_fit ( draw::rect area, float width, float height, float margin );

	void viewer_transport ( draw::rect bar );

	uint64_t viewer_live_angle ( const comp::composition& open );

	void viewer_cut ( comp::composition& open, int32_t index );

	draw::rect viewer_angles ( draw::rect body, comp::composition& open );

	void viewer_view ( draw::rect area );

	int32_t viewer_fault_count ( const comp::composition& open, const anim::expression_fault*& first, const comp::layer*& owner );

	void viewer_faults ( draw::rect strip, const comp::composition& open );

	const anim::expression_fault* viewer_fault_at ( const comp::composition& open, int32_t index, const comp::layer*& owner );

	bool viewer_fault_reveal ( comp::composition& open, int32_t index );
}