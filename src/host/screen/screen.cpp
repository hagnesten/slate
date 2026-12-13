#include "host/screen/screen.h"
#include "host/win32/win32.h"
#include "host/win32_desktop/win32_desktop.h"
#include "host/x11/x11.h"
#include "host/cocoa/cocoa.h"

#if defined ( _WIN32 )

bool host::screen_grab ( screen_shot& out ) {
	int32_t width = GetSystemMetrics ( 0 );
	int32_t height = GetSystemMetrics ( 1 );
	void* screen = GetDC ( nullptr );
	void* copy = screen ? CreateCompatibleDC ( screen ) : nullptr;
	win32::bitmap_header header;
	void* bits = nullptr;

	if ( !copy || width < 1 || height < 1 ) {
		if ( screen )
			ReleaseDC ( nullptr, screen );

		return false;
	}

	header.size = 40;
	header.width = width;
	header.height = -height;
	header.planes = 1;
	header.bits = 32;

	void* bitmap = CreateDIBSection ( screen, &header, 0, &bits, nullptr, 0 );
	void* kept = bitmap ? SelectObject ( copy, bitmap ) : nullptr;
	bool fine = bitmap && bits && BitBlt ( copy, 0, 0, width, height, screen, 0, 0, 0x00CC0020u | 0x40000000u ) != 0;

	if ( fine ) {
		const uint8_t* from = static_cast < const uint8_t* > ( bits );

		out.width = width;
		out.height = height;
		out.rgba.resize ( width * height * 4 );

		for ( int32_t i = 0; i < width * height; i++ ) {
			out.rgba [ i * 4 ] = from [ i * 4 + 2 ];
			out.rgba [ i * 4 + 1 ] = from [ i * 4 + 1 ];
			out.rgba [ i * 4 + 2 ] = from [ i * 4 ];
			out.rgba [ i * 4 + 3 ] = 255;
		}
	}

	if ( kept )
		SelectObject ( copy, kept );

	if ( bitmap )
		DeleteObject ( bitmap );

	DeleteDC ( copy );
	ReleaseDC ( nullptr, screen );

	return fine;
}

#elif defined ( __APPLE__ )

bool host::screen_grab ( screen_shot& out ) {
	if ( !CGMainDisplayID || !CGDisplayCreateImage || !CGDataProviderCopyData || !CFDataGetBytePtr )
		return false;

	void* image = CGDisplayCreateImage ( CGMainDisplayID ( ) );

	if ( !image )
		return false;

	int32_t width = static_cast < int32_t > ( CGImageGetWidth ( image ) );
	int32_t height = static_cast < int32_t > ( CGImageGetHeight ( image ) );
	int32_t stride = static_cast < int32_t > ( CGImageGetBytesPerRow ( image ) );
	void* data = CGDataProviderCopyData ( CGImageGetDataProvider ( image ) );
	const uint8_t* from = data ? CFDataGetBytePtr ( data ) : nullptr;

	if ( from && width > 0 && height > 0 && stride >= width * 4 ) {
		out.width = width;
		out.height = height;
		out.rgba.resize ( width * height * 4 );

		for ( int32_t y = 0; y < height; y++ ) {
			for ( int32_t x = 0; x < width; x++ ) {
				const uint8_t* pixel = from + y * stride + x * 4;
				uint8_t* put = out.rgba.data ( ) + ( y * width + x ) * 4;

				put [ 0 ] = pixel [ 2 ];
				put [ 1 ] = pixel [ 1 ];
				put [ 2 ] = pixel [ 0 ];
				put [ 3 ] = 255;
			}
		}
	}

	if ( data )
		CFRelease ( data );

	CGImageRelease ( image );

	return from != nullptr && width > 0;
}

#else

bool host::screen_grab ( screen_shot& out ) {
	if ( x11_now.link < 0 && !x11_connect ( ) )
		return false;

	return x11_grab ( x11_now.root, out.width, out.height, out.rgba );
}

#endif