#pragma once

#include "base/types/types.h"

namespace host {
	struct present_guid {
		uint32_t a = 0;
		uint16_t b = 0;
		uint16_t c = 0;
		uint8_t d [ 8 ] = { };
	};

	constexpr present_guid present_dxgi_device { 0x54ec77fau, 0x1377u, 0x44e6u, { 0x8c, 0x32, 0x88, 0xfd, 0x5f, 0x44, 0xc8, 0x4c } };

	constexpr present_guid present_dxgi_factory { 0x50c83a1cu, 0xe072u, 0x4c48u, { 0x87, 0xb0, 0x36, 0x30, 0xfa, 0x36, 0xa6, 0xd0 } };

	constexpr present_guid present_chain_two { 0xa8be2ac4u, 0x199fu, 0x4946u, { 0xb3, 0x31, 0x79, 0x59, 0x9f, 0xb9, 0x8d, 0xe7 } };

	constexpr present_guid present_texture { 0x6f15aaf2u, 0xd208u, 0x4e89u, { 0x9a, 0xb4, 0x48, 0x95, 0x35, 0xd3, 0x4f, 0x9c } };

	constexpr int32_t present_get_parent = 6;

	constexpr int32_t present_get_adapter = 7;

	constexpr int32_t present_window_association = 8;

	constexpr int32_t present_make_chain = 15;

	constexpr int32_t present_flip = 8;

	constexpr int32_t present_get_buffer = 9;

	constexpr int32_t present_resize_buffers = 13;

	constexpr int32_t present_set_source = 29;

	constexpr int32_t present_set_latency = 31;

	constexpr int32_t present_get_waitable = 33;

	using present_query_call = int32_t ( * ) ( void* self, const present_guid* id, void** out );

	using present_parent_call = int32_t ( * ) ( void* self, const present_guid* id, void** out );

	using present_adapter_call = int32_t ( * ) ( void* self, void** out );

	using present_association_call = int32_t ( * ) ( void* self, void* window, uint32_t flags );

	using present_make_chain_call = int32_t ( * ) ( void* self, void* device, void* window, const void* desc, const void* full, void* output, void** out );

	using present_flip_call = int32_t ( * ) ( void* self, uint32_t sync, uint32_t flags );

	using present_buffer_call = int32_t ( * ) ( void* self, uint32_t index, const present_guid* id, void** out );

	using present_resize_call = int32_t ( * ) ( void* self, uint32_t count, uint32_t width, uint32_t height, uint32_t format, uint32_t flags );

	using present_latency_call = int32_t ( * ) ( void* self, uint32_t frames );

	using present_source_call = int32_t ( * ) ( void* self, uint32_t width, uint32_t height );

	struct present_box {
		uint32_t left = 0;
		uint32_t top = 0;
		uint32_t front = 0;
		uint32_t right = 0;
		uint32_t bottom = 0;
		uint32_t back = 1;
	};

	using present_waitable_call = void* ( * ) ( void* self );

	struct present_sample {
		uint32_t count = 1;
		uint32_t quality = 0;
	};

	struct present_chain_desc {
		uint32_t width = 0;
		uint32_t height = 0;
		uint32_t format = 87;
		int32_t stereo = 0;
		present_sample sample;
		uint32_t usage = 0x20;
		uint32_t buffers = 2;
		uint32_t scaling = 0;
		uint32_t effect = 4;
		uint32_t alpha = 0;
		uint32_t flags = 0x40;
	};

	struct present_state {
		bool tried = false;
		bool ready = false;
		bool off = false;
		void* library = nullptr;
		void* device = nullptr;
		void* context = nullptr;
		void* chain = nullptr;
		void* waitable = nullptr;
		int32_t width = 0;
		int32_t height = 0;
		int32_t room_width = 0;
		int32_t room_height = 0;
		void* window = nullptr;
	};

	extern present_state present_now;

	void** present_table ( void* object );

	void present_release ( void*& object );

	bool present_open ( void* window, int32_t width, int32_t height );

	bool present_resize ( int32_t width, int32_t height );

	bool present_show ( void* window, const uint32_t* pixels, int32_t width, int32_t height );

	bool present_wait ( );

	void present_close ( );
}