#pragma once

#include "media/speech/speech_state/speech_state.h"

namespace media {
	bool speech_whole_text ( const char* bytes, int32_t size );

	bool speech_punctuation ( const char* bytes, int32_t size );

	void speech_split_words ( const speech_model& model, const base::list < int32_t >& tokens, const base::list < float >& probabilities, base::list < speech_piece >& out );

	void speech_merge_punctuation ( base::list < speech_piece >& words );

	void speech_median_filter ( float* row, int32_t count, int32_t width );

	void speech_dtw ( const float* cost, int32_t rows, int32_t cols, base::list < int32_t >& text_at, base::list < int32_t >& time_at );

	bool speech_align ( const speech_model& model, speech_cache& cache, const base::list < int32_t >& tokens, int32_t frames, double offset, base::list < speech_piece >& words, double& median );
}