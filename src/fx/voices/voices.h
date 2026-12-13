#pragma once

#include "fx/sounds/sounds.h"

namespace fx {
	extern const sound_entry voice_entries [ 13 ];

	void voice_shape ( int32_t kind, float frequency, int32_t rate, float decibels, float sharpness, float out [ 5 ] );

	float voice_filter ( float* state, float in, const float shape [ 5 ] );

	float voice_swing ( double time, int32_t frame, int32_t rate, float speed );

	float voice_late ( const sound_memory& memory, int32_t channel, float frames_back );

	void voice_keep ( sound_memory& memory, int32_t length, float left, float right );

	void equalizer ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time );

	void noise_gate ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time );

	void limiter ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time );

	void chorus ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time );

	void flanger ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time );

	void phaser ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time );

	void bit_crusher ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time );

	constexpr int32_t pitch_size = 2048;

	float pitch_wrap ( float angle );

	void pitch_frame ( float* input, float* gathered, float* last, float* total, float ratio );

	void pitch_shift ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time );

	void telephone ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time );

	void bass_boost ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time );

	void auto_pan ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time );

	void ring_modulator ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time );

	void vibrato ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time );

	void voices_add ( );
}