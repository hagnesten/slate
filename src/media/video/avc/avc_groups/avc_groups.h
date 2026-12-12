#pragma once

#include "media/video/avc/avc_state/avc_state.h"

namespace media {
	void avc_box_out ( uint8_t* map, int32_t width, int32_t height, int32_t count, bool direction );

	void avc_unit_map ( const avc_decoder& decoder, uint8_t* map, int32_t units );

	void avc_group_map ( avc_decoder& decoder );

	int32_t avc_next_address ( const avc_decoder& decoder, int32_t address );
}