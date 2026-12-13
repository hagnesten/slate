#include "fx/voices/voices.h"
#include "base/fourier/fourier.h"
#include "base/math/math.h"

const fx::sound_entry fx::voice_entries [ 13 ] = {
	{ "equalizer", equalizer },
	{ "noise_gate", noise_gate },
	{ "limiter", limiter },
	{ "chorus", chorus },
	{ "flanger", flanger },
	{ "phaser", phaser },
	{ "bit_crusher", bit_crusher },
	{ "pitch_shift", pitch_shift },
	{ "telephone", telephone },
	{ "bass_boost", bass_boost },
	{ "auto_pan", auto_pan },
	{ "ring_modulator", ring_modulator },
	{ "vibrato", vibrato }
};

void fx::voice_shape ( int32_t kind, float frequency, int32_t rate, float decibels, float sharpness, float out [ 5 ] ) {
	float lift = base::power ( 10.0f, decibels / 40.0f );
	float turn = 2.0f * base::pi * base::clamp ( frequency, 10.0f, static_cast < float > ( rate ) * 0.45f ) / static_cast < float > ( rate );
	float across = base::cosine ( turn );
	float edge = base::sine ( turn ) / ( 2.0f * base::most ( sharpness, 0.05f ) );
	float bend = 2.0f * base::root ( lift ) * edge;
	float b0 = 1.0f;
	float b1 = 0.0f;
	float b2 = 0.0f;
	float a0 = 1.0f;
	float a1 = 0.0f;
	float a2 = 0.0f;

	if ( kind == 0 ) {
		b0 = lift * ( ( lift + 1.0f ) - ( lift - 1.0f ) * across + bend );
		b1 = 2.0f * lift * ( ( lift - 1.0f ) - ( lift + 1.0f ) * across );
		b2 = lift * ( ( lift + 1.0f ) - ( lift - 1.0f ) * across - bend );
		a0 = ( lift + 1.0f ) + ( lift - 1.0f ) * across + bend;
		a1 = -2.0f * ( ( lift - 1.0f ) + ( lift + 1.0f ) * across );
		a2 = ( lift + 1.0f ) + ( lift - 1.0f ) * across - bend;
	} else if ( kind == 1 ) {
		b0 = 1.0f + edge * lift;
		b1 = -2.0f * across;
		b2 = 1.0f - edge * lift;
		a0 = 1.0f + edge / lift;
		a1 = -2.0f * across;
		a2 = 1.0f - edge / lift;
	} else if ( kind == 2 ) {
		b0 = lift * ( ( lift + 1.0f ) + ( lift - 1.0f ) * across + bend );
		b1 = -2.0f * lift * ( ( lift - 1.0f ) + ( lift + 1.0f ) * across );
		b2 = lift * ( ( lift + 1.0f ) + ( lift - 1.0f ) * across - bend );
		a0 = ( lift + 1.0f ) - ( lift - 1.0f ) * across + bend;
		a1 = 2.0f * ( ( lift - 1.0f ) - ( lift + 1.0f ) * across );
		a2 = ( lift + 1.0f ) - ( lift - 1.0f ) * across - bend;
	} else {
		b0 = kind == 3 ? ( 1.0f - across ) * 0.5f : ( 1.0f + across ) * 0.5f;
		b1 = kind == 3 ? 1.0f - across : -( 1.0f + across );
		b2 = b0;
		a0 = 1.0f + edge;
		a1 = -2.0f * across;
		a2 = 1.0f - edge;
	}

	out [ 0 ] = b0 / a0;
	out [ 1 ] = b1 / a0;
	out [ 2 ] = b2 / a0;
	out [ 3 ] = a1 / a0;
	out [ 4 ] = a2 / a0;
}

float fx::voice_filter ( float* state, float in, const float shape [ 5 ] ) {
	float out = shape [ 0 ] * in + state [ 0 ];

	state [ 0 ] = shape [ 1 ] * in - shape [ 3 ] * out + state [ 1 ];
	state [ 1 ] = shape [ 2 ] * in - shape [ 4 ] * out;

	return out;
}

float fx::voice_swing ( double time, int32_t frame, int32_t rate, float speed ) {
	double turns = ( time + static_cast < double > ( frame ) / static_cast < double > ( rate ) ) * static_cast < double > ( speed );

	return base::sine ( static_cast < float > ( turns - static_cast < double > ( static_cast < int64_t > ( turns ) ) ) * 2.0f * base::pi );
}

float fx::voice_late ( const sound_memory& memory, int32_t channel, float frames_back ) {
	int32_t length = memory.line.count ( ) / 2;
	float spot = static_cast < float > ( memory.at ) - base::clamp ( frames_back, 1.0f, static_cast < float > ( length - 2 ) );

	if ( spot < 0.0f )
		spot += static_cast < float > ( length );

	int32_t first = static_cast < int32_t > ( spot ) % length;
	int32_t second = ( first + 1 ) % length;
	float part = spot - base::floor ( spot );

	return memory.line [ first * 2 + channel ] * ( 1.0f - part ) + memory.line [ second * 2 + channel ] * part;
}

void fx::voice_keep ( sound_memory& memory, int32_t length, float left, float right ) {
	if ( memory.line.count ( ) != length * 2 ) {
		memory.line.clear ( );
		memory.line.resize ( length * 2 );
		memory.at = 0;
	}

	memory.line [ memory.at * 2 ] = left;
	memory.line [ memory.at * 2 + 1 ] = right;
	memory.at = ( memory.at + 1 ) % length;
}

void fx::equalizer ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time ) {
	float shapes [ 3 ] [ 5 ];

	voice_shape ( 0, 200.0f, rate, values [ 0 ] [ 0 ], 0.707f, shapes [ 0 ] );
	voice_shape ( 1, values [ 2 ] [ 0 ], rate, values [ 1 ] [ 0 ], 1.0f, shapes [ 1 ] );
	voice_shape ( 2, 5000.0f, rate, values [ 3 ] [ 0 ], 0.707f, shapes [ 2 ] );

	for ( int32_t i = 0; i < frames * 2; i++ )
		for ( int32_t band = 0; band < 3; band++ )
			stereo [ i ] = voice_filter ( memory.held + band * 4 + ( i & 1 ) * 2, stereo [ i ], shapes [ band ] );
}

void fx::noise_gate ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time ) {
	float edge = base::power ( 10.0f, values [ 0 ] [ 0 ] / 20.0f );
	float fall = 1.0f - base::exponent ( -1.0f / ( base::most ( values [ 1 ] [ 0 ], 1.0f ) * 0.001f * static_cast < float > ( rate ) ) );
	float rise = 1.0f - base::exponent ( -1.0f / ( 0.002f * static_cast < float > ( rate ) ) );

	for ( int32_t i = 0; i < frames; i++ ) {
		float loud = base::most ( base::absolute ( stereo [ i * 2 ] ), base::absolute ( stereo [ i * 2 + 1 ] ) );

		memory.held [ 0 ] += ( loud > memory.held [ 0 ] ? rise : fall ) * ( loud - memory.held [ 0 ] );

		float aim = memory.held [ 0 ] > edge ? 1.0f : 0.0f;

		memory.held [ 1 ] += ( aim > memory.held [ 1 ] ? rise : fall ) * ( aim - memory.held [ 1 ] );
		stereo [ i * 2 ] *= memory.held [ 1 ];
		stereo [ i * 2 + 1 ] *= memory.held [ 1 ];
	}
}

void fx::limiter ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time ) {
	float top = base::power ( 10.0f, values [ 0 ] [ 0 ] / 20.0f );
	float fall = 1.0f - base::exponent ( -1.0f / ( base::most ( values [ 1 ] [ 0 ], 1.0f ) * 0.001f * static_cast < float > ( rate ) ) );

	for ( int32_t i = 0; i < frames; i++ ) {
		float loud = base::most ( base::absolute ( stereo [ i * 2 ] ), base::absolute ( stereo [ i * 2 + 1 ] ) );
		float needed = loud > top ? top / loud : 1.0f;
		float gain = 1.0f - memory.held [ 0 ];

		if ( needed < gain )
			gain = needed;
		else
			gain += fall * ( needed - gain );

		memory.held [ 0 ] = 1.0f - gain;
		stereo [ i * 2 ] *= gain;
		stereo [ i * 2 + 1 ] *= gain;
	}
}

void fx::chorus ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time ) {
	float depth = base::clamp ( values [ 1 ] [ 0 ], 0.0f, 20.0f ) * 0.001f * static_cast < float > ( rate );
	float wet = base::clamp ( values [ 2 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float middle = 0.02f * static_cast < float > ( rate );

	for ( int32_t i = 0; i < frames; i++ ) {
		float swing = voice_swing ( time, i, rate, values [ 0 ] [ 0 ] );

		voice_keep ( memory, rate / 10, stereo [ i * 2 ], stereo [ i * 2 + 1 ] );
		stereo [ i * 2 ] = base::mix ( stereo [ i * 2 ], ( stereo [ i * 2 ] + voice_late ( memory, 0, middle + swing * depth ) ) * 0.7f, wet );
		stereo [ i * 2 + 1 ] = base::mix ( stereo [ i * 2 + 1 ], ( stereo [ i * 2 + 1 ] + voice_late ( memory, 1, middle - swing * depth ) ) * 0.7f, wet );
	}
}

void fx::flanger ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time ) {
	float depth = base::clamp ( values [ 1 ] [ 0 ], 0.0f, 10.0f ) * 0.001f * static_cast < float > ( rate ) * 0.5f;
	float back = base::clamp ( values [ 2 ] [ 0 ] / 100.0f, 0.0f, 0.9f );
	float wet = base::clamp ( values [ 3 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	for ( int32_t i = 0; i < frames; i++ ) {
		float reach = 2.0f + depth * ( 1.0f + voice_swing ( time, i, rate, values [ 0 ] [ 0 ] ) );
		float left = memory.line.empty ( ) ? 0.0f : voice_late ( memory, 0, reach );
		float right = memory.line.empty ( ) ? 0.0f : voice_late ( memory, 1, reach );

		voice_keep ( memory, rate / 20, stereo [ i * 2 ] + left * back, stereo [ i * 2 + 1 ] + right * back );
		stereo [ i * 2 ] = base::mix ( stereo [ i * 2 ], ( stereo [ i * 2 ] + left ) * 0.7f, wet );
		stereo [ i * 2 + 1 ] = base::mix ( stereo [ i * 2 + 1 ], ( stereo [ i * 2 + 1 ] + right ) * 0.7f, wet );
	}
}

void fx::phaser ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time ) {
	float depth = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float wet = base::clamp ( values [ 2 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	for ( int32_t i = 0; i < frames; i++ ) {
		float swing = voice_swing ( time, i, rate, values [ 0 ] [ 0 ] );
		float center = 400.0f * base::power ( 4.0f, 0.5f + 0.5f * swing * depth );
		float bend = base::sine ( base::pi * center / static_cast < float > ( rate ) ) / base::cosine ( base::pi * center / static_cast < float > ( rate ) );
		float pull = ( bend - 1.0f ) / ( bend + 1.0f );

		for ( int32_t channel = 0; channel < 2; channel++ ) {
			float moved = stereo [ i * 2 + channel ];

			for ( int32_t stage = 0; stage < 4; stage++ ) {
				float* state = memory.held + stage * 2 + channel;
				float out = pull * moved + *state;

				*state = moved - pull * out;
				moved = out;
			}

			stereo [ i * 2 + channel ] = base::mix ( stereo [ i * 2 + channel ], ( stereo [ i * 2 + channel ] + moved ) * 0.6f, wet );
		}
	}
}

void fx::bit_crusher ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time ) {
	float steps = base::power ( 2.0f, base::clamp ( values [ 0 ] [ 0 ], 1.0f, 16.0f ) - 1.0f );
	int32_t hold = base::clamp ( static_cast < int32_t > ( values [ 1 ] [ 0 ] + 0.5f ), 1, 256 );

	for ( int32_t i = 0; i < frames; i++ ) {
		if ( memory.at % hold == 0 ) {
			memory.held [ 0 ] = base::round ( stereo [ i * 2 ] * steps ) / steps;
			memory.held [ 1 ] = base::round ( stereo [ i * 2 + 1 ] * steps ) / steps;
		}

		memory.at = ( memory.at + 1 ) % hold;
		stereo [ i * 2 ] = memory.held [ 0 ];
		stereo [ i * 2 + 1 ] = memory.held [ 1 ];
	}
}

float fx::pitch_wrap ( float angle ) {
	return angle - 2.0f * base::pi * base::round ( angle / ( 2.0f * base::pi ) );
}

void fx::pitch_frame ( float* input, float* gathered, float* last, float* total, float ratio ) {
	const int32_t size = pitch_size;
	const int32_t hop = pitch_size / 4;
	const int32_t bins = size / 2 + 1;
	base::list < float > real;
	base::list < float > imaginary;
	base::list < float > magnitude;
	base::list < float > frequency;

	real.resize ( size );
	imaginary.resize ( size );
	magnitude.resize ( bins );
	frequency.resize ( bins );

	for ( int32_t i = 0; i < size; i++ ) {
		real [ i ] = input [ i ] * ( 0.5f - 0.5f * base::cosine ( 2.0f * base::pi * static_cast < float > ( i ) / static_cast < float > ( size ) ) );
		imaginary [ i ] = 0.0f;
	}

	base::fourier_transform ( real, imaginary );

	for ( int32_t k = 0; k < bins; k++ ) {
		magnitude [ k ] = 0.0f;
		frequency [ k ] = 0.0f;
	}

	for ( int32_t k = 0; k < bins; k++ ) {
		float size_k = base::root ( real [ k ] * real [ k ] + imaginary [ k ] * imaginary [ k ] );
		float phase = base::angle_of ( imaginary [ k ], real [ k ] );
		float expected = 2.0f * base::pi * static_cast < float > ( k * hop ) / static_cast < float > ( size );
		float drift = pitch_wrap ( phase - last [ k ] - expected );
		float exact = static_cast < float > ( k ) + drift * static_cast < float > ( size ) / ( 2.0f * base::pi * static_cast < float > ( hop ) );
		int32_t moved = static_cast < int32_t > ( base::round ( static_cast < float > ( k ) * ratio ) );

		last [ k ] = phase;

		if ( moved < 0 || moved >= bins )
			continue;

		if ( size_k > magnitude [ moved ] )
			frequency [ moved ] = exact * ratio;

		magnitude [ moved ] += size_k;
	}

	for ( int32_t k = 0; k < bins; k++ ) {
		total [ k ] = pitch_wrap ( total [ k ] + 2.0f * base::pi * frequency [ k ] * static_cast < float > ( hop ) / static_cast < float > ( size ) );
		real [ k ] = magnitude [ k ] * base::cosine ( total [ k ] );
		imaginary [ k ] = -magnitude [ k ] * base::sine ( total [ k ] );

		if ( k > 0 && k < bins - 1 ) {
			real [ size - k ] = real [ k ];
			imaginary [ size - k ] = -imaginary [ k ];
		}
	}

	base::fourier_transform ( real, imaginary );

	for ( int32_t i = 0; i < size; i++ ) {
		float window = 0.5f - 0.5f * base::cosine ( 2.0f * base::pi * static_cast < float > ( i ) / static_cast < float > ( size ) );

		gathered [ i ] += real [ i ] / static_cast < float > ( size ) * window / 1.5f;
	}
}

void fx::pitch_shift ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time ) {
	const int32_t hop = pitch_size / 4;
	const int32_t bins = pitch_size / 2 + 1;
	const int32_t lane = pitch_size * 2 + bins * 2;
	float ratio = base::power ( 2.0f, base::clamp ( values [ 0 ] [ 0 ], -24.0f, 24.0f ) / 12.0f );

	if ( memory.line.count ( ) != lane * 2 ) {
		memory.line.resize ( lane * 2 );

		for ( int32_t i = 0; i < memory.line.count ( ); i++ )
			memory.line [ i ] = 0.0f;

		memory.at = 0;
	}

	for ( int32_t f = 0; f < frames; f++ ) {
		for ( int32_t c = 0; c < 2; c++ ) {
			float* input = memory.line.data ( ) + c * lane;
			float* gathered = input + pitch_size;

			input [ pitch_size - hop + memory.at ] = stereo [ f * 2 + c ];
			stereo [ f * 2 + c ] = gathered [ memory.at ];
		}

		memory.at++;

		if ( memory.at < hop )
			continue;

		memory.at = 0;

		for ( int32_t c = 0; c < 2; c++ ) {
			float* input = memory.line.data ( ) + c * lane;
			float* gathered = input + pitch_size;
			float* last = gathered + pitch_size;
			float* total = last + bins;

			for ( int32_t i = 0; i < pitch_size; i++ )
				gathered [ i ] = i + hop < pitch_size ? gathered [ i + hop ] : 0.0f;

			pitch_frame ( input, gathered, last, total, ratio );

			for ( int32_t i = 0; i + hop < pitch_size; i++ )
				input [ i ] = input [ i + hop ];
		}
	}
}

void fx::telephone ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time ) {
	float wet = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float low [ 5 ];
	float high [ 5 ];

	voice_shape ( 4, 400.0f, rate, 0.0f, 0.9f, low );
	voice_shape ( 3, 3000.0f, rate, 0.0f, 0.9f, high );

	for ( int32_t i = 0; i < frames * 2; i++ ) {
		float thin = voice_filter ( memory.held + 4 + ( i & 1 ) * 2, voice_filter ( memory.held + ( i & 1 ) * 2, stereo [ i ], low ), high ) * 2.2f;

		stereo [ i ] = base::mix ( stereo [ i ], thin / ( 1.0f + base::absolute ( thin ) ) * 1.6f, wet );
	}
}

void fx::bass_boost ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time ) {
	float shape [ 5 ];

	voice_shape ( 0, values [ 1 ] [ 0 ], rate, values [ 0 ] [ 0 ], 0.707f, shape );

	for ( int32_t i = 0; i < frames * 2; i++ )
		stereo [ i ] = voice_filter ( memory.held + ( i & 1 ) * 2, stereo [ i ], shape );
}

void fx::auto_pan ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time ) {
	float depth = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	for ( int32_t i = 0; i < frames; i++ ) {
		float side = voice_swing ( time, i, rate, values [ 0 ] [ 0 ] ) * depth;

		stereo [ i * 2 ] *= 1.0f - base::most ( side, 0.0f );
		stereo [ i * 2 + 1 ] *= 1.0f + base::least ( side, 0.0f );
	}
}

void fx::ring_modulator ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time ) {
	float wet = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	for ( int32_t i = 0; i < frames; i++ ) {
		float carrier = voice_swing ( time, i, rate, values [ 0 ] [ 0 ] );

		stereo [ i * 2 ] = base::mix ( stereo [ i * 2 ], stereo [ i * 2 ] * carrier, wet );
		stereo [ i * 2 + 1 ] = base::mix ( stereo [ i * 2 + 1 ], stereo [ i * 2 + 1 ] * carrier, wet );
	}
}

void fx::vibrato ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time ) {
	float depth = base::clamp ( values [ 1 ] [ 0 ], 0.0f, 10.0f ) * 0.001f * static_cast < float > ( rate ) * 0.5f;

	for ( int32_t i = 0; i < frames; i++ ) {
		float reach = 2.0f + depth * ( 1.0f + voice_swing ( time, i, rate, values [ 0 ] [ 0 ] ) );

		voice_keep ( memory, rate / 20, stereo [ i * 2 ], stereo [ i * 2 + 1 ] );
		stereo [ i * 2 ] = voice_late ( memory, 0, reach );
		stereo [ i * 2 + 1 ] = voice_late ( memory, 1, reach );
	}
}

void fx::voices_add ( ) {
	with_number ( with_number ( with_number ( with_number ( catalog_add ( "equalizer", "Equalizer", "Audio", "Three bands: turn the lows, a chosen middle frequency and the highs up or down.", sound_silent ), "low", 0.0f, -24.0f, 24.0f, "Gain below 200 hertz, in decibels" ), "mid", 0.0f, -24.0f, 24.0f, "Gain around the middle frequency, in decibels" ), "mid_frequency", 1000.0f, 40.0f, 16000.0f, "Center of the middle band, in hertz" ), "high", 0.0f, -24.0f, 24.0f, "Gain above 5000 hertz, in decibels" );
	with_number ( with_number ( catalog_add ( "noise_gate", "Noise gate", "Audio", "Shuts the sound off whenever it drops below a level, to hide hiss between words.", sound_silent ), "threshold", -40.0f, -90.0f, 0.0f, "Level below which the gate closes, in decibels" ), "release", 150.0f, 1.0f, 5000.0f, "How slowly the gate closes, in milliseconds" );
	with_number ( with_number ( catalog_add ( "limiter", "Limiter", "Audio", "Stops peaks from ever going above a ceiling, so nothing clips.", sound_silent ), "ceiling", -1.0f, -40.0f, 0.0f, "Highest level let through, in decibels" ), "release", 80.0f, 1.0f, 5000.0f, "How fast the level recovers, in milliseconds" );
	with_number ( with_number ( with_number ( catalog_add ( "chorus", "Chorus", "Audio", "Doubles the sound with a copy that drifts in pitch, for a wide, shimmering feel.", sound_silent ), "rate", 0.8f, 0.05f, 10.0f, "Speed of the drift, in cycles per second" ), "depth", 4.0f, 0.0f, 20.0f, "Size of the drift, in milliseconds" ), "mix", 60.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( with_number ( with_number ( with_number ( catalog_add ( "flanger", "Flanger", "Audio", "A sweeping, jet-like whoosh made by a very short moving delay.", sound_silent ), "rate", 0.3f, 0.02f, 10.0f, "Speed of the sweep, in cycles per second" ), "depth", 3.0f, 0.0f, 10.0f, "Size of the sweep, in milliseconds" ), "feedback", 50.0f, 0.0f, 90.0f, "How strongly it resonates, in percent" ), "mix", 70.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( with_number ( with_number ( catalog_add ( "phaser", "Phaser", "Audio", "A slow swirl of notches moving through the sound.", sound_silent ), "rate", 0.4f, 0.02f, 10.0f, "Speed of the swirl, in cycles per second" ), "depth", 80.0f, 0.0f, 100.0f, "How far the notches travel, in percent" ), "mix", 70.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( with_number ( catalog_add ( "bit_crusher", "Bit crusher", "Audio", "Cuts the detail of the sound for a crunchy, old-game feel.", sound_silent ), "bits", 6.0f, 1.0f, 16.0f, "Bits kept per sample" ), "hold", 4.0f, 1.0f, 256.0f, "Samples each value is held for" );
	with_number ( catalog_add ( "pitch_shift", "Pitch shift", "Audio", "Raises or lowers the pitch without changing how long the sound lasts.", sound_silent ), "semitones", 4.0f, -24.0f, 24.0f, "How far to move the pitch; 12 is one octave" );
	with_number ( catalog_add ( "telephone", "Telephone", "Audio", "Thins the sound to the narrow, slightly gritty band of a phone line.", sound_silent ), "amount", 100.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( with_number ( catalog_add ( "bass_boost", "Bass boost", "Audio", "Lifts or trims everything below a frequency.", sound_silent ), "gain", 6.0f, -24.0f, 24.0f, "Change in decibels" ), "frequency", 120.0f, 20.0f, 1000.0f, "Frequency below which it works, in hertz" );
	with_number ( with_number ( catalog_add ( "auto_pan", "Auto pan", "Audio", "Swings the sound from one speaker to the other and back.", sound_silent ), "rate", 0.5f, 0.02f, 20.0f, "Swings per second" ), "depth", 100.0f, 0.0f, 100.0f, "How far it swings, in percent" );
	with_number ( with_number ( catalog_add ( "ring_modulator", "Ring modulator", "Audio", "Multiplies the sound by a tone for a metallic, robot-like voice.", sound_silent ), "frequency", 120.0f, 1.0f, 5000.0f, "Pitch of the tone, in hertz" ), "mix", 100.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( with_number ( catalog_add ( "vibrato", "Vibrato", "Audio", "Wobbles the pitch up and down.", sound_silent ), "rate", 5.0f, 0.1f, 20.0f, "Wobbles per second" ), "depth", 2.0f, 0.0f, 10.0f, "Size of the wobble, in milliseconds" );
}