#pragma once

#include "draw/canvas/canvas.h"
#include "fx/catalog/catalog.h"

namespace proof {
	int32_t world_alpha_outside ( const draw::canvas& from );

	bool world_effects_do_their_jobs ( );
}