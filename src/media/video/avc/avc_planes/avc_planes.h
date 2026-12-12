#pragma once

#include "media/video/avc/avc_state/avc_state.h"

namespace media {
	int32_t avc_plane_index ( const avc_decoder& decoder, int32_t plane );

	int32_t avc_plane_offset ( const avc_decoder& decoder );

	void avc_select_plane ( avc_decoder& decoder, int32_t id );
}