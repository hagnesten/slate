#pragma once

#include "draw/canvas/canvas.h"

namespace proof {
	int32_t text_lit ( const draw::canvas& frame, int32_t x0, int32_t x1, uint32_t rgb );

	bool text_selects_words_lines_and_boxes ( );
}