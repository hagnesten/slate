#pragma once

#include "draw/surface/surface.h"

namespace studio {
	enum class button_kind : int32_t {
		PLAIN,
		PRIMARY,
		QUIET
	};

	float button_width ( const char* text );

	bool button ( uint64_t id, draw::rect area, const char* text, button_kind kind = button_kind::PLAIN );
}