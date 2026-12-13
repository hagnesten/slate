#pragma once

#include "media/sound/opus_range/opus_range.h"
#include "media/sound/opus_celt_mdct/opus_celt_mdct.h"

namespace media {
	struct celt_decoder {
		int32_t channels = 2;
		int32_t stream_channels = 2;
		int32_t start = 0;
		int32_t end = 21;
		bool disable_inverse = false;
		uint32_t seed = 0;
		int32_t period = 0;
		int32_t period_old = 0;
		float gain = 0.0f;
		float gain_old = 0.0f;
		int32_t tapset = 0;
		int32_t tapset_old = 0;
		float emphasis_memory [ 2 ] = { };
		float history [ 2 ] [ 2048 + 120 ] = { };
		float energy [ 42 ] = { };
		float log_energy [ 42 ] = { };
		float log_energy2 [ 42 ] = { };
		float background [ 42 ] = { };
		float frequencies [ 960 ] = { };
		float normalized [ 2 * 960 ] = { };
		celt_mdct mdct;
	};

	void celt_reset ( celt_decoder& decoder );

	void celt_prepare ( celt_decoder& decoder, int32_t channels );

	void celt_comb_filter ( float* y, int32_t first_period, int32_t second_period, int32_t n, float first_gain, float second_gain, int32_t first_tapset, int32_t second_tapset, int32_t overlap );

	void celt_tf_decode ( opus_range& from, int32_t start, int32_t end, bool transient, int32_t* tf, int32_t lm );

	void celt_synthesis ( celt_decoder& decoder, float** out, int32_t start, int32_t end, int32_t channels, bool transient, int32_t lm, bool silence );

	void celt_deemphasis ( celt_decoder& decoder, float** in, float* pcm, int32_t n );

	void celt_silence_frame ( celt_decoder& decoder, float* pcm, int32_t frame_size );

	int32_t celt_decode ( celt_decoder& decoder, opus_range& from, int32_t length, float* pcm, int32_t frame_size );
}