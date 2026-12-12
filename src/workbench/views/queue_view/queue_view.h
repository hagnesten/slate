#pragma once

#include "draw/surface/surface.h"
#include "output/queue/queue.h"

namespace workbench {
	void queue_row ( const output::job& each, draw::rect row );

	bool queue_setting ( uint64_t id, draw::rect row, const char* name, const char* value );

	int32_t queue_stepper ( uint64_t id, draw::rect row, const char* name, const char* value );

	void queue_output ( draw::rect area );

	void queue_view ( draw::rect area );
}