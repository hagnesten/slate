#pragma once

#include "media/video/avi/avi.h"
#include "media/spill/spill.h"
#include "base/text/text.h"

namespace media {
	union mkv_bits {
		double real;
		uint64_t whole;
		float small_real;
		uint32_t small_whole;
	};

	struct mkv_writer {
		base::list < uint8_t > file;
		spill disk;
		base::list < int64_t > open;
		base::list < int64_t > clusters;
		base::list < uint64_t > cluster_times;
		int32_t width = 0;
		int32_t height = 0;
		double rate = 0.0;
		int32_t sound_rate = 0;
		int32_t frames = 0;
		int64_t sound_frames = 0;
		int64_t length_at = 0;
		int64_t flags_at = -1;
		int64_t segment_at = 0;
		int64_t seek_at [ 3 ] = { };
		bool grouped = false;
	};

	struct mkv_track {
		uint64_t number = 0;
		uint64_t kind = 0;
		base::text codec;
		base::list < uint8_t > setup;
		int32_t width = 0;
		int32_t height = 0;
		uint64_t each = 0;
		double sound_rate = 0.0;
		int32_t channels = 0;
		int32_t bits = 0;
		uint64_t codec_delay = 0;
	};

	struct mkv_reader {
		base::list < mkv_track > tracks;
		uint64_t scale = 1000000;
		uint64_t group_time = 0;
		uint64_t first_time = 0;
		uint64_t last_time = 0;
		uint64_t picture_track = 0;
		uint64_t sound_track = 0;
		int32_t sound_kind = 0;
		base::list < const uint8_t* > packets;
		base::list < int32_t > packet_sizes;
		int64_t padding = 0;
		bool sound_last = false;
		bool picture_vp8 = false;
		bool picture_vp9 = false;
		film* into = nullptr;
	};

	void mkv_laced ( mkv_reader& state, const uint8_t* data, int64_t at, int64_t size );

	void mkv_id ( base::list < uint8_t >& out, uint32_t id );

	void mkv_open ( mkv_writer& into, uint32_t id );

	void mkv_close ( mkv_writer& into );

	void mkv_seek_entry ( mkv_writer& into, uint32_t id, int32_t slot );

	void mkv_seek_fill ( mkv_writer& into, int32_t slot );

	void mkv_number ( mkv_writer& into, uint32_t id, uint64_t value );

	void mkv_words ( mkv_writer& into, uint32_t id, const char* text );

	void mkv_real ( mkv_writer& into, uint32_t id, double value );

	void mkv_block ( mkv_writer& into, int32_t track, const uint8_t* data, int64_t size );

	void mkv_block_at ( mkv_writer& into, int32_t track, const uint8_t* data, int64_t size, int32_t relative );

	void mkv_begin ( mkv_writer& into, int32_t width, int32_t height, double rate, int32_t sound_rate, const uint8_t* setup, int32_t setup_size, bool webm = false );

	void mkv_frame ( mkv_writer& into, const uint8_t* data, int32_t size );

	void mkv_frame_shown ( mkv_writer& into, const uint8_t* data, int32_t size, int32_t display );

	void mkv_not_key ( mkv_writer& into );

	void mkv_sound ( mkv_writer& into, const float* stereo, int32_t frames );

	void mkv_end ( mkv_writer& into );

	bool mkv_is ( const uint8_t* data, int64_t size );

	uint64_t mkv_whole ( const uint8_t* at, int64_t size );

	bool mkv_head ( const uint8_t* data, int64_t to, int64_t& at, uint32_t& id, int64_t& size );

	void mkv_take_block ( mkv_reader& state, const uint8_t* data, int64_t at, int64_t size );

	void mkv_walk ( mkv_reader& state, const uint8_t* data, int64_t from, int64_t to, int32_t depth );

	bool mkv_read ( film& into );
}