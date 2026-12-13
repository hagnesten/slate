#pragma once

#include "media/speech/speech_state/speech_state.h"

namespace media {
	void speech_shape ( speech_matrix& into, int32_t rows, int32_t cols );

	void speech_transpose ( const float* from, int32_t rows, int32_t cols, speech_matrix& into );

	void speech_apply ( const speech_linear& with, const float* in, int32_t rows, float* out );

	void speech_layer_norm ( const speech_norm& with, const float* in, int32_t rows, int32_t width, float* out );

	float speech_gelu ( float value );

	void speech_gelu_all ( float* values, int64_t count );

	void speech_softmax ( float* row, int32_t count );

	void speech_attend ( const float* query, int32_t rows, const float* keys, const float* values, int32_t keys_count, int32_t width, int32_t heads, bool causal, int32_t past, float* out, float* scores );
}