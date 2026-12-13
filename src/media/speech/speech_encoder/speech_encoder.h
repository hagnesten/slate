#pragma once

#include "media/speech/speech_state/speech_state.h"

namespace media {
	void speech_columns ( const float* in, int32_t channels, int32_t length, bool time_major, int32_t stride, int32_t out_length, speech_matrix& out );

	void speech_attention_block ( const speech_model& model, const speech_attention& with, speech_matrix& x, speech_matrix& work );

	void speech_feed_block ( const speech_model& model, const speech_layer& with, speech_matrix& x );

	void speech_encode ( const speech_model& model, const speech_matrix& mel, speech_matrix& out );
}