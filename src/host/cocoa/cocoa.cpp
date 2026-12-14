#include "host/cocoa/cocoa.h"

#if defined ( __APPLE__ )

host::cocoa_state host::cocoa_now;

void* host::cocoa_class ( const char* name ) {
	return objc_getClass ( name );
}

void* host::cocoa_send ( void* target, const char* selector ) {
	return reinterpret_cast < void* ( * ) ( void*, void* ) > ( objc_msgSend ) ( target, sel_registerName ( selector ) );
}

void* host::cocoa_send_with ( void* target, const char* selector, void* value ) {
	return reinterpret_cast < void* ( * ) ( void*, void*, void* ) > ( objc_msgSend ) ( target, sel_registerName ( selector ), value );
}

void* host::cocoa_send_number ( void* target, const char* selector, uint64_t value ) {
	return reinterpret_cast < void* ( * ) ( void*, void*, uint64_t ) > ( objc_msgSend ) ( target, sel_registerName ( selector ), value );
}

void host::cocoa_send_flag ( void* target, const char* selector, bool value ) {
	reinterpret_cast < void ( * ) ( void*, void*, bool ) > ( objc_msgSend ) ( target, sel_registerName ( selector ), value );
}

uint64_t host::cocoa_send_whole ( void* target, const char* selector ) {
	return reinterpret_cast < uint64_t ( * ) ( void*, void* ) > ( objc_msgSend ) ( target, sel_registerName ( selector ) );
}

double host::cocoa_send_real ( void* target, const char* selector ) {
	return reinterpret_cast < double ( * ) ( void*, void* ) > ( objc_msgSend ) ( target, sel_registerName ( selector ) );
}

host::cocoa_rect host::cocoa_send_rect ( void* target, const char* selector ) {
#if defined ( __x86_64__ )
	return reinterpret_cast < cocoa_rect ( * ) ( void*, void* ) > ( objc_msgSend_stret ) ( target, sel_registerName ( selector ) );
#else
	return reinterpret_cast < cocoa_rect ( * ) ( void*, void* ) > ( objc_msgSend ) ( target, sel_registerName ( selector ) );
#endif
}

host::cocoa_point host::cocoa_send_point ( void* target, const char* selector ) {
	return reinterpret_cast < cocoa_point ( * ) ( void*, void* ) > ( objc_msgSend ) ( target, sel_registerName ( selector ) );
}

void* host::cocoa_text ( const char* utf8 ) {
	void* made = cocoa_send_with ( cocoa_class ( "NSString" ), "stringWithUTF8String:", const_cast < char* > ( utf8 ) );

	return cocoa_send ( made, "retain" );
}

bool host::cocoa_open ( const char* title, int32_t width, int32_t height ) {
	void* pool = objc_autoreleasePoolPush ( );
	cocoa_rect frame = { 160.0, 160.0, static_cast < double > ( width ), static_cast < double > ( height ) };
	uint64_t style = 1 | 2 | 4 | 8 | ( 1ull << 15 );

	cocoa_now.application = cocoa_send ( cocoa_class ( "NSApplication" ), "sharedApplication" );

	if ( !cocoa_now.application ) {
		objc_autoreleasePoolPop ( pool );

		return false;
	}

	cocoa_send_number ( cocoa_now.application, "setActivationPolicy:", 0 );

	void* made = cocoa_send ( cocoa_class ( "NSWindow" ), "alloc" );

	cocoa_now.window = reinterpret_cast < void* ( * ) ( void*, void*, cocoa_rect, uint64_t, uint64_t, bool ) > ( objc_msgSend ) ( made, sel_registerName ( "initWithContentRect:styleMask:backing:defer:" ), frame, style, 2, false );

	if ( !cocoa_now.window ) {
		objc_autoreleasePoolPop ( pool );

		return false;
	}

	cocoa_send_with ( cocoa_now.window, "setTitle:", cocoa_text ( title ) );
	cocoa_send_flag ( cocoa_now.window, "setTitlebarAppearsTransparent:", true );
	cocoa_send_number ( cocoa_now.window, "setTitleVisibility:", 1 );

	for ( uint64_t button = 0; button < 3; button++ ) {
		void* found = cocoa_send_number ( cocoa_now.window, "standardWindowButton:", button );

		if ( found )
			cocoa_send_flag ( found, "setHidden:", true );
	}

	cocoa_send_flag ( cocoa_now.window, "setAcceptsMouseMovedEvents:", true );
	cocoa_send_flag ( cocoa_now.window, "setReleasedWhenClosed:", false );
	cocoa_now.view = cocoa_send ( cocoa_now.window, "contentView" );
	cocoa_send_flag ( cocoa_now.view, "setWantsLayer:", true );
	cocoa_send ( cocoa_now.window, "center" );
	cocoa_send_with ( cocoa_now.window, "makeKeyAndOrderFront:", nullptr );
	cocoa_send ( cocoa_now.application, "finishLaunching" );
	cocoa_send_flag ( cocoa_now.application, "activateIgnoringOtherApps:", true );
	cocoa_now.space = CGColorSpaceCreateDeviceRGB ( );
	cocoa_now.never = cocoa_send ( cocoa_send ( cocoa_class ( "NSDate" ), "distantFuture" ), "retain" );
	cocoa_now.now = cocoa_send ( cocoa_send ( cocoa_class ( "NSDate" ), "distantPast" ), "retain" );
	cocoa_now.mode = cocoa_text ( "kCFRunLoopDefaultMode" );
	cocoa_now.scale = cocoa_send_real ( cocoa_now.window, "backingScaleFactor" );
	cocoa_now.open = true;
	objc_autoreleasePoolPop ( pool );

	return true;
}

void host::cocoa_size ( window_input& input ) {
	cocoa_rect bounds = cocoa_send_rect ( cocoa_now.view, "bounds" );

	cocoa_now.scale = cocoa_send_real ( cocoa_now.window, "backingScaleFactor" );

	if ( cocoa_now.scale <= 0.0 )
		cocoa_now.scale = 1.0;

	input.scale = static_cast < float > ( cocoa_now.scale );
	input.width = static_cast < int32_t > ( bounds.w * cocoa_now.scale );
	input.height = static_cast < int32_t > ( bounds.h * cocoa_now.scale );
	input.zoomed = cocoa_send_whole ( cocoa_now.window, "isZoomed" ) & 1;
}

void host::cocoa_event ( void* event, window_input& input ) {
	uint64_t type = cocoa_send_whole ( event, "type" );
	cocoa_rect bounds = cocoa_send_rect ( cocoa_now.view, "bounds" );
	cocoa_point spot = cocoa_send_point ( event, "locationInWindow" );
	float x = static_cast < float > ( spot.x * cocoa_now.scale );
	float y = static_cast < float > ( ( bounds.h - spot.y ) * cocoa_now.scale );

	if ( type == 1 ) {
		int32_t px = static_cast < int32_t > ( x );
		int32_t py = static_cast < int32_t > ( y );
		bool caption = window_in ( window_now.drag, px, py );

		for ( int32_t i = 0; caption && i < window_now.hole_count; i++ )
			if ( window_in ( window_now.holes [ i ], px, py ) )
				caption = false;

		if ( caption && cocoa_send_whole ( event, "clickCount" ) == 2 ) {
			window_zoom ( );

			return;
		}

		if ( caption ) {
			cocoa_send_with ( cocoa_now.window, "performWindowDragWithEvent:", event );

			return;
		}

		input.x = x;
		input.y = y;
		input.inside = true;
		input.down = true;
		input.pressed = true;
	}

	if ( type == 2 && input.down ) {
		input.down = false;
		input.released = true;
	}

	if ( type == 1 || type == 2 || type == 5 || type == 6 || type == 8 ) {
		uint64_t held = cocoa_send_whole ( event, "modifierFlags" );

		input.held_shift = ( held & ( 1ull << 17 ) ) != 0;
		input.held_ctrl = ( held & ( 1ull << 18 ) ) != 0 || ( held & ( 1ull << 20 ) ) != 0;
		input.held_alt = ( held & ( 1ull << 19 ) ) != 0;
	}

	if ( type == 5 || type == 6 || type == 8 ) {
		input.x = x;
		input.y = y;
		input.inside = true;
	}

	if ( type == 9 )
		input.inside = false;

	if ( type == 22 ) {
		double delta = cocoa_send_real ( event, "scrollingDeltaY" );
		bool precise = cocoa_send_whole ( event, "hasPreciseScrollingDeltas" ) & 1;

		input.wheel += static_cast < float > ( precise ? delta / 10.0 : delta );
	}

	if ( type == 10 ) {
		uint64_t flags = cocoa_send_whole ( event, "modifierFlags" );
		uint64_t code = cocoa_send_whole ( event, "keyCode" ) & 0xFFFF;
		bool shift = flags & ( 1ull << 17 );
		bool ctrl = ( flags & ( 1ull << 18 ) ) || ( flags & ( 1ull << 20 ) );
		bool alt = flags & ( 1ull << 19 );
		const uint16_t codes [ 15 ] = { 36, 53, 51, 117, 48, 123, 124, 126, 125, 115, 119, 49, 122, 116, 121 };
		const key names [ 15 ] = { key::ENTER, key::ESCAPE, key::BACKSPACE, key::REMOVE, key::TAB, key::LEFT, key::RIGHT, key::UP, key::DOWN, key::HOME, key::END, key::SPACE, key::F1, key::PAGE_UP, key::PAGE_DOWN };
		key which = key::NONE;
		uint32_t letter = 0;
		const char* plain = static_cast < const char* > ( cocoa_send ( cocoa_send ( event, "charactersIgnoringModifiers" ), "UTF8String" ) );
		const uint8_t* typed = static_cast < const uint8_t* > ( cocoa_send ( cocoa_send ( event, "characters" ), "UTF8String" ) );

		for ( int32_t i = 0; i < 15; i++ )
			if ( code == codes [ i ] )
				which = names [ i ];

		if ( which == key::NONE && plain && plain [ 0 ] >= 'a' && plain [ 0 ] <= 'z' )
			which = static_cast < key > ( plain [ 0 ] - 32 );

		if ( which == key::NONE && plain && plain [ 0 ] >= 'A' && plain [ 0 ] <= 'Z' )
			which = static_cast < key > ( plain [ 0 ] );

		if ( which == key::NONE && plain && plain [ 0 ] >= '0' && plain [ 0 ] <= '9' )
			which = static_cast < key > ( plain [ 0 ] );

		if ( typed && typed [ 0 ] ) {
			uint32_t first = typed [ 0 ];

			if ( first >= 0xF0 && typed [ 1 ] && typed [ 2 ] && typed [ 3 ] )
				first = ( ( first & 7 ) << 18 ) | ( ( typed [ 1 ] & 63u ) << 12 ) | ( ( typed [ 2 ] & 63u ) << 6 ) | ( typed [ 3 ] & 63u );
			else if ( first >= 0xE0 && typed [ 1 ] && typed [ 2 ] )
				first = ( ( first & 15 ) << 12 ) | ( ( typed [ 1 ] & 63u ) << 6 ) | ( typed [ 2 ] & 63u );
			else if ( first >= 0xC0 && typed [ 1 ] )
				first = ( ( first & 31 ) << 6 ) | ( typed [ 1 ] & 63u );

			if ( !ctrl && !alt && first >= 0x20 && first != 0x7F && ( first < 0xF700 || first > 0xF8FF ) )
				letter = first;
		}

		window_push_key ( which, 0, ctrl, shift, alt );
		window_push_key ( key::NONE, letter, false, false, false );

		return;
	}

	cocoa_send_with ( cocoa_now.application, "sendEvent:", event );
}

bool host::cocoa_pump ( window_input& input, bool wait ) {
	void* pool = objc_autoreleasePoolPush ( );
	void* until = wait ? cocoa_now.never : cocoa_now.now;

	for ( ; ; ) {
		void* event = reinterpret_cast < void* ( * ) ( void*, void*, uint64_t, void*, void*, bool ) > ( objc_msgSend ) ( cocoa_now.application, sel_registerName ( "nextEventMatchingMask:untilDate:inMode:dequeue:" ), ~0ull, until, cocoa_now.mode, true );

		if ( !event )
			break;

		cocoa_event ( event, input );
		until = cocoa_now.now;
	}

	cocoa_send ( cocoa_now.application, "updateWindows" );

	if ( !( cocoa_send_whole ( cocoa_now.window, "isVisible" ) & 1 ) && !( cocoa_send_whole ( cocoa_now.window, "isMiniaturized" ) & 1 ) )
		input.closed = true;

	cocoa_size ( input );
	objc_autoreleasePoolPop ( pool );

	return !input.closed;
}

void host::cocoa_put ( const uint32_t* pixels, int32_t width, int32_t height ) {
	void* pool = objc_autoreleasePoolPush ( );
	void* data = CFDataCreate ( nullptr, reinterpret_cast < const uint8_t* > ( pixels ), static_cast < long > ( width ) * height * 4 );
	void* provider = CGDataProviderCreateWithCFData ( data );
	void* image = CGImageCreate ( static_cast < size_t > ( width ), static_cast < size_t > ( height ), 8, 32, static_cast < size_t > ( width ) * 4, cocoa_now.space, ( 2u << 12 ) | 6u, provider, nullptr, false, 0 );
	void* transaction = cocoa_class ( "CATransaction" );

	cocoa_send ( transaction, "begin" );
	cocoa_send_flag ( transaction, "setDisableActions:", true );
	cocoa_send_with ( cocoa_send ( cocoa_now.view, "layer" ), "setContents:", image );
	cocoa_send ( transaction, "commit" );
	CGImageRelease ( image );
	CGDataProviderRelease ( provider );
	CFRelease ( data );
	objc_autoreleasePoolPop ( pool );
}

void host::cocoa_close ( ) {
	if ( cocoa_now.open )
		cocoa_send ( cocoa_now.window, "close" );

	cocoa_now.open = false;
}

#endif