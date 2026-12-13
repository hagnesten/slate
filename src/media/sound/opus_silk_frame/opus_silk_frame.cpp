#include "media/sound/opus_silk_frame/opus_silk_frame.h"
#include "media/sound/opus_silk_tables/opus_silk_tables.h"
#include "media/sound/opus_silk_math/opus_silk_math.h"

void media::silk_channel_reset ( silk_channel& channel ) {
	channel = silk_channel { };
	channel.lag_previous = 0;
	channel.last_gain_index = 0;
	channel.previous_gain_q16 = 65536;
	channel.first_after_reset = true;
	channel.subframes = 4;
	channel.frames_per_packet = 1;
}

void media::silk_channel_rate ( silk_channel& channel, int32_t rate_khz, int32_t api_rate ) {
	channel.subframe_length = 5 * rate_khz;

	int32_t frame_length = channel.subframes * channel.subframe_length;

	if ( channel.rate_khz != rate_khz || channel.api_rate != api_rate ) {
		silk_resampler_prepare ( channel.resampler, rate_khz * 1000, api_rate );
		channel.api_rate = api_rate;
	}

	if ( channel.rate_khz == rate_khz && frame_length == channel.frame_length )
		return;

	if ( rate_khz == 8 )
		channel.contour_icdf = channel.subframes == 4 ? silk_pitch_contour_nb_icdf : silk_pitch_contour_10_ms_nb_icdf;
	else
		channel.contour_icdf = channel.subframes == 4 ? silk_pitch_contour_icdf : silk_pitch_contour_10_ms_icdf;

	if ( channel.rate_khz != rate_khz ) {
		channel.ltp_memory = 20 * rate_khz;
		channel.order = rate_khz == 16 ? 16 : 10;
		silk_codebook_pick ( channel.book, rate_khz == 16 );
		channel.lag_low_icdf = rate_khz == 16 ? silk_uniform8_icdf : rate_khz == 12 ? silk_uniform6_icdf : silk_uniform4_icdf;
		channel.first_after_reset = true;
		channel.lag_previous = 100;
		channel.last_gain_index = 10;
		channel.previous_type = silk_no_voice;

		for ( int32_t i = 0; i < 480; i++ )
			channel.out_buffer [ i ] = 0;

		for ( int32_t i = 0; i < 16; i++ )
			channel.lpc_state_q14 [ i ] = 0;
	}

	channel.rate_khz = rate_khz;
	channel.frame_length = frame_length;
}

void media::silk_indices_decode ( silk_channel& channel, opus_range& from, int32_t frame, bool redundant, int32_t coding ) {
	silk_indices& indices = channel.indices;
	int32_t ix = 0;

	if ( redundant || channel.voice_flags [ frame ] )
		ix = opus_range_icdf ( from, silk_type_offset_vad_icdf, 8 ) + 2;
	else
		ix = opus_range_icdf ( from, silk_type_offset_no_vad_icdf, 8 );

	indices.signal_type = static_cast < int8_t > ( ix >> 1 );
	indices.offset_type = static_cast < int8_t > ( ix & 1 );

	if ( coding == silk_conditional )
		indices.gains [ 0 ] = static_cast < int8_t > ( opus_range_icdf ( from, silk_delta_gain_icdf, 8 ) );
	else {
		indices.gains [ 0 ] = static_cast < int8_t > ( opus_range_icdf ( from, silk_gain_icdf + indices.signal_type * 8, 8 ) << 3 );
		indices.gains [ 0 ] = static_cast < int8_t > ( indices.gains [ 0 ] + opus_range_icdf ( from, silk_uniform8_icdf, 8 ) );
	}

	for ( int32_t i = 1; i < channel.subframes; i++ )
		indices.gains [ i ] = static_cast < int8_t > ( opus_range_icdf ( from, silk_delta_gain_icdf, 8 ) );

	const silk_codebook& book = channel.book;

	indices.lsf [ 0 ] = static_cast < int8_t > ( opus_range_icdf ( from, book.first_icdf + ( indices.signal_type >> 1 ) * book.vectors, 8 ) );

	int16_t entropy_index [ 16 ] = { };
	uint8_t prediction_q8 [ 16 ] = { };

	silk_nlsf_unpack ( entropy_index, prediction_q8, book, indices.lsf [ 0 ] );

	for ( int32_t i = 0; i < book.order; i++ ) {
		ix = opus_range_icdf ( from, book.second_icdf + entropy_index [ i ], 8 );

		if ( ix == 0 )
			ix -= opus_range_icdf ( from, silk_nlsf_ext_icdf, 8 );
		else if ( ix == 8 )
			ix += opus_range_icdf ( from, silk_nlsf_ext_icdf, 8 );

		indices.lsf [ i + 1 ] = static_cast < int8_t > ( ix - 4 );
	}

	indices.lsf_interpolation = channel.subframes == 4 ? static_cast < int8_t > ( opus_range_icdf ( from, silk_nlsf_interpolation_factor_icdf, 8 ) ) : 4;

	if ( indices.signal_type == silk_voiced ) {
		bool absolute = true;

		if ( coding == silk_conditional && channel.coded_previous_type == silk_voiced ) {
			int32_t delta = opus_range_icdf ( from, silk_pitch_delta_icdf, 8 );

			if ( delta > 0 ) {
				indices.lag = static_cast < int16_t > ( channel.coded_previous_lag + delta - 9 );
				absolute = false;
			}
		}

		if ( absolute ) {
			indices.lag = static_cast < int16_t > ( opus_range_icdf ( from, silk_pitch_lag_icdf, 8 ) * ( channel.rate_khz >> 1 ) );
			indices.lag = static_cast < int16_t > ( indices.lag + opus_range_icdf ( from, channel.lag_low_icdf, 8 ) );
		}

		channel.coded_previous_lag = indices.lag;
		indices.contour = static_cast < int8_t > ( opus_range_icdf ( from, channel.contour_icdf, 8 ) );
		indices.periodicity = static_cast < int8_t > ( opus_range_icdf ( from, silk_ltp_per_index_icdf, 8 ) );

		const uint8_t* gain_icdf = indices.periodicity == 0 ? silk_ltp_gain_icdf_0 : indices.periodicity == 1 ? silk_ltp_gain_icdf_1 : silk_ltp_gain_icdf_2;

		for ( int32_t k = 0; k < channel.subframes; k++ )
			indices.ltp [ k ] = static_cast < int8_t > ( opus_range_icdf ( from, gain_icdf, 8 ) );

		indices.ltp_scale = coding == silk_independent ? static_cast < int8_t > ( opus_range_icdf ( from, silk_ltpscale_icdf, 8 ) ) : 0;
	}

	channel.coded_previous_type = indices.signal_type;
	indices.seed = static_cast < int8_t > ( opus_range_icdf ( from, silk_uniform4_icdf, 8 ) );
}

void media::silk_shell_decode ( opus_range& from, int16_t* pulses, int32_t total, int32_t size ) {
	if ( size == 1 ) {
		pulses [ 0 ] = static_cast < int16_t > ( total );

		return;
	}

	const uint8_t* table = size == 16 ? silk_shell_code_table3 : size == 8 ? silk_shell_code_table2 : size == 4 ? silk_shell_code_table1 : silk_shell_code_table0;
	int32_t first = 0;

	if ( total > 0 )
		first = opus_range_icdf ( from, table + silk_shell_code_table_offsets [ total ], 8 );

	silk_shell_decode ( from, pulses, first, size / 2 );
	silk_shell_decode ( from, pulses + size / 2, total - first, size / 2 );
}

void media::silk_pulses_decode ( opus_range& from, int16_t* pulses, int32_t signal_type, int32_t offset_type, int32_t frame_length ) {
	int32_t sums [ 20 ] = { };
	int32_t shifts [ 20 ] = { };
	int32_t level = opus_range_icdf ( from, silk_rate_levels_icdf + ( signal_type >> 1 ) * 9, 8 );
	int32_t blocks = frame_length >> 4;

	if ( blocks * 16 < frame_length )
		blocks++;

	for ( int32_t i = 0; i < blocks; i++ ) {
		shifts [ i ] = 0;
		sums [ i ] = opus_range_icdf ( from, silk_pulses_per_block_icdf + level * 18, 8 );

		while ( sums [ i ] == 17 ) {
			shifts [ i ]++;
			sums [ i ] = opus_range_icdf ( from, silk_pulses_per_block_icdf + 9 * 18 + ( shifts [ i ] == 10 ? 1 : 0 ), 8 );
		}
	}

	for ( int32_t i = 0; i < blocks; i++ ) {
		if ( sums [ i ] > 0 )
			silk_shell_decode ( from, pulses + i * 16, sums [ i ], 16 );
		else
			for ( int32_t k = 0; k < 16; k++ )
				pulses [ i * 16 + k ] = 0;
	}

	for ( int32_t i = 0; i < blocks; i++ ) {
		if ( shifts [ i ] <= 0 )
			continue;

		int16_t* block = pulses + i * 16;

		for ( int32_t k = 0; k < 16; k++ ) {
			int32_t value = block [ k ];

			for ( int32_t j = 0; j < shifts [ i ]; j++ )
				value = ( value << 1 ) + opus_range_icdf ( from, silk_lsb_icdf, 8 );

			block [ k ] = static_cast < int16_t > ( value );
		}

		sums [ i ] |= shifts [ i ] << 5;
	}

	const uint8_t* sign_icdf = silk_sign_icdf + 7 * ( offset_type + ( signal_type << 1 ) );
	int32_t sign_blocks = ( frame_length + 8 ) >> 4;
	int16_t* at = pulses;

	for ( int32_t i = 0; i < sign_blocks; i++ ) {
		int32_t p = sums [ i ];

		if ( p > 0 ) {
			uint8_t icdf [ 2 ] = { sign_icdf [ ( p & 0x1F ) < 6 ? ( p & 0x1F ) : 6 ], 0 };

			for ( int32_t j = 0; j < 16; j++ )
				if ( at [ j ] > 0 )
					at [ j ] = static_cast < int16_t > ( at [ j ] * ( ( opus_range_icdf ( from, icdf, 8 ) << 1 ) - 1 ) );
		}

		at += 16;
	}
}

void media::silk_gains_dequant ( int32_t* gains_q16, const int8_t* indices, int8_t& previous, bool conditional, int32_t subframes ) {
	for ( int32_t k = 0; k < subframes; k++ ) {
		int32_t value = previous;

		if ( k == 0 && !conditional )
			value = indices [ k ] > value - 16 ? indices [ k ] : value - 16;
		else {
			int32_t delta = indices [ k ] - 4;
			int32_t threshold = 2 * 36 - 64 + value;

			if ( delta > threshold )
				value += ( delta << 1 ) - threshold;
			else
				value += delta;
		}

		value = silk_limit ( value, 0, 63 );
		previous = static_cast < int8_t > ( value );

		int32_t log_q7 = silk_mul_wb ( 1907825, value ) + 2090;

		gains_q16 [ k ] = silk_log_to_linear ( log_q7 < 3967 ? log_q7 : 3967 );
	}
}

void media::silk_pitch_decode ( int32_t lag_index, int32_t contour, int32_t* pitch, int32_t rate_khz, int32_t subframes ) {
	const int8_t* book = nullptr;
	int32_t size = 0;

	if ( rate_khz == 8 ) {
		book = subframes == 4 ? silk_cb_lags_stage2 : silk_cb_lags_stage2_10_ms;
		size = subframes == 4 ? 11 : 3;
	}
	else {
		book = subframes == 4 ? silk_cb_lags_stage3 : silk_cb_lags_stage3_10_ms;
		size = subframes == 4 ? 34 : 12;
	}

	int32_t low = 2 * rate_khz;
	int32_t high = 18 * rate_khz;
	int32_t lag = low + lag_index;

	for ( int32_t k = 0; k < subframes; k++ )
		pitch [ k ] = silk_limit ( lag + book [ k * size + contour ], low, high );
}

void media::silk_parameters_decode ( silk_channel& channel, silk_control& control, int32_t coding ) {
	silk_indices& indices = channel.indices;
	int16_t nlsf_q15 [ 16 ] = { };
	int16_t start_q15 [ 16 ] = { };

	silk_gains_dequant ( control.gains_q16, indices.gains, channel.last_gain_index, coding == silk_conditional, channel.subframes );
	silk_nlsf_decode ( nlsf_q15, indices.lsf, channel.book );
	silk_nlsf_to_lpc ( control.coefficients_q12 [ 1 ], nlsf_q15, channel.order );

	if ( channel.first_after_reset )
		indices.lsf_interpolation = 4;

	if ( indices.lsf_interpolation < 4 ) {
		for ( int32_t i = 0; i < channel.order; i++ )
			start_q15 [ i ] = static_cast < int16_t > ( channel.previous_nlsf_q15 [ i ] + ( ( indices.lsf_interpolation * ( nlsf_q15 [ i ] - channel.previous_nlsf_q15 [ i ] ) ) >> 2 ) );

		silk_nlsf_to_lpc ( control.coefficients_q12 [ 0 ], start_q15, channel.order );
	}
	else
		for ( int32_t i = 0; i < channel.order; i++ )
			control.coefficients_q12 [ 0 ] [ i ] = control.coefficients_q12 [ 1 ] [ i ];

	for ( int32_t i = 0; i < channel.order; i++ )
		channel.previous_nlsf_q15 [ i ] = nlsf_q15 [ i ];

	if ( indices.signal_type == silk_voiced ) {
		silk_pitch_decode ( indices.lag, indices.contour, control.pitch, channel.rate_khz, channel.subframes );

		const int8_t* book = indices.periodicity == 0 ? silk_ltp_gain_vq_0 : indices.periodicity == 1 ? silk_ltp_gain_vq_1 : silk_ltp_gain_vq_2;

		for ( int32_t k = 0; k < channel.subframes; k++ )
			for ( int32_t i = 0; i < 5; i++ )
				control.ltp_q14 [ k * 5 + i ] = static_cast < int16_t > ( book [ indices.ltp [ k ] * 5 + i ] * 128 );

		control.ltp_scale_q14 = silk_ltpscales_table_q14 [ indices.ltp_scale ];
	}
	else {
		for ( int32_t k = 0; k < channel.subframes; k++ )
			control.pitch [ k ] = 0;

		for ( int32_t i = 0; i < 5 * channel.subframes; i++ )
			control.ltp_q14 [ i ] = 0;

		indices.periodicity = 0;
		control.ltp_scale_q14 = 0;
	}
}

void media::silk_core_decode ( silk_channel& channel, silk_control& control, int16_t* out, const int16_t* pulses ) {
	int16_t ltp_state [ 320 ] = { };
	int32_t ltp_state_q15 [ 640 ] = { };
	int32_t residual_q14 [ 80 ] = { };
	int32_t lpc_q14 [ 80 + 16 ] = { };
	silk_indices& indices = channel.indices;
	int32_t offset_q10 = silk_quantization_offsets_q10 [ ( indices.signal_type >> 1 ) * 2 + indices.offset_type ];
	bool interpolated = indices.lsf_interpolation < 4;
	int32_t seed = indices.seed;

	for ( int32_t i = 0; i < channel.frame_length; i++ ) {
		seed = silk_random ( seed );

		int32_t value = silk_shift_left ( pulses [ i ], 14 );

		if ( value > 0 )
			value -= 80 << 4;
		else if ( value < 0 )
			value += 80 << 4;

		value += offset_q10 << 4;

		if ( seed < 0 )
			value = -value;

		channel.excitation_q14 [ i ] = value;
		seed = silk_wrap ( static_cast < int64_t > ( seed ) + pulses [ i ] );
	}

	for ( int32_t i = 0; i < 16; i++ )
		lpc_q14 [ i ] = channel.lpc_state_q14 [ i ];

	int32_t* excitation = channel.excitation_q14;
	int16_t* xq = out;
	int32_t ltp_index = channel.ltp_memory;
	int32_t lag = 0;

	for ( int32_t k = 0; k < channel.subframes; k++ ) {
		int32_t* residual = residual_q14;
		const int16_t* a_q12 = control.coefficients_q12 [ k >> 1 ];
		const int16_t* b_q14 = control.ltp_q14 + k * 5;
		int32_t signal_type = indices.signal_type;
		int32_t gain_q10 = control.gains_q16 [ k ] >> 6;
		int32_t inverse_gain_q31 = silk_inverse ( control.gains_q16 [ k ], 47 );
		int32_t adjust_q16 = 1 << 16;

		if ( control.gains_q16 [ k ] != channel.previous_gain_q16 ) {
			adjust_q16 = silk_divide ( channel.previous_gain_q16, control.gains_q16 [ k ], 16 );

			for ( int32_t i = 0; i < 16; i++ )
				lpc_q14 [ i ] = silk_mul_ww ( adjust_q16, lpc_q14 [ i ] );
		}

		channel.previous_gain_q16 = control.gains_q16 [ k ];

		if ( signal_type == silk_voiced ) {
			lag = control.pitch [ k ];

			if ( k == 0 || ( k == 2 && interpolated ) ) {
				int32_t start = channel.ltp_memory - lag - channel.order - 2;

				if ( k == 2 )
					for ( int32_t i = 0; i < 2 * channel.subframe_length; i++ )
						channel.out_buffer [ channel.ltp_memory + i ] = out [ i ];

				silk_analysis_filter ( ltp_state + start, channel.out_buffer + start + k * channel.subframe_length, a_q12, channel.ltp_memory - start, channel.order );

				if ( k == 0 )
					inverse_gain_q31 = silk_shift_left ( silk_mul_wb ( inverse_gain_q31, control.ltp_scale_q14 ), 2 );

				for ( int32_t i = 0; i < lag + 2; i++ )
					ltp_state_q15 [ ltp_index - i - 1 ] = silk_mul_wb ( inverse_gain_q31, ltp_state [ channel.ltp_memory - i - 1 ] );
			}
			else if ( adjust_q16 != 1 << 16 )
				for ( int32_t i = 0; i < lag + 2; i++ )
					ltp_state_q15 [ ltp_index - i - 1 ] = silk_mul_ww ( adjust_q16, ltp_state_q15 [ ltp_index - i - 1 ] );

			const int32_t* lagged = ltp_state_q15 + ltp_index - lag + 2;

			for ( int32_t i = 0; i < channel.subframe_length; i++ ) {
				int32_t prediction = 2;

				prediction = silk_mla_wb ( prediction, lagged [ 0 ], b_q14 [ 0 ] );
				prediction = silk_mla_wb ( prediction, lagged [ -1 ], b_q14 [ 1 ] );
				prediction = silk_mla_wb ( prediction, lagged [ -2 ], b_q14 [ 2 ] );
				prediction = silk_mla_wb ( prediction, lagged [ -3 ], b_q14 [ 3 ] );
				prediction = silk_mla_wb ( prediction, lagged [ -4 ], b_q14 [ 4 ] );
				lagged++;
				residual [ i ] = excitation [ i ] + silk_shift_left ( prediction, 1 );
				ltp_state_q15 [ ltp_index ] = silk_shift_left ( residual [ i ], 1 );
				ltp_index++;
			}
		}
		else
			residual = excitation;

		for ( int32_t i = 0; i < channel.subframe_length; i++ ) {
			int32_t prediction = channel.order >> 1;

			for ( int32_t j = 0; j < channel.order; j++ )
				prediction = silk_mla_wb ( prediction, lpc_q14 [ 16 + i - j - 1 ], a_q12 [ j ] );

			lpc_q14 [ 16 + i ] = silk_add_saturate ( residual [ i ], silk_shift_left_saturate ( prediction, 4 ) );
			xq [ i ] = static_cast < int16_t > ( silk_saturate16 ( silk_round_shift ( silk_mul_ww ( lpc_q14 [ 16 + i ], gain_q10 ), 8 ) ) );
		}

		for ( int32_t i = 0; i < 16; i++ )
			lpc_q14 [ i ] = lpc_q14 [ channel.subframe_length + i ];

		excitation += channel.subframe_length;
		xq += channel.subframe_length;
	}

	for ( int32_t i = 0; i < 16; i++ )
		channel.lpc_state_q14 [ i ] = lpc_q14 [ i ];
}

int32_t media::silk_frame_decode ( silk_channel& channel, opus_range& from, int16_t* out, bool lost, int32_t coding ) {
	int32_t length = channel.frame_length;
	silk_control control;

	if ( !lost ) {
		int16_t pulses [ 320 ] = { };

		silk_indices_decode ( channel, from, channel.frames_decoded, false, coding );
		silk_pulses_decode ( from, pulses, channel.indices.signal_type, channel.indices.offset_type, length );
		silk_parameters_decode ( channel, control, coding );
		silk_core_decode ( channel, control, out, pulses );
		channel.previous_type = channel.indices.signal_type;
		channel.first_after_reset = false;
	}
	else {
		for ( int32_t i = 0; i < length; i++ )
			out [ i ] = 0;

		for ( int32_t k = 0; k < channel.subframes; k++ )
			control.pitch [ k ] = channel.lag_previous;
	}

	int32_t keep = channel.ltp_memory - length;

	for ( int32_t i = 0; i < keep; i++ )
		channel.out_buffer [ i ] = channel.out_buffer [ i + length ];

	for ( int32_t i = 0; i < length; i++ )
		channel.out_buffer [ keep + i ] = out [ i ];

	channel.lag_previous = control.pitch [ channel.subframes - 1 ];

	return length;
}