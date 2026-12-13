#include "media/sound/opus_celt/opus_celt.h"
#include "media/sound/opus_celt_tables/opus_celt_tables.h"
#include "media/sound/opus_celt_energy/opus_celt_energy.h"
#include "media/sound/opus_celt_allocation/opus_celt_allocation.h"
#include "media/sound/opus_celt_bands/opus_celt_bands.h"
#include "base/math/math.h"

void media::celt_reset ( celt_decoder& decoder ) {
	decoder.seed = 0;
	decoder.period = 0;
	decoder.period_old = 0;
	decoder.gain = 0.0f;
	decoder.gain_old = 0.0f;
	decoder.tapset = 0;
	decoder.tapset_old = 0;
	decoder.emphasis_memory [ 0 ] = 0.0f;
	decoder.emphasis_memory [ 1 ] = 0.0f;

	for ( int32_t c = 0; c < 2; c++ )
		for ( int32_t i = 0; i < celt_history + celt_overlap; i++ )
			decoder.history [ c ] [ i ] = 0.0f;

	for ( int32_t i = 0; i < 2 * celt_band_count; i++ ) {
		decoder.energy [ i ] = 0.0f;
		decoder.log_energy [ i ] = -28.0f;
		decoder.log_energy2 [ i ] = -28.0f;
		decoder.background [ i ] = 0.0f;
	}
}

void media::celt_prepare ( celt_decoder& decoder, int32_t channels ) {
	decoder.channels = channels;
	decoder.stream_channels = channels;
	decoder.start = 0;
	decoder.end = celt_band_count;
	decoder.disable_inverse = channels == 1;

	if ( !decoder.mdct.ready )
		celt_mdct_prepare ( decoder.mdct );

	celt_reset ( decoder );
}

void media::celt_comb_filter ( float* y, int32_t first_period, int32_t second_period, int32_t n, float first_gain, float second_gain, int32_t first_tapset, int32_t second_tapset, int32_t overlap ) {
	if ( first_gain == 0.0f && second_gain == 0.0f )
		return;

	first_period = base::most ( first_period, celt_comb_min_period );
	second_period = base::most ( second_period, celt_comb_min_period );

	float g00 = first_gain * celt_comb_gains [ first_tapset * 3 ];
	float g01 = first_gain * celt_comb_gains [ first_tapset * 3 + 1 ];
	float g02 = first_gain * celt_comb_gains [ first_tapset * 3 + 2 ];
	float g10 = second_gain * celt_comb_gains [ second_tapset * 3 ];
	float g11 = second_gain * celt_comb_gains [ second_tapset * 3 + 1 ];
	float g12 = second_gain * celt_comb_gains [ second_tapset * 3 + 2 ];
	float x1 = y [ -second_period + 1 ];
	float x2 = y [ -second_period ];
	float x3 = y [ -second_period - 1 ];
	float x4 = y [ -second_period - 2 ];

	if ( first_gain == second_gain && first_period == second_period && first_tapset == second_tapset )
		overlap = 0;

	int32_t i = 0;

	for ( ; i < overlap; i++ ) {
		float x0 = y [ i - second_period + 2 ];
		float f = celt_window [ i ] * celt_window [ i ];
		float value = y [ i ]
			+ ( ( 1.0f - f ) * g00 ) * y [ i - first_period ]
			+ ( ( 1.0f - f ) * g01 ) * ( y [ i - first_period + 1 ] + y [ i - first_period - 1 ] )
			+ ( ( 1.0f - f ) * g02 ) * ( y [ i - first_period + 2 ] + y [ i - first_period - 2 ] )
			+ ( f * g10 ) * x2
			+ ( f * g11 ) * ( x1 + x3 )
			+ ( f * g12 ) * ( x0 + x4 );

		y [ i ] = value;
		x4 = x3;
		x3 = x2;
		x2 = x1;
		x1 = x0;
	}

	if ( second_gain == 0.0f )
		return;

	float* at = y + i;

	x4 = at [ -second_period - 2 ];
	x3 = at [ -second_period - 1 ];
	x2 = at [ -second_period ];
	x1 = at [ -second_period + 1 ];

	for ( int32_t j = 0; j < n - i; j++ ) {
		float x0 = at [ j - second_period + 2 ];

		at [ j ] = at [ j ] + g10 * x2 + g11 * ( x1 + x3 ) + g12 * ( x0 + x4 );
		x4 = x3;
		x3 = x2;
		x2 = x1;
		x1 = x0;
	}
}

void media::celt_tf_decode ( opus_range& from, int32_t start, int32_t end, bool transient, int32_t* tf, int32_t lm ) {
	uint32_t budget = from.storage * 8u;
	uint32_t tell = static_cast < uint32_t > ( opus_range_tell ( from ) );
	int32_t log_probability = transient ? 2 : 4;
	int32_t reserve = lm > 0 && tell + static_cast < uint32_t > ( log_probability ) + 1u <= budget ? 1 : 0;
	int32_t current = 0;
	int32_t changed = 0;

	budget -= static_cast < uint32_t > ( reserve );

	for ( int32_t i = start; i < end; i++ ) {
		if ( tell + static_cast < uint32_t > ( log_probability ) <= budget ) {
			current ^= opus_range_bit ( from, log_probability );
			tell = static_cast < uint32_t > ( opus_range_tell ( from ) );
			changed |= current;
		}

		tf [ i ] = current;
		log_probability = transient ? 4 : 5;
	}

	int32_t select = 0;
	int32_t base_index = lm * 8 + 4 * ( transient ? 1 : 0 );

	if ( reserve && celt_tf_select [ base_index + changed ] != celt_tf_select [ base_index + 2 + changed ] )
		select = opus_range_bit ( from, 1 );

	for ( int32_t i = start; i < end; i++ )
		tf [ i ] = celt_tf_select [ base_index + 2 * select + tf [ i ] ];
}

void media::celt_synthesis ( celt_decoder& decoder, float** out, int32_t start, int32_t end, int32_t channels, bool transient, int32_t lm, bool silence ) {
	int32_t m = 1 << lm;
	int32_t n = celt_short_size << lm;
	int32_t blocks = transient ? m : 1;
	int32_t block_size = transient ? celt_short_size : n;
	int32_t shift = transient ? celt_max_lm : celt_max_lm - lm;
	float* frequencies = decoder.frequencies;
	float second [ 960 ] = { };

	if ( decoder.channels == 2 && channels == 1 ) {
		celt_denormalise ( decoder.normalized, frequencies, decoder.energy, start, end, m, silence );

		for ( int32_t c = 0; c < 2; c++ )
			for ( int32_t b = 0; b < blocks; b++ )
				celt_mdct_backward ( decoder.mdct, frequencies + b, out [ c ] + block_size * b, shift, blocks );
	}
	else if ( decoder.channels == 1 && channels == 2 ) {
		celt_denormalise ( decoder.normalized, frequencies, decoder.energy, start, end, m, silence );
		celt_denormalise ( decoder.normalized + n, second, decoder.energy + celt_band_count, start, end, m, silence );

		for ( int32_t i = 0; i < n; i++ )
			frequencies [ i ] = 0.5f * frequencies [ i ] + 0.5f * second [ i ];

		for ( int32_t b = 0; b < blocks; b++ )
			celt_mdct_backward ( decoder.mdct, frequencies + b, out [ 0 ] + block_size * b, shift, blocks );
	}
	else
		for ( int32_t c = 0; c < decoder.channels; c++ ) {
			celt_denormalise ( decoder.normalized + c * n, frequencies, decoder.energy + c * celt_band_count, start, end, m, silence );

			for ( int32_t b = 0; b < blocks; b++ )
				celt_mdct_backward ( decoder.mdct, frequencies + b, out [ c ] + block_size * b, shift, blocks );
		}
}

void media::celt_deemphasis ( celt_decoder& decoder, float** in, float* pcm, int32_t n ) {
	for ( int32_t c = 0; c < decoder.channels; c++ ) {
		float memory = decoder.emphasis_memory [ c ];
		const float* x = in [ c ];

		for ( int32_t j = 0; j < n; j++ ) {
			float value = x [ j ] + 1e-30f + memory;

			memory = celt_emphasis * value;
			pcm [ j * decoder.channels + c ] = value * ( 1.0f / 32768.0f );
		}

		decoder.emphasis_memory [ c ] = memory;
	}
}

void media::celt_silence_frame ( celt_decoder& decoder, float* pcm, int32_t frame_size ) {
	uint8_t silence [ 2 ] = { 0xFF, 0xFF };
	opus_range from;
	int32_t start = decoder.start;

	decoder.start = 0;
	opus_range_start ( from, silence, 2 );
	celt_decode ( decoder, from, 2, pcm, frame_size );
	decoder.start = start;
}

int32_t media::celt_decode ( celt_decoder& decoder, opus_range& from, int32_t length, float* pcm, int32_t frame_size ) {
	int32_t lm = 0;

	while ( lm <= celt_max_lm && celt_short_size << lm != frame_size )
		lm++;

	if ( lm > celt_max_lm || length < 0 || length > 1275 )
		return -1;

	int32_t m = 1 << lm;
	int32_t n = m * celt_short_size;
	int32_t channels = decoder.stream_channels;
	int32_t output_channels = decoder.channels;
	int32_t start = decoder.start;
	int32_t end = decoder.end;
	float* out [ 2 ] = { };

	for ( int32_t c = 0; c < output_channels; c++ )
		out [ c ] = decoder.history [ c ] + celt_history - n;

	if ( length <= 1 ) {
		for ( int32_t c = 0; c < output_channels; c++ ) {
			float* memory = decoder.history [ c ];

			for ( int32_t i = 0; i < celt_history - n + celt_overlap / 2; i++ )
				memory [ i ] = memory [ i + n ];

			for ( int32_t i = 0; i < n; i++ )
				out [ c ] [ i ] = 0.0f;
		}

		celt_deemphasis ( decoder, out, pcm, n );

		return frame_size;
	}

	if ( channels == 1 )
		for ( int32_t i = 0; i < celt_band_count; i++ )
			decoder.energy [ i ] = base::most ( decoder.energy [ i ], decoder.energy [ celt_band_count + i ] );

	int32_t total_bits = length * 8;
	int32_t tell = opus_range_tell ( from );
	bool silence = false;

	if ( tell >= total_bits )
		silence = true;
	else if ( tell == 1 )
		silence = opus_range_bit ( from, 15 ) != 0;

	if ( silence ) {
		tell = length * 8;
		from.total_bits += tell - opus_range_tell ( from );
	}

	float postfilter_gain = 0.0f;
	int32_t postfilter_pitch = 0;
	int32_t postfilter_tapset = 0;

	if ( start == 0 && tell + 16 <= total_bits ) {
		if ( opus_range_bit ( from, 1 ) ) {
			int32_t octave = static_cast < int32_t > ( opus_range_uint ( from, 6 ) );

			postfilter_pitch = ( 16 << octave ) + static_cast < int32_t > ( opus_range_bits ( from, 4 + octave ) ) - 1;

			int32_t quantized_gain = static_cast < int32_t > ( opus_range_bits ( from, 3 ) );

			if ( opus_range_tell ( from ) + 2 <= total_bits )
				postfilter_tapset = opus_range_icdf ( from, celt_tapset_icdf, 2 );

			postfilter_gain = 0.09375f * static_cast < float > ( quantized_gain + 1 );
		}

		tell = opus_range_tell ( from );
	}

	bool transient = false;

	if ( lm > 0 && tell + 3 <= total_bits ) {
		transient = opus_range_bit ( from, 3 ) != 0;
		tell = opus_range_tell ( from );
	}

	bool intra = tell + 3 <= total_bits ? opus_range_bit ( from, 3 ) != 0 : false;

	celt_coarse_energy ( from, decoder.energy, start, end, intra, channels, lm );

	int32_t tf [ celt_band_count ] = { };

	celt_tf_decode ( from, start, end, transient, tf, lm );
	tell = opus_range_tell ( from );

	int32_t spread = celt_spread_normal;

	if ( tell + 4 <= total_bits )
		spread = opus_range_icdf ( from, celt_spread_icdf, 5 );

	int32_t cap [ celt_band_count ] = { };
	int32_t offsets [ celt_band_count ] = { };

	celt_caps ( cap, lm, channels );

	int32_t dynalloc_logp = 6;
	int32_t resolution = opus_bit_resolution;

	total_bits <<= resolution;
	tell = static_cast < int32_t > ( opus_range_tell_frac ( from ) );

	for ( int32_t i = start; i < end; i++ ) {
		int32_t width = channels * ( celt_bands [ i + 1 ] - celt_bands [ i ] ) << lm;
		int32_t quanta = base::least ( width << resolution, base::most ( 6 << resolution, width ) );
		int32_t loop_logp = dynalloc_logp;
		int32_t boost = 0;

		while ( tell + ( loop_logp << resolution ) < total_bits && boost < cap [ i ] ) {
			int32_t flag = opus_range_bit ( from, loop_logp );

			tell = static_cast < int32_t > ( opus_range_tell_frac ( from ) );

			if ( !flag )
				break;

			boost += quanta;
			total_bits -= quanta;
			loop_logp = 1;
		}

		offsets [ i ] = boost;

		if ( boost > 0 )
			dynalloc_logp = base::most ( 2, dynalloc_logp - 1 );
	}

	int32_t trim = tell + ( 6 << resolution ) <= total_bits ? opus_range_icdf ( from, celt_trim_icdf, 7 ) : 5;
	int32_t bits = ( ( length * 8 ) << resolution ) - static_cast < int32_t > ( opus_range_tell_frac ( from ) ) - 1;
	int32_t anti_collapse_reserve = transient && lm >= 2 && bits >= ( ( lm + 2 ) << resolution ) ? 1 << resolution : 0;

	bits -= anti_collapse_reserve;

	int32_t pulses [ celt_band_count ] = { };
	int32_t fine [ celt_band_count ] = { };
	int32_t priority [ celt_band_count ] = { };
	celt_allocation_result allocation = celt_allocate ( from, start, end, offsets, cap, trim, bits, pulses, fine, priority, channels, lm );

	celt_fine_energy ( from, decoder.energy, start, end, fine, channels );

	for ( int32_t c = 0; c < output_channels; c++ ) {
		float* memory = decoder.history [ c ];

		for ( int32_t i = 0; i < celt_history - n + celt_overlap / 2; i++ )
			memory [ i ] = memory [ i + n ];
	}

	uint8_t collapse [ 2 * celt_band_count ] = { };
	celt_band_request request;

	request.start = start;
	request.end = end;
	request.coded_bands = allocation.coded_bands;
	request.lm = lm;
	request.short_blocks = transient;
	request.spread = spread;
	request.dual_stereo = allocation.dual_stereo;
	request.intensity = allocation.intensity;
	request.total_bits = length * ( 8 << resolution ) - anti_collapse_reserve;
	request.balance = allocation.balance;
	request.disable_inverse = decoder.disable_inverse;
	request.tf = tf;
	request.pulses = pulses;

	for ( int32_t i = 0; i < 2 * 960; i++ )
		decoder.normalized [ i ] = 0.0f;

	celt_all_bands ( from, request, decoder.normalized, channels == 2 ? decoder.normalized + n : nullptr, collapse, decoder.seed );

	bool anti_collapse = false;

	if ( anti_collapse_reserve > 0 )
		anti_collapse = opus_range_bits ( from, 1 ) != 0;

	celt_energy_finalise ( from, decoder.energy, start, end, fine, priority, length * 8 - opus_range_tell ( from ), channels );

	if ( anti_collapse )
		celt_anti_collapse ( decoder.normalized, collapse, lm, channels, n, start, end, decoder.energy, decoder.log_energy, decoder.log_energy2, pulses, decoder.seed );

	if ( silence )
		for ( int32_t i = 0; i < channels * celt_band_count; i++ )
			decoder.energy [ i ] = -28.0f;

	celt_synthesis ( decoder, out, start, end, channels, transient, lm, silence );

	for ( int32_t c = 0; c < output_channels; c++ ) {
		decoder.period = base::most ( decoder.period, celt_comb_min_period );
		decoder.period_old = base::most ( decoder.period_old, celt_comb_min_period );
		celt_comb_filter ( out [ c ], decoder.period_old, decoder.period, celt_short_size, decoder.gain_old, decoder.gain, decoder.tapset_old, decoder.tapset, celt_overlap );

		if ( lm != 0 )
			celt_comb_filter ( out [ c ] + celt_short_size, decoder.period, postfilter_pitch, n - celt_short_size, decoder.gain, postfilter_gain, decoder.tapset, postfilter_tapset, celt_overlap );
	}

	decoder.period_old = decoder.period;
	decoder.gain_old = decoder.gain;
	decoder.tapset_old = decoder.tapset;
	decoder.period = postfilter_pitch;
	decoder.gain = postfilter_gain;
	decoder.tapset = postfilter_tapset;

	if ( lm != 0 ) {
		decoder.period_old = decoder.period;
		decoder.gain_old = decoder.gain;
		decoder.tapset_old = decoder.tapset;
	}

	if ( channels == 1 )
		for ( int32_t i = 0; i < celt_band_count; i++ )
			decoder.energy [ celt_band_count + i ] = decoder.energy [ i ];

	if ( !transient )
		for ( int32_t i = 0; i < 2 * celt_band_count; i++ ) {
			decoder.log_energy2 [ i ] = decoder.log_energy [ i ];
			decoder.log_energy [ i ] = decoder.energy [ i ];
		}
	else
		for ( int32_t i = 0; i < 2 * celt_band_count; i++ )
			decoder.log_energy [ i ] = base::least ( decoder.log_energy [ i ], decoder.energy [ i ] );

	float increase = static_cast < float > ( base::least ( 160, m ) ) * 0.001f;

	for ( int32_t i = 0; i < 2 * celt_band_count; i++ )
		decoder.background [ i ] = base::least ( decoder.background [ i ] + increase, decoder.energy [ i ] );

	for ( int32_t c = 0; c < 2; c++ ) {
		for ( int32_t i = 0; i < start; i++ ) {
			decoder.energy [ c * celt_band_count + i ] = 0.0f;
			decoder.log_energy [ c * celt_band_count + i ] = -28.0f;
			decoder.log_energy2 [ c * celt_band_count + i ] = -28.0f;
		}

		for ( int32_t i = end; i < celt_band_count; i++ ) {
			decoder.energy [ c * celt_band_count + i ] = 0.0f;
			decoder.log_energy [ c * celt_band_count + i ] = -28.0f;
			decoder.log_energy2 [ c * celt_band_count + i ] = -28.0f;
		}
	}

	decoder.seed = from.range;
	celt_deemphasis ( decoder, out, pcm, n );

	return frame_size;
}