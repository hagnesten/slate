#pragma once

#include "base/types/types.h"
#include "host/window/window.h"

#if defined ( __APPLE__ )

namespace host {
	struct cocoa_rect {
		double x;
		double y;
		double w;
		double h;
	};

	struct cocoa_point {
		double x;
		double y;
	};

	struct cocoa_state {
		void* application = nullptr;
		void* window = nullptr;
		void* view = nullptr;
		void* space = nullptr;
		void* never = nullptr;
		void* now = nullptr;
		void* mode = nullptr;
		double scale = 1.0;
		bool open = false;
	};

	extern cocoa_state cocoa_now;

	void* cocoa_class ( const char* name );

	void* cocoa_send ( void* target, const char* selector );

	void* cocoa_send_with ( void* target, const char* selector, void* value );

	void* cocoa_send_number ( void* target, const char* selector, uint64_t value );

	void cocoa_send_flag ( void* target, const char* selector, bool value );

	uint64_t cocoa_send_whole ( void* target, const char* selector );

	double cocoa_send_real ( void* target, const char* selector );

	cocoa_rect cocoa_send_rect ( void* target, const char* selector );

	cocoa_point cocoa_send_point ( void* target, const char* selector );

	void* cocoa_text ( const char* utf8 );

	bool cocoa_open ( const char* title, int32_t width, int32_t height );

	void cocoa_size ( window_input& input );

	void cocoa_event ( void* event, window_input& input );

	bool cocoa_pump ( window_input& input, bool wait );

	void cocoa_put ( const uint32_t* pixels, int32_t width, int32_t height );

	void cocoa_close ( );
}

extern "C" {
	void* objc_getClass ( const char* name );
	void* sel_registerName ( const char* name );
	void objc_msgSend ( );
	void objc_msgSend_stret ( );
	void* objc_autoreleasePoolPush ( );
	void objc_autoreleasePoolPop ( void* pool );
	void* CGColorSpaceCreateDeviceRGB ( );
	void* CGDataProviderCreateWithCFData ( void* data );
	void* CGImageCreate ( size_t width, size_t height, size_t bits, size_t pixel_bits, size_t row_bytes, void* space, uint32_t info, void* provider, const double* decode, bool interpolate, int32_t intent );
	void CGImageRelease ( void* image );
	void CGDataProviderRelease ( void* provider );
	void* CFDataCreate ( void* allocator, const uint8_t* bytes, long length );
	void CFRelease ( void* object );
}

#endif