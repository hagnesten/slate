#pragma once

#include "base/list/list.h"
#include "base/writer/writer.h"

namespace host {
	constexpr uint32_t pulse_version = 13;

	constexpr uint32_t pulse_command_error = 0;

	constexpr uint32_t pulse_command_reply = 2;

	constexpr uint32_t pulse_command_create_playback = 3;

	constexpr uint32_t pulse_command_delete_playback = 4;

	constexpr uint32_t pulse_command_auth = 8;

	constexpr uint32_t pulse_command_client_name = 9;

	constexpr uint32_t pulse_command_flush_playback = 42;

	constexpr uint32_t pulse_command_request = 61;

	constexpr uint32_t pulse_no_channel = 0xffffffffu;

	constexpr int32_t pulse_cookie_size = 256;

	struct pulse_state {
		long link = -1;
		uint32_t tag = 0;
		uint32_t channel = 0;
		uint32_t server_version = 0;
		int64_t wanted = 0;
		bool broken = false;
		base::list < uint8_t > inbox;
	};

	extern pulse_state pulse_now;

	void pulse_put32 ( base::list < uint8_t >& out, uint32_t value );

	uint32_t pulse_get32 ( const uint8_t* from );

	void pulse_u32 ( base::list < uint8_t >& out, uint32_t value );

	void pulse_u8 ( base::list < uint8_t >& out, uint8_t value );

	void pulse_flag ( base::list < uint8_t >& out, bool value );

	void pulse_text ( base::list < uint8_t >& out, const char* text );

	void pulse_blob ( base::list < uint8_t >& out, const uint8_t* data, int32_t size );

	void pulse_spec ( base::list < uint8_t >& out, int32_t rate, int32_t channels );

	void pulse_map ( base::list < uint8_t >& out, int32_t channels );

	void pulse_volume ( base::list < uint8_t >& out, int32_t channels );

	void pulse_names ( base::list < uint8_t >& out, const char* key, const char* value );

	bool pulse_read_u32 ( const base::list < uint8_t >& from, int32_t& at, uint32_t& out );

	void pulse_command ( base::list < uint8_t >& out, uint32_t command, uint32_t tag );

	void pulse_frame ( base::list < uint8_t >& out, uint32_t channel, const uint8_t* data, int32_t size );

	void pulse_auth_ask ( base::list < uint8_t >& out, uint32_t tag, const uint8_t* cookie );

	void pulse_name_ask ( base::list < uint8_t >& out, uint32_t tag );

	void pulse_stream_ask ( base::list < uint8_t >& out, uint32_t tag, int32_t rate );

	bool pulse_find_server ( base::writer& out );

	void pulse_cookie ( base::list < uint8_t >& out );

	bool pulse_take_packet ( uint32_t& channel, base::list < uint8_t >& out );

	bool pulse_send ( const base::list < uint8_t >& data );

	bool pulse_read ( bool block );

	bool pulse_note ( uint32_t channel, const base::list < uint8_t >& body, uint32_t awaited, base::list < uint8_t >& reply );

	bool pulse_wait_reply ( uint32_t tag, base::list < uint8_t >& reply );

	bool pulse_start ( long link, int32_t rate );

	long pulse_connect ( );

	bool pulse_open ( int32_t rate );

	void pulse_pump ( );

	bool pulse_write ( const int16_t* stereo, int32_t frames );

	void pulse_flush ( );

	void pulse_close ( );
}