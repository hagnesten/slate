#pragma once

#include "media/sound/aac_filter/aac_filter.h"

namespace media {
	struct aac_writer {
		base::list < uint8_t > bytes;
		uint32_t pending = 0;
		int32_t filled = 0;
		int64_t bits = 0;
	};

	struct aac_plan {
		int32_t sequence = 0;
		int32_t windows = 1;
		int32_t max_sfb = 0;
		int32_t global_gain = 100;
		int32_t books [ 8 ] [ 64 ] = { };
		int32_t scales [ 8 ] [ 64 ] = { };
		int32_t quantized [ aac_frame_lines ] = { };
	};

	struct aac_encoder {
		int32_t rate = 44100;
		int32_t rate_index = 4;
		int32_t channels = 2;
		int32_t bitrate = 128000;
		int32_t target = 0;
		int64_t reservoir = 0;
		aac_bank bank;
		float chunks [ 2 ] [ 3 * aac_frame_lines ] = { };
		int32_t arrived = 0;
		bool attacks [ 3 ] = { };
		int32_t last_sequence = 0;
		float spectrum [ 2 ] [ aac_frame_lines ] = { };
		float magnitude [ 2 ] [ aac_frame_lines ] = { };
		float allowed [ 2 ] [ 8 ] [ 64 ] = { };
		float energy [ 2 ] [ 8 ] [ 64 ] = { };
		aac_plan plans [ 2 ];
		base::list < float > powers;
		base::list < float > queue;
		double noise_db = -10.0;
	};

	void aac_put ( aac_writer& into, uint32_t value, int32_t count );

	void aac_align ( aac_writer& into );

	int32_t aac_rate_index ( int32_t rate );

	void aac_encoder_start ( aac_encoder& into, int32_t rate, int32_t channels, int32_t bitrate );

	void aac_specific_config ( const aac_encoder& from, uint8_t* out );

	bool aac_attack ( const float* window );

	int32_t aac_next_sequence ( int32_t previous, bool attack_here, bool attack_next );

	void aac_analyze ( aac_encoder& into, int32_t channel, int32_t sequence );

	int32_t aac_band_offsets ( const aac_encoder& from, int32_t sequence, const uint16_t*& offsets );

	float aac_band_error ( const aac_encoder& from, const float* values, const float* weights, int32_t count, int32_t scale );

	void aac_quantize_band ( const float* values, const float* weights, int32_t count, int32_t scale, int32_t* out );

	int32_t aac_book_cost ( int32_t book, const int32_t* values, int32_t count );

	int32_t aac_best_book ( const int32_t* values, int32_t count, int32_t& cost );

	void aac_plan_channel ( aac_encoder& into, int32_t channel, int32_t sequence, double noise_db );

	int32_t aac_plan_bits ( const aac_plan& plan, const aac_encoder& from );

	void aac_write_spectrum ( aac_writer& into, int32_t book, const int32_t* values, int32_t count );

	void aac_write_stream ( aac_writer& into, const aac_plan& plan, const aac_encoder& from, bool info );

	void aac_write_info ( aac_writer& into, const aac_plan& plan, int32_t max_sfb );

	void aac_encode_block ( aac_encoder& into, int32_t sequence, base::list < uint8_t >& packet );

	bool aac_encode_chunk ( aac_encoder& into, const float* interleaved, base::list < uint8_t >& packet );

	void aac_encode_push ( aac_encoder& into, const float* interleaved, int32_t frames, base::list < base::list < uint8_t > >& packets );

	void aac_encode_finish ( aac_encoder& into, base::list < base::list < uint8_t > >& packets );
}