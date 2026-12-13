#pragma once

#include "media/speech/speech_state/speech_state.h"

namespace media {
	void speech_decoder_start ( const speech_model& model, const speech_matrix& encoded, speech_cache& cache );

	void speech_decoder_reset ( speech_cache& cache );

	bool speech_decoder_step ( const speech_model& model, speech_cache& cache, const int32_t* tokens, int32_t count, float* logits, speech_matrix* alignment, bool every );
}