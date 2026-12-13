#pragma once

#include "media/video/avc/avc_state/avc_state.h"
#include "media/video/avi/avi.h"

namespace media {
	struct avc_shown {
		int32_t index = -1;
		picture image;
		bool waiting = false;
		bool on_card = false;
		uint64_t touched = 0;
		int32_t generation = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t chroma_width = 0;
		int32_t chroma_height = 0;
	};

	struct avc_player {
		const uint8_t* key = nullptr;
		int64_t size = 0;
		avc_decoder decoder;
		int32_t next_sample = 0;
		int32_t next_display = 0;
		int32_t ready_at = 0;
		bool started = false;
		base::list < int8_t > keys;
		base::list < avc_shown > shown;
		int32_t shown_next = 0;
		uint64_t used = 0;
		int32_t lane = 0;
		uint64_t clock = 0;
		avc_frame scratch;
		base::list < picture > spares;
	};

	struct avc_convert_job {
		const avc_frame* frame = nullptr;
		picture* out = nullptr;
		int32_t left = 0;
		int32_t top = 0;
		int32_t format = 1;
		bool full = false;
		float kr = 0.0f;
		float kb = 0.0f;
		float kg = 1.0f;
		float unit = 1.0f;
		float chroma_unit = 1.0f;
	};

	struct avc_players {
		base::list < avc_player > players;
		uint64_t clock = 0;
	};

	struct avc_quick_state {
		bool wanted = false;
		bool rough = false;
	};

	constexpr int32_t avc_quick_reach = 6;

	extern avc_players avc_players_now;

	extern avc_quick_state avc_quick_now;

	bool avc_film_key ( avc_player& player, const film& from, int32_t key, picture& out );

	bool avc_setup ( avc_decoder& decoder, const uint8_t* config, int32_t size );

	bool avc_pairs_with ( const avc_decoder& decoder );

	void avc_start_picture ( avc_decoder& decoder );

	void avc_take_partitions ( avc_decoder& decoder );

	void avc_finish ( avc_decoder& decoder );

	void avc_begin_slice ( avc_decoder& decoder, const avc_header& head );

	bool avc_slice ( avc_decoder& decoder, const base::list < uint8_t >& rbsp, int32_t type, int32_t reference );

	bool avc_slice_read ( avc_decoder& decoder, const base::list < uint8_t >& rbsp, int32_t type, int32_t reference );

	void avc_enter_block ( avc_decoder& decoder, int32_t address, bool& field_read );

	void avc_set_field ( avc_decoder& decoder, int32_t address, bool field, bool& field_read );

	int32_t avc_skip_increment ( const avc_decoder& decoder, int32_t address );

	int32_t avc_field_increment ( const avc_decoder& decoder, int32_t address );

	bool avc_unit ( avc_decoder& decoder, const uint8_t* unit, int32_t size );

	bool avc_sample ( avc_decoder& decoder, const uint8_t* data, int32_t size );

	void avc_flush ( avc_decoder& decoder );

	void avc_convert ( const avc_decoder& decoder, int32_t slot, picture& out );

	void avc_convert_frame ( const avc_decoder& decoder, const avc_frame& frame, picture& out );

	void avc_convert_rows ( void* context, int32_t first, int32_t last );

	bool avc_is_key ( const uint8_t* data, int32_t size, int32_t length_bytes );

	avc_player& avc_player_for ( const film& from );

	bool avc_film_picture ( const film& from, int32_t index, picture& out );

	bool avc_shown_ready ( avc_player& player, int32_t place );

	void avc_shown_copy ( const avc_shown& from, picture& out );

	void avc_shown_hand ( avc_player& player, avc_shown& from, picture& out );

	void avc_shown_trim ( avc_player& player, int32_t skip );

	avc_shown& avc_place ( avc_player& player, int32_t slot, int32_t shown_index );

	void avc_look_ahead ( avc_player& player, const film& from, int32_t until );

	void avc_shown_release ( avc_player& player, avc_shown& shown );

	void avc_shown_reuse ( avc_player& player, avc_shown& shown );
}