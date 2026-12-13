#pragma once

#include "base/types/types.h"

namespace proof {
	bool svg_near ( uint32_t pixel, uint32_t want, int32_t slack );

	bool svg_paints_gradients_clips_dashes_and_text ( );
}