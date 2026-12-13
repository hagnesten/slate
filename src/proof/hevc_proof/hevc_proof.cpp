#include "proof/hevc_proof/hevc_proof.h"
#include "proof/hevc_samples/hevc_samples.h"
#include "media/video/hevc/hevc_decode/hevc_decode.h"
#include "media/video/hevc/hevc_film/hevc_film.h"
#include "media/video/mov/mov.h"
#include "host/files/files.h"
#include "host/environment/environment.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/memory/memory.h"

int32_t proof::hevc_hex ( char letter ) {
	if ( letter >= '0' && letter <= '9' )
		return letter - '0';

	if ( letter >= 'a' && letter <= 'f' )
		return letter - 'a' + 10;

	if ( letter >= 'A' && letter <= 'F' )
		return letter - 'A' + 10;

	return -1;
}

int32_t proof::hevc_read_digests ( const base::list < uint8_t >& text, base::list < uint8_t >& digests ) {
	int32_t count = 0;
	int32_t at = 0;

	while ( at < text.count ( ) ) {
		int32_t end = at;

		while ( end < text.count ( ) && text [ end ] != '\n' )
			end++;

		if ( text [ at ] != '#' ) {
			int32_t stop = end;

			while ( stop > at && ( text [ stop - 1 ] == '\r' || text [ stop - 1 ] == ' ' ) )
				stop--;

			if ( stop - at >= 32 ) {
				bool fine = true;

				for ( int32_t i = 0; i < 16; i++ ) {
					int32_t high = hevc_hex ( static_cast < char > ( text [ stop - 32 + i * 2 ] ) );
					int32_t low = hevc_hex ( static_cast < char > ( text [ stop - 31 + i * 2 ] ) );

					fine = fine && high >= 0 && low >= 0;
					digests.push ( static_cast < uint8_t > ( ( high << 4 ) | ( low < 0 ? 0 : low ) ) );
				}

				if ( fine )
					count++;
			}
		}

		at = end + 1;
	}

	return count;
}

void proof::hevc_dump ( const media::hevc_picture& picture ) {
	char path [ 512 ] = { };

	if ( !host::environment_read ( "SLATE_HEVC_DUMP", path, 512 ) || !path [ 0 ] )
		return;

	base::list < uint8_t > bytes;
	base::list < uint8_t > old;
	int32_t planes = picture.chroma_format == 0 ? 1 : 3;
	int32_t sub_x = picture.chroma_format == 1 || picture.chroma_format == 2 ? 1 : 0;
	int32_t sub_y = picture.chroma_format == 1 ? 1 : 0;

	host::read_file ( path, old );
	bytes = old;

	for ( int32_t c = 0; c < planes; c++ ) {
		int32_t sx = c ? sub_x : 0;
		int32_t sy = c ? sub_y : 0;

		for ( int32_t y = picture.crop_top >> sy; y < ( picture.height - picture.crop_bottom ) >> sy; y++ ) {
			for ( int32_t x = picture.crop_left >> sx; x < ( picture.width - picture.crop_right ) >> sx; x++ ) {
				uint16_t value = picture.planes [ c ] [ y * picture.stride [ c ] + x ];

				bytes.push ( static_cast < uint8_t > ( value & 255 ) );

				if ( picture.depth > 8 )
					bytes.push ( static_cast < uint8_t > ( value >> 8 ) );
			}
		}
	}

	host::write_file ( path, bytes.data ( ), bytes.count ( ) );
}

int32_t proof::hevc_compare_file ( const char* stream, const char* digests, int32_t& frames, int32_t& first_bad ) {
	base::list < uint8_t > data;
	base::list < uint8_t > text;
	base::list < uint8_t > expected;

	frames = 0;
	first_bad = -1;

	if ( !host::read_file ( stream, data ) || !host::read_file ( digests, text ) )
		return 1;

	int32_t wanted = hevc_read_digests ( text, expected );
	media::hevc_decoder* decoder = new ( base::allocate ( sizeof ( media::hevc_decoder ) ) ) media::hevc_decoder ( );
	int32_t wrong = 0;
	int64_t at = 0;

	while ( at < data.count ( ) ) {
		int64_t end = at + 3;

		while ( end < data.count ( ) && !( end + 3 <= data.count ( ) && data [ end ] == 0 && data [ end + 1 ] == 0 && data [ end + 2 ] == 1 ) )
			end++;

		if ( end > data.count ( ) )
			end = data.count ( );

		media::hevc_packet ( *decoder, data.data ( ) + at, end - at, 0 );

		for ( int32_t index : decoder->ready ) {
			uint8_t sum [ 16 ] = { };

			media::hevc_frame_md5 ( decoder->pool [ index ], sum );
			hevc_dump ( decoder->pool [ index ] );

			if ( frames >= wanted || !base::same ( sum, expected.data ( ) + frames * 16, 16 ) ) {
				wrong++;

				if ( first_bad < 0 )
					first_bad = frames;
			}

			frames++;
		}

		media::hevc_release ( *decoder );
		at = end;
	}

	media::hevc_end ( *decoder );

	for ( int32_t index : decoder->ready ) {
		uint8_t sum [ 16 ] = { };

		media::hevc_frame_md5 ( decoder->pool [ index ], sum );
		hevc_dump ( decoder->pool [ index ] );

		if ( frames >= wanted || !base::same ( sum, expected.data ( ) + frames * 16, 16 ) ) {
			wrong++;

			if ( first_bad < 0 )
				first_bad = frames;
		}

		frames++;
	}

	media::hevc_release ( *decoder );
	decoder->~hevc_decoder ( );
	base::release ( decoder );

	if ( frames != wanted )
		wrong += frames > wanted ? frames - wanted : wanted - frames;

	return wrong;
}

int32_t proof::hevc_compare_folder ( const char* folder, const char* only ) {
	base::list < host::folder_entry > entries;
	int32_t failed = 0;

	if ( !host::list_folder ( folder, entries ) )
		return 1;

	for ( const host::folder_entry& each : entries ) {
		const char* name = each.name.get ( );
		bool bit = base::ends ( name, ".bit" );
		bool bin = base::ends ( name, ".bin" );

		if ( !bit && !bin )
			continue;

		if ( only && only [ 0 ] && !base::starts ( name, only ) )
			continue;

		base::writer path;
		base::writer digest;
		int32_t length = base::length ( name );

		path.add ( folder ).letter ( '/' ).add ( name );
		digest.add ( folder ).letter ( '/' );

		for ( int32_t i = 0; i < length - 4; i++ )
			digest.letter ( name [ i ] );

		digest.add ( ".md5" );

		base::list < uint8_t > probe;
		base::list < uint8_t > sums;

		if ( !host::read_file ( digest.get ( ), probe ) || hevc_read_digests ( probe, sums ) == 0 )
			continue;

		int32_t frames = 0;
		int32_t first_bad = -1;
		int32_t wrong = hevc_compare_file ( path.get ( ), digest.get ( ), frames, first_bad );
		base::writer said;

		said.add ( name ).add ( " " ).number ( frames ).add ( " frames, " ).number ( wrong ).add ( " differ, first at frame " ).number ( first_bad ).add ( "\n" );
		host::print ( said.get ( ) );
		failed += wrong ? 1 : 0;
	}

	return failed;
}

bool proof::hevc_sample_plays ( ) {
	media::film movie;

	for ( int32_t i = 0; i < hevc_sample_size; i++ )
		movie.file.push ( hevc_sample [ i ] );

	if ( !media::mov_read ( movie ) || !movie.hevc || movie.frames.count ( ) != hevc_sample_frames || movie.width != 96 || movie.height != 64 )
		return false;

	media::hevc_decoder* decoder = new ( base::allocate ( sizeof ( media::hevc_decoder ) ) ) media::hevc_decoder ( );
	int32_t length_size = 4;
	int32_t frames = 0;
	bool fine = media::hevc_setup ( *decoder, movie.setup.data ( ), movie.setup.count ( ), length_size );
	media::picture early;
	media::picture late;

	for ( int32_t i = 0; i <= movie.frames.count ( ); i++ ) {
		if ( i < movie.frames.count ( ) )
			media::hevc_packet ( *decoder, movie.file.data ( ) + movie.frames [ i ].at, movie.frames [ i ].size, length_size );
		else
			media::hevc_end ( *decoder );

		for ( int32_t index : decoder->ready ) {
			uint8_t sum [ 16 ] = { };

			media::hevc_frame_md5 ( decoder->pool [ index ], sum );
			fine = fine && frames < hevc_sample_frames && base::same ( sum, hevc_sample_digests [ frames ], 16 );

			if ( frames == 2 )
				media::hevc_picture_rgba ( decoder->pool [ index ], early );

			if ( frames == 11 )
				media::hevc_picture_rgba ( decoder->pool [ index ], late );

			frames++;
		}

		media::hevc_release ( *decoder );
	}

	decoder->~hevc_decoder ( );
	base::release ( decoder );
	fine = fine && frames == hevc_sample_frames;

	media::picture shown;

	fine = fine && media::film_picture ( movie, 11, shown ) && shown.width == 96 && shown.height == 64 && shown.rgba.count ( ) == late.rgba.count ( ) && base::same ( shown.rgba.data ( ), late.rgba.data ( ), late.rgba.count ( ) );
	fine = fine && media::film_picture ( movie, 2, shown ) && shown.rgba.count ( ) == early.rgba.count ( ) && base::same ( shown.rgba.data ( ), early.rgba.data ( ), early.rgba.count ( ) );

	for ( int32_t cut = 1; cut < 300; cut += 23 ) {
		media::hevc_decoder* broken = new ( base::allocate ( sizeof ( media::hevc_decoder ) ) ) media::hevc_decoder ( );

		media::hevc_setup ( *broken, movie.setup.data ( ), movie.setup.count ( ), length_size );

		for ( const media::film_frame& frame : movie.frames ) {
			base::list < uint8_t > part;

			for ( int32_t i = 0; i < frame.size && i < cut; i++ )
				part.push ( movie.file [ frame.at + i ] );

			if ( part.count ( ) >= 4 ) {
				int32_t length = part.count ( ) - 4;

				part [ 0 ] = static_cast < uint8_t > ( length >> 24 );
				part [ 1 ] = static_cast < uint8_t > ( length >> 16 );
				part [ 2 ] = static_cast < uint8_t > ( length >> 8 );
				part [ 3 ] = static_cast < uint8_t > ( length );
			}

			media::hevc_packet ( *broken, part.data ( ), part.count ( ), length_size );
			media::hevc_release ( *broken );
		}

		media::hevc_end ( *broken );
		media::hevc_release ( *broken );
		broken->~hevc_decoder ( );
		base::release ( broken );
	}

	media::hevc_players_clear ( );

	return fine;
}

bool proof::hevc_decodes_like_ffmpeg ( ) {
	char folder [ 512 ] = { };
	char only [ 128 ] = { };

	host::environment_read ( "SLATE_HEVC_ONLY", only, 128 );

	if ( host::environment_read ( "SLATE_HEVC_DIR", folder, 512 ) && folder [ 0 ] && hevc_compare_folder ( folder, only ) != 0 )
		return false;

	return hevc_sample_plays ( );
}