#pragma once

#include "media/images/png/png.h"

namespace media {
	struct h264_bits {
		base::list < uint8_t > bytes;
		uint32_t hold = 0;
		int32_t held = 0;
	};

	struct h264_writer {
		int32_t width = 0;
		int32_t height = 0;
		int32_t wide = 0;
		int32_t tall = 0;
		int32_t level = 31;
		int32_t made = 0;
		int32_t step = 20;
		base::list < uint8_t > luma;
		base::list < uint8_t > blue;
		base::list < uint8_t > red;
		base::list < uint8_t > shown_luma;
		base::list < uint8_t > shown_blue;
		base::list < uint8_t > shown_red;
		base::list < uint8_t > luma_count;
		base::list < uint8_t > blue_count;
		base::list < uint8_t > red_count;
	};

	struct h264_color {
		int32_t guess [ 64 ];
		int32_t level [ 4 ] [ 16 ];
		int32_t flat [ 4 ];
		bool busy = false;
		bool lit = false;
	};

	void h264_put ( h264_bits& into, uint32_t value, int32_t count );

	void h264_count ( h264_bits& into, uint32_t value );

	void h264_signed ( h264_bits& into, int32_t value );

	void h264_finish ( h264_bits& into );

	void h264_unit ( base::list < uint8_t >& out, uint8_t head, const h264_bits& body );

	void h264_begin ( h264_writer& into, int32_t width, int32_t height, int32_t quality );

	void h264_forward ( int32_t* block );

	void h264_inverse ( int32_t* block );

	void h264_mix ( int32_t* block );

	int32_t h264_level ( int32_t value, int32_t factor, int32_t round, int32_t shift );

	int32_t h264_kind ( int32_t index );

	int32_t h264_guess ( const base::list < uint8_t >& counts, int32_t across, int32_t x, int32_t y );

	int32_t h264_tokens ( h264_bits& into, const int32_t* levels, int32_t room, int32_t guess );

	void h264_color_plan ( const h264_writer& from, const uint8_t* source, const uint8_t* shown, int32_t row, int32_t column, h264_color& out );

	void h264_color_show ( const h264_writer& from, uint8_t* shown, int32_t row, int32_t column, int32_t depth, const h264_color& plan );

	void h264_block ( h264_writer& into, h264_bits& bits, int32_t row, int32_t column );

	void h264_sequence ( const h264_writer& from, base::list < uint8_t >& out );

	void h264_choices ( const h264_writer& from, base::list < uint8_t >& out );

	void h264_setup ( const h264_writer& from, base::list < uint8_t >& out );

	void h264_planes ( h264_writer& into, const picture& from );

	void h264_frame ( h264_writer& into, const picture& from, base::list < uint8_t >& out );
}