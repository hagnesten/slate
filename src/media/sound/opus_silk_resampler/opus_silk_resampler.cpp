#include "media/sound/opus_silk_resampler/opus_silk_resampler.h"
#include "media/sound/opus_silk_tables/opus_silk_tables.h"
#include "media/sound/opus_silk_math/opus_silk_math.h"

void media::silk_resampler_prepare ( silk_resampler& into, int32_t rate_in, int32_t rate_out ) {
	const int8_t delays [ 3 ] [ 5 ] = { { 4, 0, 2, 0, 0 }, { 0, 9, 4, 7, 4 }, { 0, 3, 12, 7, 7 } };
	int32_t row = rate_in == 8000 ? 0 : rate_in == 12000 ? 1 : 2;
	int32_t column = rate_out == 8000 ? 0 : rate_out == 12000 ? 1 : rate_out == 16000 ? 2 : rate_out == 24000 ? 3 : 4;

	into = silk_resampler { };
	into.input_delay = delays [ row ] [ column ];
	into.in_khz = rate_in / 1000;
	into.out_khz = rate_out / 1000;
	into.batch = into.in_khz * 10;
	into.copy = rate_out == rate_in;

	int32_t twice = rate_out > rate_in ? 1 : 0;

	into.inverse_ratio_q16 = silk_shift_left ( silk_shift_left ( rate_in, 14 + twice ) / rate_out, 2 );

	while ( silk_mul_ww ( into.inverse_ratio_q16, rate_out ) < silk_shift_left ( rate_in, twice ) )
		into.inverse_ratio_q16++;
}

void media::silk_upsample_twice ( int32_t* state, int16_t* out, const int16_t* in, int32_t length ) {
	for ( int32_t k = 0; k < length; k++ ) {
		int32_t value = silk_shift_left ( in [ k ], 10 );

		for ( int32_t phase = 0; phase < 2; phase++ ) {
			const int16_t* coefficients = phase == 0 ? silk_resampler_up2_hq_0 : silk_resampler_up2_hq_1;
			int32_t* s = state + phase * 3;
			int32_t y = value - s [ 0 ];
			int32_t x = silk_mul_wb ( y, coefficients [ 0 ] );
			int32_t first = s [ 0 ] + x;

			s [ 0 ] = value + x;
			y = first - s [ 1 ];
			x = silk_mul_wb ( y, coefficients [ 1 ] );

			int32_t second = s [ 1 ] + x;

			s [ 1 ] = first + x;
			y = second - s [ 2 ];
			x = silk_mla_wb ( y, y, coefficients [ 2 ] );
			first = s [ 2 ] + x;
			s [ 2 ] = second + x;
			out [ 2 * k + phase ] = static_cast < int16_t > ( silk_saturate16 ( silk_round_shift ( first, 10 ) ) );
		}
	}
}

int16_t* media::silk_interpolate ( int16_t* out, const int16_t* buffer, int32_t max_index_q16, int32_t step_q16 ) {
	for ( int32_t index = 0; index < max_index_q16; index += step_q16 ) {
		int32_t table = silk_mul_wb ( index & 0xFFFF, 12 );
		const int16_t* at = buffer + ( index >> 16 );
		const int16_t* low = silk_resampler_frac_fir_12 + table * 4;
		const int16_t* high = silk_resampler_frac_fir_12 + ( 11 - table ) * 4;
		int32_t sum = silk_mul_bb ( at [ 0 ], low [ 0 ] );

		sum = silk_mla_bb ( sum, at [ 1 ], low [ 1 ] );
		sum = silk_mla_bb ( sum, at [ 2 ], low [ 2 ] );
		sum = silk_mla_bb ( sum, at [ 3 ], low [ 3 ] );
		sum = silk_mla_bb ( sum, at [ 4 ], high [ 3 ] );
		sum = silk_mla_bb ( sum, at [ 5 ], high [ 2 ] );
		sum = silk_mla_bb ( sum, at [ 6 ], high [ 1 ] );
		sum = silk_mla_bb ( sum, at [ 7 ], high [ 0 ] );
		*out++ = static_cast < int16_t > ( silk_saturate16 ( silk_round_shift ( sum, 15 ) ) );
	}

	return out;
}

void media::silk_resample_block ( silk_resampler& with, int16_t* out, const int16_t* in, int32_t length ) {
	int16_t buffer [ 2 * 160 + 8 ] = { };
	int32_t taken = 0;

	for ( int32_t i = 0; i < 8; i++ )
		buffer [ i ] = with.fir [ i ];

	for ( ;; ) {
		taken = length < with.batch ? length : with.batch;
		silk_upsample_twice ( with.iir, buffer + 8, in, taken );
		out = silk_interpolate ( out, buffer, silk_shift_left ( taken, 17 ), with.inverse_ratio_q16 );
		in += taken;
		length -= taken;

		if ( length <= 0 )
			break;

		for ( int32_t i = 0; i < 8; i++ )
			buffer [ i ] = buffer [ ( taken << 1 ) + i ];
	}

	for ( int32_t i = 0; i < 8; i++ )
		with.fir [ i ] = buffer [ ( taken << 1 ) + i ];
}

void media::silk_resample ( silk_resampler& with, int16_t* out, const int16_t* in, int32_t length ) {
	int32_t count = with.in_khz - with.input_delay;

	for ( int32_t i = 0; i < count; i++ )
		with.delay [ with.input_delay + i ] = in [ i ];

	if ( with.copy ) {
		for ( int32_t i = 0; i < with.in_khz; i++ )
			out [ i ] = with.delay [ i ];

		for ( int32_t i = 0; i < length - with.in_khz; i++ )
			out [ with.out_khz + i ] = in [ count + i ];
	}
	else {
		silk_resample_block ( with, out, with.delay, with.in_khz );
		silk_resample_block ( with, out + with.out_khz, in + count, length - with.in_khz );
	}

	for ( int32_t i = 0; i < with.input_delay; i++ )
		with.delay [ i ] = in [ length - with.input_delay + i ];
}