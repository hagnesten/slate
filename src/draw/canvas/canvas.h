#pragma once

#include "draw/surface/surface.h"
#include "draw/affine/affine.h"

namespace draw {
	struct canvas {
		int32_t width = 0;
		int32_t height = 0;
		base::list < float > rgba;
	};

	struct box {
		bool whole = false;
		int32_t x0 = 0;
		int32_t y0 = 0;
		int32_t x1 = 0;
		int32_t y1 = 0;
	};

	struct tone_table {
		uint8_t encode [ 4097 ] = { };
		bool ready = false;
	};

	struct region {
		bool on = false;
		int32_t width = 0;
		int32_t height = 0;
		int32_t x0 = 0;
		int32_t y0 = 0;
		int32_t x1 = 0;
		int32_t y1 = 0;
	};

	struct canvas_show_job {
		const canvas* from = nullptr;
		surface* target = nullptr;
		int32_t x0 = 0;
		int32_t x1 = 0;
		int32_t y0 = 0;
		int32_t shift_x = 0;
		int32_t shift_y = 0;
		rect area;
		float step_x = 1.0f;
		float step_y = 1.0f;
	};

	struct canvas_place_job {
		canvas* target = nullptr;
		const canvas* from = nullptr;
		affine inverse;
		int32_t taps = 1;
		int32_t x0 = 0;
		int32_t x1 = 0;
		int32_t y0 = 0;
		bool rough = false;
	};

	struct place_state {
		bool rough = false;
	};

	struct canvas_fill_job {
		canvas* target = nullptr;
		float value [ 4 ] = { };
	};

	struct canvas_pack_job {
		const canvas* from = nullptr;
		uint8_t* out = nullptr;
	};

	extern tone_table tone_shared;

	extern region region_now;

	extern place_state place_now;

	void canvas_sample_near ( const canvas& from, float x, float y, float* out );

	bool region_applies ( const canvas& target );

	void region_rows ( const canvas& target, int32_t& y0, int32_t& y1 );

	void region_columns ( const canvas& target, int32_t& x0, int32_t& x1 );

	float to_linear ( float encoded );

	float to_encoded ( float linear );

	void canvas_size ( canvas& target, int32_t width, int32_t height );

	void canvas_fill_rows ( void* context, int32_t first, int32_t last );

	void clear_value ( const float* encoded_rgba, float* out );

	void canvas_flood ( canvas& target, const float* value );

	void canvas_clear ( canvas& target, const float* encoded_rgba );

	bool box_empty ( const box& which );

	void box_add ( box& into, int32_t x0, int32_t y0, int32_t x1, int32_t y1 );

	void box_join ( box& into, const box& other );

	void box_fit ( box& which, int32_t width, int32_t height );

	void canvas_wipe ( canvas& target, const box& inside );

	float quad_cover ( const affine& inverse, float width, float height, int32_t px, int32_t py );

	void canvas_quad ( canvas& target, const affine& place, float width, float height, const float* encoded_rgba, float opacity );

	void canvas_sample ( const canvas& from, float x, float y, float* out );

	void canvas_place_rows ( void* context, int32_t first, int32_t last );

	void canvas_copy_rows ( void* context, int32_t first, int32_t last );

	void canvas_place ( canvas& target, const canvas& from, const affine& place );

	uint32_t tone_byte ( float linear );

	uint32_t canvas_pixel ( const canvas& from, int32_t x, int32_t y );

	void canvas_show_rows ( void* context, int32_t first, int32_t last );

	void canvas_scale_rows ( void* context, int32_t first, int32_t last );

	void canvas_show ( const canvas& from, surface& target, rect area );

	void canvas_pack ( const canvas& from, base::list < uint8_t >& rgba );

	void canvas_pack_rows ( void* context, int32_t first, int32_t last );

	void canvas_pack_space ( const canvas& from, int32_t space, base::list < uint8_t >& rgba );
}