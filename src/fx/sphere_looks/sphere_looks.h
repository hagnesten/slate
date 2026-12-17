#pragma once

#include "fx/catalog/catalog.h"
#include "base/writer/writer.h"

namespace fx {
	void sphere_rows ( int32_t width, int32_t height, float reach, int32_t cap, base::list < float >& table );

	void sphere_box_rows ( draw::canvas& picture, const base::list < float >& table );

	void sphere_box_columns ( draw::canvas& picture, int32_t reach );

	void sphere_blur ( draw::canvas& picture, const base::list < float >& table, int32_t reach );

	void sphere_blur_text ( base::writer& out, const char* first );

	void sphere_blur_prepare_at ( const draw::canvas& picture, float radius, float* extra, base::list < float >& table );

	void vr_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void vr_blur_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void vr_sharpen ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void vr_sharpen_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	float glow_keep ( const float* pixel, float threshold );

	void vr_glow ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void vr_glow_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void denoise_rows ( const draw::canvas& picture, float radius, float* extra, base::list < float >& table );

	void vr_denoise ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void vr_denoise_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void sphere_point ( const draw::canvas& picture, const float* point, float* out );

	void vr_chromatic ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void vr_chromatic_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void vr_color_gradients ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void vr_color_gradients_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void vr_digital_glitch ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	float sphere_noise_value ( const float values [ param_room ] [ 4 ], const float* d, float reach );

	void vr_fractal_noise ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void vr_fractal_noise_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void sphere_looks_add ( );
}