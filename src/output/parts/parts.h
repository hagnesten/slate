#pragma once

#include "output/queue/queue.h"

namespace output {
	constexpr int32_t parts_least_frames = 30;

	constexpr int32_t parts_most = 16;

	constexpr uint32_t parts_magic = 0x54504C53u;

	bool parts_fit ( const job& which );

	int32_t parts_count ( const job& which, int32_t cores );

	void parts_range ( const job& which, int32_t part, int32_t parts, int32_t& first, int32_t& last );

	void parts_path ( const job& which, int32_t part, base::writer& out );

	bool parts_ready ( const job& which, int32_t part );

	void parts_clear ( const job& which );

	bool parts_begin ( job& which, int32_t part, int32_t parts );

	void parts_put ( job& which, const base::list < media::avc_access >& units );

	bool parts_frame ( job& which );

	bool parts_take ( const base::list < uint8_t >& file, int32_t& at, int32_t& size, int32_t& display, bool& key );

	bool parts_join ( job& which, int32_t parts, base::writer& error );
}