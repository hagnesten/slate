#pragma once

#include "media/video/hevc/hevc_state/hevc_state.h"

namespace media {
	bool hevc_picture_free ( const hevc_picture& picture );

	int32_t hevc_allocate ( hevc_decoder& decoder );

	void hevc_picture_shape ( hevc_picture& picture, const hevc_sps& sps );

	int32_t hevc_output_count ( const hevc_decoder& decoder );

	void hevc_bump ( hevc_decoder& decoder );

	void hevc_flush ( hevc_decoder& decoder );

	void hevc_compute_poc ( hevc_decoder& decoder, int32_t& poc );

	int32_t hevc_find_poc ( const hevc_decoder& decoder, int32_t poc, bool full, int32_t mask );

	int32_t hevc_missing ( hevc_decoder& decoder, int32_t poc, bool long_term );

	bool hevc_apply_rps ( hevc_decoder& decoder );

	bool hevc_build_lists ( hevc_decoder& decoder );

	void hevc_new_sequence ( hevc_decoder& decoder, bool discard );

	void hevc_bump_ready ( hevc_decoder& decoder );
}