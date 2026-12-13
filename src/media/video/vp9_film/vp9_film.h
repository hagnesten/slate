#pragma once

#include "media/video/vp9/vp9.h"
#include "media/video/avi/avi.h"

namespace media {
	constexpr int32_t vp9_player_count = 3;

	struct vp9_player {
		const uint8_t* key = nullptr;
		int64_t size = 0;
		vp9_decoder* decoder = nullptr;
		base::list < int32_t > shown;
		base::list < uint8_t > keys;
		int32_t next_sample = 0;
		int32_t last_index = -1;
		picture last_image;
		uint64_t used = 0;
	};

	struct vp9_players {
		base::list < vp9_player > players;
		uint64_t clock = 0;
	};

	extern vp9_players vp9_players_now;

	void vp9_player_reset ( vp9_player& player, const film& from );

	vp9_player& vp9_player_for ( const film& from );

	bool vp9_film_picture ( const film& from, int32_t index, picture& out );

	void vp9_players_clear ( );
}