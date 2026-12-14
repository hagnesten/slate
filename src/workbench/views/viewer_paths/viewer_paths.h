#pragma once

#include "comp/composition/composition.h"
#include "comp/property/property.h"
#include "draw/affine/affine.h"
#include "draw/surface/surface.h"

namespace workbench {
	constexpr float viewer_key_size = 7.0f;

	comp::property* viewer_path_property ( comp::layer& which );

	void viewer_path_screen ( const draw::affine& parent, const float* value, float& sx, float& sy );

	void viewer_paths_draw ( comp::composition& open, comp::layer& which );

	bool viewer_paths ( draw::rect stage, comp::composition& open );
}