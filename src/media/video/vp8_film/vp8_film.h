#pragma once

#include "media/video/vp8/vp8.h"
#include "media/video/avi/avi.h"

namespace media {
	constexpr int32_t vp8_player_count = 3;

	struct vp8_player {
		const uint8_t* key = nullptr;
		int64_t size = 0;
		vp8_decoder* decoder = nullptr;
		base::list < int32_t > shown;
		int32_t next_sample = 0;
		int32_t last_index = -1;
		picture last_image;
		uint64_t used = 0;
	};

	struct vp8_players {
		base::list < vp8_player > players;
		uint64_t clock = 0;
	};

	extern vp8_players vp8_players_now;

	void vp8_player_reset ( vp8_player& player, const film& from );

	vp8_player& vp8_player_for ( const film& from );

	bool vp8_film_picture ( const film& from, int32_t index, picture& out );

	void vp8_players_clear ( );
}