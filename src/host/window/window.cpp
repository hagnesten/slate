#include "host/window/window.h"
#include "host/win32/win32.h"
#include "host/win32_desktop/win32_desktop.h"
#include "host/x11/x11.h"
#include "host/cocoa/cocoa.h"
#include "base/strings/strings.h"
#include "base/math/math.h"
#include "host/clock/clock.h"
#include "host/present/present.h"

host::window_state host::window_now;

bool host::window_in ( const window_zone& zone, int32_t x, int32_t y ) {
	return x >= zone.x && y >= zone.y && x < zone.x + zone.w && y < zone.y + zone.h;
}

void host::window_drag ( window_zone zone ) {
	window_now.drag = zone;
	window_now.hole_count = 0;
}

void host::window_hole ( window_zone zone ) {
	if ( window_now.hole_count < window_hole_room )
		window_now.holes [ window_now.hole_count++ ] = zone;
}

void host::window_push_key ( key code, uint32_t letter, bool ctrl, bool shift, bool alt ) {
	window_input& input = window_now.input;

	if ( input.key_count >= window_key_room || ( code == key::NONE && letter == 0 ) )
		return;

	window_key& made = input.keys [ input.key_count++ ];

	made = window_key { };
	made.code = code;
	made.letter = letter;
	made.ctrl = ctrl;
	made.shift = shift;
	made.alt = alt;
}

#if defined ( _WIN32 )

intptr_t host::window_message ( void* window, uint32_t message, uintptr_t wide, intptr_t extra ) {
	window_input& input = window_now.input;

	if ( message == win32::message_frame_size && wide ) {
		if ( IsZoomed ( window ) ) {
			win32::monitor_info info;
			win32::box* area = reinterpret_cast < win32::box* > ( extra );

			info.size = sizeof ( win32::monitor_info ) ;

			if ( GetMonitorInfoW ( MonitorFromWindow ( window, win32::monitor_nearest ), &info ) )
				*area = info.work;
		}

		return 0;
	}

	if ( message == win32::message_frame_hit ) {
		win32::point where { static_cast < int16_t > ( extra & 0xFFFF ), static_cast < int16_t > ( ( extra >> 16 ) & 0xFFFF ) };
		win32::box client;
		int32_t edge = static_cast < int32_t > ( 6.0f * input.scale );

		ScreenToClient ( window, &where );
		GetClientRect ( window, &client );

		if ( !IsZoomed ( window ) ) {
			bool left = where.x < edge;
			bool right = where.x >= client.right - edge;
			bool top = where.y < edge;
			bool bottom = where.y >= client.bottom - edge;

			if ( top && left )
				return win32::hit_top_left;

			if ( top && right )
				return win32::hit_top_right;

			if ( bottom && left )
				return win32::hit_bottom_left;

			if ( bottom && right )
				return win32::hit_bottom_right;

			if ( left )
				return win32::hit_left;

			if ( right )
				return win32::hit_right;

			if ( top )
				return win32::hit_top;

			if ( bottom )
				return win32::hit_bottom;
		}

		if ( window_in ( window_now.drag, where.x, where.y ) ) {
			for ( int32_t i = 0; i < window_now.hole_count; i++ )
				if ( window_in ( window_now.holes [ i ], where.x, where.y ) )
					return win32::hit_client;

			return win32::hit_caption;
		}

		return win32::hit_client;
	}

	if ( message == win32::message_min_max ) {
		win32::min_max* limits = reinterpret_cast < win32::min_max* > ( extra );

		limits->min_track.x = static_cast < int32_t > ( 960.0f * input.scale );
		limits->min_track.y = static_cast < int32_t > ( 600.0f * input.scale );

		return 0;
	}

	if ( message == win32::message_size ) {
		input.width = static_cast < int32_t > ( extra & 0xFFFF );
		input.height = static_cast < int32_t > ( ( extra >> 16 ) & 0xFFFF );
		input.zoomed = IsZoomed ( window ) != 0;

		return 0;
	}

	if ( message == win32::message_paint ) {
		ValidateRect ( window, nullptr );

		if ( window_now.redraw && !window_now.drawing && !IsIconic ( window ) ) {
			window_now.drawing = true;
			window_now.redraw ( );
			window_now.drawing = false;
		}

		return 0;
	}

	if ( message == win32::message_erase )
		return 1;

	if ( message == win32::message_scale ) {
		const win32::box* wanted = reinterpret_cast < const win32::box* > ( extra );

		input.scale = static_cast < float > ( wide & 0xFFFF ) / 96.0f;
		SetWindowPos ( window, nullptr, wanted->left, wanted->top, wanted->right - wanted->left, wanted->bottom - wanted->top, win32::position_no_zorder | win32::position_no_activate );

		return 0;
	}

	if ( message == win32::message_move || message == win32::message_left_down || message == win32::message_left_up ) {
		input.x = static_cast < float > ( static_cast < int16_t > ( extra & 0xFFFF ) );
		input.y = static_cast < float > ( static_cast < int16_t > ( ( extra >> 16 ) & 0xFFFF ) );
		input.inside = true;
		input.held_shift = ( wide & 0x0004 ) != 0;
		input.held_ctrl = ( wide & 0x0008 ) != 0;
		input.held_alt = ( GetKeyState ( 0x12 ) & 0x8000 ) != 0;

		if ( !window_now.tracking ) {
			win32::mouse_track track;

			track.size = sizeof ( win32::mouse_track );
			track.flags = win32::track_leave;
			track.window = window;
			window_now.tracking = TrackMouseEvent ( &track ) != 0;
		}

		if ( message == win32::message_left_down ) {
			input.down = true;
			input.pressed = true;
			SetCapture ( window );
		}

		if ( message == win32::message_left_up ) {
			input.down = false;
			input.released = true;
			ReleaseCapture ( );
		}

		return 0;
	}

	if ( message == win32::message_leave ) {
		window_now.tracking = false;
		input.inside = false;

		return 0;
	}

	if ( message == win32::message_wheel ) {
		input.wheel += static_cast < float > ( static_cast < int16_t > ( ( wide >> 16 ) & 0xFFFF ) ) / 120.0f;
		input.wheel_ctrl = ( wide & 0x0008 ) != 0;
		input.wheel_shift = ( wide & 0x0004 ) != 0;

		return 0;
	}

	if ( message == win32::message_wheel_across ) {
		input.wheel_across += static_cast < float > ( static_cast < int16_t > ( ( wide >> 16 ) & 0xFFFF ) ) / 120.0f;

		return 0;
	}

	if ( message == win32::message_key_down || message == win32::message_system_key_down ) {
		const uint32_t from [ 11 ] = { 0x0D, 0x1B, 0x08, 0x2E, 0x09, 0x25, 0x27, 0x26, 0x28, 0x24, 0x23 };
		uint32_t virtual_key = static_cast < uint32_t > ( wide );
		key code = key::NONE;

		for ( int32_t i = 0; i < 11; i++ )
			if ( virtual_key == from [ i ] )
				code = static_cast < key > ( i + 1 );

		if ( virtual_key == 0x20 || virtual_key == 0x21 || virtual_key == 0x22 || ( virtual_key >= '0' && virtual_key <= '9' ) || ( virtual_key >= 'A' && virtual_key <= 'Z' ) || ( virtual_key >= 0x70 && virtual_key <= 0x7B ) )
			code = static_cast < key > ( virtual_key );

		window_push_key ( code, 0, ( GetKeyState ( 0x11 ) & 0x8000 ) != 0, ( GetKeyState ( 0x10 ) & 0x8000 ) != 0, ( GetKeyState ( 0x12 ) & 0x8000 ) != 0 );

		if ( message == win32::message_key_down )
			return 0;
	}

	if ( message == win32::message_letter ) {
		uint32_t unit = static_cast < uint32_t > ( wide );

		if ( unit >= 0xD800 && unit < 0xDC00 ) {
			window_now.pending_high = unit;

			return 0;
		}

		if ( unit >= 0xDC00 && unit < 0xE000 && window_now.pending_high )
			unit = 0x10000 + ( ( window_now.pending_high - 0xD800 ) << 10 ) + ( unit - 0xDC00 );

		window_now.pending_high = 0;

		if ( unit >= 32 && unit != 127 )
			window_push_key ( key::NONE, unit, false, false, false );

		return 0;
	}

	if ( message == win32::message_close ) {
		input.closed = true;

		return 0;
	}

	return DefWindowProcW ( window, message, wide, extra );
}

bool host::window_open ( const char* title, int32_t width, int32_t height ) {
	win32::window_class made;
	wchar_t wide_title [ 256 ];
	win32::box client;

	base::widen ( title, wide_title, 256 );
	made.size = sizeof ( win32::window_class );
	made.style = win32::class_redraw;
	made.proc = window_message;
	made.instance = GetModuleHandleW ( nullptr );
	made.cursor = LoadCursorW ( nullptr, reinterpret_cast < const wchar_t* > ( static_cast < uintptr_t > ( 32512 ) ) );
	made.icon = LoadIconW ( made.instance, reinterpret_cast < const wchar_t* > ( static_cast < uintptr_t > ( 1 ) ) );
	made.small_icon = LoadImageW ( made.instance, reinterpret_cast < const wchar_t* > ( static_cast < uintptr_t > ( 1 ) ), 1, GetSystemMetrics ( 49 ), GetSystemMetrics ( 50 ), 0 );
	made.name = L"slate_window";

	if ( !RegisterClassExW ( &made ) )
		return false;

	window_now.handle = CreateWindowExW ( 0, made.name, wide_title, win32::style_overlapped_window | win32::style_clip_children, win32::use_default, win32::use_default, width, height, nullptr, nullptr, made.instance, nullptr );

	if ( !window_now.handle )
		return false;

	window_now.input.scale = static_cast < float > ( GetDpiForWindow ( window_now.handle ) ) / 96.0f;

	win32::monitor_info screen;
	int32_t wide = static_cast < int32_t > ( static_cast < float > ( width ) * window_now.input.scale );
	int32_t tall = static_cast < int32_t > ( static_cast < float > ( height ) * window_now.input.scale );

	screen.size = sizeof ( win32::monitor_info );

	if ( GetMonitorInfoW ( MonitorFromWindow ( window_now.handle, win32::monitor_nearest ), &screen ) ) {
		int32_t room_w = screen.work.right - screen.work.left;
		int32_t room_h = screen.work.bottom - screen.work.top;

		wide = wide < room_w - 48 ? wide : room_w - 48;
		tall = tall < room_h - 48 ? tall : room_h - 48;
		SetWindowPos ( window_now.handle, nullptr, screen.work.left + ( room_w - wide ) / 2, screen.work.top + ( room_h - tall ) / 2, wide, tall, win32::position_no_zorder | win32::position_no_activate | win32::position_frame_changed );
	} else {
		SetWindowPos ( window_now.handle, nullptr, 0, 0, wide, tall, win32::position_no_move | win32::position_no_zorder | win32::position_frame_changed );
	}
	GetClientRect ( window_now.handle, &client );
	window_now.input.width = client.right;
	window_now.input.height = client.bottom;
	ShowWindow ( window_now.handle, win32::show_normal );

	return true;
}

bool host::window_read ( window_input& out, bool wait ) {
	win32::message next;

	if ( !window_now.handle )
		return false;

	if ( wait && GetMessageW ( &next, nullptr, 0, 0 ) > 0 ) {
		TranslateMessage ( &next );
		DispatchMessageW ( &next );
	}

	while ( PeekMessageW ( &next, nullptr, 0, 0, win32::peek_remove ) ) {
		TranslateMessage ( &next );
		DispatchMessageW ( &next );
	}

	out = window_now.input;
	window_now.input.pressed = false;
	window_now.input.released = false;
	window_now.input.wheel = 0.0f;
	window_now.input.wheel_across = 0.0f;
	window_now.input.key_count = 0;

	return !out.closed;
}

void host::window_show ( const uint32_t* pixels, int32_t width, int32_t height ) {
	win32::bitmap_header header;

	if ( !window_now.handle || !pixels || width <= 0 || height <= 0 )
		return;

	if ( window_now.flipping && present_show ( window_now.handle, pixels, width, height ) )
		return;

	void* context = GetDC ( window_now.handle );

	header.size = 40;
	header.width = width;
	header.height = -height;
	header.planes = 1;
	header.bits = 32;
	SetDIBitsToDevice ( context, 0, 0, static_cast < uint32_t > ( width ), static_cast < uint32_t > ( height ), 0, 0, 0, static_cast < uint32_t > ( height ), pixels, &header, 0 );
	ReleaseDC ( window_now.handle, context );
}

void host::window_vblank ( ) {
	double began = seconds_now ( );

	if ( window_now.flipping && present_wait ( ) )
		return;

	if ( !window_now.flush_tried ) {
		void* library = LoadLibraryW ( L"dwmapi.dll" );

		window_now.flush_tried = true;
		window_now.flush = library ? reinterpret_cast < int32_t ( * ) ( ) > ( GetProcAddress ( library, "DwmFlush" ) ) : nullptr;
	}

	if ( window_now.flush )
		window_now.flush ( );

	double spent = seconds_now ( ) - began;

	if ( spent < 0.001 )
		sleep_for ( 1.0 / 240.0 - spent );
}

void host::window_wait ( double seconds ) {
	MsgWaitForMultipleObjects ( 0, nullptr, 0, static_cast < uint32_t > ( seconds * 1000.0 + 0.5 ), 0x04FF );
}

void host::window_minimize ( ) {
	if ( window_now.handle )
		ShowWindow ( window_now.handle, win32::show_minimize );
}

void host::window_zoom ( ) {
	if ( window_now.handle )
		ShowWindow ( window_now.handle, IsZoomed ( window_now.handle ) ? win32::show_restore : win32::show_maximize );
}

void host::window_close ( ) {
	present_close ( );

	if ( window_now.handle )
		DestroyWindow ( window_now.handle );

	window_now.handle = nullptr;
	window_now.input.closed = true;
}

bool host::window_matches ( const uint32_t* pixels, int32_t width, int32_t height ) {
	return window_now.handle != nullptr;
}

#elif defined ( __APPLE__ )

int32_t host::window_edge ( int32_t x, int32_t y ) {
	return -1;
}

bool host::window_open ( const char* title, int32_t width, int32_t height ) {
	if ( !cocoa_open ( title, width, height ) )
		return false;

	window_now.handle = &cocoa_now;
	cocoa_size ( window_now.input );

	return true;
}

bool host::window_read ( window_input& out, bool wait ) {
	window_input& input = window_now.input;

	if ( !window_now.handle )
		return false;

	cocoa_pump ( input, wait );
	out = input;
	input.pressed = false;
	input.released = false;
	input.wheel = 0.0f;
	input.wheel_across = 0.0f;
	input.key_count = 0;

	return !out.closed;
}

void host::window_show ( const uint32_t* pixels, int32_t width, int32_t height ) {
	if ( window_now.handle && pixels && width > 0 && height > 0 )
		cocoa_put ( pixels, width, height );
}

void host::window_vblank ( ) {
	sleep_for ( 1.0 / 240.0 );
}

void host::window_wait ( double seconds ) {
	sleep_for ( base::least ( seconds, 0.004 ) );
}

void host::window_minimize ( ) {
	if ( window_now.handle )
		cocoa_send_with ( cocoa_now.window, "miniaturize:", nullptr );
}

void host::window_zoom ( ) {
	if ( !window_now.handle )
		return;

	cocoa_send_with ( cocoa_now.window, "zoom:", nullptr );
	window_now.input.zoomed = cocoa_send_whole ( cocoa_now.window, "isZoomed" ) & 1;
}

void host::window_close ( ) {
	if ( window_now.handle )
		cocoa_close ( );

	window_now.handle = nullptr;
	window_now.input.closed = true;
}

bool host::window_matches ( const uint32_t* pixels, int32_t width, int32_t height ) {
	return window_now.handle != nullptr;
}

#else

int32_t host::window_edge ( int32_t x, int32_t y ) {
	const window_input& input = window_now.input;
	int32_t edge = static_cast < int32_t > ( 6.0f * input.scale );
	bool left = x < edge;
	bool right = x >= input.width - edge;
	bool top = y < edge;
	bool bottom = y >= input.height - edge;

	if ( input.zoomed )
		return -1;

	if ( top && left )
		return 0;

	if ( top && right )
		return 2;

	if ( bottom && right )
		return 4;

	if ( bottom && left )
		return 6;

	if ( top )
		return 1;

	if ( right )
		return 3;

	if ( bottom )
		return 5;

	if ( left )
		return 7;

	return -1;
}

bool host::window_open ( const char* title, int32_t width, int32_t height ) {
	if ( !x11_connect ( ) || !x11_create ( title, width, height ) )
		return false;

	window_now.handle = &x11_now;
	window_now.input.scale = x11_now.scale;
	window_now.input.width = static_cast < int32_t > ( static_cast < float > ( width ) * x11_now.scale );
	window_now.input.height = static_cast < int32_t > ( static_cast < float > ( height ) * x11_now.scale );

	return true;
}

bool host::window_read ( window_input& out, bool wait ) {
	window_input& input = window_now.input;
	uint8_t event [ 32 ];

	if ( !window_now.handle )
		return false;

	if ( !x11_pull ( wait && x11_now.events.empty ( ) ) )
		input.closed = true;

	while ( x11_event ( event ) ) {
		uint8_t kind = event [ 0 ] & 0x7F;
		int32_t x = static_cast < int16_t > ( x11_read16 ( event + 24 ) );
		int32_t y = static_cast < int16_t > ( x11_read16 ( event + 26 ) );

		if ( kind == x11_motion || kind == x11_button_press || kind == x11_button_release ) {
			uint32_t held = x11_read16 ( event + 28 );

			input.held_shift = ( held & 1 ) != 0;
			input.held_ctrl = ( held & 4 ) != 0;
			input.held_alt = ( held & 8 ) != 0;
		}

		if ( kind == x11_motion || kind == x11_enter ) {
			input.x = static_cast < float > ( x );
			input.y = static_cast < float > ( y );
			input.inside = true;
		}

		if ( kind == x11_leave )
			input.inside = false;

		if ( kind == x11_key_press ) {
			uint32_t state = x11_read16 ( event + 28 );
			bool shift = ( state & 1 ) != 0;
			bool caps = ( state & 2 ) != 0;
			bool ctrl = ( state & 4 ) != 0;
			bool alt = ( state & 8 ) != 0;
			uint32_t plain = x11_key_name ( event [ 1 ], false );
			uint32_t name = x11_key_name ( event [ 1 ], shift );
			const uint32_t from [ 11 ] = { 0xFF0D, 0xFF1B, 0xFF08, 0xFFFF, 0xFF09, 0xFF51, 0xFF53, 0xFF52, 0xFF54, 0xFF50, 0xFF57 };
			key code = key::NONE;
			uint32_t letter = 0;

			for ( int32_t i = 0; i < 11; i++ )
				if ( plain == from [ i ] )
					code = static_cast < key > ( i + 1 );

			if ( plain == 0xFF8D )
				code = key::ENTER;

			if ( plain == 0xFF55 || plain == 0xFF56 )
				code = plain == 0xFF55 ? key::PAGE_UP : key::PAGE_DOWN;

			if ( plain >= 'a' && plain <= 'z' )
				code = static_cast < key > ( plain - 32 );

			if ( plain == ' ' || ( plain >= '0' && plain <= '9' ) )
				code = static_cast < key > ( plain );

			if ( plain >= 0xFFBE && plain <= 0xFFC9 )
				code = static_cast < key > ( 112 + plain - 0xFFBE );

			if ( caps && name >= 'a' && name <= 'z' )
				name -= 32;
			else if ( caps && name >= 'A' && name <= 'Z' )
				name += 32;

			if ( !ctrl && !alt && ( ( name >= 0x20 && name <= 0x7E ) || ( name >= 0xA0 && name <= 0xFF ) ) )
				letter = name;

			if ( !ctrl && !alt && name >= 0x01000100 && name <= 0x0110FFFF )
				letter = name - 0x01000000;

			window_push_key ( code, 0, ctrl, shift, alt );
			window_push_key ( key::NONE, letter, false, false, false );
		}

		if ( kind == x11_button_press && event [ 1 ] >= 4 && event [ 1 ] <= 7 ) {
			uint32_t held = x11_read16 ( event + 28 );

			input.wheel_ctrl = ( held & 4 ) != 0;
			input.wheel_shift = ( held & 1 ) != 0;
		}

		if ( kind == x11_button_press && event [ 1 ] == 4 )
			input.wheel += 1.0f;

		if ( kind == x11_button_press && event [ 1 ] == 5 )
			input.wheel -= 1.0f;

		if ( kind == x11_button_press && event [ 1 ] == 6 )
			input.wheel_across -= 1.0f;

		if ( kind == x11_button_press && event [ 1 ] == 7 )
			input.wheel_across += 1.0f;

		if ( kind == x11_button_press && event [ 1 ] == 1 ) {
			int32_t root_x = static_cast < int16_t > ( x11_read16 ( event + 20 ) );
			int32_t root_y = static_cast < int16_t > ( x11_read16 ( event + 22 ) );
			uint32_t time = x11_read32 ( event + 4 );
			int32_t edge = window_edge ( x, y );
			bool caption = window_in ( window_now.drag, x, y );

			for ( int32_t i = 0; caption && i < window_now.hole_count; i++ )
				if ( window_in ( window_now.holes [ i ], x, y ) )
					caption = false;

			input.x = static_cast < float > ( x );
			input.y = static_cast < float > ( y );

			if ( edge >= 0 ) {
				x11_move_resize ( root_x, root_y, edge );
			} else if ( caption && time - x11_now.last_press < 400 ) {
				window_zoom ( );
				x11_now.last_press = 0;
			} else if ( caption ) {
				x11_now.last_press = time;
				x11_move_resize ( root_x, root_y, 8 );
			} else {
				input.down = true;
				input.pressed = true;
			}
		}

		if ( kind == x11_button_release && event [ 1 ] == 1 && input.down ) {
			input.down = false;
			input.released = true;
		}

		if ( kind == x11_configure ) {
			input.width = static_cast < int32_t > ( x11_read16 ( event + 20 ) );
			input.height = static_cast < int32_t > ( x11_read16 ( event + 22 ) );
		}

		if ( kind == x11_client_message && x11_read32 ( event + 12 ) == x11_now.names.delete_window )
			input.closed = true;
	}

	out = input;
	input.pressed = false;
	input.released = false;
	input.wheel = 0.0f;
	input.wheel_across = 0.0f;
	input.key_count = 0;

	return !out.closed;
}

void host::window_show ( const uint32_t* pixels, int32_t width, int32_t height ) {
	if ( window_now.handle && pixels && width > 0 && height > 0 )
		x11_put ( pixels, width, height );
}

void host::window_vblank ( ) {
	sleep_for ( 1.0 / 240.0 );
}

void host::window_wait ( double seconds ) {
	sleep_for ( base::least ( seconds, 0.004 ) );
}

void host::window_minimize ( ) {
	if ( window_now.handle )
		x11_message ( x11_now.names.change_state, 3, 0, 0, 0, 0 );
}

void host::window_zoom ( ) {
	if ( !window_now.handle )
		return;

	x11_message ( x11_now.names.state, 2, x11_now.names.tall, x11_now.names.wide, 1, 0 );
	window_now.input.zoomed = !window_now.input.zoomed;
}

void host::window_close ( ) {
	if ( window_now.handle )
		x11_close ( );

	window_now.handle = nullptr;
	window_now.input.closed = true;
}

bool host::window_matches ( const uint32_t* pixels, int32_t width, int32_t height ) {
	const int32_t spots [ 5 ] [ 2 ] = { { 20, 20 }, { width / 2, height / 2 }, { width - 30, 20 }, { 40, height - 12 }, { width / 3, height / 4 } };

	if ( !window_now.handle )
		return false;

	for ( int32_t i = 0; i < 5; i++ ) {
		uint32_t seen = 0;

		if ( !x11_peek ( spots [ i ] [ 0 ], spots [ i ] [ 1 ], seen ) )
			return false;

		if ( ( seen & 0xFFFFFFu ) != ( pixels [ spots [ i ] [ 1 ] * width + spots [ i ] [ 0 ] ] & 0xFFFFFFu ) )
			return false;
	}

	return true;
}

#endif