#pragma once

#include "base/types/types.h"

namespace d3d11 {
	constexpr uint32_t sdk_version = 7;
	constexpr uint32_t driver_hardware = 1;
	constexpr uint32_t driver_software = 5;
	constexpr uint32_t usage_default = 0;
	constexpr uint32_t usage_dynamic = 2;
	constexpr uint32_t usage_staging = 3;
	constexpr uint32_t bind_constants = 0x4;
	constexpr uint32_t bind_shader_resource = 0x8;
	constexpr uint32_t bind_unordered_access = 0x80;
	constexpr uint32_t cpu_write = 0x10000;
	constexpr uint32_t cpu_read = 0x20000;
	constexpr uint32_t misc_structured = 0x40;
	constexpr uint32_t map_read = 1;

	constexpr int32_t device_release = 2;
	constexpr int32_t device_create_buffer = 3;
	constexpr int32_t device_create_resource_view = 7;
	constexpr int32_t device_create_access_view = 8;
	constexpr int32_t device_create_compute = 18;
	constexpr int32_t context_map = 14;
	constexpr int32_t context_unmap = 15;
	constexpr int32_t context_dispatch = 41;
	constexpr int32_t context_copy_resource = 47;
	constexpr int32_t context_update = 48;
	constexpr int32_t context_cs_resources = 67;
	constexpr int32_t context_cs_access = 68;
	constexpr int32_t context_cs_shader = 69;
	constexpr int32_t context_cs_constants = 71;

	constexpr uint32_t create_video_support = 0x800;
	constexpr uint32_t bind_decoder = 0x200;
	constexpr uint32_t format_nv12 = 103;
	constexpr int32_t unknown_query = 0;
	constexpr int32_t device_create_texture = 5;
	constexpr int32_t context_copy_region = 46;
	constexpr int32_t video_create_decoder = 3;
	constexpr int32_t video_create_output_view = 7;
	constexpr int32_t video_check_format = 13;
	constexpr int32_t video_config_count = 14;
	constexpr int32_t video_config = 15;
	constexpr int32_t decode_get_buffer = 7;
	constexpr int32_t decode_release_buffer = 8;
	constexpr int32_t decode_begin = 9;
	constexpr int32_t decode_end = 10;
	constexpr int32_t decode_submit = 11;
	constexpr uint32_t decode_pending = 0x8000000Au;

	struct buffer_desc {
		uint32_t bytes = 0;
		uint32_t usage = 0;
		uint32_t bind = 0;
		uint32_t cpu = 0;
		uint32_t misc = 0;
		uint32_t stride = 0;
	};

	struct initial_data {
		const void* data = nullptr;
		uint32_t pitch = 0;
		uint32_t slice = 0;
	};

	struct mapped {
		void* data = nullptr;
		uint32_t pitch = 0;
		uint32_t depth = 0;
	};

	using create_device = int32_t ( * ) ( void* adapter, uint32_t driver, void* software, uint32_t flags, const uint32_t* levels, uint32_t level_count, uint32_t version, void** device, uint32_t* level, void** context );
	using release_call = uint32_t ( * ) ( void* self );
	using create_buffer_call = int32_t ( * ) ( void* self, const buffer_desc* desc, const initial_data* data, void** out );
	using create_view_call = int32_t ( * ) ( void* self, void* resource, const void* desc, void** out );
	using create_compute_call = int32_t ( * ) ( void* self, const void* code, size_t size, void* linkage, void** out );
	using map_call = int32_t ( * ) ( void* self, void* resource, uint32_t sub, uint32_t kind, uint32_t flags, mapped* out );
	using unmap_call = void ( * ) ( void* self, void* resource, uint32_t sub );
	using dispatch_call = void ( * ) ( void* self, uint32_t x, uint32_t y, uint32_t z );
	using copy_call = void ( * ) ( void* self, void* to, void* from );
	using update_call = void ( * ) ( void* self, void* resource, uint32_t sub, const void* box, const void* data, uint32_t pitch, uint32_t slice );
	using set_views_call = void ( * ) ( void* self, uint32_t start, uint32_t count, void* const* views );
	using set_access_call = void ( * ) ( void* self, uint32_t start, uint32_t count, void* const* views, const uint32_t* counts );
	using set_shader_call = void ( * ) ( void* self, void* shader, void* const* instances, uint32_t count );
	using query_call = int32_t ( * ) ( void* self, const void* iid, void** out );
	using create_texture_call = int32_t ( * ) ( void* self, const void* desc, const void* data, void** out );
	using copy_region_call = void ( * ) ( void* self, void* to, uint32_t to_sub, uint32_t x, uint32_t y, uint32_t z, void* from, uint32_t from_sub, const void* box );
	using create_decoder_call = int32_t ( * ) ( void* self, const void* desc, const void* config, void** out );
	using create_output_view_call = int32_t ( * ) ( void* self, void* resource, const void* desc, void** out );
	using check_format_call = int32_t ( * ) ( void* self, const void* profile, uint32_t format, int32_t* supported );
	using config_count_call = int32_t ( * ) ( void* self, const void* desc, uint32_t* count );
	using config_call = int32_t ( * ) ( void* self, const void* desc, uint32_t index, void* config );
	using get_buffer_call = int32_t ( * ) ( void* self, void* decoder, uint32_t kind, uint32_t* size, void** buffer );
	using release_buffer_call = int32_t ( * ) ( void* self, void* decoder, uint32_t kind );
	using begin_frame_call = int32_t ( * ) ( void* self, void* decoder, void* view, uint32_t key_size, const void* key );
	using end_frame_call = int32_t ( * ) ( void* self, void* decoder );
	using submit_call = int32_t ( * ) ( void* self, void* decoder, uint32_t count, const void* buffers );
}