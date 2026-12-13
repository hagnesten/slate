#pragma once

#include "media/video/av1/av1_state/av1_state.h"
#include "media/video/avi/avi.h"

namespace media {
	constexpr int32_t av1_player_count = 3;

	struct av1_shown {
		int32_t index = -1;
		picture image;
	};

	struct av1_player {
		const uint8_t* key = nullptr;
		int64_t size = 0;
		av1_decoder* decoder = nullptr;
		base::list < int8_t > keys;
		base::list < av1_shown > shown;
		int32_t shown_next = 0;
		int32_t next_sample = 0;
		bool started = false;
		uint64_t used = 0;
	};

	struct av1_players {
		base::list < av1_player > players;
		uint64_t clock = 0;
	};

	extern av1_players av1_players_now;

	bool av1_setup ( av1_decoder& decoder, const uint8_t* config, int32_t size );

	bool av1_unit_key ( const uint8_t* data, int64_t size );

	void av1_player_restart ( av1_player& player, const film& from );

	av1_player& av1_player_for ( const film& from );

	void av1_picture_rgba ( const av1_frame& source, picture& out );

	bool av1_film_picture ( const film& from, int32_t index, picture& out );

	void av1_players_clear ( );
}