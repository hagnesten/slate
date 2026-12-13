#pragma once

#include "base/list/list.h"
#include "base/json/json.h"
#include "media/images/png/png.h"

namespace media {
	struct mesh_model {
		base::list < float > points;
		base::list < float > colors;
		base::list < float > uvs;
		base::list < int32_t > looks;
		base::list < picture > images;
		float low [ 3 ] = { };
		float high [ 3 ] = { };
	};

	struct gltf_file {
		base::json document;
		base::list < base::list < uint8_t > > buffers;
	};

	void gltf_multiply ( const float* a, const float* b, float* out );

	void gltf_node_matrix ( const base::json& node, float* out );

	bool gltf_accessor ( const gltf_file& file, int32_t index, int32_t parts, base::list < float >& out );

	bool gltf_indices ( const gltf_file& file, int32_t index, base::list < uint32_t >& out );

	bool gltf_view_bytes ( const gltf_file& file, int32_t view, base::list < uint8_t >& out );

	void gltf_images ( const gltf_file& file, const char* folder, mesh_model& out );

	int32_t gltf_material_image ( const gltf_file& file, int32_t material );

	void gltf_mesh ( const gltf_file& file, int32_t index, const float* matrix, mesh_model& out );

	void gltf_node ( const gltf_file& file, int32_t index, const float* parent, int32_t depth, mesh_model& out );

	bool gltf_is ( const uint8_t* data, int64_t size );

	bool gltf_read ( const uint8_t* data, int64_t size, const char* folder, mesh_model& out );
}