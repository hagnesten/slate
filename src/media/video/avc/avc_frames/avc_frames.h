#pragma once

#include "media/video/avc/avc_state/avc_state.h"

namespace media {
	void avc_settle ( avc_frame& frame );

	void avc_release ( avc_decoder& decoder );

	int32_t avc_capacity ( const avc_sequence& sequence );

	void avc_order ( avc_decoder& decoder, avc_frame& frame );

	int32_t avc_slot ( avc_decoder& decoder );

	void avc_output ( avc_decoder& decoder, bool all );

	void avc_open_frame ( avc_decoder& decoder, int32_t slot );

	void avc_fill_gaps ( avc_decoder& decoder );

	int32_t avc_picture_number ( const avc_decoder& decoder, const avc_frame& frame );

	void avc_mark ( avc_decoder& decoder );

	void avc_build_lists ( avc_decoder& decoder );

	void avc_modify_lists ( avc_decoder& decoder );
}