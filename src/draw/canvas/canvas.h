#pragma once

#include "draw/surface/surface.h"
#include "draw/affine/affine.h"

namespace draw {
	struct canvas {
		int32_t width = 0;
		int32_t height = 0;
		base::list < float > rgba;
	};

	struct tone_table {
		uint8_t encode [ 4097 ] = { };
		bool ready = false;
	};

	extern tone_table tone_shared;

	float to_linear ( float encoded );

	float to_encoded ( float linear );

	void canvas_size ( canvas& target, int32_t width, int32_t height );

	void canvas_clear ( canvas& target, const float* encoded_rgba );

	float quad_cover ( const affine& inverse, float width, float height, int32_t px, int32_t py );

	void canvas_quad ( canvas& target, const affine& place, float width, float height, const float* encoded_rgba, float opacity );

	void canvas_sample ( const canvas& from, float x, float y, float* out );

	void canvas_place ( canvas& target, const canvas& from, const affine& place );

	uint32_t tone_byte ( float linear );

	uint32_t canvas_pixel ( const canvas& from, int32_t x, int32_t y );

	void canvas_show ( const canvas& from, surface& target, rect area );

	void canvas_pack ( const canvas& from, base::list < uint8_t >& rgba );

	void canvas_pack_space ( const canvas& from, int32_t space, base::list < uint8_t >& rgba );
}