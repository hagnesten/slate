#pragma once

#include "media/sound/opus_range/opus_range.h"
#include "media/sound/opus_silk_lpc/opus_silk_lpc.h"
#include "media/sound/opus_silk_resampler/opus_silk_resampler.h"

namespace media {
	constexpr int32_t silk_no_voice = 0;

	constexpr int32_t silk_unvoiced = 1;

	constexpr int32_t silk_voiced = 2;

	constexpr int32_t silk_independent = 0;

	constexpr int32_t silk_independent_no_ltp_scaling = 1;

	constexpr int32_t silk_conditional = 2;

	struct silk_indices {
		int8_t gains [ 4 ] = { };
		int8_t lsf [ 17 ] = { };
		int16_t lag = 0;
		int8_t contour = 0;
		int8_t signal_type = 0;
		int8_t offset_type = 0;
		int8_t lsf_interpolation = 0;
		int8_t periodicity = 0;
		int8_t ltp [ 4 ] = { };
		int8_t ltp_scale = 0;
		int8_t seed = 0;
	};

	struct silk_control {
		int32_t pitch [ 4 ] = { };
		int32_t gains_q16 [ 4 ] = { };
		int16_t coefficients_q12 [ 2 ] [ 16 ] = { };
		int16_t ltp_q14 [ 20 ] = { };
		int32_t ltp_scale_q14 = 0;
	};

	struct silk_channel {
		int32_t previous_gain_q16 = 65536;
		int32_t excitation_q14 [ 320 ] = { };
		int32_t lpc_state_q14 [ 16 ] = { };
		int16_t out_buffer [ 480 ] = { };
		int32_t lag_previous = 100;
		int8_t last_gain_index = 10;
		int32_t rate_khz = 0;
		int32_t api_rate = 0;
		int32_t subframes = 4;
		int32_t frame_length = 0;
		int32_t subframe_length = 0;
		int32_t ltp_memory = 0;
		int32_t order = 16;
		int16_t previous_nlsf_q15 [ 16 ] = { };
		bool first_after_reset = true;
		const uint8_t* lag_low_icdf = nullptr;
		const uint8_t* contour_icdf = nullptr;
		int32_t frames_decoded = 0;
		int32_t frames_per_packet = 1;
		int32_t coded_previous_type = 0;
		int16_t coded_previous_lag = 0;
		int32_t voice_flags [ 3 ] = { };
		int32_t redundancy_flag = 0;
		int32_t redundancy_flags [ 3 ] = { };
		int32_t previous_type = 0;
		silk_resampler resampler;
		silk_codebook book;
		silk_indices indices;
	};

	void silk_channel_reset ( silk_channel& channel );

	void silk_channel_rate ( silk_channel& channel, int32_t rate_khz, int32_t api_rate );

	void silk_indices_decode ( silk_channel& channel, opus_range& from, int32_t frame, bool redundant, int32_t coding );

	void silk_shell_decode ( opus_range& from, int16_t* pulses, int32_t total, int32_t size );

	void silk_pulses_decode ( opus_range& from, int16_t* pulses, int32_t signal_type, int32_t offset_type, int32_t frame_length );

	void silk_gains_dequant ( int32_t* gains_q16, const int8_t* indices, int8_t& previous, bool conditional, int32_t subframes );

	void silk_pitch_decode ( int32_t lag_index, int32_t contour, int32_t* pitch, int32_t rate_khz, int32_t subframes );

	void silk_parameters_decode ( silk_channel& channel, silk_control& control, int32_t coding );

	void silk_core_decode ( silk_channel& channel, silk_control& control, int16_t* out, const int16_t* pulses );

	int32_t silk_frame_decode ( silk_channel& channel, opus_range& from, int16_t* out, bool lost, int32_t coding );
}