#pragma once

#include "media/images/png/png.h"

namespace media {
	struct jpeg_huffman {
		bool set = false;
		uint8_t sizes [ 17 ] = { };
		uint8_t symbols [ 256 ] = { };
		int32_t low [ 17 ] = { };
		int32_t high [ 17 ] = { };
		int32_t start [ 17 ] = { };
		uint16_t quick [ 512 ] = { };
	};

	struct jpeg_part {
		int32_t id = 0;
		int32_t across = 1;
		int32_t down = 1;
		int32_t quant = 0;
		int32_t dc_table = 0;
		int32_t ac_table = 0;
		int32_t wide = 0;
		int32_t tall = 0;
		int32_t real_wide = 0;
		int32_t real_tall = 0;
		int32_t pixels_wide = 0;
		int32_t pixels_tall = 0;
		int32_t last_dc = 0;
		base::list < int16_t > blocks;
		base::list < uint8_t > samples;
	};

	struct jpeg_reader {
		const uint8_t* data = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		uint32_t bits = 0;
		int32_t held = 0;
		bool ended = false;
		bool failed = false;
		bool progressive = false;
		bool framed = false;
		int32_t width = 0;
		int32_t height = 0;
		int32_t part_count = 0;
		int32_t most_across = 1;
		int32_t most_down = 1;
		int32_t restart = 0;
		int32_t run = 0;
		int32_t transform = -1;
		int32_t turn = 1;
		int32_t scans = 0;
		jpeg_part parts [ 4 ];
		uint16_t quant [ 4 ] [ 64 ] = { };
		jpeg_huffman dc [ 4 ];
		jpeg_huffman ac [ 4 ];
		float basis [ 8 ] [ 8 ] = { };
	};

	struct jpeg_job {
		const jpeg_reader* from = nullptr;
		jpeg_part* part = nullptr;
		picture* out = nullptr;
		bool plain = false;
	};

	struct jpeg_scan {
		int32_t count = 0;
		int32_t which [ 4 ] = { };
		int32_t first = 0;
		int32_t last = 63;
		int32_t high = 0;
		int32_t low = 0;
	};

	struct jpeg_code {
		int32_t uses [ 257 ] = { };
		uint8_t sizes [ 17 ] = { };
		uint8_t symbols [ 256 ] = { };
		uint16_t codes [ 256 ] = { };
		uint8_t lengths [ 256 ] = { };
		int32_t total = 0;
	};

	struct jpeg_choice {
		int32_t quality = 90;
		bool progressive = false;
		bool half_color = true;
		int32_t restart = 0;
	};

	struct jpeg_plane {
		int32_t across = 1;
		int32_t down = 1;
		int32_t wide = 0;
		int32_t tall = 0;
		int32_t real_wide = 0;
		int32_t real_tall = 0;
		int32_t last_dc = 0;
		base::list < int16_t > blocks;
	};

	struct jpeg_writer {
		base::list < uint8_t >* out = nullptr;
		uint32_t bits = 0;
		int32_t held = 0;
		bool counting = false;
		int32_t run = 0;
		int32_t restart = 0;
		int32_t most_across = 1;
		int32_t most_down = 1;
		int32_t across_count = 0;
		int32_t down_count = 0;
		jpeg_plane planes [ 3 ];
		jpeg_code dc [ 2 ];
		jpeg_code ac [ 2 ];
		uint16_t quant [ 2 ] [ 64 ] = { };
		float basis [ 8 ] [ 8 ] = { };
		base::list < uint8_t > carried;
		base::list < uint8_t > fresh;
	};

	extern const uint8_t jpeg_zigzag [ 64 ];

	extern const uint8_t jpeg_quant_light [ 64 ];

	extern const uint8_t jpeg_quant_color [ 64 ];

	extern const jpeg_scan jpeg_script [ 10 ];

	void jpeg_basis ( float basis [ 8 ] [ 8 ] );

	bool jpeg_huffman_build ( jpeg_huffman& table );

	void jpeg_fill ( jpeg_reader& from );

	int32_t jpeg_bits ( jpeg_reader& from, int32_t count );

	int32_t jpeg_symbol ( jpeg_reader& from, const jpeg_huffman& table );

	int32_t jpeg_extend ( int32_t value, int32_t count );

	void jpeg_block_whole ( jpeg_reader& from, jpeg_part& part, int16_t* block );

	void jpeg_block_first ( jpeg_reader& from, jpeg_part& part, const jpeg_scan& scan, int16_t* block );

	void jpeg_block_refine ( jpeg_reader& from, jpeg_part& part, const jpeg_scan& scan, int16_t* block );

	void jpeg_block_read ( jpeg_reader& from, jpeg_part& part, const jpeg_scan& scan, int16_t* block );

	void jpeg_restart_read ( jpeg_reader& from );

	bool jpeg_frame_read ( jpeg_reader& from, int32_t length );

	bool jpeg_scan_read ( jpeg_reader& from, int32_t length );

	void jpeg_orientation ( jpeg_reader& from, int32_t length );

	void jpeg_inverse ( const jpeg_reader& from, const int16_t* block, const uint16_t* quant, uint8_t* out, int32_t stride );

	float jpeg_sample ( const jpeg_reader& from, const jpeg_part& part, int32_t x, int32_t y );

	void jpeg_turn ( picture& image, int32_t turn );

	bool jpeg_read ( const uint8_t* data, int64_t size, picture& out );

	void jpeg_inverse_rows ( void* context, int32_t first, int32_t last );

	void jpeg_color_rows ( void* context, int32_t top, int32_t bottom );

	bool jpeg_is ( const uint8_t* data, int64_t size );

	void jpeg_code_build ( jpeg_code& code );

	void jpeg_put_bits ( jpeg_writer& into, int32_t value, int32_t count );

	void jpeg_put_symbol ( jpeg_writer& into, jpeg_code& code, int32_t symbol );

	void jpeg_put_flush ( jpeg_writer& into );

	void jpeg_put_marker ( jpeg_writer& into, int32_t marker, int32_t length );

	void jpeg_put_code ( jpeg_writer& into, int32_t kind, int32_t slot, const jpeg_code& code );

	int32_t jpeg_category ( int32_t value );

	void jpeg_forward ( const jpeg_writer& into, const float* pixels, const uint16_t* quant, int16_t* block );

	void jpeg_plane_fill ( jpeg_writer& into, jpeg_plane& plane, const base::list < float >& values, int32_t wide, int32_t tall, const uint16_t* quant );

	void jpeg_run_end ( jpeg_writer& into, jpeg_code& code );

	void jpeg_block_write ( jpeg_writer& into, jpeg_plane& plane, int32_t slot, const jpeg_scan& scan, bool whole, const int16_t* block );

	void jpeg_scan_blocks ( jpeg_writer& into, const jpeg_scan& scan, bool whole );

	void jpeg_scan_write ( jpeg_writer& into, const jpeg_scan& scan, bool whole );

	bool jpeg_write ( const picture& from, const jpeg_choice& choice, base::list < uint8_t >& out );
}