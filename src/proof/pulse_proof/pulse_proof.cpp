#include "proof/pulse_proof/pulse_proof.h"
#include "host/pulse/pulse.h"
#include "host/syscalls/syscalls.h"

void proof::pulse_answer ( base::list < uint8_t >& out, uint32_t tag, const uint32_t* values, int32_t count ) {
	base::list < uint8_t > body;

	host::pulse_command ( body, host::pulse_command_reply, tag );

	for ( int32_t i = 0; i < count; i++ )
		host::pulse_u32 ( body, values [ i ] );

	host::pulse_frame ( out, host::pulse_no_channel, body.data ( ), body.count ( ) );
}

bool proof::pulse_packets_are_framed ( ) {
	base::list < uint8_t > ask;
	base::list < uint8_t > names;
	uint8_t cookie [ host::pulse_cookie_size ] = { };
	int32_t at = 20;
	uint32_t command = 0;
	uint32_t tag = 0;

	host::pulse_stream_ask ( ask, 2, 48000 );

	bool framed = ask.count ( ) > 20 && host::pulse_get32 ( ask.data ( ) ) == static_cast < uint32_t > ( ask.count ( ) - 20 ) && host::pulse_get32 ( ask.data ( ) + 4 ) == host::pulse_no_channel;
	bool asked = framed && host::pulse_read_u32 ( ask, at, command ) && host::pulse_read_u32 ( ask, at, tag ) && command == host::pulse_command_create_playback && tag == 2;
	bool spec = asked && ask [ at ] == 'a' && ask [ at + 1 ] == 3 && ask [ at + 2 ] == 2 && host::pulse_get32 ( ask.data ( ) + at + 3 ) == 48000;
	bool mapped = spec && ask [ at + 7 ] == 'm' && ask [ at + 8 ] == 2 && ask [ at + 9 ] == 1 && ask [ at + 10 ] == 2;

	host::pulse_names ( names, "a", "bc" );

	const uint8_t wanted_names [ ] = { 'P', 't', 'a', 0, 'L', 0, 0, 0, 3, 'x', 0, 0, 0, 3, 'b', 'c', 0, 'N' };
	bool listed = names.count ( ) == 18;

	for ( int32_t i = 0; listed && i < 18; i++ )
		listed = names [ i ] == wanted_names [ i ];

	ask.clear ( );
	host::pulse_auth_ask ( ask, 0, cookie );

	bool authed = ask.count ( ) == 20 + 10 + 5 + 5 + host::pulse_cookie_size && ask [ 30 ] == 'L' && host::pulse_get32 ( ask.data ( ) + 31 ) == host::pulse_version && ask [ 35 ] == 'x';

	return mapped && listed && authed;
}

#if !defined ( _WIN32 )

bool proof::pulse_talks_to_a_server ( ) {
	int32_t ends [ 2 ] = { -1, -1 };
	base::list < uint8_t > server;
	base::list < uint8_t > heard;
	base::list < uint8_t > body;
	const uint32_t version [ 1 ] = { 32 };
	const uint32_t client [ 1 ] = { 5 };
	const uint32_t stream [ 3 ] = { 7, 3, 8000 };
	int16_t quiet [ 2000 ] = { };

	if ( host::system_call ( host::call_pair, 1, 1, 0, reinterpret_cast < long > ( ends ) ) < 0 )
		return false;

	pulse_answer ( server, 0, version, 1 );
	pulse_answer ( server, 1, client, 1 );
	pulse_answer ( server, 2, stream, 3 );
	host::pulse_command ( body, host::pulse_command_request, host::pulse_no_channel );
	host::pulse_u32 ( body, 7 );
	host::pulse_u32 ( body, 4000 );
	host::pulse_frame ( server, host::pulse_no_channel, body.data ( ), body.count ( ) );
	host::system_call ( host::call_write, ends [ 1 ], reinterpret_cast < long > ( server.data ( ) ), server.count ( ) );

	bool started = host::pulse_start ( ends [ 0 ], 48000 ) && host::pulse_now.channel == 7 && host::pulse_now.server_version == 32;

	host::pulse_pump ( );

	bool asked = host::pulse_now.wanted == 12000;
	bool wrote = host::pulse_write ( quiet, 1000 ) && host::pulse_now.wanted == 8000;

	host::pulse_close ( );

	for ( ;; ) {
		int32_t before = heard.count ( );

		heard.resize ( before + 65536 );

		long got = host::system_call ( host::call_read, ends [ 1 ], reinterpret_cast < long > ( heard.data ( ) + before ), 65536 );

		heard.resize ( before + static_cast < int32_t > ( got > 0 ? got : 0 ) );

		if ( got <= 0 )
			break;
	}

	host::system_call ( host::call_close, ends [ 1 ] );

	const uint32_t expected [ 5 ] = { host::pulse_command_auth, host::pulse_command_client_name, host::pulse_command_create_playback, 0, host::pulse_command_delete_playback };
	int32_t at = 0;
	bool ordered = true;

	for ( int32_t i = 0; i < 5 && ordered; i++ ) {
		if ( at + 20 > heard.count ( ) ) {
			ordered = false;

			break;
		}

		uint32_t size = host::pulse_get32 ( heard.data ( ) + at );
		uint32_t channel = host::pulse_get32 ( heard.data ( ) + at + 4 );

		if ( i == 3 )
			ordered = channel == 7 && size == 4000;
		else
			ordered = channel == host::pulse_no_channel && heard [ at + 20 ] == 'L' && host::pulse_get32 ( heard.data ( ) + at + 21 ) == expected [ i ];

		at += 20 + static_cast < int32_t > ( size );
	}

	return started && asked && wrote && ordered && at == heard.count ( );
}

bool proof::pulse_reaches_the_sound_server ( ) {
	int16_t quiet [ 960 ] = { };
	long link = host::pulse_connect ( );

	if ( link < 0 )
		return true;

	if ( !host::pulse_start ( link, 48000 ) ) {
		host::system_call ( host::call_close, link );
		host::pulse_now = host::pulse_state ( );

		return false;
	}

	host::pulse_pump ( );

	bool wanted = host::pulse_now.wanted > 0;
	bool wrote = host::pulse_write ( quiet, 480 );

	host::pulse_pump ( );

	bool alive = !host::pulse_now.broken;

	host::pulse_close ( );

	return wanted && wrote && alive;
}

#else

bool proof::pulse_talks_to_a_server ( ) {
	return true;
}

bool proof::pulse_reaches_the_sound_server ( ) {
	return true;
}

#endif

bool proof::speaker_speaks_pulse ( ) {
	return pulse_packets_are_framed ( ) && pulse_talks_to_a_server ( ) && pulse_reaches_the_sound_server ( );
}