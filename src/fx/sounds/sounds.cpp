#include "fx/sounds/sounds.h"
#include "fx/voices/voices.h"
#include "fx/sound_tools/sound_tools.h"
#include "base/fourier/fourier.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const fx::sound_entry fx::sound_entries [ 9 ] = {
	{ "noise_reduction", sound_denoise },
	{ "high_cut", low_pass },
	{ "low_cut", high_pass },
	{ "echo", echo },
	{ "reverb", reverb },
	{ "compressor", compressor },
	{ "distortion", distortion },
	{ "tremolo", tremolo },
	{ "stereo_width", stereo_width }
};

fx::sound_apply fx::sound_find ( const char* name ) {
	for ( const sound_entry& each : sound_entries )
		if ( base::equal ( each.name, name ) )
			return each.apply;

	for ( const sound_entry& each : voice_entries )
		if ( base::equal ( each.name, name ) )
			return each.apply;

	for ( const sound_entry& each : sound_tool_entries )
		if ( base::equal ( each.name, name ) )
			return each.apply;

	return nullptr;
}

void fx::sound_silent ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
}

void fx::low_pass ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time ) {
	float share = 1.0f - base::exponent ( -2.0f * base::pi * base::clamp ( values [ 0 ] [ 0 ], 10.0f, static_cast < float > ( rate ) * 0.45f ) / static_cast < float > ( rate ) );

	for ( int32_t i = 0; i < frames * 2; i++ ) {
		float* first = memory.held + ( i & 1 );
		float* second = memory.held + 2 + ( i & 1 );

		*first += share * ( stereo [ i ] - *first );
		*second += share * ( *first - *second );
		stereo [ i ] = *second;
	}
}

void fx::high_pass ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time ) {
	float share = 1.0f - base::exponent ( -2.0f * base::pi * base::clamp ( values [ 0 ] [ 0 ], 10.0f, static_cast < float > ( rate ) * 0.45f ) / static_cast < float > ( rate ) );

	for ( int32_t i = 0; i < frames * 2; i++ ) {
		float* first = memory.held + ( i & 1 );
		float* second = memory.held + 2 + ( i & 1 );
		float once = 0.0f;

		*first += share * ( stereo [ i ] - *first );
		once = stereo [ i ] - *first;
		*second += share * ( once - *second );
		stereo [ i ] = once - *second;
	}
}

void fx::echo ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time ) {
	int32_t length = base::clamp ( static_cast < int32_t > ( values [ 0 ] [ 0 ] * static_cast < float > ( rate ) ), 1, rate * 4 ) * 2;
	float back = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 0.95f );
	float wet = base::clamp ( values [ 2 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	if ( memory.line.count ( ) != length ) {
		memory.line.clear ( );
		memory.line.resize ( length );
		memory.at = 0;
	}

	for ( int32_t i = 0; i < frames * 2; i++ ) {
		float late = memory.line [ memory.at ];

		memory.line [ memory.at ] = stereo [ i ] + late * back;
		memory.at = ( memory.at + 1 ) % length;
		stereo [ i ] += late * wet;
	}
}

void fx::reverb ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time ) {
	const int32_t lengths [ 6 ] = { 1557, 1617, 1491, 1422, 225, 556 };
	float size = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float wet = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float back = 0.7f + 0.28f * size;
	int32_t starts [ 7 ] = { };

	for ( int32_t i = 0; i < 6; i++ )
		starts [ i + 1 ] = starts [ i ] + lengths [ i ] * rate / 44100;

	if ( memory.line.count ( ) != starts [ 6 ] ) {
		memory.line.clear ( );
		memory.line.resize ( starts [ 6 ] );
		memory.at = 0;
	}

	for ( int32_t i = 0; i < frames; i++ ) {
		float dry = ( stereo [ i * 2 ] + stereo [ i * 2 + 1 ] ) * 0.5f;
		float sum = 0.0f;

		for ( int32_t k = 0; k < 4; k++ ) {
			int32_t length = starts [ k + 1 ] - starts [ k ];
			float* cell = memory.line.data ( ) + starts [ k ] + memory.at % length;
			float late = *cell;

			memory.held [ k ] = late * 0.8f + memory.held [ k ] * 0.2f;
			*cell = dry + memory.held [ k ] * back;
			sum += late;
		}

		sum *= 0.25f;

		for ( int32_t k = 4; k < 6; k++ ) {
			int32_t length = starts [ k + 1 ] - starts [ k ];
			float* cell = memory.line.data ( ) + starts [ k ] + memory.at % length;
			float late = *cell;

			*cell = sum + late * 0.5f;
			sum = late - sum * 0.5f;
		}

		memory.at = ( memory.at + 1 ) & 0x3FFFFFFF;
		stereo [ i * 2 ] = stereo [ i * 2 ] * ( 1.0f - wet * 0.5f ) + sum * wet;
		stereo [ i * 2 + 1 ] = stereo [ i * 2 + 1 ] * ( 1.0f - wet * 0.5f ) + sum * wet;
	}
}

void fx::compressor ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time ) {
	float edge = base::power ( 10.0f, values [ 0 ] [ 0 ] / 20.0f );
	float ratio = base::most ( values [ 1 ] [ 0 ], 1.0f );
	float rise = 1.0f - base::exponent ( -1.0f / ( base::most ( values [ 2 ] [ 0 ], 0.1f ) * 0.001f * static_cast < float > ( rate ) ) );
	float fall = 1.0f - base::exponent ( -1.0f / ( base::most ( values [ 3 ] [ 0 ], 1.0f ) * 0.001f * static_cast < float > ( rate ) ) );
	float lift = base::power ( 10.0f, values [ 4 ] [ 0 ] / 20.0f );

	for ( int32_t i = 0; i < frames; i++ ) {
		float loud = base::most ( base::absolute ( stereo [ i * 2 ] ), base::absolute ( stereo [ i * 2 + 1 ] ) );

		memory.held [ 0 ] += ( loud > memory.held [ 0 ] ? rise : fall ) * ( loud - memory.held [ 0 ] );

		float gain = memory.held [ 0 ] > edge ? base::power ( memory.held [ 0 ] / edge, 1.0f / ratio - 1.0f ) : 1.0f;

		stereo [ i * 2 ] *= gain * lift;
		stereo [ i * 2 + 1 ] *= gain * lift;
	}
}

void fx::distortion ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time ) {
	float drive = base::power ( 10.0f, base::clamp ( values [ 0 ] [ 0 ], 0.0f, 60.0f ) / 20.0f );
	float wet = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float level = ( 1.0f + drive ) / drive;

	for ( int32_t i = 0; i < frames * 2; i++ ) {
		float pushed = stereo [ i ] * drive;

		stereo [ i ] = base::mix ( stereo [ i ], pushed / ( 1.0f + base::absolute ( pushed ) ) * level * 0.5f, wet );
	}
}

void fx::tremolo ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time ) {
	float depth = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	for ( int32_t i = 0; i < frames; i++ ) {
		double turns = ( time + static_cast < double > ( i ) / static_cast < double > ( rate ) ) * static_cast < double > ( values [ 0 ] [ 0 ] );
		float gain = 1.0f - depth * ( 0.5f + 0.5f * base::sine ( static_cast < float > ( turns - static_cast < double > ( static_cast < int64_t > ( turns ) ) ) * 2.0f * base::pi ) );

		stereo [ i * 2 ] *= gain;
		stereo [ i * 2 + 1 ] *= gain;
	}
}

void fx::stereo_width ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time ) {
	float wide = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 2.0f );

	for ( int32_t i = 0; i < frames; i++ ) {
		float middle = ( stereo [ i * 2 ] + stereo [ i * 2 + 1 ] ) * 0.5f;
		float side = ( stereo [ i * 2 ] - stereo [ i * 2 + 1 ] ) * 0.5f * wide;

		stereo [ i * 2 ] = middle + side;
		stereo [ i * 2 + 1 ] = middle - side;
	}
}

void fx::denoise_frame ( float* input, float* gathered, float* noise, float strength, float floor_gain ) {
	base::list < float > real;
	base::list < float > imaginary;

	real.resize ( denoise_size );
	imaginary.resize ( denoise_size );

	for ( int32_t i = 0; i < denoise_size; i++ ) {
		float window = base::root ( 0.5f - 0.5f * base::cosine ( 2.0f * base::pi * static_cast < float > ( i ) / static_cast < float > ( denoise_size ) ) );

		real [ i ] = input [ i ] * window;
		imaginary [ i ] = 0.0f;
	}

	base::fourier_transform ( real, imaginary );

	for ( int32_t k = 0; k <= denoise_size / 2; k++ ) {
		float size = base::root ( real [ k ] * real [ k ] + imaginary [ k ] * imaginary [ k ] );
		float& level = noise [ k ];

		if ( level <= 0.0f )
			level = size;
		else if ( size < level * 2.0f )
			level = level * 0.95f + size * 0.05f;
		else
			level *= 1.0005f;

		float ratio = size > 0.0000001f ? strength * level / size : 1.0f;
		float gain = base::most ( 1.0f - ratio * ratio, floor_gain );

		real [ k ] *= gain;
		imaginary [ k ] *= gain;

		if ( k > 0 && k < denoise_size / 2 ) {
			real [ denoise_size - k ] *= gain;
			imaginary [ denoise_size - k ] *= gain;
		}
	}

	for ( int32_t i = 0; i < denoise_size; i++ )
		imaginary [ i ] = -imaginary [ i ];

	base::fourier_transform ( real, imaginary );

	for ( int32_t i = 0; i < denoise_size; i++ ) {
		float window = base::root ( 0.5f - 0.5f * base::cosine ( 2.0f * base::pi * static_cast < float > ( i ) / static_cast < float > ( denoise_size ) ) );

		gathered [ i ] += real [ i ] / static_cast < float > ( denoise_size ) * window;
	}
}

void fx::sound_denoise ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time ) {
	const int32_t hop = denoise_size / 2;
	const int32_t lane = denoise_size * 2 + denoise_size / 2 + 1;
	float strength = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 4.0f );
	float floor_gain = base::exponent ( -base::clamp ( values [ 1 ] [ 0 ], 0.0f, 60.0f ) / 20.0f * 2.302585f );

	if ( memory.line.count ( ) != lane * 2 ) {
		memory.line.resize ( lane * 2 );

		for ( int32_t i = 0; i < memory.line.count ( ); i++ )
			memory.line [ i ] = 0.0f;

		memory.at = 0;
	}

	for ( int32_t f = 0; f < frames; f++ ) {
		for ( int32_t c = 0; c < 2; c++ ) {
			float* input = memory.line.data ( ) + c * lane;
			float* gathered = input + denoise_size;

			input [ hop + memory.at ] = stereo [ f * 2 + c ];
			stereo [ f * 2 + c ] = gathered [ memory.at ];
		}

		memory.at++;

		if ( memory.at < hop )
			continue;

		memory.at = 0;

		for ( int32_t c = 0; c < 2; c++ ) {
			float* input = memory.line.data ( ) + c * lane;
			float* gathered = input + denoise_size;
			float* noise = gathered + denoise_size;

			for ( int32_t i = 0; i < denoise_size; i++ )
				gathered [ i ] = i + hop < denoise_size ? gathered [ i + hop ] : 0.0f;

			denoise_frame ( input, gathered, noise, strength, floor_gain );

			for ( int32_t i = 0; i < hop; i++ )
				input [ i ] = input [ i + hop ];
		}
	}
}

void fx::sounds_add ( ) {
	kind& clean = catalog_add ( "noise_reduction", "Noise reduction", "Audio", "Takes steady background noise, hiss and hum out of a sound by learning its level in each frequency and turning those bands down where nothing louder is playing.", sound_silent );

	with_number ( clean, "strength", 150.0f, 0.0f, 400.0f, "How hard the learned noise is pushed down, in percent" );
	with_number ( clean, "reduction", 18.0f, 0.0f, 60.0f, "Most the noise is turned down, in decibels" );

	with_number ( catalog_add ( "high_cut", "High cut", "Audio", "Removes the high end of a sound above a frequency, for a muffled or distant feel.", sound_silent ), "cutoff", 1200.0f, 10.0f, 20000.0f, "Frequency above which sound fades away, in hertz" );
	with_number ( catalog_add ( "low_cut", "Low cut", "Audio", "Removes the low end of a sound below a frequency, to clear rumble or thin it out.", sound_silent ), "cutoff", 200.0f, 10.0f, 20000.0f, "Frequency below which sound fades away, in hertz" );
	with_number ( with_number ( with_number ( catalog_add ( "echo", "Echo", "Audio", "Repeats the sound after a delay, each repeat quieter than the last.", sound_silent ), "delay", 0.3f, 0.001f, 4.0f, "Time between repeats in seconds" ), "feedback", 40.0f, 0.0f, 95.0f, "How much of each repeat feeds the next, in percent" ), "mix", 50.0f, 0.0f, 100.0f, "Loudness of the repeats in percent" );
	with_number ( with_number ( catalog_add ( "reverb", "Reverb", "Audio", "Puts the sound in a room, from a small booth to a long hall.", sound_silent ), "size", 50.0f, 0.0f, 100.0f, "Room size in percent" ), "mix", 30.0f, 0.0f, 100.0f, "How much room sound is added, in percent" );

	kind& squeeze = catalog_add ( "compressor", "Compressor", "Audio", "Turns down the loud parts so the whole sound sits at a more even level.", sound_silent );

	with_number ( squeeze, "threshold", -18.0f, -60.0f, 0.0f, "Level where it starts working, in decibels" );
	with_number ( squeeze, "ratio", 4.0f, 1.0f, 40.0f, "How hard it turns down; 4 means 4 to 1" );
	with_number ( squeeze, "attack", 5.0f, 0.1f, 500.0f, "How fast it reacts, in milliseconds" );
	with_number ( squeeze, "release", 120.0f, 1.0f, 5000.0f, "How fast it lets go, in milliseconds" );
	with_number ( squeeze, "makeup", 0.0f, -24.0f, 24.0f, "Gain added afterward, in decibels" );
	with_number ( with_number ( catalog_add ( "distortion", "Distortion", "Audio", "Overdrives the sound for grit, from a little warmth to heavy fuzz.", sound_silent ), "drive", 18.0f, 0.0f, 60.0f, "How hard it is pushed, in decibels" ), "mix", 100.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( with_number ( catalog_add ( "tremolo", "Tremolo", "Audio", "Makes the volume pulse up and down at a steady rate.", sound_silent ), "rate", 5.0f, 0.1f, 40.0f, "Pulses per second" ), "depth", 60.0f, 0.0f, 100.0f, "How far the volume dips, in percent" );
	with_number ( catalog_add ( "stereo_width", "Stereo width", "Audio", "Narrows a sound toward mono or spreads it wider between the speakers.", sound_silent ), "width", 150.0f, 0.0f, 200.0f, "0 is mono, 100 unchanged, 200 twice as wide" );
}