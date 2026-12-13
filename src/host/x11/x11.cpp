#include "host/x11/x11.h"

#if !defined ( _WIN32 )

#include "host/syscalls/syscalls.h"
#include "host/environment/environment.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/memory/memory.h"
#include "base/math/math.h"

host::x11_state host::x11_now;

void host::x11_u8 ( base::list < uint8_t >& out, uint32_t value ) {
	out.push ( static_cast < uint8_t > ( value ) );
}

void host::x11_u16 ( base::list < uint8_t >& out, uint32_t value ) {
	out.push ( static_cast < uint8_t > ( value ) );
	out.push ( static_cast < uint8_t > ( value >> 8 ) );
}

void host::x11_u32 ( base::list < uint8_t >& out, uint32_t value ) {
	x11_u16 ( out, value );
	x11_u16 ( out, value >> 16 );
}

void host::x11_text ( base::list < uint8_t >& out, const char* text, int32_t size ) {
	for ( int32_t i = 0; i < size; i++ )
		out.push ( static_cast < uint8_t > ( text [ i ] ) );

	while ( out.count ( ) % 4 )
		out.push ( 0 );
}

uint32_t host::x11_read16 ( const uint8_t* from ) {
	return static_cast < uint32_t > ( from [ 0 ] ) | ( static_cast < uint32_t > ( from [ 1 ] ) << 8 );
}

uint32_t host::x11_read32 ( const uint8_t* from ) {
	return x11_read16 ( from ) | ( x11_read16 ( from + 2 ) << 16 );
}

bool host::x11_send ( const void* data, int64_t size ) {
	int64_t at = 0;

	while ( at < size ) {
		long put = system_call ( call_write, x11_now.link, reinterpret_cast < long > ( static_cast < const uint8_t* > ( data ) + at ), static_cast < long > ( size - at ) );

		if ( put == -4 || put == -11 )
			continue;

		if ( put <= 0 )
			return false;

		at += put;
	}

	return true;
}

bool host::x11_take ( uint8_t* out, int64_t size ) {
	int64_t at = 0;

	while ( at < size ) {
		long got = system_call ( call_read, x11_now.link, reinterpret_cast < long > ( out + at ), static_cast < long > ( size - at ) );

		if ( got == -4 )
			continue;

		if ( got <= 0 )
			return false;

		at += got;
	}

	return true;
}

bool host::x11_pull ( bool block ) {
	if ( x11_now.link < 0 )
		return false;

	if ( x11_now.inbox_at > 0 ) {
		int32_t left = x11_now.inbox.count ( ) - x11_now.inbox_at;

		if ( left > 0 )
			memmove ( x11_now.inbox.data ( ), x11_now.inbox.data ( ) + x11_now.inbox_at, static_cast < size_t > ( left ) );

		x11_now.inbox.resize ( left );
		x11_now.inbox_at = 0;
	}

	for ( ;; ) {
		x11_wait wait;
		long none [ 2 ] = { 0, 0 };

		wait.file = static_cast < int32_t > ( x11_now.link );
		wait.wanted = 1;

		long ready = system_call ( call_wait, reinterpret_cast < long > ( &wait ), 1, block ? 0 : reinterpret_cast < long > ( none ), 0, 8 );

		if ( ready == -4 )
			continue;

		if ( ready <= 0 )
			return ready == 0;

		int32_t before = x11_now.inbox.count ( );

		x11_now.inbox.resize ( before + 65536 );

		long got = system_call ( call_read, x11_now.link, reinterpret_cast < long > ( x11_now.inbox.data ( ) + before ), 65536 );

		x11_now.inbox.resize ( before + static_cast < int32_t > ( got > 0 ? got : 0 ) );

		if ( got <= 0 )
			return false;

		block = false;
	}
}

bool host::x11_reply ( base::list < uint8_t >& out ) {
	for ( ;; ) {
		int32_t left = x11_now.inbox.count ( ) - x11_now.inbox_at;
		const uint8_t* head = x11_now.inbox.data ( ) + x11_now.inbox_at;

		if ( left >= 32 && head [ 0 ] == 0 ) {
			x11_now.inbox_at += 32;

			return false;
		}

		if ( left >= 32 && head [ 0 ] != 1 ) {
			for ( int32_t i = 0; i < 32; i++ )
				x11_now.events.push ( head [ i ] );

			x11_now.inbox_at += 32;

			continue;
		}

		if ( left >= 32 ) {
			int32_t total = 32 + static_cast < int32_t > ( x11_read32 ( head + 4 ) ) * 4;

			if ( left >= total ) {
				out.resize ( total );
				base::copy ( out.data ( ), head, static_cast < size_t > ( total ) );
				x11_now.inbox_at += total;

				return true;
			}
		}

		if ( !x11_pull ( true ) )
			return false;
	}
}

bool host::x11_event ( uint8_t* out ) {
	if ( x11_now.events_at < x11_now.events.count ( ) ) {
		base::copy ( out, x11_now.events.data ( ) + x11_now.events_at, 32 );
		x11_now.events_at += 32;

		if ( x11_now.events_at >= x11_now.events.count ( ) ) {
			x11_now.events.clear ( );
			x11_now.events_at = 0;
		}

		return true;
	}

	for ( ;; ) {
		int32_t left = x11_now.inbox.count ( ) - x11_now.inbox_at;
		const uint8_t* head = x11_now.inbox.data ( ) + x11_now.inbox_at;

		if ( left < 32 )
			return false;

		if ( head [ 0 ] == 1 ) {
			int32_t total = 32 + static_cast < int32_t > ( x11_read32 ( head + 4 ) ) * 4;

			if ( left < total )
				return false;

			x11_now.inbox_at += total;

			continue;
		}

		x11_now.inbox_at += 32;

		if ( head [ 0 ] == 0 )
			continue;

		base::copy ( out, head, 32 );

		return true;
	}
}

bool host::x11_cookie ( int32_t display, base::list < uint8_t >& out ) {
	char path [ 512 ];
	base::list < uint8_t > file;
	base::writer wanted;

	if ( !environment_read ( "XAUTHORITY", path, 512 ) ) {
		base::writer made;

		if ( !environment_read ( "HOME", path, 480 ) )
			return false;

		made.add ( path ).add ( "/.Xauthority" );
		base::copy ( path, made.get ( ), static_cast < size_t > ( made.size ( ) + 1 ) );
	}

	if ( !read_file ( path, file ) )
		return false;

	wanted.number ( display );

	int32_t at = 0;

	while ( at + 2 <= file.count ( ) ) {
		int32_t starts [ 4 ] = { };
		int32_t sizes [ 4 ] = { };

		at += 2;

		for ( int32_t part = 0; part < 4; part++ ) {
			if ( at + 2 > file.count ( ) )
				return false;

			sizes [ part ] = ( file [ at ] << 8 ) | file [ at + 1 ];
			starts [ part ] = at + 2;
			at += 2 + sizes [ part ];

			if ( at > file.count ( ) )
				return false;
		}

		bool number_fits = sizes [ 1 ] == 0 || ( sizes [ 1 ] == wanted.size ( ) && base::same ( file.data ( ) + starts [ 1 ], wanted.get ( ), static_cast < size_t > ( sizes [ 1 ] ) ) );
		bool name_fits = sizes [ 2 ] == 18 && base::same ( file.data ( ) + starts [ 2 ], "MIT-MAGIC-COOKIE-1", 18 );

		if ( number_fits && name_fits ) {
			out.resize ( sizes [ 3 ] );
			base::copy ( out.data ( ), file.data ( ) + starts [ 3 ], static_cast < size_t > ( sizes [ 3 ] ) );

			return true;
		}
	}

	return false;
}

bool host::x11_handshake ( int32_t display, bool with_cookie ) {
	x11_address address;
	base::writer path;
	base::list < uint8_t > hello;
	base::list < uint8_t > cookie;
	base::list < uint8_t > body;
	uint8_t head [ 8 ] = { };

	if ( with_cookie && !x11_cookie ( display, cookie ) )
		return false;

	path.add ( "/tmp/.X11-unix/X" ).number ( display );
	base::copy ( address.path, path.get ( ), static_cast < size_t > ( path.size ( ) + 1 ) );
	x11_now.link = system_call ( call_socket, 1, 1, 0 );

	if ( x11_now.link < 0 )
		return false;

	if ( system_call ( call_connect, x11_now.link, reinterpret_cast < long > ( &address ), 2 + path.size ( ) + 1 ) < 0 ) {
		x11_close ( );

		return false;
	}

	x11_u8 ( hello, 'l' );
	x11_u8 ( hello, 0 );
	x11_u16 ( hello, 11 );
	x11_u16 ( hello, 0 );
	x11_u16 ( hello, with_cookie ? 18 : 0 );
	x11_u16 ( hello, static_cast < uint32_t > ( cookie.count ( ) ) );
	x11_u16 ( hello, 0 );

	if ( with_cookie ) {
		x11_text ( hello, "MIT-MAGIC-COOKIE-1", 18 );
		x11_text ( hello, reinterpret_cast < const char* > ( cookie.data ( ) ), cookie.count ( ) );
	}

	if ( !x11_send ( hello.data ( ), hello.count ( ) ) || !x11_take ( head, 8 ) ) {
		x11_close ( );

		return false;
	}

	body.resize ( static_cast < int32_t > ( x11_read16 ( head + 6 ) ) * 4 );

	if ( !x11_take ( body.data ( ), body.count ( ) ) || head [ 0 ] != 1 || body.count ( ) < 32 ) {
		x11_close ( );

		return false;
	}

	int32_t vendor = static_cast < int32_t > ( x11_read16 ( body.data ( ) + 16 ) );
	int32_t formats = body [ 21 ];
	int32_t screen = 32 + ( ( vendor + 3 ) & ~3 ) + formats * 8;

	if ( body [ 20 ] < 1 || screen + 40 > body.count ( ) ) {
		x11_close ( );

		return false;
	}

	x11_now.id_base = x11_read32 ( body.data ( ) + 4 );
	x11_now.id_next = 1;
	x11_now.request_room = static_cast < int32_t > ( x11_read16 ( body.data ( ) + 18 ) ) * 4;
	x11_now.key_first = body [ 26 ];
	x11_now.key_last = body [ 27 ];
	x11_now.root = x11_read32 ( body.data ( ) + screen );
	x11_now.depth = body [ screen + 38 ];

	return true;
}

bool host::x11_connect ( ) {
	char display [ 128 ];
	int64_t number = 0;

	if ( !environment_read ( "DISPLAY", display, 128 ) )
		return false;

	int32_t colon = base::find ( display, ":" );

	if ( colon < 0 )
		return false;

	char digits [ 16 ] = { };

	for ( int32_t i = 0; i < 15 && display [ colon + 1 + i ] >= '0' && display [ colon + 1 + i ] <= '9'; i++ )
		digits [ i ] = display [ colon + 1 + i ];

	if ( !base::parse_whole ( digits, number ) )
		return false;

	return x11_handshake ( static_cast < int32_t > ( number ), false ) || x11_handshake ( static_cast < int32_t > ( number ), true );
}

uint32_t host::x11_name ( const char* text ) {
	base::list < uint8_t > ask;
	base::list < uint8_t > answer;
	int32_t size = base::length ( text );

	x11_u8 ( ask, 16 );
	x11_u8 ( ask, 0 );
	x11_u16 ( ask, static_cast < uint32_t > ( 2 + ( size + 3 ) / 4 ) );
	x11_u16 ( ask, static_cast < uint32_t > ( size ) );
	x11_u16 ( ask, 0 );
	x11_text ( ask, text, size );

	if ( !x11_send ( ask.data ( ), ask.count ( ) ) || !x11_reply ( answer ) )
		return 0;

	return x11_read32 ( answer.data ( ) + 8 );
}

void host::x11_property ( uint32_t property, uint32_t type, int32_t format, const void* data, int32_t count ) {
	base::list < uint8_t > ask;
	int32_t bytes = count * ( format / 8 );

	x11_u8 ( ask, 18 );
	x11_u8 ( ask, 0 );
	x11_u16 ( ask, static_cast < uint32_t > ( 6 + ( bytes + 3 ) / 4 ) );
	x11_u32 ( ask, x11_now.window );
	x11_u32 ( ask, property );
	x11_u32 ( ask, type );
	x11_u8 ( ask, static_cast < uint32_t > ( format ) );
	x11_u8 ( ask, 0 );
	x11_u16 ( ask, 0 );
	x11_u32 ( ask, static_cast < uint32_t > ( count ) );
	x11_text ( ask, static_cast < const char* > ( data ), bytes );
	x11_send ( ask.data ( ), ask.count ( ) );
}

void host::x11_keys ( ) {
	base::list < uint8_t > ask;
	base::list < uint8_t > answer;
	int32_t count = x11_now.key_last - x11_now.key_first + 1;

	x11_u8 ( ask, 101 );
	x11_u8 ( ask, 0 );
	x11_u16 ( ask, 2 );
	x11_u8 ( ask, static_cast < uint32_t > ( x11_now.key_first ) );
	x11_u8 ( ask, static_cast < uint32_t > ( count ) );
	x11_u16 ( ask, 0 );

	if ( count <= 0 || !x11_send ( ask.data ( ), ask.count ( ) ) || !x11_reply ( answer ) )
		return;

	x11_now.key_levels = answer [ 1 ];

	int32_t names = ( answer.count ( ) - 32 ) / 4;

	x11_now.key_names.resize ( names );

	for ( int32_t i = 0; i < names; i++ )
		x11_now.key_names [ i ] = x11_read32 ( answer.data ( ) + 32 + i * 4 );
}

uint32_t host::x11_key_name ( int32_t code, bool shifted ) {
	int32_t at = ( code - x11_now.key_first ) * x11_now.key_levels;

	if ( x11_now.key_levels <= 0 || code < x11_now.key_first || at + x11_now.key_levels > x11_now.key_names.count ( ) )
		return 0;

	uint32_t plain = x11_now.key_names [ at ];
	uint32_t upper = x11_now.key_levels > 1 ? x11_now.key_names [ at + 1 ] : 0;

	if ( shifted && upper )
		return upper;

	if ( shifted && plain >= 'a' && plain <= 'z' )
		return plain - 32;

	return plain;
}

float host::x11_scale ( ) {
	base::list < uint8_t > ask;
	base::list < uint8_t > answer;
	double dots = 96.0;

	x11_u8 ( ask, 20 );
	x11_u8 ( ask, 0 );
	x11_u16 ( ask, 6 );
	x11_u32 ( ask, x11_now.root );
	x11_u32 ( ask, 23 );
	x11_u32 ( ask, 31 );
	x11_u32 ( ask, 0 );
	x11_u32 ( ask, 16384 );

	if ( !x11_send ( ask.data ( ), ask.count ( ) ) || !x11_reply ( answer ) )
		return 1.0f;

	answer.push ( 0 );

	const char* text = reinterpret_cast < const char* > ( answer.data ( ) ) + 32;
	int32_t found = base::find ( text, "Xft.dpi:" );

	if ( found >= 0 )
		base::parse_number ( base::skip_blank ( text + found + 8 ), dots );

	return base::clamp ( static_cast < float > ( dots ) / 96.0f, 1.0f, 3.0f );
}

bool host::x11_create ( const char* title, int32_t width, int32_t height ) {
	base::list < uint8_t > ask;
	uint32_t frame_hints [ 5 ] = { 2, 0, 0, 0, 0 };
	uint32_t size_hints [ 18 ] = { };
	int32_t title_size = base::length ( title );

	x11_now.scale = x11_scale ( );
	x11_keys ( );
	x11_now.window = x11_now.id_base | x11_now.id_next++;
	x11_now.pen = x11_now.id_base | x11_now.id_next++;
	x11_u8 ( ask, 1 );
	x11_u8 ( ask, 0 );
	x11_u16 ( ask, 10 );
	x11_u32 ( ask, x11_now.window );
	x11_u32 ( ask, x11_now.root );
	x11_u16 ( ask, 80 );
	x11_u16 ( ask, 60 );
	x11_u16 ( ask, static_cast < uint32_t > ( static_cast < float > ( width ) * x11_now.scale ) );
	x11_u16 ( ask, static_cast < uint32_t > ( static_cast < float > ( height ) * x11_now.scale ) );
	x11_u16 ( ask, 0 );
	x11_u16 ( ask, 1 );
	x11_u32 ( ask, 0 );
	x11_u32 ( ask, 0x802 );
	x11_u32 ( ask, 0x121416 );
	x11_u32 ( ask, 0x2807F );
	x11_u8 ( ask, 55 );
	x11_u8 ( ask, 0 );
	x11_u16 ( ask, 4 );
	x11_u32 ( ask, x11_now.pen );
	x11_u32 ( ask, x11_now.window );
	x11_u32 ( ask, 0 );

	if ( !x11_send ( ask.data ( ), ask.count ( ) ) )
		return false;

	x11_now.names.protocols = x11_name ( "WM_PROTOCOLS" );
	x11_now.names.delete_window = x11_name ( "WM_DELETE_WINDOW" );
	x11_now.names.frame_hints = x11_name ( "_MOTIF_WM_HINTS" );
	x11_now.names.title = x11_name ( "_NET_WM_NAME" );
	x11_now.names.utf8 = x11_name ( "UTF8_STRING" );
	x11_now.names.state = x11_name ( "_NET_WM_STATE" );
	x11_now.names.tall = x11_name ( "_NET_WM_STATE_MAXIMIZED_VERT" );
	x11_now.names.wide = x11_name ( "_NET_WM_STATE_MAXIMIZED_HORZ" );
	x11_now.names.move_resize = x11_name ( "_NET_WM_MOVERESIZE" );
	x11_now.names.change_state = x11_name ( "WM_CHANGE_STATE" );

	if ( !x11_now.names.protocols || !x11_now.names.delete_window )
		return false;

	size_hints [ 0 ] = 16;
	size_hints [ 5 ] = static_cast < uint32_t > ( 960.0f * x11_now.scale );
	size_hints [ 6 ] = static_cast < uint32_t > ( 600.0f * x11_now.scale );
	x11_property ( 39, 31, 8, title, title_size );
	x11_property ( x11_now.names.title, x11_now.names.utf8, 8, title, title_size );
	x11_property ( 67, 31, 8, "slate\0Slate", 12 );
	x11_property ( x11_now.names.protocols, 4, 32, &x11_now.names.delete_window, 1 );
	x11_property ( x11_now.names.frame_hints, x11_now.names.frame_hints, 32, frame_hints, 5 );
	x11_property ( 40, 41, 32, size_hints, 18 );
	ask.clear ( );
	x11_u8 ( ask, 8 );
	x11_u8 ( ask, 0 );
	x11_u16 ( ask, 2 );
	x11_u32 ( ask, x11_now.window );

	return x11_send ( ask.data ( ), ask.count ( ) );
}

void host::x11_message ( uint32_t type, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e ) {
	base::list < uint8_t > ask;

	x11_u8 ( ask, 25 );
	x11_u8 ( ask, 0 );
	x11_u16 ( ask, 11 );
	x11_u32 ( ask, x11_now.root );
	x11_u32 ( ask, 0x180000 );
	x11_u8 ( ask, x11_client_message );
	x11_u8 ( ask, 32 );
	x11_u16 ( ask, 0 );
	x11_u32 ( ask, x11_now.window );
	x11_u32 ( ask, type );
	x11_u32 ( ask, a );
	x11_u32 ( ask, b );
	x11_u32 ( ask, c );
	x11_u32 ( ask, d );
	x11_u32 ( ask, e );
	x11_send ( ask.data ( ), ask.count ( ) );
}

void host::x11_move_resize ( int32_t root_x, int32_t root_y, int32_t direction ) {
	base::list < uint8_t > ask;

	x11_u8 ( ask, 27 );
	x11_u8 ( ask, 0 );
	x11_u16 ( ask, 2 );
	x11_u32 ( ask, 0 );
	x11_send ( ask.data ( ), ask.count ( ) );
	x11_message ( x11_now.names.move_resize, static_cast < uint32_t > ( root_x ), static_cast < uint32_t > ( root_y ), static_cast < uint32_t > ( direction ), 1, 1 );
}

void host::x11_put ( const uint32_t* pixels, int32_t width, int32_t height ) {
	int32_t rows_each = base::most ( ( x11_now.request_room - 24 ) / ( width * 4 ), 1 );

	for ( int32_t row = 0; row < height; row += rows_each ) {
		base::list < uint8_t > ask;
		int32_t rows = base::least ( rows_each, height - row );
		int32_t bytes = rows * width * 4;

		x11_u8 ( ask, 72 );
		x11_u8 ( ask, 2 );
		x11_u16 ( ask, static_cast < uint32_t > ( 6 + bytes / 4 ) );
		x11_u32 ( ask, x11_now.window );
		x11_u32 ( ask, x11_now.pen );
		x11_u16 ( ask, static_cast < uint32_t > ( width ) );
		x11_u16 ( ask, static_cast < uint32_t > ( rows ) );
		x11_u16 ( ask, 0 );
		x11_u16 ( ask, static_cast < uint32_t > ( row ) );
		x11_u8 ( ask, 0 );
		x11_u8 ( ask, x11_now.depth );
		x11_u16 ( ask, 0 );

		if ( !x11_send ( ask.data ( ), ask.count ( ) ) || !x11_send ( pixels + row * width, bytes ) )
			return;
	}
}

bool host::x11_peek ( int32_t x, int32_t y, uint32_t& out ) {
	base::list < uint8_t > ask;
	base::list < uint8_t > answer;

	x11_u8 ( ask, 73 );
	x11_u8 ( ask, 2 );
	x11_u16 ( ask, 5 );
	x11_u32 ( ask, x11_now.window );
	x11_u16 ( ask, static_cast < uint32_t > ( x ) );
	x11_u16 ( ask, static_cast < uint32_t > ( y ) );
	x11_u16 ( ask, 1 );
	x11_u16 ( ask, 1 );
	x11_u32 ( ask, 0xFFFFFFFFu );

	if ( !x11_send ( ask.data ( ), ask.count ( ) ) || !x11_reply ( answer ) || answer.count ( ) < 36 )
		return false;

	out = 0xFF000000u | ( x11_read32 ( answer.data ( ) + 32 ) & 0xFFFFFFu );

	return true;
}

bool host::x11_grab ( uint32_t drawable, int32_t& width, int32_t& height, base::list < uint8_t >& rgba ) {
	base::list < uint8_t > ask;
	base::list < uint8_t > answer;

	x11_u8 ( ask, 14 );
	x11_u8 ( ask, 0 );
	x11_u16 ( ask, 2 );
	x11_u32 ( ask, drawable );

	if ( !x11_send ( ask.data ( ), ask.count ( ) ) || !x11_reply ( answer ) || answer.count ( ) < 24 )
		return false;

	width = static_cast < int32_t > ( x11_read16 ( answer.data ( ) + 16 ) );
	height = static_cast < int32_t > ( x11_read16 ( answer.data ( ) + 18 ) );

	if ( width < 1 || height < 1 )
		return false;

	rgba.resize ( width * height * 4 );

	int32_t strip = base::most ( 1, 1048576 / ( width * 4 ) );

	for ( int32_t top = 0; top < height; top += strip ) {
		int32_t rows = base::least ( strip, height - top );

		ask.clear ( );
		answer.clear ( );
		x11_u8 ( ask, 73 );
		x11_u8 ( ask, 2 );
		x11_u16 ( ask, 5 );
		x11_u32 ( ask, drawable );
		x11_u16 ( ask, 0 );
		x11_u16 ( ask, static_cast < uint32_t > ( top ) );
		x11_u16 ( ask, static_cast < uint32_t > ( width ) );
		x11_u16 ( ask, static_cast < uint32_t > ( rows ) );
		x11_u32 ( ask, 0xFFFFFFFFu );

		if ( !x11_send ( ask.data ( ), ask.count ( ) ) || !x11_reply ( answer ) || answer.count ( ) < 32 + width * rows * 4 )
			return false;

		for ( int32_t i = 0; i < width * rows; i++ ) {
			const uint8_t* pixel = answer.data ( ) + 32 + i * 4;
			uint8_t* put = rgba.data ( ) + ( top * width + i ) * 4;

			put [ 0 ] = pixel [ 2 ];
			put [ 1 ] = pixel [ 1 ];
			put [ 2 ] = pixel [ 0 ];
			put [ 3 ] = 255;
		}
	}

	return true;
}

void host::x11_close ( ) {
	if ( x11_now.link >= 0 )
		system_call ( call_close, x11_now.link );

	x11_now.link = -1;
}

#endif