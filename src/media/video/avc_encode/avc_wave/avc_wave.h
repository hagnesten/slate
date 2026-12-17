#pragma once

#include "media/video/avc_encode/avc_encoder/avc_encoder.h"

namespace media {
	struct avc_kept {
		int16_t luma [ 256 ];
		int16_t chroma [ 2 ] [ 64 ];
		int16_t dc [ 3 ] [ 16 ];
		int16_t part_mvd [ 4 ] [ 2 ];
		int16_t sub_mvd [ 4 ] [ 4 ] [ 2 ];
		int16_t list_mvd [ 2 ] [ 2 ];
		int8_t subs [ 4 ];
		int8_t shape;
		int8_t parts;
		int8_t b_type;
		int8_t itype;
	};

	struct avc_wave {
		const avc_encoder* encoder = nullptr;
		avc_decoder* decoder = nullptr;
		base::list < avc_kept > kept;
		base::list < int32_t > done;
	};

	constexpr int32_t avc_wave_gap = 16;

	extern avc_wave avc_wave_now;

	void avc_wave_keep ( const avc_block& block, const avc_residual& work, const avc_plan& plan, int32_t itype, avc_kept& out );

	void avc_wave_give ( const avc_block& block, const avc_kept& from, avc_residual& work, avc_plan& plan, int32_t& itype );

	void avc_wave_rows ( void* context, int32_t first, int32_t last );

	void avc_wave_run ( const avc_encoder& encoder, avc_decoder& decoder, avc_arith& engine );
}