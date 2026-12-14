#pragma once

#include "draw/surface/surface.h"
#include "media/fonts/glyphs/glyphs.h"

namespace draw {
	constexpr int32_t type_face_room = 4;

	enum class type_role : int32_t {
		BODY,
		STRONG,
		CAPTION,
		NUMBERS,
		SMALL,
		CODE
	};

	struct type_state {
		media::font_face faces [ type_face_room ];
		media::glyph_cache cache;
		bool loaded = false;
	};

	extern type_state type_shared;

	bool type_load ( );

	int32_t type_face_of ( type_role role );

	float type_size_of ( type_role role );

	uint32_t type_code_of ( type_role role, uint32_t code );

	void type_stamp ( surface& target, int32_t face_index, int32_t glyph, float size, float pen, float baseline, color tint );

	float type_measure ( const char* text, type_role role, float scale );

	float type_draw ( surface& target, const char* text, type_role role, float x, float middle_y, color tint, float scale, float max_width = 0.0f );
}