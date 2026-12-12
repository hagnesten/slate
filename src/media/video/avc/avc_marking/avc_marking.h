#pragma once

#include "media/video/avc/avc_state/avc_state.h"

namespace media {
	int32_t avc_picture_number ( const avc_decoder& decoder, const avc_frame& frame );

	int32_t avc_field_number ( const avc_decoder& decoder, const avc_frame& frame, int32_t parity );

	int32_t avc_long_number ( const avc_decoder& decoder, const avc_frame& frame, int32_t parity );

	int32_t avc_current_number ( const avc_decoder& decoder );

	void avc_unmark_long ( avc_decoder& decoder, int32_t index, int32_t keep );

	bool avc_find_short ( avc_decoder& decoder, int32_t number, int32_t& slot, int32_t& parity );

	void avc_slide ( avc_decoder& decoder );

	void avc_mark ( avc_decoder& decoder );
}