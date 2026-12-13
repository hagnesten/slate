#pragma once

#include "media/fonts/truetype/truetype.h"

namespace media {
	constexpr int32_t compact_stack = 48;

	constexpr int32_t compact_depth = 10;

	constexpr int32_t compact_pieces = 4;

	struct compact_index {
		uint32_t count = 0;
		uint32_t size = 0;
		uint32_t offsets = 0;
		uint32_t data = 0;
		uint32_t end = 0;
	};

	struct compact_dict {
		float operands [ compact_stack ] = { };
		int32_t count = 0;
		float glyphs = 0.0f;
		float private_size = 0.0f;
		float private_at = 0.0f;
		float subrs = 0.0f;
		float fonts = 0.0f;
		float select = 0.0f;
	};

	struct compact_run {
		const font_face* face = nullptr;
		base::list < font_point >* out = nullptr;
		uint32_t local_at = 0;
		float stack [ compact_stack ] = { };
		int32_t depth = 0;
		int32_t stems = 0;
		int32_t calls = 0;
		float x = 0.0f;
		float y = 0.0f;
		float start_x = 0.0f;
		float start_y = 0.0f;
		bool open = false;
		bool sized = false;
		bool ended = false;
		bool broken = false;
	};

	uint32_t compact_byte ( const font_face& face, uint32_t at );

	uint32_t compact_offset ( const font_face& face, const compact_index& index, uint32_t which );

	float compact_real ( const font_face& face, uint32_t& at );

	compact_index compact_index_at ( const font_face& face, uint32_t at );

	bool compact_item ( const font_face& face, const compact_index& index, uint32_t which, uint32_t& from, uint32_t& to );

	void compact_parse_dict ( const font_face& face, uint32_t from, uint32_t to, compact_dict& out );

	bool compact_read ( font_face& face );

	int32_t compact_bias ( uint32_t count );

	void compact_move ( compact_run& run, float dx, float dy );

	void compact_line ( compact_run& run, float dx, float dy );

	void compact_curve ( compact_run& run, float ax, float ay, float bx, float by, float cx, float cy );

	void compact_close ( compact_run& run );

	void compact_hints ( compact_run& run );

	void compact_execute ( compact_run& run, uint32_t from, uint32_t to );

	bool compact_outline ( const font_face& face, int32_t glyph, base::list < font_point >& out );
}