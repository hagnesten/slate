#include "media/video/vp8_film/vp8_film.h"
#include "base/memory/memory.h"
#include "base/math/math.h"

media::vp8_players media::vp8_players_now;

void media::vp8_player_reset ( vp8_player& player, const film& from ) {
	if ( player.decoder ) {
		player.decoder->~vp8_decoder ( );
		base::release ( player.decoder );
	}

	player.decoder = new ( base::allocate ( sizeof ( vp8_decoder ) ) ) vp8_decoder ( );
	player.key = from.file.data ( );
	player.size = from.file.count ( );
	player.next_sample = 0;
	player.last_index = -1;
	player.shown.clear ( );

	const base::list < film_frame >& all = from.packets.empty ( ) ? from.frames : from.packets;

	for ( int32_t i = 0; i < all.count ( ); i++ ) {
		const film_frame& frame = all [ i ];

		if ( frame.size >= 3 && ( from.file [ frame.at ] & 0x10 ) )
			player.shown.push ( i );
	}
}

media::vp8_player& media::vp8_player_for ( const film& from ) {
	vp8_players& all = vp8_players_now;

	all.clock++;

	for ( vp8_player& each : all.players ) {
		if ( each.key == from.file.data ( ) && each.size == from.file.count ( ) ) {
			each.used = all.clock;

			return each;
		}
	}

	int32_t slot = 0;

	all.players.reserve ( vp8_player_count );

	if ( all.players.count ( ) < vp8_player_count ) {
		all.players.emplace ( );
		slot = all.players.count ( ) - 1;
	} else {
		for ( int32_t i = 1; i < all.players.count ( ); i++ )
			if ( all.players [ i ].used < all.players [ slot ].used )
				slot = i;
	}

	vp8_player& made = all.players [ slot ];

	vp8_player_reset ( made, from );
	made.used = all.clock;

	return made;
}

bool media::vp8_film_picture ( const film& from, int32_t index, picture& out ) {
	vp8_player& player = vp8_player_for ( from );

	if ( index < 0 || index >= player.shown.count ( ) )
		return false;

	if ( index == player.last_index ) {
		out = player.last_image;

		return true;
	}

	const base::list < film_frame >& all = from.packets.empty ( ) ? from.frames : from.packets;
	int32_t target = player.shown [ index ];
	int32_t key = target;

	while ( key > 0 && ( from.file [ all [ key ].at ] & 1 ) )
		key--;

	if ( player.next_sample > target + 1 || player.next_sample < key || player.next_sample == 0 ) {
		player.decoder->~vp8_decoder ( );
		new ( player.decoder ) vp8_decoder ( );
		player.next_sample = key;
	}

	while ( player.next_sample <= target ) {
		const film_frame& frame = all [ player.next_sample++ ];

		if ( !vp8_frame ( *player.decoder, from.file.data ( ) + frame.at, frame.size ) ) {
			player.next_sample = 0;

			return false;
		}
	}

	const vp8_picture& shown = player.decoder->picture;

	out.width = shown.width;
	out.height = shown.height;
	out.rgba.resize ( shown.width * shown.height * 4 );
	vp8_to_rgba ( shown, out.rgba.data ( ) );
	player.last_index = index;
	player.last_image = out;

	return true;
}

void media::vp8_players_clear ( ) {
	for ( vp8_player& each : vp8_players_now.players ) {
		if ( each.decoder ) {
			each.decoder->~vp8_decoder ( );
			base::release ( each.decoder );
			each.decoder = nullptr;
		}
	}

	vp8_players_now.players.clear ( );
}