#pragma once

#include "draw/canvas/canvas.h"
#include "fx/extent/extent.h"

namespace fx {
	struct tone_tables {
		float encode [ 4097 ] = { };
		float decode [ 4097 ] = { };
		bool ready = false;
	};

	struct blur_job {
		const float* from = nullptr;
		float* to = nullptr;
		int32_t width = 0;
		int32_t height = 0;
		int32_t pitch = 0;
		int32_t reach = 0;
		int32_t x0 = 0;
		int32_t x1 = 0;
		int32_t y0 = 0;
		int32_t y1 = 0;
		int32_t* lows = nullptr;
		int32_t* highs = nullptr;
	};

	struct blur_state {
		base::list < float > spare;
		base::list < int32_t > lows;
		base::list < int32_t > highs;
	};

	extern blur_state blur_now;

	extern tone_tables tones_shared;

	void tones_ready ( );

	float encoded ( float linear );

	float linear ( float encoded_value );

	bool color_get ( const float* pixel, float* rgb );

	void color_put ( float* pixel, const float* rgb );

	float luma_of ( const float* rgb );

	void to_hsl ( const float* rgb, float* hsl );

	void from_hsl ( const float* hsl, float* rgb );

	void blur_bounds ( void* context, int32_t first, int32_t last );

	void blur_across ( void* context, int32_t first, int32_t last );

	void blur_down ( void* context, int32_t first, int32_t last );

	void blur_canvas ( draw::canvas& picture, float radius_x, float radius_y, const draw::box* within = nullptr, draw::box* wrote = nullptr );

	void blur_inked ( draw::canvas& picture, float radius_x, float radius_y );

	void copy_canvas ( const draw::canvas& from, draw::canvas& out );

	float noise_at ( uint32_t x, uint32_t y, uint32_t seed );

	float noise_smooth ( float x, float y, float z, uint32_t seed );

	float noise_layers ( float x, float y, float z, int32_t layers, uint32_t seed );
}