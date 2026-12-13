#pragma once

#include "media/sound/clip/clip.h"
#include "media/sound/aac_filter/aac_filter.h"
#include "media/sound/aac_sbr_qmf/aac_sbr_qmf.h"

namespace media {
	constexpr int32_t aac_noise_book = 13;

	constexpr int32_t aac_flipped_book = 14;

	constexpr int32_t aac_intensity_book = 15;

	constexpr int32_t aac_max_channels = 8;

	constexpr int32_t aac_largest_value = 8191;

	struct aac_bits {
		const uint8_t* data = nullptr;
		int64_t size = 0;
		int64_t at = 0;
	};

	struct aac_config {
		int32_t object = 2;
		int32_t rate_index = 4;
		int32_t rate = 44100;
		int32_t channels = 2;
		int32_t sbr = 0;
		int32_t ps = 0;
		int32_t extended_rate = 0;
	};

	struct aac_info {
		int32_t sequence = 0;
		int32_t shape = 0;
		int32_t max_sfb = 0;
		int32_t groups = 1;
		int32_t group_lengths [ 8 ] = { };
		int32_t windows = 1;
		int32_t band_count = 0;
		const uint16_t* offsets = nullptr;
	};

	struct aac_tns {
		int32_t filters [ 8 ] = { };
		int32_t lengths [ 8 ] [ 4 ] = { };
		int32_t orders [ 8 ] [ 4 ] = { };
		bool down [ 8 ] [ 4 ] = { };
		float coefs [ 8 ] [ 4 ] [ 32 ] = { };
	};

	struct aac_stream {
		aac_info info;
		int32_t global_gain = 0;
		uint8_t books [ 8 ] [ 64 ] = { };
		int32_t scales [ 8 ] [ 64 ] = { };
		bool pulse = false;
		int32_t pulse_start = 0;
		int32_t pulse_count = 0;
		int32_t pulse_offsets [ 4 ] = { };
		int32_t pulse_amps [ 4 ] = { };
		bool tns_on = false;
		aac_tns tns;
		int32_t quantized [ aac_frame_lines ] = { };
		float spectrum [ aac_frame_lines ] = { };
	};

	struct aac_decoder {
		aac_config config;
		base::list < int32_t > trees [ 12 ];
		base::list < int32_t > scale_tree;
		base::list < float > powers;
		aac_bank bank;
		aac_history history [ aac_max_channels ];
		aac_stream left;
		aac_stream right;
		bool ms_used [ 8 ] [ 64 ] = { };
		uint32_t seed = 0x1F2E3D4Cu;
		float output [ aac_max_channels ] [ 2 * aac_frame_lines ] = { };
		int32_t produced = 0;
		int32_t frame_lines = aac_frame_lines;
		int32_t sbr_mode = 0;
		bool sbr_found = false;
		int32_t element_count = 0;
		int32_t element_types [ 16 ] = { };
		int32_t element_channels [ 16 ] = { };
		sbr_books books;
		sbr_transform transform;
		base::list < sbr_state* > sbr_states;
	};

	sbr_state& aac_sbr_for ( aac_decoder& decoder, int32_t index, int32_t element );

	void aac_release ( aac_decoder& decoder );

	void aac_extension ( aac_decoder& decoder, aac_bits& from, int32_t count );

	void aac_finish_block ( aac_decoder& decoder );

	uint32_t aac_take ( aac_bits& from, int32_t count );

	void aac_tree_build ( base::list < int32_t >& nodes, const uint16_t* codes, const uint32_t* wide_codes, const uint8_t* lengths, int32_t count );

	int32_t aac_codeword ( const base::list < int32_t >& nodes, aac_bits& from );

	void aac_prepare ( aac_decoder& decoder );

	bool aac_config_read ( const uint8_t* data, int64_t size, aac_config& out );

	bool aac_adts_read ( const uint8_t* data, int64_t size, aac_config& out, int32_t& head, int32_t& length, int32_t& blocks );

	bool aac_info_read ( aac_bits& from, const aac_config& config, aac_info& info );

	bool aac_sections_read ( aac_bits& from, aac_stream& stream );

	bool aac_scales_read ( const aac_decoder& decoder, aac_bits& from, aac_stream& stream );

	bool aac_tns_read ( aac_bits& from, aac_stream& stream );

	bool aac_spectrum_read ( const aac_decoder& decoder, aac_bits& from, aac_stream& stream );

	bool aac_stream_read ( const aac_decoder& decoder, aac_bits& from, aac_stream& stream, bool common );

	void aac_dequantize ( aac_decoder& decoder, aac_stream& stream );

	void aac_joint ( aac_decoder& decoder, int32_t mask );

	void aac_tns_apply ( const aac_decoder& decoder, aac_stream& stream );

	void aac_render ( aac_decoder& decoder, aac_stream& stream, int32_t channel );

	bool aac_skip_program ( aac_bits& from );

	bool aac_block ( aac_decoder& decoder, aac_bits& from );

	void aac_mix ( const aac_decoder& decoder, int32_t channels, base::list < float >& samples );

	bool aac_is ( const uint8_t* data, int64_t size );

	bool aac_read ( const uint8_t* data, int64_t size, sound& out );

	bool aac_packets ( const uint8_t* config, int64_t config_size, const base::list < const uint8_t* >& packets, const base::list < int32_t >& sizes, sound& out );
}