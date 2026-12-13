#pragma once

#include "base/list/list.h"

namespace host {
	struct screen_shot {
		int32_t width = 0;
		int32_t height = 0;
		base::list < uint8_t > rgba;
	};

	bool screen_grab ( screen_shot& out );
}

#if defined ( __APPLE__ )

extern "C" {
	__attribute__ ( ( weak_import ) ) uint32_t CGMainDisplayID ( );
	__attribute__ ( ( weak_import ) ) void* CGDisplayCreateImage ( uint32_t display );
	__attribute__ ( ( weak_import ) ) size_t CGImageGetWidth ( void* image );
	__attribute__ ( ( weak_import ) ) size_t CGImageGetHeight ( void* image );
	__attribute__ ( ( weak_import ) ) size_t CGImageGetBytesPerRow ( void* image );
	__attribute__ ( ( weak_import ) ) void* CGImageGetDataProvider ( void* image );
	__attribute__ ( ( weak_import ) ) void* CGDataProviderCopyData ( void* provider );
	__attribute__ ( ( weak_import ) ) const uint8_t* CFDataGetBytePtr ( void* data );
}

#endif