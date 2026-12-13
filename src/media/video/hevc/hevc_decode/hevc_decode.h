#pragma once

#include "media/video/hevc/hevc_state/hevc_state.h"

namespace media {
	void hevc_finish_picture ( hevc_decoder& decoder );

	bool hevc_start_picture ( hevc_decoder& decoder );

	bool hevc_decode_slice ( hevc_decoder& decoder );

	bool hevc_decode_nal ( hevc_decoder& decoder, const uint8_t* nal, int64_t size );

	bool hevc_packet ( hevc_decoder& decoder, const uint8_t* data, int64_t size, int32_t length_size );

	void hevc_end ( hevc_decoder& decoder );

	void hevc_release ( hevc_decoder& decoder );

	void hevc_frame_md5 ( const hevc_picture& picture, uint8_t* digest );

	void hevc_to_rgba ( const hevc_picture& picture, uint8_t* rgba );
}