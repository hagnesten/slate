#pragma once

#include "media/video/avc/avc_state/avc_state.h"

namespace media {
	void avc_settle ( avc_frame& frame );

	void avc_set_marks ( avc_frame& frame, int32_t value );

	void avc_set_mark ( avc_frame& frame, int32_t parity, int32_t value );

	bool avc_frame_kind ( const avc_frame& frame, int32_t kind );

	bool avc_has_kind ( const avc_frame& frame, int32_t kind );

	void avc_release ( avc_decoder& decoder );

	int32_t avc_capacity ( const avc_sequence& sequence );

	void avc_order ( avc_decoder& decoder, avc_frame& frame );

	int32_t avc_slot ( avc_decoder& decoder );

	void avc_output ( avc_decoder& decoder, bool all );

	void avc_open_frame ( avc_decoder& decoder, int32_t slot );

	void avc_fill_gaps ( avc_decoder& decoder );
}