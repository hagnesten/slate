#pragma once

#include "base/list/list.h"

namespace proof {
	bool stream_film_reads ( const char* path, int32_t kind, int32_t frames );

	bool queue_streams_to_disk_and_is_kept ( );
}