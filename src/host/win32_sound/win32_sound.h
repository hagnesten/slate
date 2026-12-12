#pragma once

#include "base/types/types.h"

#if defined ( _WIN32 )

namespace host {
	struct wave_format {
		uint16_t kind = 1;
		uint16_t channels = 2;
		uint32_t rate = 48000;
		uint32_t bytes_per_second = 192000;
		uint16_t block = 4;
		uint16_t bits = 16;
		uint16_t extra = 0;
	};

	struct wave_block {
		char* data = nullptr;
		uint32_t bytes = 0;
		uint32_t recorded = 0;
		uintptr_t user = 0;
		uint32_t flags = 0;
		uint32_t loops = 0;
		wave_block* next = nullptr;
		uintptr_t reserved = 0;
	};

	constexpr uint32_t wave_any_device = 0xFFFFFFFFu;

	constexpr uint32_t wave_done = 1;

	constexpr uint32_t wave_queued = 16;
}

extern "C" {
	__declspec ( dllimport ) uint32_t waveOutOpen ( void** device, uint32_t which, const host::wave_format* format, uintptr_t callback, uintptr_t instance, uint32_t flags );
	__declspec ( dllimport ) uint32_t waveOutPrepareHeader ( void* device, host::wave_block* block, uint32_t size );
	__declspec ( dllimport ) uint32_t waveOutUnprepareHeader ( void* device, host::wave_block* block, uint32_t size );
	__declspec ( dllimport ) uint32_t waveOutWrite ( void* device, host::wave_block* block, uint32_t size );
	__declspec ( dllimport ) uint32_t waveOutReset ( void* device );
	__declspec ( dllimport ) uint32_t waveOutClose ( void* device );
}

#endif