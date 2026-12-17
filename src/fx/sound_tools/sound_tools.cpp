#include "fx/sound_tools/sound_tools.h"
#include "fx/voices/voices.h"
#include "base/math/math.h"

const fx::sound_entry fx::sound_tool_entries [ 4 ] = {
	{ "backwards", backwards },
	{ "bass_treble", bass_treble },
	{ "stereo_mixer", stereo_mixer },
	{ "tone", tone }
};

void fx::backwards ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time ) {
}

void fx::bass_treble ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time ) {
	float shapes [ 2 ] [ 5 ];

	voice_shape ( 0, 250.0f, rate, base::clamp ( values [ 0 ] [ 0 ], -100.0f, 100.0f ) * 0.15f, 0.707f, shapes [ 0 ] );
	voice_shape ( 2, 4000.0f, rate, base::clamp ( values [ 1 ] [ 0 ], -100.0f, 100.0f ) * 0.15f, 0.707f, shapes [ 1 ] );

	for ( int32_t i = 0; i < frames * 2; i++ )
		for ( int32_t band = 0; band < 2; band++ )
			stereo [ i ] = voice_filter ( memory.held + band * 4 + ( i & 1 ) * 2, stereo [ i ], shapes [ band ] );
}

void fx::stereo_mixer ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time ) {
	float left_level = values [ 0 ] [ 0 ] / 100.0f;
	float right_level = values [ 1 ] [ 0 ] / 100.0f;
	float left_pan = base::clamp ( values [ 2 ] [ 0 ] / 100.0f, -1.0f, 1.0f );
	float right_pan = base::clamp ( values [ 3 ] [ 0 ] / 100.0f, -1.0f, 1.0f );
	float flip = values [ 4 ] [ 0 ] >= 0.5f ? -1.0f : 1.0f;
	float ll = base::least ( 1.0f, 1.0f - left_pan ) * left_level;
	float lr = base::least ( 1.0f, 1.0f + left_pan ) * left_level;
	float rl = base::least ( 1.0f, 1.0f - right_pan ) * right_level;
	float rr = base::least ( 1.0f, 1.0f + right_pan ) * right_level;

	for ( int32_t i = 0; i < frames; i++ ) {
		float left = stereo [ i * 2 ];
		float right = stereo [ i * 2 + 1 ];

		stereo [ i * 2 ] = ( left * ll + right * rl ) * flip;
		stereo [ i * 2 + 1 ] = ( left * lr + right * rr ) * flip;
	}
}

float fx::tone_wave ( int32_t shape, double turns ) {
	float part = static_cast < float > ( turns - base::floor_wide ( turns ) );

	if ( shape == 1 )
		return 1.0f - 4.0f * base::absolute ( part - 0.5f );

	if ( shape == 2 )
		return part * 2.0f - 1.0f;

	if ( shape == 3 )
		return part < 0.5f ? 1.0f : -1.0f;

	return base::sine ( part * 2.0f * base::pi );
}

void fx::tone ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time ) {
	int32_t shape = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 0 ] [ 0 ] + 0.5f ), 0.0f, 3.0f ) );
	float level = values [ 6 ] [ 0 ] / 100.0f;
	int32_t live = 0;

	for ( int32_t k = 0; k < 5; k++ )
		live += values [ 1 + k ] [ 0 ] > 0.0f ? 1 : 0;

	if ( live == 0 )
		return;

	float share = level / static_cast < float > ( live );

	for ( int32_t i = 0; i < frames; i++ ) {
		double at = time + static_cast < double > ( i ) / static_cast < double > ( rate );
		float sum = 0.0f;

		for ( int32_t k = 0; k < 5; k++ )
			if ( values [ 1 + k ] [ 0 ] > 0.0f )
				sum += tone_wave ( shape, at * static_cast < double > ( values [ 1 + k ] [ 0 ] ) );

		stereo [ i * 2 ] += sum * share;
		stereo [ i * 2 + 1 ] += sum * share;
	}
}

void fx::sound_tools_add ( ) {
	with_number ( catalog_add ( "backwards", "Backwards", "Audio", "Plays the layer's sound in reverse, from the end of the layer to its start, with the left and right channels swapped if wanted.", sound_silent ), "swap_channels", 0.0f, 0.0f, 1.0f, "1 swaps left and right" );

	kind& shelves = catalog_add ( "bass_treble", "Bass and treble", "Audio", "Raises or lowers the low end below 250 hertz and the high end above 4 kilohertz.", sound_silent );

	with_number ( shelves, "bass", 0.0f, -100.0f, 100.0f, "Low end, -100 to 100; 100 adds 15 decibels" );
	with_number ( shelves, "treble", 0.0f, -100.0f, 100.0f, "High end, -100 to 100; 100 adds 15 decibels" );

	kind& mixer = catalog_add ( "stereo_mixer", "Stereo mixer", "Audio", "Sets the level and the place between the speakers of the left and right channels on their own, and can invert the phase.", sound_silent );

	with_number ( mixer, "left_level", 100.0f, 0.0f, 400.0f, "Level of the left channel, in percent" );
	with_number ( mixer, "right_level", 100.0f, 0.0f, 400.0f, "Level of the right channel, in percent" );
	with_number ( mixer, "left_pan", -100.0f, -100.0f, 100.0f, "Where the left channel sits, -100 left to 100 right" );
	with_number ( mixer, "right_pan", 100.0f, -100.0f, 100.0f, "Where the right channel sits, -100 left to 100 right" );
	with_number ( mixer, "invert_phase", 0.0f, 0.0f, 1.0f, "1 turns both channels upside down" );

	kind& beep = catalog_add ( "tone", "Tone", "Audio", "Makes sound from up to five tones of one wave shape, on any layer, such as a solid, for beeps, hums and test tones.", sound_silent );

	with_number ( beep, "waveform", 0.0f, 0.0f, 3.0f, "0 sine, 1 triangle, 2 saw, 3 square" );
	with_number ( beep, "frequency_1", 440.0f, 0.0f, 20000.0f, "First tone in hertz; 0 turns it off" );
	with_number ( beep, "frequency_2", 0.0f, 0.0f, 20000.0f, "Second tone in hertz; 0 turns it off" );
	with_number ( beep, "frequency_3", 0.0f, 0.0f, 20000.0f, "Third tone in hertz; 0 turns it off" );
	with_number ( beep, "frequency_4", 0.0f, 0.0f, 20000.0f, "Fourth tone in hertz; 0 turns it off" );
	with_number ( beep, "frequency_5", 0.0f, 0.0f, 20000.0f, "Fifth tone in hertz; 0 turns it off" );
	with_number ( beep, "level", 20.0f, 0.0f, 100.0f, "Loudness of all tones together, in percent of full scale" );
}