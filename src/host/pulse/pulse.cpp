#include "host/pulse/pulse.h"
#include "host/syscalls/syscalls.h"
#include "host/environment/environment.h"
#include "host/files/files.h"
#include "host/x11/x11.h"
#include "base/strings/strings.h"
#include "base/memory/memory.h"

host::pulse_state host::pulse_now;

void host::pulse_put32 ( base::list < uint8_t >& out, uint32_t value ) {
	out.push ( static_cast < uint8_t > ( value >> 24 ) );
	out.push ( static_cast < uint8_t > ( value >> 16 ) );
	out.push ( static_cast < uint8_t > ( value >> 8 ) );
	out.push ( static_cast < uint8_t > ( value ) );
}

uint32_t host::pulse_get32 ( const uint8_t* from ) {
	return ( static_cast < uint32_t > ( from [ 0 ] ) << 24 ) | ( static_cast < uint32_t > ( from [ 1 ] ) << 16 ) | ( static_cast < uint32_t > ( from [ 2 ] ) << 8 ) | from [ 3 ];
}

void host::pulse_u32 ( base::list < uint8_t >& out, uint32_t value ) {
	out.push ( 'L' );
	pulse_put32 ( out, value );
}

void host::pulse_u8 ( base::list < uint8_t >& out, uint8_t value ) {
	out.push ( 'B' );
	out.push ( value );
}

void host::pulse_flag ( base::list < uint8_t >& out, bool value ) {
	out.push ( value ? '1' : '0' );
}

void host::pulse_text ( base::list < uint8_t >& out, const char* text ) {
	if ( !text ) {
		out.push ( 'N' );

		return;
	}

	out.push ( 't' );

	for ( int32_t i = 0; text [ i ]; i++ )
		out.push ( static_cast < uint8_t > ( text [ i ] ) );

	out.push ( 0 );
}

void host::pulse_blob ( base::list < uint8_t >& out, const uint8_t* data, int32_t size ) {
	out.push ( 'x' );
	pulse_put32 ( out, static_cast < uint32_t > ( size ) );

	for ( int32_t i = 0; i < size; i++ )
		out.push ( data [ i ] );
}

void host::pulse_spec ( base::list < uint8_t >& out, int32_t rate, int32_t channels ) {
	out.push ( 'a' );
	out.push ( 3 );
	out.push ( static_cast < uint8_t > ( channels ) );
	pulse_put32 ( out, static_cast < uint32_t > ( rate ) );
}

void host::pulse_map ( base::list < uint8_t >& out, int32_t channels ) {
	out.push ( 'm' );
	out.push ( static_cast < uint8_t > ( channels ) );

	for ( int32_t i = 0; i < channels; i++ )
		out.push ( static_cast < uint8_t > ( channels == 1 ? 0 : i + 1 ) );
}

void host::pulse_volume ( base::list < uint8_t >& out, int32_t channels ) {
	out.push ( 'v' );
	out.push ( static_cast < uint8_t > ( channels ) );

	for ( int32_t i = 0; i < channels; i++ )
		pulse_put32 ( out, 0x10000u );
}

void host::pulse_names ( base::list < uint8_t >& out, const char* key, const char* value ) {
	int32_t size = base::length ( value ) + 1;

	out.push ( 'P' );
	pulse_text ( out, key );
	pulse_u32 ( out, static_cast < uint32_t > ( size ) );
	pulse_blob ( out, reinterpret_cast < const uint8_t* > ( value ), size );
	pulse_text ( out, nullptr );
}

bool host::pulse_read_u32 ( const base::list < uint8_t >& from, int32_t& at, uint32_t& out ) {
	if ( at + 5 > from.count ( ) || from [ at ] != 'L' )
		return false;

	out = pulse_get32 ( from.data ( ) + at + 1 );
	at += 5;

	return true;
}

void host::pulse_command ( base::list < uint8_t >& out, uint32_t command, uint32_t tag ) {
	pulse_u32 ( out, command );
	pulse_u32 ( out, tag );
}

void host::pulse_frame ( base::list < uint8_t >& out, uint32_t channel, const uint8_t* data, int32_t size ) {
	pulse_put32 ( out, static_cast < uint32_t > ( size ) );
	pulse_put32 ( out, channel );
	pulse_put32 ( out, 0 );
	pulse_put32 ( out, 0 );
	pulse_put32 ( out, 0 );

	for ( int32_t i = 0; i < size; i++ )
		out.push ( data [ i ] );
}

void host::pulse_auth_ask ( base::list < uint8_t >& out, uint32_t tag, const uint8_t* cookie ) {
	base::list < uint8_t > body;

	pulse_command ( body, pulse_command_auth, tag );
	pulse_u32 ( body, pulse_version );
	pulse_blob ( body, cookie, pulse_cookie_size );
	pulse_frame ( out, pulse_no_channel, body.data ( ), body.count ( ) );
}

void host::pulse_name_ask ( base::list < uint8_t >& out, uint32_t tag ) {
	base::list < uint8_t > body;

	pulse_command ( body, pulse_command_client_name, tag );
	pulse_names ( body, "application.name", "Slate" );
	pulse_frame ( out, pulse_no_channel, body.data ( ), body.count ( ) );
}

void host::pulse_stream_ask ( base::list < uint8_t >& out, uint32_t tag, int32_t rate ) {
	base::list < uint8_t > body;

	pulse_command ( body, pulse_command_create_playback, tag );
	pulse_spec ( body, rate, 2 );
	pulse_map ( body, 2 );
	pulse_u32 ( body, pulse_no_channel );
	pulse_text ( body, nullptr );
	pulse_u32 ( body, 0xffffffffu );
	pulse_flag ( body, false );
	pulse_u32 ( body, static_cast < uint32_t > ( rate / 10 * 4 ) );
	pulse_u32 ( body, 0xffffffffu );
	pulse_u32 ( body, 0xffffffffu );
	pulse_u32 ( body, 0 );
	pulse_volume ( body, 2 );

	for ( int32_t i = 0; i < 7; i++ )
		pulse_flag ( body, false );

	pulse_flag ( body, false );
	pulse_flag ( body, true );
	pulse_names ( body, "media.name", "Slate playback" );
	pulse_frame ( out, pulse_no_channel, body.data ( ), body.count ( ) );
}

bool host::pulse_find_server ( base::writer& out ) {
	char given [ 512 ] = { };

	out.clear ( );

	if ( environment_read ( "PULSE_SERVER", given, 512 ) && given [ 0 ] ) {
		int32_t at = 0;

		while ( given [ at ] ) {
			while ( given [ at ] == ' ' )
				at++;

			int32_t end = at;

			while ( given [ end ] && given [ end ] != ' ' )
				end++;

			int32_t from = base::starts ( given + at, "unix:" ) ? at + 5 : at;

			if ( given [ from ] == '/' ) {
				for ( int32_t i = from; i < end; i++ )
					out.letter ( given [ i ] );

				return true;
			}

			at = end;
		}

		return false;
	}

	if ( !environment_read ( "XDG_RUNTIME_DIR", given, 512 ) || !given [ 0 ] )
		return false;

	out.add ( given ).add ( "/pulse/native" );

	return true;
}

void host::pulse_cookie ( base::list < uint8_t >& out ) {
	char given [ 512 ] = { };
	base::writer path;

	out.clear ( );

	if ( environment_read ( "PULSE_COOKIE", given, 512 ) && given [ 0 ] )
		path.add ( given );
	else if ( environment_read ( "HOME", given, 512 ) && given [ 0 ] )
		path.add ( given ).add ( "/.config/pulse/cookie" );

	if ( path.size ( ) == 0 || !read_file ( path.get ( ), out ) || out.count ( ) < pulse_cookie_size )
		out.clear ( );

	out.resize ( pulse_cookie_size );
}

bool host::pulse_take_packet ( uint32_t& channel, base::list < uint8_t >& out ) {
	if ( pulse_now.inbox.count ( ) < 20 )
		return false;

	uint32_t size = pulse_get32 ( pulse_now.inbox.data ( ) );

	if ( size > 16u * 1024u * 1024u ) {
		pulse_now.broken = true;

		return false;
	}

	int32_t whole = 20 + static_cast < int32_t > ( size );

	if ( pulse_now.inbox.count ( ) < whole )
		return false;

	channel = pulse_get32 ( pulse_now.inbox.data ( ) + 4 );
	out.resize ( static_cast < int32_t > ( size ) );

	if ( size > 0 )
		base::copy ( out.data ( ), pulse_now.inbox.data ( ) + 20, static_cast < size_t > ( size ) );

	int32_t left = pulse_now.inbox.count ( ) - whole;

	if ( left > 0 )
		memmove ( pulse_now.inbox.data ( ), pulse_now.inbox.data ( ) + whole, static_cast < size_t > ( left ) );

	pulse_now.inbox.resize ( left );

	return true;
}

bool host::pulse_note ( uint32_t channel, const base::list < uint8_t >& body, uint32_t awaited, base::list < uint8_t >& reply ) {
	int32_t at = 0;
	uint32_t command = 0;
	uint32_t tag = 0;

	if ( channel != pulse_no_channel || !pulse_read_u32 ( body, at, command ) || !pulse_read_u32 ( body, at, tag ) )
		return false;

	if ( command == pulse_command_request ) {
		uint32_t stream = 0;
		uint32_t bytes = 0;

		if ( pulse_read_u32 ( body, at, stream ) && pulse_read_u32 ( body, at, bytes ) && stream == pulse_now.channel )
			pulse_now.wanted += bytes;

		return false;
	}

	if ( ( command != pulse_command_reply && command != pulse_command_error ) || tag != awaited )
		return false;

	reply = body;

	return true;
}

#if !defined ( _WIN32 )

bool host::pulse_send ( const base::list < uint8_t >& data ) {
	int64_t at = 0;

	while ( pulse_now.link >= 0 && at < data.count ( ) ) {
		long put = system_call ( call_write, pulse_now.link, reinterpret_cast < long > ( data.data ( ) + at ), static_cast < long > ( data.count ( ) - at ) );

		if ( put == -4 || put == -11 )
			continue;

		if ( put <= 0 ) {
			pulse_now.broken = true;

			return false;
		}

		at += put;
	}

	return pulse_now.link >= 0;
}

bool host::pulse_read ( bool block ) {
	x11_wait wait;
	long limit [ 2 ] = { block ? 2 : 0, 0 };

	if ( pulse_now.link < 0 )
		return false;

	wait.file = static_cast < int32_t > ( pulse_now.link );
	wait.wanted = 1;

	long ready = system_call ( call_wait, reinterpret_cast < long > ( &wait ), 1, reinterpret_cast < long > ( limit ), 0, 8 );

	if ( ready == -4 )
		return true;

	if ( ready <= 0 )
		return false;

	int32_t before = pulse_now.inbox.count ( );

	pulse_now.inbox.resize ( before + 65536 );

	long got = system_call ( call_read, pulse_now.link, reinterpret_cast < long > ( pulse_now.inbox.data ( ) + before ), 65536 );

	pulse_now.inbox.resize ( before + static_cast < int32_t > ( got > 0 ? got : 0 ) );

	if ( got <= 0 )
		pulse_now.broken = true;

	return got > 0;
}

bool host::pulse_wait_reply ( uint32_t tag, base::list < uint8_t >& reply ) {
	base::list < uint8_t > body;
	uint32_t channel = 0;

	for ( int32_t tries = 0; tries < 64 && !pulse_now.broken; ) {
		if ( pulse_take_packet ( channel, body ) ) {
			if ( !pulse_note ( channel, body, tag, reply ) )
				continue;

			int32_t at = 0;
			uint32_t command = 0;

			return pulse_read_u32 ( reply, at, command ) && command == pulse_command_reply;
		}

		if ( !pulse_read ( true ) )
			tries++;
	}

	return false;
}

bool host::pulse_start ( long link, int32_t rate ) {
	base::list < uint8_t > ask;
	base::list < uint8_t > cookie;
	base::list < uint8_t > reply;
	uint32_t number = 0;
	int32_t at = 0;

	pulse_now = pulse_state ( );
	pulse_now.link = link;
	pulse_cookie ( cookie );
	pulse_auth_ask ( ask, pulse_now.tag, cookie.data ( ) );

	if ( !pulse_send ( ask ) || !pulse_wait_reply ( pulse_now.tag, reply ) )
		return false;

	at = 10;

	if ( !pulse_read_u32 ( reply, at, pulse_now.server_version ) )
		return false;

	pulse_now.tag++;
	ask.clear ( );
	pulse_name_ask ( ask, pulse_now.tag );

	if ( !pulse_send ( ask ) || !pulse_wait_reply ( pulse_now.tag, reply ) )
		return false;

	pulse_now.tag++;
	ask.clear ( );
	pulse_stream_ask ( ask, pulse_now.tag, rate );

	if ( !pulse_send ( ask ) || !pulse_wait_reply ( pulse_now.tag, reply ) )
		return false;

	at = 10;

	uint32_t stream = 0;
	uint32_t missing = 0;

	if ( !pulse_read_u32 ( reply, at, pulse_now.channel ) || !pulse_read_u32 ( reply, at, stream ) || !pulse_read_u32 ( reply, at, missing ) )
		return false;

	pulse_now.tag++;
	pulse_now.wanted += missing;
	number = stream;

	return number != pulse_no_channel;
}

long host::pulse_connect ( ) {
	x11_address address;
	base::writer path;

	if ( !pulse_find_server ( path ) || path.size ( ) >= 107 )
		return -1;

	base::copy ( address.path, path.get ( ), static_cast < size_t > ( path.size ( ) + 1 ) );

	long link = system_call ( call_socket, 1, 1, 0 );

	if ( link < 0 )
		return -1;

	if ( system_call ( call_connect, link, reinterpret_cast < long > ( &address ), 2 + path.size ( ) + 1 ) < 0 ) {
		system_call ( call_close, link );

		return -1;
	}

	return link;
}

bool host::pulse_open ( int32_t rate ) {
	long link = pulse_connect ( );

	if ( link < 0 )
		return false;

	if ( !pulse_start ( link, rate ) ) {
		system_call ( call_close, link );
		pulse_now = pulse_state ( );

		return false;
	}

	return true;
}

void host::pulse_pump ( ) {
	base::list < uint8_t > body;
	base::list < uint8_t > reply;
	uint32_t channel = 0;

	while ( pulse_now.link >= 0 && !pulse_now.broken && pulse_read ( false ) ) {
	}

	while ( pulse_take_packet ( channel, body ) )
		pulse_note ( channel, body, pulse_no_channel, reply );
}

bool host::pulse_write ( const int16_t* stereo, int32_t frames ) {
	base::list < uint8_t > packet;

	if ( pulse_now.link < 0 || pulse_now.broken || frames <= 0 )
		return false;

	pulse_frame ( packet, pulse_now.channel, reinterpret_cast < const uint8_t* > ( stereo ), frames * 4 );
	pulse_now.wanted -= frames * 4;

	return pulse_send ( packet );
}

void host::pulse_flush ( ) {
	base::list < uint8_t > body;
	base::list < uint8_t > packet;

	if ( pulse_now.link < 0 )
		return;

	pulse_command ( body, pulse_command_flush_playback, pulse_now.tag++ );
	pulse_u32 ( body, pulse_now.channel );
	pulse_frame ( packet, pulse_no_channel, body.data ( ), body.count ( ) );
	pulse_send ( packet );
}

void host::pulse_close ( ) {
	base::list < uint8_t > body;
	base::list < uint8_t > packet;

	if ( pulse_now.link < 0 )
		return;

	pulse_command ( body, pulse_command_delete_playback, pulse_now.tag++ );
	pulse_u32 ( body, pulse_now.channel );
	pulse_frame ( packet, pulse_no_channel, body.data ( ), body.count ( ) );
	pulse_send ( packet );
	system_call ( call_close, pulse_now.link );
	pulse_now = pulse_state ( );
}

#else

bool host::pulse_send ( const base::list < uint8_t >& data ) {
	return false;
}

bool host::pulse_read ( bool block ) {
	return false;
}

bool host::pulse_wait_reply ( uint32_t tag, base::list < uint8_t >& reply ) {
	return false;
}

bool host::pulse_start ( long link, int32_t rate ) {
	return false;
}

long host::pulse_connect ( ) {
	return -1;
}

bool host::pulse_open ( int32_t rate ) {
	return false;
}

void host::pulse_pump ( ) {
}

bool host::pulse_write ( const int16_t* stereo, int32_t frames ) {
	return false;
}

void host::pulse_flush ( ) {
}

void host::pulse_close ( ) {
}

#endif