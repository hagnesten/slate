#pragma once

#include "draw/type/type.h"
#include "studio/theme/theme.h"

namespace studio {
	enum class align : int32_t {
		LEFT,
		CENTER,
		RIGHT
	};

	float label_width ( const char* text, draw::type_role role );

	void label ( draw::rect area, const char* text, draw::type_role role, draw::color tint, align side = align::LEFT );
}