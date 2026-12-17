#pragma once

#include "draw/icons/icons.h"
#include "draw/type/type.h"

namespace studio {
	enum class button_kind : int32_t {
		PLAIN,
		PRIMARY,
		QUIET,
		IDLE,
		CHOSEN
	};

	float button_width ( const char* text, draw::icon mark = draw::icon::NONE );

	void button_face ( draw::rect area, const char* text, draw::icon mark, draw::type_role role, draw::color tint );

	bool button ( uint64_t id, draw::rect area, const char* text, button_kind kind = button_kind::PLAIN, draw::icon mark = draw::icon::NONE );
}