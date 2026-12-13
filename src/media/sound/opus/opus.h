#pragma once

#include "media/sound/clip/clip.h"
#include "media/sound/opus_celt/opus_celt.h"
#include "media/sound/opus_silk/opus_silk.h"

namespace media {
	constexpr int32_t opus_mode_silk = 1000;

	constexpr int32_t opus_mode_hybrid = 1001;

	constexpr int32_t opus_mode_celt = 1002;

	constexpr int32_t opus_narrowband = 1101;

	constexpr int32_t opus_mediumband = 1102;

	constexpr int32_t opus_wideband = 1103;

	constexpr int32_t opus_superwideband = 1104;

	constexpr int32_t opus_fullband = 1105;

	struct opus_head {
		int32_t channels = 2;
		int32_t pre_skip = 0;
		int32_t gain = 0;
		int32_t family = 0;
		int32_t streams = 1;
		int32_t coupled = 1;
		uint8_t mapping [ 255 ] = { };
	};

	struct opus_frames {
		uint8_t toc = 0;
		int32_t count = 0;
		const uint8_t* data [ 48 ] = { };
		int32_t sizes [ 48 ] = { };
		int32_t used = 0;
	};

	struct opus_stream {
		celt_decoder celt;
		silk_decoder silk;
		int32_t channels = 2;
		int32_t stream_channels = 2;
		int32_t mode = 0;
		int32_t previous_mode = 0;
		int32_t bandwidth = 0;
		int32_t frame_size = 0;
		bool previous_redundancy = false;
		float pcm [ 2 * 5760 ] = { };
		int16_t silk_pcm [ 2 * 2880 ] = { };
		float redundant [ 2 * 240 ] = { };
		float transition [ 2 * 240 ] = { };
	};

	struct opus_decoder {
		opus_head head;
		base::list < opus_stream* > streams;
		base::list < float > frame;
	};

	bool opus_head_read ( const uint8_t* data, int64_t size, opus_head& out );

	int32_t opus_frame_samples ( uint8_t toc );

	int32_t opus_size_read ( const uint8_t* data, int32_t length, int32_t& size );

	bool opus_frames_read ( const uint8_t* data, int32_t length, bool self_delimited, opus_frames& out );

	void opus_stream_prepare ( opus_stream& stream, int32_t channels );

	void opus_smooth_fade ( const float* first, const float* second, float* out, int32_t overlap, int32_t channels );

	int32_t opus_end_band ( int32_t bandwidth );

	int32_t opus_stream_frame ( opus_stream& stream, const uint8_t* data, int32_t length, float* pcm, int32_t frame_size );

	int32_t opus_stream_packet ( opus_stream& stream, const uint8_t* data, int32_t length, bool self_delimited, int32_t& used );

	bool opus_prepare ( opus_decoder& decoder, const opus_head& head );

	void opus_release ( opus_decoder& decoder );

	int32_t opus_packet ( opus_decoder& decoder, const uint8_t* data, int32_t length, base::list < float >& interleaved );

	bool opus_packets ( const uint8_t* head, int64_t head_size, const base::list < const uint8_t* >& packets, const base::list < int32_t >& sizes, int64_t skip, int64_t total, sound& out );
}