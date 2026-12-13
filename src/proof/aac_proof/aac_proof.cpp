#include "proof/aac_proof/aac_proof.h"
#include "proof/aac_samples/aac_samples.h"
#include "proof/aac_he_samples/aac_he_samples.h"
#include "media/sound/aac/aac.h"
#include "media/video/mov/mov.h"
#include "media/video/mkv/mkv.h"
#include "base/math/math.h"
#include "host/files/files.h"
#include "host/environment/environment.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/memory/memory.h"

int32_t proof::aac_compare_folder ( const char* folder ) {
	base::list < host::folder_entry > entries;
	int32_t failed = 0;

	if ( !host::list_folder ( folder, entries ) )
		return 1;

	for ( const host::folder_entry& each : entries ) {
		bool adts = base::ends ( each.name.get ( ), ".aac" );
		bool quick = base::ends ( each.name.get ( ), ".m4a" ) || base::ends ( each.name.get ( ), ".mp4" ) || base::ends ( each.name.get ( ), ".mov" );
		bool boxed = base::ends ( each.name.get ( ), ".mkv" );

		if ( !adts && !quick && !boxed )
			continue;

		base::writer path;
		base::writer reference;
		base::list < uint8_t > file;
		base::list < uint8_t > expected;
		media::sound decoded;
		int32_t length = base::length ( each.name.get ( ) );
		double signal = 0.0;
		double noise = 0.0;
		float worst = 0.0f;

		path.add ( folder ).letter ( '/' ).add ( each.name.get ( ) );
		reference.add ( folder ).letter ( '/' );

		for ( int32_t i = 0; i < length - 4; i++ )
			reference.letter ( each.name.get ( ) [ i ] );

		reference.add ( ".raw" );

		bool read = host::read_file ( path.get ( ), file );

		if ( read && adts ) {
			read = media::aac_read ( file.data ( ), file.count ( ), decoded );
		} else if ( read ) {
			media::film movie;

			movie.file = static_cast < base::list < uint8_t >&& > ( file );

			if ( quick )
				media::mov_read ( movie );
			else
				media::mkv_read ( movie );

			decoded = static_cast < media::sound&& > ( movie.audio );
			read = !decoded.samples.empty ( );
		}
		bool compared = read && host::read_file ( reference.get ( ), expected );
		int32_t wanted = expected.count ( ) / 4;
		int32_t step = decoded.channels == 1 && wanted == 2 * decoded.samples.count ( ) ? 2 : 1;

		wanted /= step;

		for ( int32_t i = 0; compared && i < wanted && i < decoded.samples.count ( ); i++ ) {
			float truth = 0.0f;

			base::copy ( &truth, expected.data ( ) + i * step * 4, 4 );

			float error = decoded.samples [ i ] - truth;

			signal += static_cast < double > ( truth ) * truth;
			noise += static_cast < double > ( error ) * error;
			worst = base::most ( worst, base::absolute ( error ) );
		}

		double ratio = noise > 0.0 ? 10.0 * base::logarithm_wide ( signal / noise ) / 2.302585092994046 : 200.0;
		bool close = compared ? decoded.samples.count ( ) == wanted && worst < 1.0e-3f && ratio > 60.0 : read;
		base::writer said;

		said.add ( each.name.get ( ) ).add ( read ? " decoded " : " failed " ).number ( decoded.samples.count ( ) ).add ( " of " ).number ( wanted ).add ( " samples at " ).number ( decoded.rate ).add ( " Hz, worst " ).fixed ( worst, 7 ).add ( ", " ).fixed ( ratio, 1 ).add ( " dB\n" );
		host::print ( said.get ( ) );
		failed += close ? 0 : 1;
	}

	return failed;
}

bool proof::aac_decodes_like_ffmpeg ( ) {
	char folder [ 512 ] = { };

	media::sound decoded;

	if ( host::environment_read ( "SLATE_AAC_DIR", folder, 512 ) && folder [ 0 ] && aac_compare_folder ( folder ) != 0 )
		return false;

	bool read = media::aac_is ( aac_sample, aac_sample_size ) && media::aac_read ( aac_sample, aac_sample_size, decoded ) && decoded.rate == 22050 && decoded.channels == 2 && decoded.samples.count ( ) == aac_sample_values;
	bool close = read;
	double energy = 0.0;

	for ( int32_t i = 0; close && i < 6; i++ )
		close = base::absolute ( decoded.samples [ aac_sample_picks [ i ] ] - aac_sample_expected [ i ] ) < 1.0e-5f;

	for ( int32_t i = 0; read && i < decoded.samples.count ( ); i++ )
		energy += static_cast < double > ( decoded.samples [ i ] ) * decoded.samples [ i ];

	bool level = read && base::absolute ( static_cast < float > ( energy / aac_sample_energy - 1.0 ) ) < 1.0e-4f;
	bool refused = !media::aac_is ( aac_sample + 3, 200 ) && !media::aac_read ( aac_sample, 6, decoded );

	return close && level && refused && aac_parametric_matches ( );
}

bool proof::aac_parametric_matches ( ) {
	media::sound decoded;
	bool read = media::aac_read ( aac_he_sample, aac_he_sample_size, decoded ) && decoded.rate == 44100 && decoded.channels == 2 && decoded.samples.count ( ) == aac_he_sample_values;
	bool close = read;
	double energy = 0.0;

	for ( int32_t i = 0; close && i < 6; i++ )
		close = base::absolute ( decoded.samples [ aac_he_sample_picks [ i ] ] - aac_he_sample_expected [ i ] ) < 1.0e-4f;

	for ( int32_t i = 0; read && i < decoded.samples.count ( ); i++ )
		energy += static_cast < double > ( decoded.samples [ i ] ) * decoded.samples [ i ];

	return close && base::absolute ( static_cast < float > ( energy / aac_he_sample_energy - 1.0 ) ) < 1.0e-4f;
}