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
		base::list < uint8_t > luma;
		base::list < uint8_t > blue;
		base::list < uint8_t > red;
	};

	void h264_put ( h264_bits& into, uint32_t value, int32_t count );

	void h264_count ( h264_bits& into, uint32_t value );

	void h264_signed ( h264_bits& into, int32_t value );

	void h264_finish ( h264_bits& into );

	void h264_unit ( base::list < uint8_t >& out, uint8_t head, const h264_bits& body );

	void h264_begin ( h264_writer& into, int32_t width, int32_t height );

	void h264_sequence ( const h264_writer& from, base::list < uint8_t >& out );

	void h264_choices ( const h264_writer& from, base::list < uint8_t >& out );

	void h264_setup ( const h264_writer& from, base::list < uint8_t >& out );

	void h264_planes ( h264_writer& into, const picture& from );

	void h264_frame ( h264_writer& into, const picture& from, base::list < uint8_t >& out );
}