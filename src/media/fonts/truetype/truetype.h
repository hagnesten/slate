#pragma once

#include "base/list/list.h"

namespace media {
	constexpr int32_t font_nesting = 6;

	struct font_face {
		base::list < uint8_t > file;
		uint32_t start = 0;
		int32_t faces = 1;
		bool compact = false;
		uint32_t glyphs_at = 0;
		uint32_t global_at = 0;
		uint32_t select_at = 0;
		base::list < uint32_t > locals;
		base::list < uint32_t > pairs;
		uint32_t kern_at = 0;
		uint32_t kern_count = 0;
		int32_t units = 1000;
		int32_t ascent = 800;
		int32_t descent = -200;
		int32_t line_gap = 0;
		int32_t cap_height = 700;
		int32_t glyph_count = 0;
		int32_t metric_count = 0;
		bool long_offsets = false;
		uint32_t map_at = 0;
		int32_t map_format = 0;
		uint32_t loca_at = 0;
		uint32_t glyf_at = 0;
		uint32_t hmtx_at = 0;
		bool ready = false;
	};

	struct font_point {
		float x = 0.0f;
		float y = 0.0f;
		bool on = true;
		bool last = false;
	};

	uint32_t font_u16 ( const font_face& face, uint32_t at );

	int32_t font_s16 ( const font_face& face, uint32_t at );

	uint32_t font_u32 ( const font_face& face, uint32_t at );

	uint32_t font_table ( const font_face& face, const char* tag );

	uint32_t font_table_size ( const font_face& face, const char* tag );

	bool font_read ( font_face& face, int32_t index = 0 );

	int32_t font_glyph ( const font_face& face, uint32_t code );

	float font_advance ( const font_face& face, int32_t glyph );

	bool font_outline ( const font_face& face, int32_t glyph, base::list < font_point >& out, int32_t depth = 0 );
}