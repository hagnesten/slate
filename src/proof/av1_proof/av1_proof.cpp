#include "proof/av1_proof/av1_proof.h"
#include "proof/hevc_proof/hevc_proof.h"
#include "proof/av1_samples/av1_samples.h"
#include "media/video/av1/av1_decode/av1_decode.h"
#include "media/video/av1/av1_film/av1_film.h"
#include "media/video/mov/mov.h"
#include "host/files/files.h"
#include "host/environment/environment.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/memory/memory.h"

void proof::av1_dump ( const media::av1_frame& frame ) {
	char path [ 512 ] = { };

	if ( !host::environment_read ( "SLATE_AV1_DUMP", path, 512 ) || !path [ 0 ] )
		return;

	base::list < uint8_t > bytes;
	int32_t planes = frame.mono ? 1 : 3;

	host::read_file ( path, bytes );

	for ( int32_t c = 0; c < planes; c++ ) {
		int32_t sx = c ? frame.sub_x : 0;
		int32_t sy = c ? frame.sub_y : 0;

		for ( int32_t y = 0; y < ( frame.height + sy ) >> sy; y++ ) {
			for ( int32_t x = 0; x < ( frame.upscaled_width + sx ) >> sx; x++ ) {
				uint16_t value = frame.planes [ c ] [ y * frame.stride [ c ] + x ];

				bytes.push ( static_cast < uint8_t > ( value & 255 ) );

				if ( frame.depth > 8 )
					bytes.push ( static_cast < uint8_t > ( value >> 8 ) );
			}
		}
	}

	host::write_file ( path, bytes.data ( ), bytes.count ( ) );
}

int32_t proof::av1_compare_file ( const char* stream, const char* digests, int32_t& frames, int32_t& first_bad ) {
	base::list < uint8_t > data;
	base::list < uint8_t > text;
	base::list < uint8_t > expected;

	frames = 0;
	first_bad = -1;

	if ( !host::read_file ( stream, data ) || !host::read_file ( digests, text ) || data.count ( ) < 32 )
		return 1;

	int32_t wanted = hevc_read_digests ( text, expected );
	media::av1_decoder* decoder = new ( base::allocate ( sizeof ( media::av1_decoder ) ) ) media::av1_decoder ( );
	int32_t wrong = 0;
	char filters [ 16 ] = { };

	if ( host::environment_read ( "SLATE_AV1_FILTERS", filters, 16 ) && filters [ 0 ] >= '0' && filters [ 0 ] <= '7' )
		decoder->filters = filters [ 0 ] - '0';

	int64_t header = data [ 6 ] | ( data [ 7 ] << 8 );
	int64_t at = header;

	while ( at + 12 <= data.count ( ) ) {
		int64_t size = static_cast < int64_t > ( data [ at ] ) | ( static_cast < int64_t > ( data [ at + 1 ] ) << 8 ) | ( static_cast < int64_t > ( data [ at + 2 ] ) << 16 ) | ( static_cast < int64_t > ( data [ at + 3 ] ) << 24 );

		at += 12;

		if ( at + size > data.count ( ) )
			break;

		bool fine = media::av1_decode_unit ( *decoder, data.data ( ) + at, size );
		const media::av1_frame* shown = media::av1_output ( *decoder );

		at += size;

		if ( !fine ) {
			wrong++;

			if ( first_bad < 0 )
				first_bad = frames;

			decoder->corrupt = false;
		}

		if ( !shown )
			continue;

		uint8_t sum [ 16 ] = { };

		media::av1_frame_md5 ( *shown, sum );
		av1_dump ( *shown );

		if ( frames >= wanted || !base::same ( sum, expected.data ( ) + frames * 16, 16 ) ) {
			wrong++;

			if ( first_bad < 0 )
				first_bad = frames;
		}

		frames++;
	}

	media::av1_release ( *decoder );
	decoder->~av1_decoder ( );
	base::release ( decoder );

	if ( frames != wanted )
		wrong += frames > wanted ? frames - wanted : wanted - frames;

	return wrong;
}

int32_t proof::av1_compare_folder ( const char* folder, const char* only ) {
	base::list < host::folder_entry > entries;
	int32_t failed = 0;
	int32_t files = 0;

	if ( !host::list_folder ( folder, entries ) )
		return 1;

	for ( const host::folder_entry& each : entries ) {
		const char* name = each.name.get ( );

		if ( !base::ends ( name, ".ivf" ) )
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
		base::writer said;

		said.add ( name ).add ( " " );
		host::print ( said.get ( ) );

		int32_t wrong = av1_compare_file ( path.get ( ), digest.get ( ), frames, first_bad );

		said.clear ( );
		said.number ( frames ).add ( " frames, " ).number ( wrong ).add ( " differ, first at frame " ).number ( first_bad ).add ( "\n" );
		host::print ( said.get ( ) );
		failed += wrong ? 1 : 0;
		files++;
	}

	base::writer total;

	total.add ( "av1 files " ).number ( files ).add ( ", failed " ).number ( failed ).add ( "\n" );
	host::print ( total.get ( ) );

	return failed;
}

bool proof::av1_sample_plays ( ) {
	media::film movie;

	for ( int32_t i = 0; i < av1_sample_size; i++ )
		movie.file.push ( av1_sample [ i ] );

	if ( !media::mov_read ( movie ) || !movie.av1 || movie.frames.count ( ) != av1_sample_frames || movie.width != 96 || movie.height != 64 )
		return false;

	media::av1_decoder* decoder = new ( base::allocate ( sizeof ( media::av1_decoder ) ) ) media::av1_decoder ( );
	bool fine = media::av1_setup ( *decoder, movie.setup.data ( ), movie.setup.count ( ) );
	int32_t frames = 0;
	media::picture early;
	media::picture late;

	for ( int32_t i = 0; i < movie.frames.count ( ); i++ ) {
		fine = fine && media::av1_decode_unit ( *decoder, movie.file.data ( ) + movie.frames [ i ].at, movie.frames [ i ].size );

		const media::av1_frame* shown = media::av1_output ( *decoder );

		if ( !shown )
			continue;

		uint8_t sum [ 16 ] = { };

		media::av1_frame_md5 ( *shown, sum );
		fine = fine && frames < av1_sample_frames && base::same ( sum, av1_sample_digests [ frames ], 16 );

		if ( frames == 2 )
			media::av1_picture_rgba ( *shown, early );

		if ( frames == 11 )
			media::av1_picture_rgba ( *shown, late );

		frames++;
	}

	media::av1_release ( *decoder );
	decoder->~av1_decoder ( );
	base::release ( decoder );
	fine = fine && frames == av1_sample_frames;

	media::picture shown;

	fine = fine && media::film_picture ( movie, 11, shown ) && shown.width == 96 && shown.height == 64 && shown.rgba.count ( ) == late.rgba.count ( ) && base::same ( shown.rgba.data ( ), late.rgba.data ( ), late.rgba.count ( ) );
	fine = fine && media::film_picture ( movie, 2, shown ) && shown.rgba.count ( ) == early.rgba.count ( ) && base::same ( shown.rgba.data ( ), early.rgba.data ( ), early.rgba.count ( ) );

	for ( int32_t cut = 1; cut < 400; cut += 29 ) {
		media::av1_decoder* broken = new ( base::allocate ( sizeof ( media::av1_decoder ) ) ) media::av1_decoder ( );

		media::av1_setup ( *broken, movie.setup.data ( ), movie.setup.count ( ) );

		for ( const media::film_frame& frame : movie.frames ) {
			int32_t length = frame.size < cut ? frame.size : cut;

			if ( !media::av1_decode_unit ( *broken, movie.file.data ( ) + frame.at, length ) )
				broken->corrupt = false;
		}

		media::av1_release ( *broken );
		broken->~av1_decoder ( );
		base::release ( broken );
	}

	media::av1_players_clear ( );

	return fine;
}

bool proof::av1_decodes_like_dav1d ( ) {
	char folder [ 512 ] = { };
	char only [ 128 ] = { };

	host::environment_read ( "SLATE_AV1_ONLY", only, 128 );

	if ( host::environment_read ( "SLATE_AV1_DIR", folder, 512 ) && folder [ 0 ] && av1_compare_folder ( folder, only ) != 0 )
		return false;

	return av1_sample_plays ( );
}