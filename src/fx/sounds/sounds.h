#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	struct sound_memory {
		float held [ 16 ] = { };
		base::list < float > line;
		int32_t at = 0;
	};

	using sound_apply = void ( * ) ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time );

	struct sound_entry {
		const char* name = nullptr;
		sound_apply apply = nullptr;
	};

	extern const sound_entry sound_entries [ 8 ];

	sound_apply sound_find ( const char* name );

	void sound_silent ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void low_pass ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time );

	void high_pass ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time );

	void echo ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time );

	void reverb ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time );

	void compressor ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time );

	void distortion ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time );

	void tremolo ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time );

	void stereo_width ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time );

	void sounds_add ( );
}