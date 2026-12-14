#include "proof/vp9_proof/vp9_proof.h"
#include "proof/vp9_samples/vp9_samples.h"
#include "proof/vp9_tile_samples/vp9_tile_samples.h"
#include "media/video/mkv/mkv.h"
#include "media/video/vp9_film/vp9_film.h"
#include "host/files/files.h"
#include "host/environment/environment.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/memory/memory.h"
#include "base/digest/digest.h"

void proof::vp9_planes ( const media::vp9_decoder& from, base::list < uint8_t >& out ) {
	const media::vp9_frame& frame = from.pool [ from.shown ];
	bool wide = frame.depth > 8;

	out.clear ( );

	for ( int32_t plane = 0; plane < 3; plane++ ) {
		int32_t width = plane ? ( frame.width + frame.ss_x ) >> frame.ss_x : frame.width;
		int32_t height = plane ? ( frame.height + frame.ss_y ) >> frame.ss_y : frame.height;

		for ( int32_t y = 0; y < height; y++ ) {
			for ( int32_t x = 0; x < width; x++ ) {
				uint16_t value = frame.planes [ plane ] [ y * frame.stride [ plane ] + x ];

				out.push ( static_cast < uint8_t > ( value ) );

				if ( wide )
					out.push ( static_cast < uint8_t > ( value >> 8 ) );
			}
		}
	}
}

bool proof::vp9_split ( media::film& movie, bool ivf ) {
	if ( !ivf )
		return media::mkv_read ( movie ) && movie.vp9;

	const base::list < uint8_t >& file = movie.file;
	int64_t at = 32;

	movie.packets.clear ( );

	while ( file.count ( ) >= 32 && at + 12 <= file.count ( ) ) {
		int64_t size = file [ at ] | file [ at + 1 ] << 8 | file [ at + 2 ] << 16 | static_cast < int64_t > ( file [ at + 3 ] ) << 24;

		at += 12;

		if ( at + size > file.count ( ) )
			break;

		media::film_frame& packet = movie.packets.emplace ( );

		packet.at = static_cast < int32_t > ( at );
		packet.size = static_cast < int32_t > ( size );
		at += size;
	}

	return !movie.packets.empty ( );
}

int32_t proof::vp9_compare_stream ( media::film& movie, const base::list < uint8_t >& expected, bool digests, int32_t& frames, int32_t& first_bad ) {
	media::vp9_decoder* decoder = new ( base::allocate ( sizeof ( media::vp9_decoder ) ) ) media::vp9_decoder ( );
	base::list < uint8_t > planes;
	int32_t wrong = 0;
	int64_t used = 0;
	const base::list < media::film_frame >& all = movie.packets.empty ( ) ? movie.frames : movie.packets;

	frames = 0;
	first_bad = -1;

	for ( const media::film_frame& packet : all ) {
		if ( !media::vp9_packet ( *decoder, movie.file.data ( ) + packet.at, packet.size ) ) {
			wrong += 1000000;

			break;
		}

		if ( decoder->shown < 0 )
			continue;

		vp9_planes ( *decoder, planes );

		int32_t here = 0;

		if ( digests ) {
			uint8_t sum [ 16 ] = { };
			const char* hex = "0123456789abcdef";

			base::md5 ( planes.data ( ), planes.count ( ), sum );

			while ( used < expected.count ( ) && ( expected [ used ] == '\n' || expected [ used ] == '\r' ) )
				used++;

			for ( int32_t i = 0; i < 16; i++ ) {
				bool high = used + 2 * i < expected.count ( ) && expected [ used + 2 * i ] == hex [ sum [ i ] >> 4 ];
				bool low = used + 2 * i + 1 < expected.count ( ) && expected [ used + 2 * i + 1 ] == hex [ sum [ i ] & 15 ];

				here += high && low ? 0 : 1;
			}

			while ( used < expected.count ( ) && expected [ used ] != '\n' )
				used++;
		} else {
			for ( int32_t i = 0; i < planes.count ( ); i++ ) {
				bool same = used + i < expected.count ( ) && planes [ i ] == expected [ used + i ];

				if ( !same && here == 0 && first_bad < 0 ) {
					base::writer said;

					said.add ( "  first difference at byte " ).number ( i ).add ( " of frame " ).number ( frames ).add ( ", got " ).number ( planes [ i ] ).add ( " wanted " ).number ( used + i < expected.count ( ) ? expected [ used + i ] : -1 ).add ( "\n" );
					host::print ( said.get ( ) );
				}

				here += same ? 0 : 1;
			}

			used += planes.count ( );
		}

		if ( here && first_bad < 0 )
			first_bad = frames;

		wrong += here;
		frames++;
	}

	while ( digests && used < expected.count ( ) && ( expected [ used ] == '\n' || expected [ used ] == '\r' ) )
		used++;

	if ( used != expected.count ( ) )
		wrong++;

	decoder->~vp9_decoder ( );
	base::release ( decoder );

	return wrong;
}

int32_t proof::vp9_compare_folder ( const char* folder ) {
	base::list < host::folder_entry > entries;
	int32_t failed = 0;

	if ( !host::list_folder ( folder, entries ) )
		return 1;

	for ( const host::folder_entry& each : entries ) {
		bool ivf = base::ends ( each.name.get ( ), ".ivf" );
		bool webm = base::ends ( each.name.get ( ), ".webm" );

		if ( !ivf && !webm )
			continue;

		base::writer path;
		base::writer reference;
		base::writer digest;
		base::list < uint8_t > expected;
		media::film movie;
		int32_t length = base::length ( each.name.get ( ) );
		int32_t frames = 0;
		int32_t first_bad = -1;

		path.add ( folder ).letter ( '/' ).add ( each.name.get ( ) );
		digest.add ( folder ).letter ( '/' ).add ( each.name.get ( ) ).add ( ".md5" );
		reference.add ( folder ).letter ( '/' );

		for ( int32_t i = 0; i < length - ( ivf ? 4 : 5 ); i++ )
			reference.letter ( each.name.get ( ) [ i ] );

		reference.add ( ".yuv" );

		bool digests = host::read_file ( digest.get ( ), expected );
		int32_t wrong = 1;

		if ( ( digests || host::read_file ( reference.get ( ), expected ) ) && host::read_file ( path.get ( ), movie.file ) && vp9_split ( movie, ivf ) )
			wrong = vp9_compare_stream ( movie, expected, digests, frames, first_bad );

		base::writer said;

		said.add ( each.name.get ( ) ).add ( " " ).number ( frames ).add ( " frames, " ).number ( wrong ).add ( " differ, first at frame " ).number ( first_bad ).add ( "\n" );
		host::print ( said.get ( ) );
		failed += wrong ? 1 : 0;
	}

	return failed;
}

bool proof::vp9_sample_plays ( ) {
	media::film movie;

	for ( int32_t i = 0; i < vp9_sample_size; i++ )
		movie.file.push ( vp9_sample [ i ] );

	if ( !media::mkv_read ( movie ) || !movie.vp9 || movie.frames.count ( ) != vp9_sample_frames || movie.width != 96 || movie.height != 64 )
		return false;

	media::vp9_decoder* decoder = new ( base::allocate ( sizeof ( media::vp9_decoder ) ) ) media::vp9_decoder ( );
	base::list < uint8_t > planes;
	int32_t frames = 0;
	bool fine = true;

	for ( const media::film_frame& packet : movie.packets ) {
		fine = fine && media::vp9_packet ( *decoder, movie.file.data ( ) + packet.at, packet.size );

		if ( !fine || decoder->shown < 0 )
			continue;

		uint8_t sum [ 16 ] = { };

		vp9_planes ( *decoder, planes );
		base::md5 ( planes.data ( ), planes.count ( ), sum );

		for ( int32_t i = 0; i < 16 && frames < vp9_sample_frames; i++ )
			fine = fine && sum [ i ] == vp9_sample_digests [ frames ] [ i ];

		frames++;
	}

	for ( int32_t cut = 1; cut < 400; cut += 37 ) {
		media::vp9_decoder* broken = new ( base::allocate ( sizeof ( media::vp9_decoder ) ) ) media::vp9_decoder ( );

		for ( const media::film_frame& packet : movie.packets ) {
			int32_t size = packet.size > cut ? packet.size - cut : 1;

			media::vp9_packet ( *broken, movie.file.data ( ) + packet.at, size );
		}

		broken->~vp9_decoder ( );
		base::release ( broken );
	}

	decoder->~vp9_decoder ( );
	base::release ( decoder );

	media::picture late;
	media::picture early;
	media::picture again;
	bool seeks = media::film_picture ( movie, vp9_sample_frames - 1, late ) && media::film_picture ( movie, 3, early ) && media::film_picture ( movie, vp9_sample_frames - 1, again ) && late.width == 96 && late.height == 64 && late.rgba.count ( ) == again.rgba.count ( );

	for ( int32_t i = 0; seeks && i < late.rgba.count ( ); i++ )
		seeks = late.rgba [ i ] == again.rgba [ i ];

	media::vp9_players_clear ( );

	return fine && frames == vp9_sample_frames && seeks;
}

bool proof::vp9_tiles_decode_in_parallel ( ) {
	media::film movie;

	for ( int32_t i = 0; i < vp9_tile_sample_size; i++ )
		movie.file.push ( vp9_tile_sample [ i ] );

	if ( !media::mkv_read ( movie ) || !movie.vp9 || movie.width != 512 || movie.height != 64 )
		return false;

	media::vp9_decoder* decoder = new ( base::allocate ( sizeof ( media::vp9_decoder ) ) ) media::vp9_decoder ( );
	base::list < uint8_t > planes;
	int32_t frames = 0;
	bool fine = true;
	bool tiled = false;

	for ( const media::film_frame& packet : movie.packets ) {
		fine = fine && media::vp9_packet ( *decoder, movie.file.data ( ) + packet.at, packet.size );
		tiled = tiled || decoder->tile_cols_log2 > 0;

		if ( !fine || decoder->shown < 0 )
			continue;

		uint8_t sum [ 16 ] = { };

		vp9_planes ( *decoder, planes );
		base::md5 ( planes.data ( ), planes.count ( ), sum );

		for ( int32_t i = 0; i < 16 && frames < vp9_tile_sample_frames; i++ )
			fine = fine && sum [ i ] == vp9_tile_sample_digests [ frames ] [ i ];

		frames++;
	}

	decoder->~vp9_decoder ( );
	base::release ( decoder );

	return fine && tiled && frames == vp9_tile_sample_frames;
}

bool proof::vp9_decodes_like_libvpx ( ) {
	char folder [ 512 ] = { };

	if ( host::environment_read ( "SLATE_VP9_DIR", folder, 512 ) && folder [ 0 ] && vp9_compare_folder ( folder ) != 0 )
		return false;

	return vp9_sample_plays ( );
}