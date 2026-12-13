#pragma once

#include "base/list/list.h"
#include "base/text/text.h"

namespace media {
	constexpr int32_t speech_rate = 16000;

	constexpr int32_t speech_hop = 160;

	constexpr int32_t speech_window = 400;

	constexpr int32_t speech_frames = 3000;

	constexpr int32_t speech_bins = 201;

	struct speech_matrix {
		base::list < float > data;
		int32_t rows = 0;
		int32_t cols = 0;
	};

	struct speech_norm {
		const float* weight = nullptr;
		const float* bias = nullptr;
	};

	struct speech_linear {
		speech_matrix transposed;
		const float* bias = nullptr;
	};

	struct speech_attention {
		speech_norm norm;
		speech_linear query;
		speech_linear key;
		speech_linear value;
		speech_linear out;
	};

	struct speech_layer {
		speech_attention self;
		speech_attention cross;
		speech_norm feed_norm;
		speech_linear up;
		speech_linear down;
	};

	struct speech_tokens {
		int32_t end = 50256;
		int32_t start = 50257;
		int32_t english = -1;
		int32_t transcribe = -1;
		int32_t no_speech = -1;
		int32_t no_timestamps = 50362;
		int32_t timestamp_begin = 50363;
		int32_t space = 220;
	};

	struct speech_model {
		bool loaded = false;
		base::text folder;
		base::list < uint8_t > file;
		int64_t data_at = 0;
		int32_t width = 0;
		int32_t heads = 0;
		int32_t encoder_layers = 0;
		int32_t decoder_layers = 0;
		int32_t mels = 80;
		int32_t vocabulary = 0;
		int32_t context = 448;
		bool multilingual = false;
		speech_tokens special;
		speech_linear conv1;
		speech_linear conv2;
		int32_t positions = 1500;
		const float* encoder_positions = nullptr;
		const float* decoder_positions = nullptr;
		const float* embedding = nullptr;
		speech_norm encoder_norm;
		speech_norm decoder_norm;
		base::list < speech_layer > encoder;
		base::list < speech_layer > decoder;
		base::list < base::text > pieces;
		base::list < int32_t > suppress;
		base::list < int32_t > begin_suppress;
		base::list < int32_t > alignment;
		float filters [ 128 * speech_bins ] = { };
	};

	struct speech_cache {
		base::list < speech_matrix > keys;
		base::list < speech_matrix > values;
		base::list < speech_matrix > cross_keys;
		base::list < speech_matrix > cross_values;
		int32_t length = 0;
	};

	struct speech_word {
		base::text text;
		double from = 0.0;
		double to = 0.0;
		float probability = 0.0f;
	};

	struct speech_piece {
		base::text text;
		base::list < int32_t > tokens;
		float probability = 0.0f;
		double from = 0.0;
		double to = 0.0;
	};

	struct speech_segment {
		double from = 0.0;
		double to = 0.0;
		base::text text;
		base::list < int32_t > tokens;
		base::list < float > probabilities;
		base::list < speech_word > words;
	};

	struct speech_result {
		base::list < speech_segment > segments;
		double seconds = 0.0;
	};
}