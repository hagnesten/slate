#include "media/speech/speech_mel/speech_mel.h"
#include "media/speech/speech_tensor/speech_tensor.h"
#include "base/math/math.h"

void media::speech_mono ( const sound& from, base::list < float >& out ) {
	sound mono;
	sound resampled;
	int32_t channels = base::most ( from.channels, 1 );
	int64_t frames = from.samples.count ( ) / channels;

	mono.rate = from.rate;
	mono.channels = 1;
	mono.samples.resize ( static_cast < int32_t > ( frames ) );

	for ( int64_t i = 0; i < frames; i++ ) {
		float sum = 0.0f;

		for ( int32_t c = 0; c < channels; c++ )
			sum += from.samples [ static_cast < int32_t > ( i * channels + c ) ];

		mono.samples [ static_cast < int32_t > ( i ) ] = sum / channels;
	}

	if ( mono.rate == speech_rate ) {
		out = mono.samples;

		return;
	}

	sound_resample ( mono, speech_rate, resampled );
	out = resampled.samples;
}

float media::speech_reflect ( const float* samples, int64_t count, int64_t at ) {
	if ( count <= 1 )
		return count == 1 ? samples [ 0 ] : 0.0f;

	while ( at < 0 || at >= count ) {
		if ( at < 0 )
			at = -at;

		if ( at >= count )
			at = 2 * ( count - 1 ) - at;
	}

	return samples [ at ];
}

void media::speech_log_mel ( const speech_model& model, const base::list < float >& samples, speech_matrix& out ) {
	int64_t padded = samples.count ( ) + static_cast < int64_t > ( speech_frames ) * speech_hop;
	int32_t frames = static_cast < int32_t > ( padded / speech_hop );
	base::list < float > audio;
	base::list < float > cosines;
	base::list < float > sines;
	float window [ speech_window ] = { };
	float power [ speech_bins ] = { };
	float frame [ speech_window ] = { };
	int32_t mels = model.mels;

	audio.resize ( static_cast < int32_t > ( padded ) );

	for ( int64_t i = 0; i < padded; i++ )
		audio [ static_cast < int32_t > ( i ) ] = i < samples.count ( ) ? samples [ static_cast < int32_t > ( i ) ] : 0.0f;

	for ( int32_t n = 0; n < speech_window; n++ )
		window [ n ] = static_cast < float > ( 0.5 - 0.5 * base::cosine_wide ( 2.0 * 3.14159265358979323846 * n / speech_window ) );

	cosines.resize ( speech_bins * speech_window );
	sines.resize ( speech_bins * speech_window );

	for ( int32_t k = 0; k < speech_bins; k++ ) {
		for ( int32_t n = 0; n < speech_window; n++ ) {
			int32_t turn = ( k * n ) % speech_window;
			double angle = 2.0 * 3.14159265358979323846 * turn / speech_window;

			cosines [ k * speech_window + n ] = static_cast < float > ( base::cosine_wide ( angle ) );
			sines [ k * speech_window + n ] = static_cast < float > ( base::sine_wide ( angle ) );
		}
	}

	speech_shape ( out, mels, frames );

	float highest = -1e30f;

	for ( int32_t f = 0; f < frames; f++ ) {
		int64_t center = static_cast < int64_t > ( f ) * speech_hop - speech_window / 2;

		for ( int32_t n = 0; n < speech_window; n++ )
			frame [ n ] = speech_reflect ( audio.data ( ), padded, center + n ) * window [ n ];

		for ( int32_t k = 0; k < speech_bins; k++ ) {
			const float* c = cosines.data ( ) + k * speech_window;
			const float* s = sines.data ( ) + k * speech_window;
			float real = 0.0f;
			float imaginary = 0.0f;

			for ( int32_t n = 0; n < speech_window; n++ ) {
				real += frame [ n ] * c [ n ];
				imaginary += frame [ n ] * s [ n ];
			}

			power [ k ] = real * real + imaginary * imaginary;
		}

		for ( int32_t m = 0; m < mels; m++ ) {
			const float* filter = model.filters + m * speech_bins;
			float sum = 0.0f;

			for ( int32_t k = 0; k < speech_bins; k++ )
				sum += filter [ k ] * power [ k ];

			float value = base::logarithm ( base::most ( sum, 1e-10f ) ) * 0.43429448190325182f;

			out.data [ m * frames + f ] = value;
			highest = base::most ( highest, value );
		}
	}

	for ( int32_t i = 0; i < out.data.count ( ); i++ )
		out.data [ i ] = ( base::most ( out.data [ i ], highest - 8.0f ) + 4.0f ) * 0.25f;
}

void media::speech_mel_window ( const speech_matrix& mel, int32_t from, int32_t count, speech_matrix& out ) {
	speech_shape ( out, mel.rows, speech_frames );

	for ( int32_t m = 0; m < mel.rows; m++ )
		for ( int32_t f = 0; f < speech_frames; f++ )
			out.data [ m * speech_frames + f ] = f < count && from + f < mel.cols ? mel.data [ m * mel.cols + from + f ] : 0.0f;
}