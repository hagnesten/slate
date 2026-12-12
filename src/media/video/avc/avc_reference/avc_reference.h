#pragma once

#include "media/video/avc/avc_state/avc_state.h"

namespace media {
	int32_t avc_now_parity ( const avc_decoder& decoder, int32_t address );

	bool avc_reference_of ( const avc_decoder& decoder, int32_t address, int32_t list, int32_t reference, int32_t& slot, int32_t& parity );

	int32_t avc_motion_address ( const avc_decoder& decoder, int32_t address );

	int32_t avc_target ( const avc_decoder& decoder, int32_t slot, int32_t parity );

	int32_t avc_field_order ( const avc_frame& frame, int32_t parity );

	bool avc_long_term ( const avc_frame& frame, int32_t parity );

	int32_t avc_find_reference ( const avc_decoder& decoder, int32_t list, int32_t id, int32_t parity );
}