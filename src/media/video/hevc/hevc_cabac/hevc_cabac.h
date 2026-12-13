#pragma once

#include "media/video/hevc/hevc_state/hevc_state.h"

namespace media {
	void hevc_init_contexts ( hevc_decoder& decoder );

	uint32_t hevc_bin ( hevc_decoder& decoder, int32_t context );

	uint32_t hevc_bypass_bin ( hevc_decoder& decoder );

	uint32_t hevc_bypass_bits ( hevc_decoder& decoder, int32_t count );

	int32_t hevc_exp_golomb ( hevc_decoder& decoder, int32_t k );

	int32_t hevc_read_part_mode ( hevc_decoder& decoder, bool intra, int32_t log2, bool amp );

	int32_t hevc_read_merge_index ( hevc_decoder& decoder );

	int32_t hevc_read_inter_dir ( hevc_decoder& decoder, int32_t width, int32_t height, int32_t depth );

	int32_t hevc_read_ref_index ( hevc_decoder& decoder, int32_t count );

	void hevc_read_mvd ( hevc_decoder& decoder, int32_t* mvd );

	int32_t hevc_read_qp_delta ( hevc_decoder& decoder );

	int32_t hevc_read_chroma_mode ( hevc_decoder& decoder );
}