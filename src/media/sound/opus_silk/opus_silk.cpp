#include "media/sound/opus_silk/opus_silk.h"
#include "media/sound/opus_silk_tables/opus_silk_tables.h"
#include "media/sound/opus_silk_math/opus_silk_math.h"

void media::silk_reset ( silk_decoder& decoder ) {
	silk_channel_reset ( decoder.channels [ 0 ] );
	silk_channel_reset ( decoder.channels [ 1 ] );
	decoder.stereo = silk_stereo { };
	decoder.previous_mid_only = false;
	decoder.api_channels = 0;
	decoder.internal_channels = 0;
}

void media::silk_stereo_predictors ( opus_range& from, int32_t* predictors_q13 ) {
	int32_t ix [ 2 ] [ 3 ] = { };
	int32_t joint = opus_range_icdf ( from, silk_stereo_pred_joint_icdf, 8 );

	ix [ 0 ] [ 2 ] = joint / 5;
	ix [ 1 ] [ 2 ] = joint - 5 * ix [ 0 ] [ 2 ];

	for ( int32_t n = 0; n < 2; n++ ) {
		ix [ n ] [ 0 ] = opus_range_icdf ( from, silk_uniform3_icdf, 8 );
		ix [ n ] [ 1 ] = opus_range_icdf ( from, silk_uniform5_icdf, 8 );
	}

	for ( int32_t n = 0; n < 2; n++ ) {
		ix [ n ] [ 0 ] += 3 * ix [ n ] [ 2 ];

		int32_t low = silk_stereo_pred_quant_q13 [ ix [ n ] [ 0 ] ];
		int32_t step = silk_mul_wb ( silk_stereo_pred_quant_q13 [ ix [ n ] [ 0 ] + 1 ] - low, 6554 );

		predictors_q13 [ n ] = silk_mla_bb ( low, step, 2 * ix [ n ] [ 1 ] + 1 );
	}

	predictors_q13 [ 0 ] -= predictors_q13 [ 1 ];
}

void media::silk_stereo_unmix ( silk_stereo& state, int16_t* x1, int16_t* x2, const int32_t* predictors_q13, int32_t rate_khz, int32_t length ) {
	x1 [ 0 ] = state.mid [ 0 ];
	x1 [ 1 ] = state.mid [ 1 ];
	x2 [ 0 ] = state.side [ 0 ];
	x2 [ 1 ] = state.side [ 1 ];
	state.mid [ 0 ] = x1 [ length ];
	state.mid [ 1 ] = x1 [ length + 1 ];
	state.side [ 0 ] = x2 [ length ];
	state.side [ 1 ] = x2 [ length + 1 ];

	int32_t pred0 = state.previous_q13 [ 0 ];
	int32_t pred1 = state.previous_q13 [ 1 ];
	int32_t span = 8 * rate_khz;
	int32_t denominator = ( 1 << 16 ) / span;
	int32_t delta0 = silk_round_shift ( silk_mul_bb ( predictors_q13 [ 0 ] - state.previous_q13 [ 0 ], denominator ), 16 );
	int32_t delta1 = silk_round_shift ( silk_mul_bb ( predictors_q13 [ 1 ] - state.previous_q13 [ 1 ], denominator ), 16 );

	for ( int32_t n = 0; n < length; n++ ) {
		if ( n < span ) {
			pred0 += delta0;
			pred1 += delta1;
		}
		else if ( n == span ) {
			pred0 = predictors_q13 [ 0 ];
			pred1 = predictors_q13 [ 1 ];
		}

		int32_t sum = silk_shift_left ( x1 [ n ] + static_cast < int32_t > ( x1 [ n + 2 ] ) + silk_shift_left ( x1 [ n + 1 ], 1 ), 9 );

		sum = silk_mla_wb ( silk_shift_left ( x2 [ n + 1 ], 8 ), sum, pred0 );
		sum = silk_mla_wb ( sum, silk_shift_left ( x1 [ n + 1 ], 11 ), pred1 );
		x2 [ n + 1 ] = static_cast < int16_t > ( silk_saturate16 ( silk_round_shift ( sum, 8 ) ) );
	}

	state.previous_q13 [ 0 ] = predictors_q13 [ 0 ];
	state.previous_q13 [ 1 ] = predictors_q13 [ 1 ];

	for ( int32_t n = 0; n < length; n++ ) {
		int32_t sum = x1 [ n + 1 ] + static_cast < int32_t > ( x2 [ n + 1 ] );
		int32_t difference = x1 [ n + 1 ] - static_cast < int32_t > ( x2 [ n + 1 ] );

		x1 [ n + 1 ] = static_cast < int16_t > ( silk_saturate16 ( sum ) );
		x2 [ n + 1 ] = static_cast < int16_t > ( silk_saturate16 ( difference ) );
	}
}

int32_t media::silk_decode ( silk_decoder& decoder, const silk_request& request, opus_range& from, int16_t* out ) {
	silk_channel* channels = decoder.channels;
	int32_t internal = request.internal_channels;
	int32_t predictors_q13 [ 2 ] = { };
	bool mid_only = false;

	if ( request.first_frame )
		for ( int32_t n = 0; n < internal; n++ )
			channels [ n ].frames_decoded = 0;

	if ( internal > decoder.internal_channels )
		silk_channel_reset ( channels [ 1 ] );

	bool stereo_to_mono = internal == 1 && decoder.internal_channels == 2 && request.internal_rate == 1000 * channels [ 0 ].rate_khz;

	if ( channels [ 0 ].frames_decoded == 0 )
		for ( int32_t n = 0; n < internal; n++ ) {
			int32_t ms = request.payload_ms;

			channels [ n ].frames_per_packet = ms <= 20 ? 1 : ms / 20;
			channels [ n ].subframes = ms == 10 ? 2 : 4;
			silk_channel_rate ( channels [ n ], ( request.internal_rate >> 10 ) + 1, request.api_rate );
		}

	if ( request.api_channels == 2 && internal == 2 && ( decoder.api_channels == 1 || decoder.internal_channels == 1 ) ) {
		decoder.stereo.previous_q13 [ 0 ] = 0;
		decoder.stereo.previous_q13 [ 1 ] = 0;
		decoder.stereo.side [ 0 ] = 0;
		decoder.stereo.side [ 1 ] = 0;
		channels [ 1 ].resampler = channels [ 0 ].resampler;
	}

	decoder.api_channels = request.api_channels;
	decoder.internal_channels = internal;

	if ( !request.lost && channels [ 0 ].frames_decoded == 0 ) {
		for ( int32_t n = 0; n < internal; n++ ) {
			for ( int32_t i = 0; i < channels [ n ].frames_per_packet; i++ )
				channels [ n ].voice_flags [ i ] = opus_range_bit ( from, 1 );

			channels [ n ].redundancy_flag = opus_range_bit ( from, 1 );
		}

		for ( int32_t n = 0; n < internal; n++ ) {
			for ( int32_t i = 0; i < 3; i++ )
				channels [ n ].redundancy_flags [ i ] = 0;

			if ( !channels [ n ].redundancy_flag )
				continue;

			if ( channels [ n ].frames_per_packet == 1 )
				channels [ n ].redundancy_flags [ 0 ] = 1;
			else {
				const uint8_t* icdf = channels [ n ].frames_per_packet == 2 ? silk_lbrr_flags_2_icdf : silk_lbrr_flags_3_icdf;
				int32_t symbol = opus_range_icdf ( from, icdf, 8 ) + 1;

				for ( int32_t i = 0; i < channels [ n ].frames_per_packet; i++ )
					channels [ n ].redundancy_flags [ i ] = ( symbol >> i ) & 1;
			}
		}

		for ( int32_t i = 0; i < channels [ 0 ].frames_per_packet; i++ )
			for ( int32_t n = 0; n < internal; n++ ) {
				if ( !channels [ n ].redundancy_flags [ i ] )
					continue;

				int16_t pulses [ 320 ] = { };

				if ( internal == 2 && n == 0 ) {
					silk_stereo_predictors ( from, predictors_q13 );

					if ( channels [ 1 ].redundancy_flags [ i ] == 0 )
						mid_only = opus_range_icdf ( from, silk_stereo_only_code_mid_icdf, 8 ) != 0;
				}

				int32_t coding = i > 0 && channels [ n ].redundancy_flags [ i - 1 ] ? silk_conditional : silk_independent;

				silk_indices_decode ( channels [ n ], from, i, true, coding );
				silk_pulses_decode ( from, pulses, channels [ n ].indices.signal_type, channels [ n ].indices.offset_type, channels [ n ].frame_length );
			}
	}

	if ( internal == 2 ) {
		if ( !request.lost ) {
			silk_stereo_predictors ( from, predictors_q13 );

			if ( channels [ 1 ].voice_flags [ channels [ 0 ].frames_decoded ] == 0 )
				mid_only = opus_range_icdf ( from, silk_stereo_only_code_mid_icdf, 8 ) != 0;
			else
				mid_only = false;
		}
		else {
			predictors_q13 [ 0 ] = decoder.stereo.previous_q13 [ 0 ];
			predictors_q13 [ 1 ] = decoder.stereo.previous_q13 [ 1 ];
		}
	}

	if ( internal == 2 && !mid_only && decoder.previous_mid_only ) {
		silk_channel& side = channels [ 1 ];

		for ( int32_t i = 0; i < 480; i++ )
			side.out_buffer [ i ] = 0;

		for ( int32_t i = 0; i < 16; i++ )
			side.lpc_state_q14 [ i ] = 0;

		side.lag_previous = 100;
		side.last_gain_index = 10;
		side.previous_type = silk_no_voice;
		side.first_after_reset = true;
	}

	bool has_side = request.lost ? !decoder.previous_mid_only : !mid_only;
	int32_t decoded = 0;

	for ( int32_t n = 0; n < internal; n++ ) {
		if ( n == 0 || has_side ) {
			int32_t frame_index = channels [ 0 ].frames_decoded - n;
			int32_t coding = silk_conditional;

			if ( frame_index <= 0 )
				coding = silk_independent;
			else if ( n > 0 && decoder.previous_mid_only )
				coding = silk_independent_no_ltp_scaling;

			decoded = silk_frame_decode ( channels [ n ], from, decoder.work [ n ] + 2, request.lost, coding );
		}
		else
			for ( int32_t i = 0; i < decoded; i++ )
				decoder.work [ n ] [ 2 + i ] = 0;

		channels [ n ].frames_decoded++;
	}

	if ( request.api_channels == 2 && internal == 2 )
		silk_stereo_unmix ( decoder.stereo, decoder.work [ 0 ], decoder.work [ 1 ], predictors_q13, channels [ 0 ].rate_khz, decoded );
	else {
		decoder.work [ 0 ] [ 0 ] = decoder.stereo.mid [ 0 ];
		decoder.work [ 0 ] [ 1 ] = decoder.stereo.mid [ 1 ];
		decoder.stereo.mid [ 0 ] = decoder.work [ 0 ] [ decoded ];
		decoder.stereo.mid [ 1 ] = decoder.work [ 0 ] [ decoded + 1 ];
	}

	int32_t produced = decoded * request.api_rate / ( channels [ 0 ].rate_khz * 1000 );
	int32_t channel_count = request.api_channels < internal ? request.api_channels : internal;

	for ( int32_t n = 0; n < channel_count; n++ ) {
		silk_resample ( channels [ n ].resampler, decoder.resampled, decoder.work [ n ] + 1, decoded );

		for ( int32_t i = 0; i < produced; i++ )
			out [ n + request.api_channels * i ] = decoder.resampled [ i ];
	}

	if ( request.api_channels == 2 && internal == 1 ) {
		if ( stereo_to_mono ) {
			silk_resample ( channels [ 1 ].resampler, decoder.resampled, decoder.work [ 0 ] + 1, decoded );

			for ( int32_t i = 0; i < produced; i++ )
				out [ 1 + 2 * i ] = decoder.resampled [ i ];
		}
		else
			for ( int32_t i = 0; i < produced; i++ )
				out [ 1 + 2 * i ] = out [ 2 * i ];
	}

	if ( request.lost )
		for ( int32_t i = 0; i < decoder.internal_channels; i++ )
			channels [ i ].last_gain_index = 10;
	else
		decoder.previous_mid_only = mid_only;

	return produced;
}