#pragma once

#include "media/video/avc/avc_state/avc_state.h"

namespace media {
#pragma pack ( push, 1 )
	struct avc_dxva_picture {
		uint16_t width_minus1 = 0;
		uint16_t height_minus1 = 0;
		uint8_t current = 0;
		uint8_t references = 0;
		uint16_t flags = 0;
		uint8_t luma_depth_minus8 = 0;
		uint8_t chroma_depth_minus8 = 0;
		uint16_t reserved = 3;
		uint32_t report = 0;
		uint8_t list [ 16 ] = { };
		int32_t current_order [ 2 ] = { };
		int32_t orders [ 16 ] [ 2 ] = { };
		int8_t qs_minus26 = 0;
		int8_t chroma_offset = 0;
		int8_t second_chroma_offset = 0;
		uint8_t continuation = 1;
		int8_t qp_minus26 = 0;
		uint8_t active_l0_minus1 = 0;
		uint8_t active_l1_minus1 = 0;
		uint8_t reserved_a = 0;
		uint16_t frame_numbers [ 16 ] = { };
		uint32_t used = 0;
		uint16_t non_existing = 0;
		uint16_t frame_num = 0;
		uint8_t frame_bits_minus4 = 0;
		uint8_t order_type = 0;
		uint8_t order_bits_minus4 = 0;
		uint8_t delta_zero = 0;
		uint8_t direct8 = 0;
		uint8_t cabac = 0;
		uint8_t bottom_order = 0;
		uint8_t groups_minus1 = 0;
		uint8_t group_type = 0;
		uint8_t deblock = 0;
		uint8_t redundant = 0;
		uint8_t reserved_b = 0;
		uint16_t group_rate_minus1 = 0;
		uint8_t group_map [ 810 ] = { };
	};

	struct avc_dxva_matrix {
		uint8_t lists4 [ 6 ] [ 16 ] = { };
		uint8_t lists8 [ 2 ] [ 64 ] = { };
	};

	struct avc_dxva_slice {
		uint32_t at = 0;
		uint32_t bytes = 0;
		uint16_t chopping = 0;
	};
#pragma pack ( pop )

	bool avc_dxva_allowed ( const avc_decoder& decoder );

	bool avc_dxva_begin ( avc_decoder& decoder );

	void avc_dxva_keep ( avc_decoder& decoder, int32_t kind );

	bool avc_dxva_submit ( avc_decoder& decoder );

	bool avc_dxva_fetch ( avc_decoder& decoder, int32_t slot );

	void avc_dxva_fill ( const avc_decoder& decoder, avc_dxva_picture& picture, avc_dxva_matrix& matrix );
}