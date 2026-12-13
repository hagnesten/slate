#pragma once

#include "base/types/types.h"

namespace media {
	struct silk_codebook {
		int32_t vectors = 32;
		int32_t order = 16;
		int32_t step_q16 = 0;
		const uint8_t* first_q8 = nullptr;
		const int16_t* weights_q9 = nullptr;
		const uint8_t* first_icdf = nullptr;
		const uint8_t* prediction_q8 = nullptr;
		const uint8_t* select = nullptr;
		const uint8_t* second_icdf = nullptr;
		const int16_t* minimum_q15 = nullptr;
	};

	void silk_codebook_pick ( silk_codebook& out, bool wide );

	void silk_nlsf_unpack ( int16_t* entropy_index, uint8_t* prediction_q8, const silk_codebook& book, int32_t first );

	void silk_nlsf_stabilize ( int16_t* nlsf_q15, const int16_t* minimum_q15, int32_t order );

	void silk_nlsf_decode ( int16_t* nlsf_q15, const int8_t* indices, const silk_codebook& book );

	void silk_bandwidth_expand_wide ( int32_t* ar, int32_t order, int32_t chirp_q16 );

	void silk_bandwidth_expand ( int16_t* ar, int32_t order, int32_t chirp_q16 );

	void silk_lpc_fit ( int16_t* out, int32_t* in, int32_t q_out, int32_t q_in, int32_t order );

	int32_t silk_inverse_gain ( const int16_t* a_q12, int32_t order );

	void silk_nlsf_to_lpc ( int16_t* a_q12, const int16_t* nlsf_q15, int32_t order );

	void silk_analysis_filter ( int16_t* out, const int16_t* in, const int16_t* b_q12, int32_t length, int32_t order );
}