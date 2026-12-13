#pragma once

#include "media/video/vp8/vp8.h"
#include "media/images/png/png.h"

namespace media {
	struct vp8_bool_writer {
		base::list < uint8_t > out;
		uint32_t low = 0;
		uint32_t range = 255;
		int32_t count = -24;
	};

	struct vp8_source {
		int32_t mb_w = 0;
		int32_t mb_h = 0;
		base::list < uint8_t > y;
		base::list < uint8_t > u;
		base::list < uint8_t > v;
	};

	void vp8_write_bool ( vp8_bool_writer& into, int32_t bit, int32_t prob );

	void vp8_write_literal ( vp8_bool_writer& into, uint32_t value, int32_t bits );

	bool vp8_tree_path ( const int8_t* tree, int32_t at, int32_t value, int32_t* bits, int32_t* nodes, int32_t& depth );

	void vp8_write_tree ( vp8_bool_writer& into, const int8_t* tree, const uint8_t* probs, int32_t value );

	void vp8_write_flush ( vp8_bool_writer& into );

	void vp8_fdct ( const int16_t* in, int16_t* out );

	void vp8_fwalsh ( const int16_t* in, int16_t* out );

	int32_t vp8_quantize ( int32_t value, int32_t step );

	bool vp8_write_tokens ( vp8_bool_writer& into, int32_t type, int32_t context, int32_t first, const int16_t* levels );

	void vp8_source_fill ( const picture& from, vp8_source& out );

	int32_t vp8_square_cost ( const uint8_t* at, int32_t stride, const uint8_t* source, int32_t pitch, int32_t size );

	int32_t vp8_quality_index ( int32_t quality );

	bool vp8_encode ( const picture& from, int32_t quality, base::list < uint8_t >& out );
}