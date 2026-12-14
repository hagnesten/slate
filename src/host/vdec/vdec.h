#pragma once

#include "base/types/types.h"

namespace host {
	constexpr int32_t vdec_surfaces = 24;

	constexpr int32_t vdec_lane = 32;

	constexpr int32_t vdec_kept = vdec_lane * 2;

	struct vdec_guid {
		uint32_t a = 0;
		uint16_t b = 0;
		uint16_t c = 0;
		uint8_t d [ 8 ] = { };
	};

	constexpr vdec_guid vdec_h264 { 0x1b81be68u, 0xa0c7, 0x11d3, { 0xb9, 0x84, 0x00, 0xc0, 0x4f, 0x2e, 0x73, 0xc5 } };

	constexpr vdec_guid vdec_video_device { 0x10ec4d5bu, 0x975a, 0x4689, { 0xb9, 0xe4, 0xd0, 0xaa, 0xc3, 0x0f, 0xe3, 0x33 } };

	constexpr vdec_guid vdec_video_context { 0x61f21c45u, 0x3c0e, 0x4a74, { 0x9c, 0xea, 0x67, 0x10, 0x0d, 0x9a, 0xd5, 0xe4 } };

	struct vdec_texture_desc {
		uint32_t width = 0;
		uint32_t height = 0;
		uint32_t mips = 1;
		uint32_t array = 1;
		uint32_t format = 0;
		uint32_t samples = 1;
		uint32_t quality = 0;
		uint32_t usage = 0;
		uint32_t bind = 0;
		uint32_t cpu = 0;
		uint32_t misc = 0;
	};

	struct vdec_decoder_desc {
		vdec_guid profile;
		uint32_t width = 0;
		uint32_t height = 0;
		uint32_t format = 0;
	};

	struct vdec_config {
		vdec_guid encryption [ 3 ];
		uint32_t raw = 0;
		uint32_t values [ 11 ] = { };
		uint16_t minimum = 0;
		uint16_t specific = 0;
	};

	struct vdec_view_desc {
		vdec_guid profile;
		uint32_t dimension = 1;
		uint32_t slice = 0;
	};

	struct vdec_buffer_desc {
		uint32_t kind = 0;
		uint32_t index = 0;
		uint32_t offset = 0;
		uint32_t size = 0;
		uint32_t first_block = 0;
		uint32_t blocks = 0;
		uint32_t width = 0;
		uint32_t height = 0;
		uint32_t stride = 0;
		uint32_t reserved = 0;
		void* iv = nullptr;
		uint32_t iv_size = 0;
		int32_t partial = 0;
		uint32_t encrypted [ 3 ] = { };
	};

	struct vdec_mapped {
		void* data = nullptr;
		uint32_t pitch = 0;
		uint32_t depth = 0;
	};

	struct vdec_read_job {
		const uint8_t* bytes = nullptr;
		int32_t pitch = 0;
		int32_t width = 0;
		int32_t height = 0;
		uint16_t* luma = nullptr;
		uint16_t* blue = nullptr;
		uint16_t* red = nullptr;
	};

	struct vdec_state {
		bool tried = false;
		bool ready = false;
		bool enabled = true;
		void* library = nullptr;
		void* device = nullptr;
		void* context = nullptr;
		void* video_device = nullptr;
		void* video_context = nullptr;
		void* decoder = nullptr;
		void* surfaces = nullptr;
		void* staging = nullptr;
		void* kept = nullptr;
		void* views [ vdec_surfaces ] = { };
		int32_t generation = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t raw = 0;
		uint32_t report = 0;
		int64_t decoded = 0;
	};

	extern vdec_state vdec_now;

	bool vdec_available ( );

	bool vdec_open ( int32_t width, int32_t height );

	void vdec_close ( );

	bool vdec_decode ( int32_t surface, const void* params, int32_t params_size, const void* matrix, int32_t matrix_size, const void* slices, int32_t slices_size, const uint8_t* stream, int32_t stream_size, int32_t blocks );

	bool vdec_read ( int32_t surface, uint16_t* luma, uint16_t* blue, uint16_t* red, int32_t width, int32_t height );

	bool vdec_keep ( int32_t surface, int32_t place );

	bool vdec_read_kept ( int32_t place, uint16_t* luma, uint16_t* blue, uint16_t* red, int32_t width, int32_t height );

	bool vdec_unpack ( void* texture, int32_t sub, uint16_t* luma, uint16_t* blue, uint16_t* red );

	void vdec_read_rows ( void* context, int32_t first, int32_t last );
}