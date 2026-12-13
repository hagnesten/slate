#pragma once

#include "media/sound/clip/clip.h"
#include "media/sound/mp3_synth/mp3_synth.h"

namespace media {
	constexpr int32_t mp3_lines = 576;

	constexpr int32_t mp3_reservoir_keep = 4096;

	constexpr int32_t mp3_decoder_delay = 529;

	struct mp3_header {
		int32_t version = 0;
		int32_t rate_index = 0;
		int32_t rate = 44100;
		int32_t bitrate = 0;
		int32_t mode = 0;
		int32_t extension = 0;
		int32_t channels = 2;
		int32_t granules = 2;
		int32_t side_bytes = 32;
		int32_t bytes = 0;
		bool crc = false;
	};

	struct mp3_granule {
		int32_t part23 = 0;
		int32_t big_values = 0;
		int32_t global_gain = 0;
		int32_t compress = 0;
		int32_t block_type = 0;
		bool switched = false;
		bool mixed = false;
		int32_t tables [ 3 ] = { };
		int32_t sub_gain [ 3 ] = { };
		int32_t region0 = 0;
		int32_t region1 = 0;
		bool preflag = false;
		bool scale_shift = false;
		bool quad_b = false;
		int32_t long_scales [ 22 ] = { };
		int32_t short_scales [ 13 ] [ 3 ] = { };
		int32_t long_limits [ 22 ] = { };
		int32_t short_limits [ 13 ] = { };
		bool intensity_half = false;
	};

	struct mp3_side {
		int32_t main_begin = 0;
		int32_t share [ 2 ] [ 4 ] = { };
		mp3_granule granules [ 2 ] [ 2 ];
	};

	struct mp3_bits {
		const uint8_t* data = nullptr;
		int64_t size = 0;
		int64_t at = 0;
	};

	struct mp3_decoder {
		base::list < uint8_t > reservoir;
		base::list < int32_t > trees [ 34 ];
		base::list < float > powers;
		mp3_synth synth;
		float spectrum [ 2 ] [ mp3_lines ] = { };
		int32_t filled [ 2 ] = { };
		float times [ mp3_lines ] = { };
		float alias_keep [ 8 ] = { };
		float alias_mix [ 8 ] = { };
	};

	uint32_t mp3_take ( mp3_bits& from, int32_t count );

	bool mp3_header_read ( const uint8_t* data, int64_t size, mp3_header& out );

	int64_t mp3_skip_tag ( const uint8_t* data, int64_t size );

	bool mp3_info_frame ( const uint8_t* data, const mp3_header& header, int32_t& delay, int32_t& padding );

	void mp3_side_read ( mp3_bits& from, const mp3_header& header, mp3_side& out );

	void mp3_trees_build ( mp3_decoder& decoder );

	int32_t mp3_symbol ( const mp3_decoder& decoder, mp3_bits& from, int32_t table );

	void mp3_scales_long ( mp3_bits& from, const mp3_side& side, int32_t granule, int32_t channel, mp3_granule& now );

	void mp3_scales_lsf ( mp3_bits& from, const mp3_header& header, int32_t channel, mp3_granule& now );

	int32_t mp3_huffman ( const mp3_decoder& decoder, mp3_bits& from, const mp3_header& header, const mp3_granule& now, int64_t end, int32_t* values );

	void mp3_requantize ( const mp3_decoder& decoder, const mp3_header& header, const mp3_granule& now, const int32_t* values, int32_t filled, float* lines );

	int32_t mp3_short_start ( const mp3_header& header, const mp3_granule& now );

	void mp3_intensity_line ( const mp3_header& header, const mp3_granule& right, int32_t position, bool legal, float* left, float* other );

	void mp3_stereo ( mp3_decoder& decoder, const mp3_header& header, const mp3_granule& right );

	void mp3_reorder ( const mp3_header& header, const mp3_granule& now, float* lines );

	void mp3_antialias ( const mp3_decoder& decoder, const mp3_granule& now, float* lines );

	void mp3_prepare ( mp3_decoder& decoder );

	int32_t mp3_band_start ( const uint8_t* widths, int32_t band, int32_t count );

	bool mp3_frame ( mp3_decoder& decoder, const uint8_t* frame, const mp3_header& header, float* out );

	bool mp3_is ( const uint8_t* data, int64_t size );

	bool mp3_read ( const uint8_t* data, int64_t size, sound& out );
}