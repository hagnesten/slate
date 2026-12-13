#pragma once

#include "comp/composition/composition.h"
#include "draw/canvas/canvas.h"
#include "media/models/gltf/gltf.h"

namespace comp {
	constexpr int32_t scene_most_planes = 64;

	constexpr int32_t scene_most_lamps = 8;

	constexpr int32_t light_kind_count = 4;

	extern const char* const light_kind_names [ light_kind_count ];

	constexpr float scene_flat_most = 8388608.0f;

	struct flat_frame {
		bool on = false;
		float origin [ 2 ] = { };
		float scale = 1.0f;
		int32_t width = 0;
		int32_t height = 0;
	};

	extern bool layer_flat_now;

	extern flat_frame flat_frame_now;

	struct scene_view {
		float eye [ 3 ] = { };
		float focal = 1.0f;
		bool turned = false;
		float view_x [ 3 ] = { 1.0f, 0.0f, 0.0f };
		float view_y [ 3 ] = { 0.0f, 1.0f, 0.0f };
		float view_z [ 3 ] = { 0.0f, 0.0f, 1.0f };
		bool blur = false;
		float focus = 0.0f;
		float aperture = 0.0f;
	};

	struct scene_plane {
		const layer* which = nullptr;
		draw::canvas flat;
		float pivot [ 3 ] = { };
		float across [ 3 ] = { };
		float down [ 3 ] = { };
		float facing [ 3 ] = { };
		float center [ 2 ] = { };
		float origin [ 2 ] = { };
		float scale = 1.0f;
		float reach = 0.0f;
		float thick = 0.0f;
		float side [ 3 ] = { 0.5f, 0.5f, 0.5f };
		float opacity = 1.0f;
		int32_t blend = 0;
		uint32_t seed = 0;
		const media::mesh_model* model = nullptr;
		float model_scale [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float spin = 0.0f;
		bool unlit = false;
		int32_t mesh_width = 0;
		int32_t mesh_height = 0;
		base::list < float > mesh_depth;
		base::list < float > mesh_color;
		base::list < float > mesh_normal;
		base::list < float > mesh_world;
		float mesh_low [ 3 ] = { };
		float mesh_high [ 3 ] = { };
	};

	struct scene_lamp {
		int32_t kind = 0;
		float at [ 3 ] = { };
		float aim [ 3 ] = { 0.0f, 0.0f, 1.0f };
		float tint [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float power = 1.0f;
		float floor = 0.2f;
		float cone = 90.0f;
		float feather = 50.0f;
		bool shadows = false;
		float darkness = 1.0f;
		float softness = 0.0f;
	};

	struct scene_hit {
		float color [ 4 ] = { };
		float depth = 0.0f;
		float point [ 3 ] = { };
		float normal [ 3 ] = { };
		bool side = false;
	};

	struct scene_sample {
		float color [ 4 ] = { };
		float depth = 0.0f;
		int32_t plane = 0;
	};

	void scene_rotate ( const scene_view& view, float* vector );

	void scene_place ( const scene_view& view, float* point );

	void scene_view_read ( const composition& in, double time, scene_view& out );

	int32_t scene_lamps_read ( const composition& in, double time, const scene_view& view, scene_lamp* out );

	bool scene_needed ( const composition& in, double time, int32_t first, int32_t last );

	void scene_plane_read ( const composition& in, const layer& which, double time, int32_t depth, const scene_view& view, scene_plane& out );

	void scene_flat_sample ( const scene_plane& plane, float u, float v, float* out );

	bool scene_frame_for ( const composition& in, const layer& which, double time, flat_frame& out );

	float scene_alpha ( const scene_plane& plane, const float* point );

	const media::mesh_model* scene_model_for ( const layer& which );

	void scene_model_point ( const scene_plane& plane, const float* from, float* out );

	void scene_mesh_raster ( const scene_view& view, scene_plane& plane, int32_t width, int32_t height );

	bool scene_mesh_cast ( const scene_view& view, const scene_plane& plane, float x, float y, scene_hit& out );

	void scene_texel ( const media::picture& image, float u, float v, float* out );

	bool scene_mesh_blocks ( const scene_plane& plane, const float* point, const float* toward );

	bool scene_cast ( const scene_view& view, const scene_plane& plane, float x, float y, scene_hit& out );

	float scene_shadow ( const scene_plane* planes, int32_t count, int32_t self, const scene_lamp& lamp, const float* point );

	void scene_light ( const scene_plane* planes, int32_t count, int32_t self, const scene_lamp* lamps, int32_t lamp_count, scene_hit& hit );

	void scene_blur ( const scene_view& view, draw::canvas& picture, const base::list < float >& depth );

	void scene_draw ( const composition& in, double time, int32_t first, int32_t last, int32_t depth, draw::canvas& out );
}