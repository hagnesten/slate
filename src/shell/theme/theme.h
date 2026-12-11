#pragma once

#include "render/surface/surface.h"

namespace shell {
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
		render::color tones [ static_cast < int32_t > ( tone::COUNT ) ];
	};

	extern theme theme_now;

	void theme_set ( bool dark );

	render::color ink ( tone which, float alpha = 1.0f );

	render::color label_color ( int32_t index );
}