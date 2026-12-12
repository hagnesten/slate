#pragma once

#include "media/video/avc/avc_state/avc_state.h"

namespace media {
	void avc_read_weights ( base::bits_in& from, const avc_sequence& sequence, avc_header& into );

	bool avc_read_header ( avc_decoder& decoder, base::bits_in& from, int32_t unit, int32_t reference, avc_header& into );

	bool avc_new_picture ( const avc_header& now, const avc_header& before, const avc_sequence& sequence );
}