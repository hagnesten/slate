#pragma once

#include "draw/path/path.h"
#include "media/fonts/truetype/truetype.h"

namespace comp {
	struct letters_style {
		float size = 72.0f;
		float tracking = 0.0f;
		float leading = 120.0f;
		int32_t align = 1;
		bool bold = false;
	};

	const media::font_face* letters_face ( bool bold );

	void letters_ring ( const media::font_point* ring, int32_t count, float scale, float pen_x, float pen_y, draw::outline& out );

	float letters_line_width ( const media::font_face& face, const char* words, int32_t size, const letters_style& style );

	void letters_outline ( const char* words, const letters_style& style, draw::outline& out );

	float letters_width ( const char* words, const letters_style& style );
}