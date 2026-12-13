#pragma once

#include "media/video/avc/avc_state/avc_state.h"

namespace media {
	struct avc_arith {
		base::bits_out* out = nullptr;
		uint32_t low = 0;
		uint32_t range = 510;
		int32_t outstanding = 0;
		bool first = true;
		avc_cabac model;
	};

	void avc_arith_start ( avc_arith& engine, base::bits_out& out, int32_t kind, int32_t init, int32_t qp );

	void avc_arith_bit ( avc_arith& engine, uint32_t bit );

	void avc_arith_renorm ( avc_arith& engine );

	void avc_put_decision ( avc_arith& engine, int32_t context, uint32_t bin );

	void avc_put_bypass ( avc_arith& engine, uint32_t bin );

	void avc_put_terminate ( avc_arith& engine, uint32_t bin );

	void avc_put_golomb ( avc_arith& engine, uint32_t value, int32_t k );

	void avc_put_intra_type ( avc_arith& engine, int32_t offset, int32_t increment, int32_t type );

	void avc_put_p_type ( avc_arith& engine, int32_t type );

	void avc_put_b_type ( avc_arith& engine, int32_t increment, int32_t type );

	void avc_put_p_sub ( avc_arith& engine, int32_t sub );

	void avc_put_reference ( avc_arith& engine, int32_t increment, int32_t value );

	void avc_put_difference ( avc_arith& engine, int32_t offset, int32_t sum, int32_t value );

	void avc_put_qp_delta ( avc_arith& engine, int32_t increment, int32_t delta );

	void avc_put_chroma_mode ( avc_arith& engine, int32_t increment, int32_t mode );

	void avc_put_intra_mode ( avc_arith& engine, int32_t remaining );

	bool avc_put_residual ( avc_arith& engine, int32_t category, int32_t flag_increment, int32_t chroma_count, int32_t start, int32_t end, const int32_t* levels );
}