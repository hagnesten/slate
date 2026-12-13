#pragma once

#include "media/video/avi/avi.h"
#include "media/spill/spill.h"
#include "media/sound/aac_encode/aac_encode.h"

namespace media {
	constexpr int32_t mov_sound_bitrate = 256000;

	struct mov_writer {
		base::list < uint8_t > file;
		spill disk;
		base::list < uint64_t > frame_at;
		base::list < uint32_t > frame_size;
		base::list < uint8_t > frame_delta;
		base::list < int32_t > frame_display;
		base::list < uint64_t > sound_at;
		base::list < uint32_t > sound_count;
		base::list < uint32_t > sound_sizes;
		aac_encoder* sound_coder = nullptr;
		base::list < int32_t > open;
		base::list < uint8_t > setup;
		bool plain = false;
		int32_t prores = -1;
		int32_t vc3 = 0;
		int32_t width = 0;
		int32_t height = 0;
		double rate = 0.0;
		int32_t sound_rate = 0;
		int32_t sound_frames = 0;
		int64_t data_at = 0;
	};

	struct mov_track {
		uint32_t handler = 0;
		uint32_t format = 0;
		uint32_t scale = 0;
		uint32_t delta = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t channels = 0;
		int32_t bits = 0;
		int32_t sound_rate = 0;
		uint32_t same_size = 0;
		base::list < uint32_t > sizes;
		base::list < uint64_t > chunks;
		base::list < uint32_t > runs;
		base::list < uint8_t > setup;
		base::list < uint8_t > sound_setup;
		int32_t sound_object = 0;
		int64_t edit_start = 0;
		int64_t edit_length = -1;
	};

	void mov_put ( base::list < uint8_t >& out, uint32_t value, int32_t bytes );

	void mov_tag ( base::list < uint8_t >& out, const char* tag );

	void mov_open ( mov_writer& into, const char* tag );

	void mov_close ( mov_writer& into );

	uint32_t mov_number ( const uint8_t* at, int32_t bytes );

	uint32_t mov_name ( const char* tag );

	void mov_begin ( mov_writer& into, int32_t width, int32_t height, double rate, int32_t sound_rate, bool plain );

	void mov_coded ( mov_writer& into, const uint8_t* setup, int32_t size );

	void mov_frame ( mov_writer& into, const uint8_t* jpeg, int32_t size );

	void mov_not_key ( mov_writer& into );

	void mov_frame_shown ( mov_writer& into, const uint8_t* data, int32_t size, int32_t display );

	int32_t mov_reorder_shift ( const mov_writer& from );

	void mov_sound ( mov_writer& into, const float* stereo, int32_t frames );

	void mov_sound_packets ( mov_writer& into, const base::list < base::list < uint8_t > >& packets );

	void mov_release ( mov_writer& into );

	void mov_sound_entry ( mov_writer& into );

	void mov_matrix ( mov_writer& into );

	void mov_data_boxes ( mov_writer& into, const char* kind );

	void mov_end ( mov_writer& into );

	bool mov_is ( const uint8_t* data, int64_t size );

	int32_t mov_descriptor ( const uint8_t* in, int64_t room, int64_t& at, int32_t& tag );

	void mov_esds ( const uint8_t* in, int64_t room, mov_track& track );

	void mov_sound_boxes ( const uint8_t* in, int64_t from, int64_t room, mov_track& track, int32_t depth );

	uint32_t mov_movie_scale ( const uint8_t* data, int64_t size );

	void mov_walk ( const uint8_t* data, int64_t from, int64_t to, base::list < mov_track >& tracks, int32_t depth );

	void mov_trim ( sound& audio, const mov_track& track, uint32_t movie_scale );

	bool mov_coded_sound ( const uint8_t* data, int64_t size, const mov_track& track, uint32_t movie_scale, sound& out );

	bool mov_read ( film& into );
}