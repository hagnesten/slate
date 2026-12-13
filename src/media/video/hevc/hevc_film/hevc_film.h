#pragma once

#include "media/video/hevc/hevc_state/hevc_state.h"
#include "media/video/avi/avi.h"

namespace media {
	constexpr int32_t hevc_player_count = 3;

	struct hevc_shown {
		int32_t index = -1;
		picture image;
	};

	struct hevc_player {
		const uint8_t* key = nullptr;
		int64_t size = 0;
		hevc_decoder* decoder = nullptr;
		int32_t length_size = 4;
		base::list < int8_t > keys;
		base::list < hevc_shown > shown;
		int32_t shown_next = 0;
		int32_t next_sample = 0;
		int32_t next_display = 0;
		bool started = false;
		uint64_t used = 0;
	};

	struct hevc_players {
		base::list < hevc_player > players;
		uint64_t clock = 0;
	};

	extern hevc_players hevc_players_now;

	bool hevc_setup ( hevc_decoder& decoder, const uint8_t* config, int32_t size, int32_t& length_size );

	int32_t hevc_first_type ( const uint8_t* data, int32_t size, int32_t length_size );

	bool hevc_sample_key ( const film& from, int32_t index, int32_t length_size );

	void hevc_player_restart ( hevc_player& player, const film& from );

	hevc_player& hevc_player_for ( const film& from );

	void hevc_picture_rgba ( const hevc_picture& source, picture& out );

	bool hevc_film_picture ( const film& from, int32_t index, picture& out );

	void hevc_players_clear ( );
}