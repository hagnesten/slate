#pragma once

#include "media/speech/speech_state/speech_state.h"
#include "media/sound/clip/clip.h"

namespace media {
	void speech_mono ( const sound& from, base::list < float >& out );

	float speech_reflect ( const float* samples, int64_t count, int64_t at );

	void speech_log_mel ( const speech_model& model, const base::list < float >& samples, speech_matrix& out );

	void speech_mel_window ( const speech_matrix& mel, int32_t from, int32_t count, speech_matrix& out );
}