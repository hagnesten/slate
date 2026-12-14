#pragma once

#include "base/types/types.h"

#if defined ( _WIN32 )

namespace win32 {
	using window_proc_type = intptr_t ( * ) ( void* window, uint32_t message, uintptr_t wide, intptr_t extra );

	struct point {
		int32_t x = 0;
		int32_t y = 0;
	};

	struct box {
		int32_t left = 0;
		int32_t top = 0;
		int32_t right = 0;
		int32_t bottom = 0;
	};

	struct window_class {
		uint32_t size = 0;
		uint32_t style = 0;
		window_proc_type proc = nullptr;
		int32_t class_extra = 0;
		int32_t window_extra = 0;
		void* instance = nullptr;
		void* icon = nullptr;
		void* cursor = nullptr;
		void* background = nullptr;
		const wchar_t* menu = nullptr;
		const wchar_t* name = nullptr;
		void* small_icon = nullptr;
	};

	struct message {
		void* window = nullptr;
		uint32_t kind = 0;
		uintptr_t wide = 0;
		intptr_t extra = 0;
		uint32_t time = 0;
		point where;
		uint32_t reserved = 0;
	};

	struct monitor_info {
		uint32_t size = 0;
		box whole;
		box work;
		uint32_t flags = 0;
	};

	struct min_max {
		point reserved;
		point max_size;
		point max_position;
		point min_track;
		point max_track;
	};

	struct mouse_track {
		uint32_t size = 0;
		uint32_t flags = 0;
		void* window = nullptr;
		uint32_t hover_time = 0;
	};

	struct bitmap_header {
		uint32_t size = 0;
		int32_t width = 0;
		int32_t height = 0;
		uint16_t planes = 0;
		uint16_t bits = 0;
		uint32_t compression = 0;
		uint32_t image_size = 0;
		int32_t x_per_meter = 0;
		int32_t y_per_meter = 0;
		uint32_t colors_used = 0;
		uint32_t colors_important = 0;
		uint32_t palette [ 4 ] = { };
	};

	constexpr uint32_t style_overlapped_window = 0x00CF0000u;
	constexpr uint32_t style_clip_children = 0x02000000u;
	constexpr uint32_t class_redraw = 3;
	constexpr int32_t use_default = static_cast < int32_t > ( 0x80000000u );
	constexpr int32_t show_normal = 1;
	constexpr int32_t show_minimize = 6;
	constexpr int32_t show_maximize = 3;
	constexpr int32_t show_restore = 9;
	constexpr uint32_t peek_remove = 1;
	constexpr uint32_t position_no_zorder = 0x0004;
	constexpr uint32_t position_no_activate = 0x0010;
	constexpr uint32_t position_frame_changed = 0x0020;
	constexpr uint32_t position_no_move = 0x0002;
	constexpr uint32_t position_no_size = 0x0001;
	constexpr uint32_t monitor_nearest = 2;
	constexpr uint32_t track_leave = 2;
	constexpr uint32_t message_size = 0x0005;
	constexpr uint32_t message_paint = 0x000F;
	constexpr uint32_t message_close = 0x0010;
	constexpr uint32_t message_erase = 0x0014;
	constexpr uint32_t message_activate = 0x0006;
	constexpr uint32_t message_min_max = 0x0024;
	constexpr uint32_t message_frame_size = 0x0083;
	constexpr uint32_t message_frame_hit = 0x0084;
	constexpr uint32_t message_key_down = 0x0100;
	constexpr uint32_t message_key_up = 0x0101;
	constexpr uint32_t message_letter = 0x0102;
	constexpr uint32_t message_system_key_down = 0x0104;
	constexpr uint32_t message_move = 0x0200;
	constexpr uint32_t message_left_down = 0x0201;
	constexpr uint32_t message_left_up = 0x0202;
	constexpr uint32_t message_wheel = 0x020A;
	constexpr uint32_t message_wheel_across = 0x020E;
	constexpr uint32_t message_leave = 0x02A3;
	constexpr uint32_t message_scale = 0x02E0;
	constexpr uint32_t message_wake = 0x0400;
	constexpr intptr_t hit_client = 1;
	constexpr intptr_t hit_caption = 2;
	constexpr intptr_t hit_left = 10;
	constexpr intptr_t hit_right = 11;
	constexpr intptr_t hit_top = 12;
	constexpr intptr_t hit_top_left = 13;
	constexpr intptr_t hit_top_right = 14;
	constexpr intptr_t hit_bottom = 15;
	constexpr intptr_t hit_bottom_left = 16;
	constexpr intptr_t hit_bottom_right = 17;
}

extern "C" {
	__declspec ( dllimport ) void* GetModuleHandleW ( const wchar_t* name );
	__declspec ( dllimport ) uint16_t RegisterClassExW ( const win32::window_class* made );
	__declspec ( dllimport ) void* CreateWindowExW ( uint32_t extended, const wchar_t* class_name, const wchar_t* title, uint32_t style, int32_t x, int32_t y, int32_t width, int32_t height, void* parent, void* menu, void* instance, void* extra );
	__declspec ( dllimport ) intptr_t DefWindowProcW ( void* window, uint32_t message, uintptr_t wide, intptr_t extra );
	__declspec ( dllimport ) int32_t DestroyWindow ( void* window );
	__declspec ( dllimport ) int32_t ShowWindow ( void* window, int32_t how );
	__declspec ( dllimport ) int32_t PeekMessageW ( win32::message* out, void* window, uint32_t first, uint32_t last, uint32_t remove );
	__declspec ( dllimport ) int32_t GetMessageW ( win32::message* out, void* window, uint32_t first, uint32_t last );
	__declspec ( dllimport ) int32_t TranslateMessage ( const win32::message* from );
	__declspec ( dllimport ) intptr_t DispatchMessageW ( const win32::message* from );
	__declspec ( dllimport ) int32_t PostMessageW ( void* window, uint32_t message, uintptr_t wide, intptr_t extra );
	__declspec ( dllimport ) int32_t GetClientRect ( void* window, win32::box* out );
	__declspec ( dllimport ) int32_t GetWindowRect ( void* window, win32::box* out );
	__declspec ( dllimport ) int32_t SetWindowPos ( void* window, void* after, int32_t x, int32_t y, int32_t width, int32_t height, uint32_t flags );
	__declspec ( dllimport ) int32_t IsZoomed ( void* window );
	__declspec ( dllimport ) int32_t IsIconic ( void* window );
	__declspec ( dllimport ) void* GetDC ( void* window );
	__declspec ( dllimport ) int32_t ReleaseDC ( void* window, void* context );
	__declspec ( dllimport ) int32_t ValidateRect ( void* window, const win32::box* area );
	__declspec ( dllimport ) void* LoadCursorW ( void* instance, const wchar_t* name );

	__declspec ( dllimport ) void* LoadIconW ( void* instance, const wchar_t* name );

	__declspec ( dllimport ) uint32_t MsgWaitForMultipleObjects ( uint32_t count, void* const* handles, int32_t all, uint32_t milliseconds, uint32_t wake );

	__declspec ( dllimport ) void* LoadImageW ( void* instance, const wchar_t* name, uint32_t kind, int32_t width, int32_t height, uint32_t flags );
	__declspec ( dllimport ) void* SetCapture ( void* window );
	__declspec ( dllimport ) int32_t ReleaseCapture ( );
	__declspec ( dllimport ) int32_t ScreenToClient ( void* window, win32::point* where );
	__declspec ( dllimport ) void* MonitorFromWindow ( void* window, uint32_t flags );
	__declspec ( dllimport ) int32_t GetMonitorInfoW ( void* monitor, win32::monitor_info* out );
	__declspec ( dllimport ) uint32_t GetDpiForWindow ( void* window );
	__declspec ( dllimport ) int16_t GetKeyState ( int32_t virtual_key );
	__declspec ( dllimport ) int32_t TrackMouseEvent ( win32::mouse_track* track );
	__declspec ( dllimport ) void* CreateCompatibleDC ( void* context );
	__declspec ( dllimport ) void* CreateDIBSection ( void* context, const win32::bitmap_header* header, uint32_t usage, void** bits, void* section, uint32_t offset );
	__declspec ( dllimport ) void* SelectObject ( void* context, void* object );
	__declspec ( dllimport ) int32_t BitBlt ( void* to, int32_t x, int32_t y, int32_t width, int32_t height, void* from, int32_t from_x, int32_t from_y, uint32_t operation );
	__declspec ( dllimport ) int32_t DeleteObject ( void* object );
	__declspec ( dllimport ) int32_t DeleteDC ( void* context );
	__declspec ( dllimport ) int32_t GetSystemMetrics ( int32_t which );
	__declspec ( dllimport ) int32_t SetDIBitsToDevice ( void* context, int32_t x, int32_t y, uint32_t width, uint32_t height, int32_t from_x, int32_t from_y, uint32_t first_line, uint32_t lines, const void* pixels, const win32::bitmap_header* header, uint32_t usage );
	__declspec ( dllimport ) int32_t OpenClipboard ( void* owner );
	__declspec ( dllimport ) int32_t CloseClipboard ( );
	__declspec ( dllimport ) int32_t EmptyClipboard ( );
	__declspec ( dllimport ) void* GetClipboardData ( uint32_t format );
	__declspec ( dllimport ) void* SetClipboardData ( uint32_t format, void* data );
	__declspec ( dllimport ) void* GlobalAlloc ( uint32_t flags, size_t bytes );
	__declspec ( dllimport ) void* GlobalLock ( void* memory );
	__declspec ( dllimport ) int32_t GlobalUnlock ( void* memory );
	__declspec ( dllimport ) void* GlobalFree ( void* memory );
}

#endif