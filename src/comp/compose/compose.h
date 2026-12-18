#pragma once

#include "comp/composition/composition.h"
#include "draw/canvas/canvas.h"
#include "draw/path/path.h"
#include "comp/letters/letters.h"

namespace comp {
	constexpr int32_t compose_scale_room = 16;

	constexpr float compose_collapse_least = 0.125f;

	constexpr float compose_collapse_most = 4.0f;

	struct compose_trace {
		const float* data = nullptr;
		int32_t width = 0;
		int32_t height = 0;
		draw::box ink;
	};

	struct compose_state {
		draw::canvas pictures [ 16 ];
		draw::cover covers [ 16 ];
		compose_trace traces [ 16 ];
		float draft = 1.0f;
		float scales [ compose_scale_room ] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
	};

	extern compose_state compose_now;

	constexpr int32_t compose_depth = 12;

	struct layer_fetching {
		const composition* in = nullptr;
		const layer* which = nullptr;
		int32_t depth = 0;
		int32_t upto = 0;
	};

	bool layer_fetch ( const void* from, double time, draw::canvas& out );

	bool layer_fetch_source ( const void* from, double time, draw::canvas& out );

	bool layer_fetch_setting ( const void* from, int32_t setting, double time, float* out );

	bool layer_fetch_words ( const void* from, int32_t id, double time, char* out, int32_t room );

	bool layer_fetch_other ( const void* from, int32_t id, double time, draw::canvas& out );

	bool layer_fetch_mask ( const void* from, int32_t index, double time, draw::outline& out );

	bool layer_fetch_sound ( const void* from, double start, double end, base::list < float >& out );

	const layer* compose_layer ( const composition& in, uint64_t id );

	void layer_value ( const composition& in, const layer& which, const char* name, double time, float* out );

	double layer_source_length ( const layer& which );

	bool layer_time_plain ( const layer& which );

	double layer_time ( const composition& in, const layer& which, double time );

	draw::affine layer_place ( const composition& in, const layer& which, double time, int32_t depth = 0 );

	float layer_heading ( const composition& in, const layer& which, double time );

	bool layer_holds_still ( const composition& in, const layer& which, double time, double span );

	bool layer_drawn ( const composition& in, const layer& which, double time );

	float layer_opacity ( const composition& in, const layer& which, double time );

	bool layer_outline ( const composition& in, const layer& which, double time, draw::outline& out );

	void text_style ( const composition& in, const layer& which, double time, letters_style& style );

	void text_style_plain ( const composition& in, const layer& which, double time, letters_style& style );

	void text_paint ( const composition& in, const layer& which, double time, float* fill, float* stroke, float* stroke_width );

	bool text_pieced ( const layer& which );

	bool layer_inner_expressions ( const layer& which );

	void shape_operators ( const composition& in, const layer& which, double time, draw::outline& path );

	void shape_cover ( const composition& in, const layer& which, double time, const draw::affine& place, int32_t width, int32_t height, draw::cover& out );

	void layer_bake_inner ( const composition& in, layer& into, double time, int32_t depth );

	void text_words ( const composition& in, const layer& which, double time, base::text& out );

	void text_letters_draw ( const composition& in, const layer& which, double time, const draw::affine& place, draw::canvas& picture, uint32_t seed, draw::box& ink );

	void cover_ink ( const draw::cover& covered, draw::box& ink );

	int32_t compose_slot ( const draw::canvas& picture );

	void layer_inked ( const draw::canvas& picture, int32_t slot, const draw::box& mark, draw::box* ink );

	bool layer_vector ( const layer& which );

	bool layer_masks_gpu ( const layer& which, double time, const draw::affine& place, draw::canvas& picture );

	void layer_masks ( const layer& which, double time, const draw::affine& place, draw::canvas& picture );

	void layer_matte ( const composition& in, const layer& which, double time, draw::canvas& picture, int32_t depth );

	void layer_depth ( const composition& in, const layer& which, double time, draw::canvas& picture );

	void layer_puppet ( const composition& in, const layer& which, double time, const draw::affine& place, draw::canvas& picture );

	void layer_fill_time ( const composition& in, const layer& which, const fill& each, const base::list < float >& cover, int32_t depth, draw::canvas& filled );

	void layer_fills ( const composition& in, const layer& which, double time, const draw::affine& place, draw::canvas& picture, int32_t depth );

	void layer_picture ( const composition& in, const layer& which, double time, draw::canvas& picture, int32_t depth, int32_t upto = -1, draw::box* ink = nullptr );

	bool compose_footage_direct ( const composition& in, const layer& each, double time, draw::canvas& out, int32_t depth, float opacity, draw::blend_mode mode, uint32_t seed );

	void compose_preserving ( draw::canvas& out, draw::canvas& picture, float opacity, draw::blend_mode mode, uint32_t seed );

	int32_t compose_layer ( const composition& in, double time, draw::canvas& out, int32_t i, int32_t depth, draw::canvas& picture, draw::cover& covered );

	void compose_frame ( const composition& in, double time, draw::canvas& out, int32_t depth = 0, bool backdrop = true );

	bool compose_draftable ( const composition& in, bool effects = false );

	float compose_draft ( int32_t depth );

	float compose_collapse_scale ( const draw::affine& place );

	int32_t compose_size ( int32_t full, int32_t depth );
}