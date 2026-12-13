#pragma once

#include "media/speech/speech_state/speech_state.h"

namespace media {
	void speech_rules ( const speech_model& model, float* logits, const base::list < int32_t >& sampled );

	int32_t speech_pick ( const float* logits, int32_t count, float& probability, double& chance );

	bool speech_decode_window ( const speech_model& model, speech_cache& cache, base::list < int32_t >& tokens, base::list < float >& probabilities, double& average, double& silence );

	void speech_add_segment ( const speech_model& model, const base::list < int32_t >& tokens, const base::list < float >& probabilities, int32_t from, int32_t to, double start, double end, speech_result& result );

	bool speech_transcribe ( const speech_model& model, const base::list < float >& samples, bool words, speech_result& result );
}