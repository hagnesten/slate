#include "media/video/vp9_film/vp9_film.h"
#include "base/memory/memory.h"

media::vp9_players media::vp9_players_now;

void media::vp9_player_reset ( vp9_player& player, const film& from ) {
	if ( player.decoder ) {
		player.decoder->~vp9_decoder ( );
		base::release ( player.decoder );
	}

	player.decoder = new ( base::allocate ( sizeof ( vp9_decoder ) ) ) vp9_decoder ( );
	player.key = from.file.data ( );
	player.size = from.file.count ( );
	player.next_sample = 0;
	player.last_index = -1;
	player.shown.clear ( );
	player.keys.clear ( );

	const base::list < film_frame >& all = from.packets.empty ( ) ? from.frames : from.packets;

	for ( int32_t i = 0; i < all.count ( ); i++ ) {
		const film_frame& frame = all [ i ];
		bool key = false;
		bool shown = false;

		vp9_packet_info ( from.file.data ( ) + frame.at, frame.size, key, shown );
		player.keys.push ( key ? 1 : 0 );

		if ( shown )
			player.shown.push ( i );
	}
}

media::vp9_player& media::vp9_player_for ( const film& from ) {
	vp9_players& all = vp9_players_now;

	all.clock++;

	for ( vp9_player& each : all.players ) {
		if ( each.key == from.file.data ( ) && each.size == from.file.count ( ) ) {
			each.used = all.clock;

			return each;
		}
	}

	int32_t slot = 0;

	all.players.reserve ( vp9_player_count );

	if ( all.players.count ( ) < vp9_player_count ) {
		all.players.emplace ( );
		slot = all.players.count ( ) - 1;
	} else {
		for ( int32_t i = 1; i < all.players.count ( ); i++ )
			if ( all.players [ i ].used < all.players [ slot ].used )
				slot = i;
	}

	vp9_player& made = all.players [ slot ];

	vp9_player_reset ( made, from );
	made.used = all.clock;

	return made;
}

bool media::vp9_film_picture ( const film& from, int32_t index, picture& out ) {
	vp9_player& player = vp9_player_for ( from );

	if ( index < 0 || index >= player.shown.count ( ) )
		return false;

	if ( index == player.last_index ) {
		out = player.last_image;

		return true;
	}

	const base::list < film_frame >& all = from.packets.empty ( ) ? from.frames : from.packets;
	int32_t target = player.shown [ index ];
	int32_t key = target;

	while ( key > 0 && !player.keys [ key ] )
		key--;

	if ( player.next_sample > target + 1 || player.next_sample < key || player.next_sample == 0 ) {
		player.decoder->~vp9_decoder ( );
		new ( player.decoder ) vp9_decoder ( );
		player.next_sample = key;
	}

	while ( player.next_sample <= target ) {
		const film_frame& frame = all [ player.next_sample++ ];

		if ( !vp9_packet ( *player.decoder, from.file.data ( ) + frame.at, frame.size ) ) {
			player.next_sample = 0;

			return false;
		}
	}

	if ( player.decoder->shown < 0 )
		return false;

	const vp9_frame& shown = player.decoder->pool [ player.decoder->shown ];

	out.width = shown.width;
	out.height = shown.height;
	out.rgba.resize ( shown.width * shown.height * 4 );
	vp9_to_rgba ( *player.decoder, out.rgba.data ( ) );
	player.last_index = index;
	player.last_image = out;

	return true;
}

void media::vp9_players_clear ( ) {
	for ( vp9_player& each : vp9_players_now.players ) {
		if ( each.decoder ) {
			each.decoder->~vp9_decoder ( );
			base::release ( each.decoder );
			each.decoder = nullptr;
		}
	}

	vp9_players_now.players.clear ( );
}