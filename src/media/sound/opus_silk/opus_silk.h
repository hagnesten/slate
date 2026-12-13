#pragma once

#include "media/sound/opus_silk_frame/opus_silk_frame.h"

namespace media {
	struct silk_stereo {
		int32_t previous_q13 [ 2 ] = { };
		int16_t mid [ 2 ] = { };
		int16_t side [ 2 ] = { };
	};

	struct silk_request {
		int32_t api_channels = 2;
		int32_t internal_channels = 1;
		int32_t internal_rate = 16000;
		int32_t payload_ms = 20;
		int32_t api_rate = 48000;
		bool lost = false;
		bool first_frame = true;
	};

	struct silk_decoder {
		silk_channel channels [ 2 ];
		silk_stereo stereo;
		int32_t api_channels = 0;
		int32_t internal_channels = 0;
		bool previous_mid_only = false;
		int16_t work [ 2 ] [ 322 ] = { };
		int16_t resampled [ 960 ] = { };
	};

	void silk_reset ( silk_decoder& decoder );

	void silk_stereo_predictors ( opus_range& from, int32_t* predictors_q13 );

	void silk_stereo_unmix ( silk_stereo& state, int16_t* x1, int16_t* x2, const int32_t* predictors_q13, int32_t rate_khz, int32_t length );

	int32_t silk_decode ( silk_decoder& decoder, const silk_request& request, opus_range& from, int16_t* out );
}