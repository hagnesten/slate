#pragma once

#include "media/images/png/png.h"
#include "media/sound/clip/clip.h"
#include "media/spill/spill.h"

namespace media {
	struct film_frame {
		int32_t at = 0;
		int32_t size = 0;
	};

	struct film {
		int32_t width = 0;
		int32_t height = 0;
		double rate = 0.0;
		bool raw = false;
		bool upright = false;
		bool clear = false;
		bool stills = false;
		bool prores = false;
		bool vc3 = false;
		bool vp8 = false;
		bool vp9 = false;
		bool hevc = false;
		bool av1 = false;
		int32_t bits = 24;
		int32_t plugin = -1;
		int32_t plugin_part = -1;
		base::list < film_frame > frames;
		base::list < film_frame > packets;
		base::list < uint8_t > file;
		base::list < uint8_t > setup;
		sound audio;
	};

	struct avi_writer {
		base::list < uint8_t > file;
		spill disk;
		base::list < uint8_t > index;
		int32_t width = 0;
		int32_t height = 0;
		double rate = 0.0;
		int32_t sound_rate = 0;
		int32_t frames = 0;
		int32_t sound_frames = 0;
		int32_t largest = 0;
		int64_t list_at = 0;
	};

	void avi_put ( base::list < uint8_t >& out, uint32_t value, int32_t bytes );

	void avi_tag ( base::list < uint8_t >& out, const char* tag );

	void avi_patch ( base::list < uint8_t >& out, int32_t at, uint32_t value );

	void avi_patch_far ( avi_writer& into, int64_t at, uint32_t value );

	uint32_t avi_number ( const uint8_t* at, int32_t bytes );

	bool avi_named ( const uint8_t* at, const char* tag );

	void avi_begin ( avi_writer& into, int32_t width, int32_t height, double rate, int32_t sound_rate );

	void avi_chunk ( avi_writer& into, const char* tag, const uint8_t* data, int32_t size );

	void avi_frame ( avi_writer& into, const uint8_t* jpeg, int32_t size );

	void avi_sound ( avi_writer& into, const float* stereo, int32_t frames );

	void avi_end ( avi_writer& into );

	bool avi_is ( const uint8_t* data, int64_t size );

	void avi_walk ( film& into, int64_t from, int64_t to, int32_t video, int32_t audio, int32_t audio_block, int32_t audio_bits, base::list < uint8_t >& heard );

	bool avi_read ( film& into );

	bool film_picture ( const film& from, int32_t index, picture& out );
}