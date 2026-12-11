#pragma once

#include "draw/surface/surface.h"
#include "studio/motion/motion.h"

namespace studio {
	enum class tone : int32_t {
		WINDOW,
		PANEL,
		RAISED,
		SUNKEN,
		LINE,
		INK,
		INK_SOFT,
		INK_FAINT,
		ACCENT,
		ACCENT_INK,
		HOVER,
		RECORD,
		GOOD,
		WARN,
		COUNT
	};

	constexpr int32_t tone_count = static_cast < int32_t > ( tone::COUNT );

	constexpr float unit = 4.0f;

	constexpr float row_dense = 24.0f;

	constexpr float row_default = 28.0f;

	constexpr float bar_title = 40.0f;

	constexpr float bar_panel = 32.0f;

	constexpr float bar_status = 24.0f;

	constexpr float radius_control = 4.0f;

	constexpr float radius_panel = 6.0f;

	constexpr float gap = 8.0f;

	struct theme {
		bool dark = true;
		draw::color tones [ tone_count ];
		draw::color from [ tone_count ];
		draw::color to [ tone_count ];
		motion_value blend;
		bool fading = false;
	};

	extern theme theme_now;

	void theme_fill ( bool dark, draw::color* out );

	void theme_set ( bool dark );

	void theme_fade ( bool dark );

	void theme_step ( );

	draw::color ink ( tone which, float alpha = 1.0f );

	draw::color label_color ( int32_t index );
}