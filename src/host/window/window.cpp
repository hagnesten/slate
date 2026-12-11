#include "host/window/window.h"
#include "host/win32/win32.h"
#include "host/win32_desktop/win32_desktop.h"
#include "base/strings/strings.h"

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

	return !out.closed;
}

void host::window_show ( const uint32_t* pixels, int32_t width, int32_t height ) {
	win32::bitmap_header header;

	if ( !window_now.handle || !pixels || width <= 0 || height <= 0 )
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

void host::window_minimize ( ) {
	if ( window_now.handle )
		ShowWindow ( window_now.handle, win32::show_minimize );
}

void host::window_zoom ( ) {
	if ( window_now.handle )
		ShowWindow ( window_now.handle, IsZoomed ( window_now.handle ) ? win32::show_restore : win32::show_maximize );
}

void host::window_close ( ) {
	if ( window_now.handle )
		DestroyWindow ( window_now.handle );

	window_now.handle = nullptr;
	window_now.input.closed = true;
}

#else

bool host::window_open ( const char* title, int32_t width, int32_t height ) {
	return false;
}

bool host::window_read ( window_input& out, bool wait ) {
	out = window_now.input;

	return false;
}

void host::window_show ( const uint32_t* pixels, int32_t width, int32_t height ) {
}

void host::window_minimize ( ) {
}

void host::window_zoom ( ) {
}

void host::window_close ( ) {
}

#endif