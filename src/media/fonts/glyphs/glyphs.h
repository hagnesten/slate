#pragma once

#include "media/fonts/truetype/truetype.h"

namespace media {
	constexpr int32_t glyph_buckets = 4096;

	constexpr int32_t glyph_phases = 4;

	constexpr int32_t glyph_curve_steps = 6;

	struct glyph_key {
		int32_t face = 0;
		int32_t glyph = 0;
		int32_t size = 0;
		int32_t phase = 0;
	};

	struct glyph_image {
		glyph_key key;
		int32_t left = 0;
		int32_t top = 0;
		int32_t width = 0;
		int32_t height = 0;
		float advance = 0.0f;
		base::list < uint8_t > cover;
		int32_t next = -1;
	};

	struct glyph_cache {
		base::list < glyph_image > images;
		int32_t heads [ glyph_buckets ];
		bool started = false;
	};

	struct glyph_edges {
		base::list < float > sums;
		int32_t width = 0;
		int32_t height = 0;
	};

	void glyph_line ( glyph_edges& into, float x0, float y0, float x1, float y1 );

	void glyph_curve ( glyph_edges& into, float x0, float y0, float cx, float cy, float x1, float y1 );

	void glyph_ring ( glyph_edges& into, const font_point* ring, int32_t count, float left, float top );

	void glyph_render ( const font_face& face, const glyph_key& key, glyph_image& out );

	const glyph_image& glyph_get ( glyph_cache& cache, const font_face& face, const glyph_key& key );
}