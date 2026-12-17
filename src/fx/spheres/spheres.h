#pragma once

#include "fx/catalog/catalog.h"
#include "base/writer/writer.h"

namespace fx {
	constexpr int32_t sphere_text_room = 16;

	extern base::writer sphere_texts [ sphere_text_room ];

	extern int32_t sphere_text_count;

	base::writer& sphere_text ( );

	void sphere_direction ( float x, float y, float width, float height, float* out );

	void sphere_coords ( const float* d, float width, float height, float* out );

	void sphere_sample ( const draw::canvas& from, float x, float y, float* out );

	void sphere_turn ( float pan, float tilt, float roll, bool inverse, float* out );

	void sphere_apply ( const float* m, const float* d, float* out );

	void sphere_dir_text ( base::writer& out, const char* name );

	void sphere_coords_text ( base::writer& out, const char* name, const char* dir );

	void sphere_fetch_text ( base::writer& out, const char* name, const char* x, const char* y, const char* source );

	void sphere_turn_prepare ( const float values [ param_room ] [ 4 ], int32_t first, bool inverse, float* extra );

	void sphere_turn_pack ( float pan, float tilt, float roll, bool inverse, float* extra );

	void rotate_sphere ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void rotate_sphere_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void sphere_to_plane ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void sphere_to_plane_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void plane_to_sphere ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void plane_to_sphere_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	bool projection_ray ( int32_t kind, float fov, float sx, float sy, float* out );

	void vr_projection ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void vr_projection_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void cube_direction ( int32_t layout, float x, float y, float width, float height, float* out );

	void cube_coords ( int32_t layout, const float* d, float width, float height, float* out );

	void converter_map ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], base::list < float >& map );

	void vr_converter ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void vr_converter_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void spheres_add ( );
}