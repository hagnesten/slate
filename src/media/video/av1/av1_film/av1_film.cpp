#include "media/video/av1/av1_film/av1_film.h"
#include "media/video/av1/av1_decode/av1_decode.h"
#include "media/video/av1/av1_obu/av1_obu.h"
#include "base/memory/memory.h"

media::av1_players media::av1_players_now;

bool media::av1_setup ( av1_decoder& decoder, const uint8_t* config, int32_t size ) {
	if ( size < 4 || ( config [ 0 ] & 0x7f ) != 1 )
		return false;

	if ( size == 4 )
		return true;

	return av1_decode_unit ( decoder, config + 4, size - 4 );
}

bool media::av1_unit_key ( const uint8_t* data, int64_t size ) {
	int64_t at = 0;
	bool sequence = false;

	while ( at < size ) {
		base::bits_in from;

		from.data = data + at;
		from.size = size - at;

		if ( base::bits_take ( from, 1 ) )
			return false;

		int32_t type = static_cast < int32_t > ( base::bits_take ( from, 4 ) );
		bool extension = base::bits_take ( from, 1 ) != 0;
		bool has_size = base::bits_take ( from, 1 ) != 0;

		base::bits_skip ( from, 1 );

		if ( extension )
			base::bits_skip ( from, 8 );

		int64_t payload = has_size ? av1_leb128 ( from ) : ( size - at ) - ( from.at >> 3 );
		int64_t header = from.at >> 3;

		if ( from.failed || payload < 0 || at + header + payload > size )
			return false;

		if ( type == 1 )
			sequence = true;

		if ( ( type == 3 || type == 6 ) && payload > 0 ) {
			base::bits_in bits;

			bits.data = data + at + header;
			bits.size = payload;

			bool existing = base::bits_take ( bits, 1 ) != 0;
			int32_t frame_type = static_cast < int32_t > ( base::bits_take ( bits, 2 ) );
			bool shown = base::bits_take ( bits, 1 ) != 0;

			return sequence && !existing && frame_type == av1_key_frame && shown;
		}

		at += header + payload;
	}

	return false;
}

void media::av1_player_restart ( av1_player& player, const film& from ) {
	if ( player.decoder ) {
		av1_release ( *player.decoder );
		player.decoder->~av1_decoder ( );
		base::release ( player.decoder );
	}

	player.decoder = new ( base::allocate ( sizeof ( av1_decoder ) ) ) av1_decoder ( );
	av1_setup ( *player.decoder, from.setup.data ( ), from.setup.count ( ) );
}

media::av1_player& media::av1_player_for ( const film& from ) {
	av1_players& all = av1_players_now;

	all.clock++;

	for ( av1_player& each : all.players ) {
		if ( each.key == from.file.data ( ) && each.size == from.file.count ( ) ) {
			each.used = all.clock;

			return each;
		}
	}

	int32_t slot = 0;

	all.players.reserve ( av1_player_count );

	if ( all.players.count ( ) < av1_player_count ) {
		all.players.emplace ( );
		slot = all.players.count ( ) - 1;
	} else {
		for ( int32_t i = 1; i < all.players.count ( ); i++ )
			if ( all.players [ i ].used < all.players [ slot ].used )
				slot = i;
	}

	av1_player& made = all.players [ slot ];
	av1_decoder* kept = made.decoder;

	made = av1_player { };
	made.decoder = kept;
	made.key = from.file.data ( );
	made.size = from.file.count ( );
	made.used = all.clock;
	made.keys.resize ( from.frames.count ( ) );

	for ( int8_t& key : made.keys )
		key = -1;

	made.shown.resize ( 8 );
	av1_player_restart ( made, from );

	return made;
}

void media::av1_picture_rgba ( const av1_frame& source, picture& out ) {
	out.width = source.upscaled_width;
	out.height = source.height;
	out.rgba.resize ( out.width * out.height * 4 );
	av1_to_rgba ( source, out.rgba.data ( ) );
}

bool media::av1_film_picture ( const film& from, int32_t index, picture& out ) {
	av1_player& player = av1_player_for ( from );
	int32_t count = from.frames.count ( );

	if ( index < 0 || index >= count )
		return false;

	for ( const av1_shown& each : player.shown ) {
		if ( each.index == index ) {
			out = each.image;

			return true;
		}
	}

	int32_t key = index;

	for ( ; key > 0; key-- ) {
		if ( player.keys [ key ] < 0 ) {
			const film_frame& frame = from.frames [ key ];

			player.keys [ key ] = av1_unit_key ( from.file.data ( ) + frame.at, frame.size ) ? 1 : 0;
		}

		if ( player.keys [ key ] == 1 )
			break;
	}

	if ( !player.started || index < player.next_sample || key > player.next_sample ) {
		av1_player_restart ( player, from );
		player.next_sample = key;
		player.started = true;
	}

	while ( player.next_sample <= index ) {
		int32_t sample = player.next_sample++;
		const film_frame& frame = from.frames [ sample ];
		av1_decoder& decoder = *player.decoder;

		if ( !av1_decode_unit ( decoder, from.file.data ( ) + frame.at, frame.size ) )
			decoder.corrupt = false;

		const av1_frame* shown = av1_output ( decoder );

		if ( !shown )
			continue;

		av1_shown& place = player.shown [ player.shown_next ];

		player.shown_next = ( player.shown_next + 1 ) % player.shown.count ( );
		place.index = sample;
		av1_picture_rgba ( *shown, place.image );
	}

	for ( const av1_shown& each : player.shown ) {
		if ( each.index == index ) {
			out = each.image;

			return true;
		}
	}

	return false;
}

void media::av1_players_clear ( ) {
	for ( av1_player& each : av1_players_now.players ) {
		if ( each.decoder ) {
			av1_release ( *each.decoder );
			each.decoder->~av1_decoder ( );
			base::release ( each.decoder );
			each.decoder = nullptr;
		}
	}

	av1_players_now.players.clear ( );
}