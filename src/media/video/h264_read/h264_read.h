#pragma once

#include "media/video/h264/h264.h"

namespace media {
	struct h264_source {
		const uint8_t* data = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		bool broken = false;
	};

	struct h264_stream {
		int32_t width = 0;
		int32_t height = 0;
		int32_t wide = 0;
		int32_t tall = 0;
		int32_t crop_left = 0;
		int32_t crop_top = 0;
		int32_t number_bits = 4;
		int32_t order_kind = 2;
		int32_t order_bits = 4;
		int32_t first_step = 26;
		int32_t color_shift = 0;
		int32_t length_bytes = 4;
		bool order_pairs = false;
		bool filter_named = false;
		bool spare_counted = false;
		bool sized = false;
		bool chosen = false;
		base::list < uint8_t > luma;
		base::list < uint8_t > blue;
		base::list < uint8_t > red;
		base::list < uint8_t > luma_count;
		base::list < uint8_t > blue_count;
		base::list < uint8_t > red_count;
	};

	uint32_t h264_take ( h264_source& from, int32_t count );

	uint32_t h264_peek ( const h264_source& from, int32_t count );

	uint32_t h264_take_count ( h264_source& from );

	int32_t h264_take_signed ( h264_source& from );

	void h264_plain ( const uint8_t* unit, int32_t size, base::list < uint8_t >& out );

	void h264_open ( h264_source& into, const base::list < uint8_t >& plain );

	bool h264_read_sequence ( h264_stream& into, h264_source& from );

	bool h264_read_choices ( h264_stream& into, h264_source& from );

	bool h264_read_unit ( h264_stream& into, const uint8_t* unit, int32_t size );

	bool h264_read_setup ( h264_stream& into, const uint8_t* setup, int32_t size );

	int32_t h264_read_tokens ( h264_source& from, int32_t* levels, int32_t room, int32_t guess );

	bool h264_read_color ( h264_stream& into, base::list < uint8_t >& plane, const int32_t* flat, const int32_t levels [ 4 ] [ 16 ], int32_t row, int32_t column, int32_t mode, int32_t step );

	bool h264_read_block ( h264_stream& into, h264_source& from, int32_t row, int32_t column, int32_t& step );

	bool h264_read_slice ( h264_stream& into, h264_source& from, uint8_t head );

	void h264_show ( const h264_stream& from, picture& out );

	bool h264_picture ( const uint8_t* setup, int32_t setup_size, const uint8_t* sample, int32_t size, picture& out );
}