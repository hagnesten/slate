#pragma once

#include "draw/icons/icons.h"

namespace studio {
	void divider_across ( float x, float y, float width );

	void divider_down ( float x, float y, float height );

	draw::rect pane ( draw::rect area, const char* title, const char* note = nullptr, draw::icon mark = draw::icon::NONE );

	void pane_hint ( draw::rect area, const char* title, const char* detail );

	void pane_hint_in ( draw::rect area, const char* title, const char* detail, draw::color strong, draw::color soft );
}