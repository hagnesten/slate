#include "proof/vorbis_proof/vorbis_proof.h"
#include "proof/vorbis_samples/vorbis_samples.h"
#include "proof/vorbis_lsp_samples/vorbis_lsp_samples.h"
#include "media/sound/ogg/ogg.h"
#include "media/video/mkv/mkv.h"
#include "base/math/math.h"
#include "host/files/files.h"
#include "host/environment/environment.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/memory/memory.h"

int32_t proof::vorbis_compare_folder ( const char* folder ) {
	base::list < host::folder_entry > entries;
	int32_t failed = 0;

	if ( !host::list_folder ( folder, entries ) )
		return 1;

	for ( const host::folder_entry& each : entries ) {
		bool ogg = base::ends ( each.name.get ( ), ".ogg" );
		bool boxed = base::ends ( each.name.get ( ), ".mka" ) || base::ends ( each.name.get ( ), ".webm" );

		if ( !ogg && !boxed )
			continue;

		base::writer path;
		base::writer reference;
		base::list < uint8_t > file;
		base::list < uint8_t > expected;
		media::sound decoded;
		int32_t length = base::length ( each.name.get ( ) );
		int32_t cut = ogg ? 4 : base::ends ( each.name.get ( ), ".webm" ) ? 5 : 4;
		double signal = 0.0;
		double noise = 0.0;
		float worst = 0.0f;

		path.add ( folder ).letter ( '/' ).add ( each.name.get ( ) );
		reference.add ( folder ).letter ( '/' );

		for ( int32_t i = 0; i < length - cut; i++ )
			reference.letter ( each.name.get ( ) [ i ] );

		reference.add ( ".raw" );

		bool read = host::read_file ( path.get ( ), file ) && host::read_file ( reference.get ( ), expected );

		if ( read && ogg ) {
			read = media::ogg_read ( file.data ( ), file.count ( ), decoded );
		} else if ( read ) {
			media::film movie;

			movie.file = static_cast < base::list < uint8_t >&& > ( file );
			media::mkv_read ( movie );
			decoded = static_cast < media::sound&& > ( movie.audio );
			read = !decoded.samples.empty ( );
		}

		int32_t wanted = expected.count ( ) / 4;

		for ( int32_t i = 0; read && i < wanted && i < decoded.samples.count ( ); i++ ) {
			float truth = 0.0f;

			base::copy ( &truth, expected.data ( ) + i * 4, 4 );

			float error = decoded.samples [ i ] - truth;

			signal += static_cast < double > ( truth ) * truth;
			noise += static_cast < double > ( error ) * error;
			worst = base::most ( worst, base::absolute ( error ) );
		}

		double ratio = noise > 0.0 ? 10.0 * base::logarithm_wide ( signal / noise ) / 2.302585092994046 : 200.0;
		bool close = read && decoded.samples.count ( ) == wanted && worst < 1.0e-3f && ratio > 60.0;
		base::writer said;

		said.add ( each.name.get ( ) ).add ( read ? " decoded " : " failed " ).number ( decoded.samples.count ( ) ).add ( " of " ).number ( wanted ).add ( " samples at " ).number ( decoded.rate ).add ( " Hz, worst " ).fixed ( worst, 7 ).add ( ", " ).fixed ( ratio, 1 ).add ( " dB\n" );
		host::print ( said.get ( ) );
		failed += close ? 0 : 1;
	}

	return failed;
}

bool proof::vorbis_lacing_splits ( ) {
	const uint8_t xiph [ 12 ] = { 0x81, 0x00, 0x00, 0x82, 0x02, 0x02, 0x03, 1, 2, 3, 4, 5 };
	const uint8_t fixed [ 11 ] = { 0x81, 0x00, 0x00, 0x84, 0x01, 9, 9, 9, 8, 8, 8 };
	const uint8_t ebml [ 13 ] = { 0x81, 0x00, 0x00, 0x86, 0x02, 0x82, 0xC0, 1, 2, 3, 4, 5, 6 };
	const int32_t xiph_sizes [ 3 ] = { 2, 3, 0 };
	const int32_t ebml_sizes [ 3 ] = { 2, 3, 1 };
	bool fine = true;

	for ( int32_t kind = 0; kind < 3; kind++ ) {
		media::mkv_reader state;
		const uint8_t* block = kind == 0 ? xiph : kind == 1 ? fixed : ebml;
		int64_t size = kind == 0 ? 12 : kind == 1 ? 11 : 13;

		media::mkv_laced ( state, block, 0, size );

		if ( kind == 1 ) {
			fine = fine && state.packets.count ( ) == 2 && state.packet_sizes [ 0 ] == 3 && state.packet_sizes [ 1 ] == 3 && state.packets [ 1 ] [ 0 ] == 8;

			continue;
		}

		const int32_t* sizes = kind == 0 ? xiph_sizes : ebml_sizes;
		int32_t last = static_cast < int32_t > ( size ) - ( kind == 0 ? 7 : 7 ) - sizes [ 0 ] - sizes [ 1 ];

		fine = fine && state.packets.count ( ) == 3 && state.packet_sizes [ 0 ] == sizes [ 0 ] && state.packet_sizes [ 1 ] == sizes [ 1 ] && state.packet_sizes [ 2 ] == last;
	}

	return fine;
}

bool proof::vorbis_decodes_like_ffmpeg ( ) {
	char folder [ 512 ] = { };
	media::sound decoded;

	if ( host::environment_read ( "SLATE_VORBIS_DIR", folder, 512 ) && folder [ 0 ] && vorbis_compare_folder ( folder ) != 0 )
		return false;

	bool read = media::ogg_is ( vorbis_sample, vorbis_sample_size ) && media::ogg_read ( vorbis_sample, vorbis_sample_size, decoded ) && decoded.rate == 16000 && decoded.channels == 2 && decoded.samples.count ( ) == vorbis_sample_values;
	bool close = read;
	double energy = 0.0;

	for ( int32_t i = 0; close && i < 6; i++ )
		close = base::absolute ( decoded.samples [ vorbis_sample_picks [ i ] ] - vorbis_sample_expected [ i ] ) < 1.0e-5f;

	for ( int32_t i = 0; read && i < decoded.samples.count ( ); i++ )
		energy += static_cast < double > ( decoded.samples [ i ] ) * decoded.samples [ i ];

	bool level = read && base::absolute ( static_cast < float > ( energy / vorbis_sample_energy - 1.0 ) ) < 1.0e-4f;
	bool refused = !media::ogg_read ( vorbis_sample, 200, decoded );

	return close && level && refused && vorbis_lacing_splits ( ) && vorbis_lsp_floor_matches ( );
}

bool proof::vorbis_lsp_floor_matches ( ) {
	media::sound decoded;
	bool read = media::ogg_read ( vorbis_lsp_sample, vorbis_lsp_sample_size, decoded ) && decoded.rate == 44100 && decoded.channels == 1 && decoded.samples.count ( ) == vorbis_lsp_sample_values;
	bool close = read;
	double energy = 0.0;

	for ( int32_t i = 0; close && i < 6; i++ )
		close = base::absolute ( decoded.samples [ vorbis_lsp_sample_picks [ i ] ] - vorbis_lsp_sample_expected [ i ] ) < 1.0e-5f;

	for ( int32_t i = 0; read && i < decoded.samples.count ( ); i++ )
		energy += static_cast < double > ( decoded.samples [ i ] ) * decoded.samples [ i ];

	return close && base::absolute ( static_cast < float > ( energy / vorbis_lsp_sample_energy - 1.0 ) ) < 1.0e-4f;
}