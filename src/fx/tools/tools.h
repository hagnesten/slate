#pragma once

#include "draw/canvas/canvas.h"

namespace fx {
	struct tone_tables {
		float encode [ 4097 ] = { };
		float decode [ 4097 ] = { };
		bool ready = false;
	};

	extern tone_tables tones_shared;

	void tones_ready ( );

	float encoded ( float linear );

	float linear ( float encoded_value );

	bool color_get ( const float* pixel, float* rgb );

	void color_put ( float* pixel, const float* rgb );

	float luma_of ( const float* rgb );

	void to_hsl ( const float* rgb, float* hsl );

	void from_hsl ( const float* hsl, float* rgb );

	void blur_canvas ( draw::canvas& picture, float radius_x, float radius_y );

	void copy_canvas ( const draw::canvas& from, draw::canvas& out );

	float noise_at ( uint32_t x, uint32_t y, uint32_t seed );

	float noise_smooth ( float x, float y, float z, uint32_t seed );

	float noise_layers ( float x, float y, float z, int32_t layers, uint32_t seed );
}