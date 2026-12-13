#include "media/sound/clip/clip.h"
#include "base/math/math.h"

int32_t media::sound_frames ( const sound& from ) {
	return from.channels > 0 ? from.samples.count ( ) / from.channels : 0;
}

double media::sound_length ( const sound& from ) {
	return from.rate > 0 ? static_cast < double > ( sound_frames ( from ) ) / static_cast < double > ( from.rate ) : 0.0;
}

void media::sound_stereo ( const sound& from, sound& out ) {
	int32_t frames = sound_frames ( from );

	out.rate = from.rate;
	out.channels = 2;
	out.samples.clear ( );
	out.samples.resize ( frames * 2 );

	for ( int32_t i = 0; i < frames; i++ ) {
		const float* in = from.samples.data ( ) + i * from.channels;
		float left = in [ 0 ];
		float right = from.channels > 1 ? in [ 1 ] : in [ 0 ];

		if ( from.channels > 2 ) {
			float center = in [ 2 ] * 0.7071f;

			left += center;
			right += center;

			for ( int32_t c = 4; c < from.channels; c++ ) {
				if ( c % 2 == 0 )
					left += in [ c ] * 0.7071f;
				else
					right += in [ c ] * 0.7071f;
			}
		}

		out.samples [ i * 2 ] = left;
		out.samples [ i * 2 + 1 ] = right;
	}
}

void media::sound_resample ( const sound& from, int32_t rate, sound& out ) {
	const int32_t phases = 128;
	int32_t frames = sound_frames ( from );

	out.rate = rate;
	out.channels = from.channels;

	if ( from.rate == rate || frames == 0 || from.rate < 1 || rate < 1 ) {
		out.samples = from.samples;

		return;
	}

	double step = static_cast < double > ( from.rate ) / static_cast < double > ( rate );
	float cut = step > 1.0 ? static_cast < float > ( 1.0 / step ) : 1.0f;
	int32_t reach = base::clamp ( static_cast < int32_t > ( 16.0f / cut + 0.5f ), 16, 256 );
	int32_t taps = reach * 2;
	int32_t made = static_cast < int32_t > ( static_cast < double > ( frames ) / step + 0.5 );
	base::list < float > table;

	table.resize ( ( phases + 1 ) * taps );

	for ( int32_t phase = 0; phase <= phases; phase++ ) {
		float part = static_cast < float > ( phase ) / static_cast < float > ( phases );
		float total = 0.0f;

		for ( int32_t tap = 0; tap < taps; tap++ ) {
			float away = static_cast < float > ( tap - reach + 1 ) - part;
			float turn = away * cut * base::pi;
			float wave = base::absolute ( turn ) < 0.00001f ? 1.0f : base::sine ( turn ) / turn;
			float edge = away / static_cast < float > ( reach );
			float window = base::absolute ( edge ) >= 1.0f ? 0.0f : 0.42f + 0.5f * base::cosine ( base::pi * edge ) + 0.08f * base::cosine ( 2.0f * base::pi * edge );

			table [ phase * taps + tap ] = wave * window;
			total += wave * window;
		}

		for ( int32_t tap = 0; tap < taps && total != 0.0f; tap++ )
			table [ phase * taps + tap ] /= total;
	}

	out.samples.clear ( );
	out.samples.resize ( made * from.channels );

	for ( int32_t i = 0; i < made; i++ ) {
		double place = static_cast < double > ( i ) * step;
		int32_t whole = static_cast < int32_t > ( place );
		float along = static_cast < float > ( place - static_cast < double > ( whole ) ) * static_cast < float > ( phases );
		int32_t phase = static_cast < int32_t > ( along );
		float between = along - static_cast < float > ( phase );
		const float* here = table.data ( ) + phase * taps;
		const float* next = here + taps;

		for ( int32_t tap = 0; tap < taps; tap++ ) {
			int32_t source = whole + tap - reach + 1;

			if ( source < 0 || source >= frames )
				continue;

			float weight = here [ tap ] + ( next [ tap ] - here [ tap ] ) * between;

			for ( int32_t c = 0; c < from.channels; c++ )
				out.samples [ i * from.channels + c ] += from.samples [ source * from.channels + c ] * weight;
		}
	}
}

media::sound_level media::sound_measure ( const sound& from, int32_t first, int32_t last ) {
	sound_level found;
	double squares = 0.0;
	int32_t frames = sound_frames ( from );

	first = base::clamp ( first, 0, frames );
	last = base::clamp ( last, first, frames );

	for ( int32_t i = first; i < last; i++ )
		for ( int32_t c = 0; c < from.channels; c++ ) {
			float value = base::absolute ( from.samples [ i * from.channels + c ] );

			squares += static_cast < double > ( value ) * static_cast < double > ( value );
			found.peak = base::most ( found.peak, value );

			if ( c == 0 )
				found.peak_left = base::most ( found.peak_left, value );

			if ( c == 1 || from.channels == 1 )
				found.peak_right = base::most ( found.peak_right, value );
		}

	if ( last > first && from.channels > 0 )
		found.average = base::root ( static_cast < float > ( squares / static_cast < double > ( ( last - first ) * from.channels ) ) );

	return found;
}

float media::sound_decibels ( float level ) {
	return level <= 0.000001f ? -120.0f : 20.0f * base::logarithm ( level ) / 2.302585f;
}

float media::sound_gain ( float decibels ) {
	return decibels <= -120.0f ? 0.0f : base::power ( 10.0f, decibels / 20.0f );
}

void media::sound_fold ( const float* interleaved, int32_t frames, int32_t from, int32_t channels, base::list < float >& samples ) {
	float half = 0.70710678118654752f;

	for ( int32_t i = 0; i < frames; i++ ) {
		const float* in = interleaved + static_cast < int64_t > ( i ) * from;

		if ( channels == 1 ) {
			samples.push ( in [ 0 ] );
		} else if ( from == 1 ) {
			samples.push ( in [ 0 ] );
			samples.push ( in [ 0 ] );
		} else if ( from == 2 ) {
			samples.push ( in [ 0 ] );
			samples.push ( in [ 1 ] );
		} else if ( from == 3 ) {
			samples.push ( in [ 0 ] + in [ 1 ] * half );
			samples.push ( in [ 2 ] + in [ 1 ] * half );
		} else if ( from == 4 ) {
			samples.push ( in [ 0 ] + in [ 2 ] * half );
			samples.push ( in [ 1 ] + in [ 3 ] * half );
		} else {
			samples.push ( in [ 0 ] + in [ 1 ] * half + in [ 3 ] * half );
			samples.push ( in [ 2 ] + in [ 1 ] * half + in [ 4 ] * half );
		}
	}
}