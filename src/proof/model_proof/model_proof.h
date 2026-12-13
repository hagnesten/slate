#pragma once

#include "base/writer/writer.h"

namespace proof {
	void model_square ( base::list < uint8_t >& buffer );

	bool models_load_and_draw_in_depth ( );

	bool models_take_textures_and_cast_shadows ( );
}