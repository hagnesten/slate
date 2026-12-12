#pragma once

#include "draw/surface/surface.h"
#include "output/queue/queue.h"

namespace workbench {
	void queue_row ( const output::job& each, draw::rect row );

	void queue_view ( draw::rect area );
}