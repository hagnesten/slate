#pragma once

#include "draw/canvas/canvas.h"
#include "draw/blend/blend.h"
#include "media/fonts/truetype/truetype.h"
#include "media/fonts/glyphs/glyphs.h"

namespace draw {
	struct outline {
		base::list < float > xs;
		base::list < float > ys;
		base::list < int32_t > ends;
		base::list < bool > open;
	};

	struct cover {
		int32_t x = 0;
		int32_t y = 0;
		int32_t width = 0;
		int32_t height = 0;
		base::list < float > alpha;
	};

	struct merge_job {
		canvas* target = nullptr;
		const canvas* from = nullptr;
		const cover* covered = nullptr;
		float tint [ 3 ] = { };
		float alpha = 0.0f;
		blend_mode mode = blend_mode::NORMAL;
		uint32_t seed = 0;
		int32_t x0 = 0;
		int32_t x1 = 0;
		int32_t y0 = 0;
		int32_t shift_x = 0;
		int32_t shift_y = 0;
	};

	struct cover_state {
		media::glyph_edges edges;
	};

	extern cover_state cover_now;

	void cover_reset ( cover& out );

	struct cover_job {
		const float* sums = nullptr;
		float* alpha = nullptr;
		int32_t width = 0;
		bool even = false;
	};

	void cover_fold_rows ( void* context, int32_t first, int32_t last );

	void outline_clear ( outline& out );

	void outline_point ( outline& out, float x, float y );

	void outline_quad ( outline& out, float cx, float cy, float x, float y );

	void outline_cubic ( outline& out, float ax, float ay, float bx, float by, float x, float y );

	void outline_close ( outline& out );

	void outline_end ( outline& out, bool open );

	void blur_alpha ( base::list < float >& alpha, int32_t width, int32_t height, float radius );

	void outline_rect ( outline& out, float x, float y, float width, float height, float radius );

	void outline_ellipse ( outline& out, float cx, float cy, float rx, float ry );

	void outline_star ( outline& out, float cx, float cy, int32_t points, float outer, float inner );

	void outline_place ( outline& out, const affine& by );

	void outline_join ( outline& into, const outline& from );

	void outline_rings ( const outline& from, int32_t first, int32_t last, outline& out );

	void outline_trim ( const outline& from, float start, float end, float offset, outline& out );

	void outline_stroke ( const outline& from, float width, outline& out );

	void outline_font_ring ( const media::font_point* ring, int32_t count, float scale, float pen_x, float pen_y, outline& out );

	void outline_dash ( const outline& from, const float* pattern, int32_t count, float offset, outline& out );

	void outline_cover ( const outline& from, int32_t width, int32_t height, cover& out, bool even = false );

	void cover_span ( float* row, int32_t width, float from, float to, float weight );

	void outline_cover_union ( const outline& from, int32_t width, int32_t height, cover& out );

	void merge_rows ( void* context, int32_t first, int32_t last );

	void cover_rows ( void* context, int32_t first, int32_t last );

	void canvas_merge ( canvas& target, const canvas& from, float opacity, blend_mode mode, uint32_t seed, const box* ink = nullptr );

	void canvas_merge_moved ( canvas& target, const canvas& from, int32_t shift_x, int32_t shift_y, float opacity, blend_mode mode, uint32_t seed );

	void canvas_cover ( canvas& target, const cover& from, const float* encoded_rgba, float opacity, blend_mode mode, uint32_t seed );

	void cover_harden ( cover& from );
}