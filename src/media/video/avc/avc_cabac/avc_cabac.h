#pragma once

#include "media/video/avc/avc_state/avc_state.h"

namespace media {
	extern const uint8_t avc_significance8 [ 2 ] [ 63 ];

	extern const uint8_t avc_last8 [ 63 ];

	extern const uint16_t avc_cbf_offsets [ 14 ];

	extern const uint16_t avc_significant_offsets [ 2 ] [ 14 ];

	extern const uint16_t avc_last_offsets [ 2 ] [ 14 ];

	extern const uint16_t avc_level_offsets [ 14 ];

	uint32_t avc_cabac_bit ( avc_cabac& engine );

	void avc_cabac_start ( avc_cabac& engine, const uint8_t* data, int64_t size, int64_t at );

	void avc_cabac_contexts ( avc_cabac& engine, int32_t kind, int32_t init, int32_t qp );

	uint32_t avc_decision ( avc_cabac& engine, int32_t context );

	uint32_t avc_bypass ( avc_cabac& engine );

	uint32_t avc_terminate ( avc_cabac& engine );

	int32_t avc_cabac_intra_type ( avc_cabac& engine, int32_t offset, int32_t increment );

	int32_t avc_cabac_p_type ( avc_cabac& engine );

	int32_t avc_cabac_b_type ( avc_cabac& engine, int32_t increment );

	int32_t avc_cabac_p_sub ( avc_cabac& engine );

	int32_t avc_cabac_b_sub ( avc_cabac& engine );

	int32_t avc_cabac_reference ( avc_cabac& engine, int32_t increment );

	int32_t avc_cabac_difference ( avc_cabac& engine, int32_t offset, int32_t sum );

	int32_t avc_cabac_qp_delta ( avc_cabac& engine, int32_t increment );

	int32_t avc_cabac_chroma_mode ( avc_cabac& engine, int32_t increment );

	int32_t avc_cabac_intra_mode ( avc_cabac& engine );

	bool avc_cabac_residual ( avc_cabac& engine, int32_t category, int32_t flag_increment, bool field, int32_t chroma_count, int32_t start, int32_t end, int32_t count, int32_t* levels );
}