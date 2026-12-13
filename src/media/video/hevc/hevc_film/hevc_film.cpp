#include "media/video/hevc/hevc_film/hevc_film.h"
#include "media/video/hevc/hevc_decode/hevc_decode.h"
#include "base/memory/memory.h"

media::hevc_players media::hevc_players_now;

bool media::hevc_setup ( hevc_decoder& decoder, const uint8_t* config, int32_t size, int32_t& length_size ) {
	if ( size < 23 )
		return false;

	length_size = ( config [ 21 ] & 3 ) + 1;

	int32_t arrays = config [ 22 ];
	int32_t at = 23;

	for ( int32_t a = 0; a < arrays; a++ ) {
		if ( at + 3 > size )
			return false;

		int32_t count = config [ at + 1 ] << 8 | config [ at + 2 ];

		at += 3;

		for ( int32_t i = 0; i < count; i++ ) {
			if ( at + 2 > size )
				return false;

			int32_t length = config [ at ] << 8 | config [ at + 1 ];

			at += 2;

			if ( at + length > size )
				return false;

			hevc_decode_nal ( decoder, config + at, length );
			at += length;
		}
	}

	return true;
}

int32_t media::hevc_first_type ( const uint8_t* data, int32_t size, int32_t length_size ) {
	int32_t at = 0;

	while ( at + length_size < size ) {
		int32_t length = 0;

		for ( int32_t i = 0; i < length_size; i++ )
			length = length << 8 | data [ at + i ];

		at += length_size;

		if ( length <= 0 || at + length > size )
			return -1;

		int32_t type = ( data [ at ] >> 1 ) & 63;

		if ( type <= 31 )
			return type;

		at += length;
	}

	return -1;
}

bool media::hevc_sample_key ( const film& from, int32_t index, int32_t length_size ) {
	if ( index == 0 )
		return true;

	const film_frame& frame = from.frames [ index ];
	int32_t type = hevc_first_type ( from.file.data ( ) + frame.at, frame.size, length_size );

	if ( type == 20 || type == 18 )
		return true;

	if ( type < 16 || type > 21 )
		return false;

	if ( index + 1 >= from.frames.count ( ) )
		return true;

	const film_frame& next = from.frames [ index + 1 ];
	int32_t after = hevc_first_type ( from.file.data ( ) + next.at, next.size, length_size );

	return after < 6 || after > 9;
}

void media::hevc_player_restart ( hevc_player& player, const film& from ) {
	if ( player.decoder ) {
		player.decoder->~hevc_decoder ( );
		base::release ( player.decoder );
	}

	player.decoder = new ( base::allocate ( sizeof ( hevc_decoder ) ) ) hevc_decoder ( );
	hevc_setup ( *player.decoder, from.setup.data ( ), from.setup.count ( ), player.length_size );
}

media::hevc_player& media::hevc_player_for ( const film& from ) {
	hevc_players& all = hevc_players_now;

	all.clock++;

	for ( hevc_player& each : all.players ) {
		if ( each.key == from.file.data ( ) && each.size == from.file.count ( ) ) {
			each.used = all.clock;

			return each;
		}
	}

	int32_t slot = 0;

	all.players.reserve ( hevc_player_count );

	if ( all.players.count ( ) < hevc_player_count ) {
		all.players.emplace ( );
		slot = all.players.count ( ) - 1;
	} else {
		for ( int32_t i = 1; i < all.players.count ( ); i++ )
			if ( all.players [ i ].used < all.players [ slot ].used )
				slot = i;
	}

	hevc_player& made = all.players [ slot ];
	hevc_decoder* kept = made.decoder;

	made = hevc_player { };
	made.decoder = kept;
	made.key = from.file.data ( );
	made.size = from.file.count ( );
	made.used = all.clock;
	made.keys.resize ( from.frames.count ( ) );

	for ( int8_t& key : made.keys )
		key = -1;

	made.shown.resize ( 8 );
	hevc_player_restart ( made, from );

	return made;
}

void media::hevc_picture_rgba ( const hevc_picture& source, picture& out ) {
	out.width = source.width - source.crop_left - source.crop_right;
	out.height = source.height - source.crop_top - source.crop_bottom;
	out.rgba.resize ( out.width * out.height * 4 );
	hevc_to_rgba ( source, out.rgba.data ( ) );
}

bool media::hevc_film_picture ( const film& from, int32_t index, picture& out ) {
	hevc_player& player = hevc_player_for ( from );
	int32_t count = from.frames.count ( );

	if ( index < 0 || index >= count )
		return false;

	for ( const hevc_shown& each : player.shown ) {
		if ( each.index == index ) {
			out = each.image;

			return true;
		}
	}

	int32_t key = index;

	for ( ; key > 0; key-- ) {
		if ( player.keys [ key ] < 0 )
			player.keys [ key ] = hevc_sample_key ( from, key, player.length_size ) ? 1 : 0;

		if ( player.keys [ key ] == 1 )
			break;
	}

	if ( !player.started || index < player.next_display || key > player.next_sample ) {
		hevc_player_restart ( player, from );
		player.next_sample = key;
		player.next_display = key;
		player.started = true;
	}

	for ( int32_t guard = 0; guard < count * 2 + 8; guard++ ) {
		hevc_decoder& decoder = *player.decoder;

		for ( int32_t slot : decoder.ready ) {
			hevc_shown& place = player.shown [ player.shown_next ];

			player.shown_next = ( player.shown_next + 1 ) % player.shown.count ( );
			place.index = player.next_display++;
			hevc_picture_rgba ( decoder.pool [ slot ], place.image );
		}

		hevc_release ( decoder );

		for ( const hevc_shown& each : player.shown ) {
			if ( each.index == index ) {
				out = each.image;

				return true;
			}
		}

		if ( player.next_sample < count ) {
			const film_frame& frame = from.frames [ player.next_sample++ ];

			hevc_packet ( decoder, from.file.data ( ) + frame.at, frame.size, player.length_size );
		} else {
			hevc_end ( decoder );

			if ( decoder.ready.empty ( ) )
				return false;
		}
	}

	return false;
}

void media::hevc_players_clear ( ) {
	for ( hevc_player& each : hevc_players_now.players ) {
		if ( each.decoder ) {
			each.decoder->~hevc_decoder ( );
			base::release ( each.decoder );
			each.decoder = nullptr;
		}
	}

	hevc_players_now.players.clear ( );
}