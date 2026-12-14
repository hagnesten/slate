#pragma once

#include "comp/composition/composition.h"
#include "comp/bezier/bezier.h"
#include "draw/affine/affine.h"
#include "draw/surface/surface.h"

namespace workbench {
	enum class viewer_tool : int32_t {
		SELECT,
		PEN,
		PAINT,
		HAND,
		ZOOM,
		ROTATE,
		ANCHOR,
		SHAPE,
		TYPE,
		PUPPET
	};

	constexpr int32_t viewer_tool_plugin_first = 10;

	constexpr float viewer_point_size = 7.0f;

	constexpr float viewer_point_reach = 7.0f;

	void viewer_to_layer ( const draw::affine& place, float comp_x, float comp_y, float& x, float& y );

	void viewer_layer_screen ( const draw::affine& place, float x, float y, float& sx, float& sy );

	void viewer_mask_draw ( const draw::affine& place, const comp::bezier& path, bool active, int32_t chosen, int32_t index );

	void viewer_masks_draw ( comp::composition& open, const comp::layer& which );

	bool viewer_masks ( draw::rect stage, comp::composition& open );
}