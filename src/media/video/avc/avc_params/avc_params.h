#pragma once

#include "media/video/avc/avc_state/avc_state.h"

namespace media {
	void avc_scaling_list ( base::bits_in& from, uint8_t* list, int32_t size, bool& use_default );

	void avc_skip_hrd ( base::bits_in& from );

	void avc_read_vui ( base::bits_in& from, avc_sequence& into );

	bool avc_read_sequence ( avc_decoder& decoder, base::bits_in& from );

	bool avc_read_set ( avc_decoder& decoder, base::bits_in& from );

	void avc_resolve_lists ( const avc_sequence& sequence, const avc_picture_set& set, uint8_t lists [ 12 ] [ 64 ] );

	void avc_activate ( avc_decoder& decoder );
}