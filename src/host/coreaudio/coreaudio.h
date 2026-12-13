#pragma once

#include "base/ring/ring.h"

#if defined ( __APPLE__ )

namespace host {
	struct audio_format {
		double rate = 48000.0;
		uint32_t format = 0x6c70636du;
		uint32_t flags = 4u | 8u;
		uint32_t packet_bytes = 4;
		uint32_t packet_frames = 1;
		uint32_t frame_bytes = 4;
		uint32_t channels = 2;
		uint32_t bits = 16;
		uint32_t reserved = 0;
	};

	struct audio_buffer {
		uint32_t capacity;
		void* data;
		uint32_t size;
		void* user;
		uint32_t description_capacity;
		void* descriptions;
		uint32_t description_count;
	};

	constexpr int32_t coreaudio_buffers = 3;

	constexpr int32_t coreaudio_buffer_frames = 1024;

	struct coreaudio_state {
		void* queue = nullptr;
		audio_buffer* buffers [ coreaudio_buffers ] = { };
		base::sound_ring ring;
		bool running = false;
	};

	extern coreaudio_state coreaudio_now;

	void coreaudio_fill ( void* user, void* queue, audio_buffer* buffer );

	bool coreaudio_open ( int32_t rate );

	void coreaudio_close ( );
}

extern "C" {
	__attribute__ ( ( weak_import ) ) int32_t AudioQueueNewOutput ( const host::audio_format* format, void ( *callback ) ( void*, void*, host::audio_buffer* ), void* user, void* loop, void* mode, uint32_t flags, void** out );
	__attribute__ ( ( weak_import ) ) int32_t AudioQueueAllocateBuffer ( void* queue, uint32_t bytes, host::audio_buffer** out );
	__attribute__ ( ( weak_import ) ) int32_t AudioQueueEnqueueBuffer ( void* queue, host::audio_buffer* buffer, uint32_t count, const void* descriptions );
	__attribute__ ( ( weak_import ) ) int32_t AudioQueueStart ( void* queue, const void* when );
	__attribute__ ( ( weak_import ) ) int32_t AudioQueueStop ( void* queue, bool immediate );
	__attribute__ ( ( weak_import ) ) int32_t AudioQueueDispose ( void* queue, bool immediate );
}

#endif