#include "proof/mp3_proof/mp3_proof.h"
#include "proof/mp3_samples/mp3_samples.h"
#include "media/sound/mp3/mp3.h"
#include "base/math/math.h"
#include "host/files/files.h"
#include "host/environment/environment.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/memory/memory.h"

int32_t proof::mp3_compare_folder ( const char* folder ) {
	base::list < host::folder_entry > entries;
	int32_t failed = 0;

	if ( !host::list_folder ( folder, entries ) )
		return 1;

	for ( const host::folder_entry& each : entries ) {
		if ( !base::ends ( each.name.get ( ), ".mp3" ) )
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

		bool read = host::read_file ( path.get ( ), file ) && host::read_file ( reference.get ( ), expected ) && media::mp3_read ( file.data ( ), file.count ( ), decoded );
		int32_t wanted = expected.count ( ) / 4;
		bool same_length = read && decoded.samples.count ( ) == wanted;

		for ( int32_t i = 0; read && i < wanted && i < decoded.samples.count ( ); i++ ) {
			float truth = 0.0f;

			base::copy ( &truth, expected.data ( ) + i * 4, 4 );

			float error = decoded.samples [ i ] - truth;

			signal += static_cast < double > ( truth ) * truth;
			noise += static_cast < double > ( error ) * error;
			worst = base::most ( worst, base::absolute ( error ) );
		}

		double ratio = noise > 0.0 ? 10.0 * base::logarithm_wide ( signal / noise ) / 2.302585092994046 : 200.0;
		bool close = same_length && worst < 1.0e-3f && ratio > 60.0;
		base::writer said;

		said.add ( each.name.get ( ) ).add ( read ? " decoded " : " failed " ).number ( decoded.samples.count ( ) ).add ( " of " ).number ( wanted ).add ( " samples at " ).number ( decoded.rate ).add ( " Hz, worst " ).fixed ( worst, 7 ).add ( ", " ).fixed ( ratio, 1 ).add ( " dB\n" );
		host::print ( said.get ( ) );
		failed += close ? 0 : 1;
	}

	return failed;
}

bool proof::mp3_decodes_like_ffmpeg ( ) {
	char folder [ 512 ] = { };
	media::sound decoded;

	if ( host::environment_read ( "SLATE_MP3_DIR", folder, 512 ) && folder [ 0 ] && mp3_compare_folder ( folder ) != 0 )
		return false;

	bool read = media::mp3_is ( mp3_sample_tone, mp3_sample_tone_size ) && media::mp3_read ( mp3_sample_tone, mp3_sample_tone_size, decoded ) && decoded.rate == 44100 && decoded.channels == 2 && decoded.samples.count ( ) == mp3_sample_tone_frames * 2;
	double signal = 0.0;
	double noise = 0.0;

	for ( int32_t i = 2000; read && i < mp3_sample_tone_frames - 2000; i++ ) {
		double time = static_cast < double > ( i ) / 44100.0;
		float left = static_cast < float > ( 0.5 * base::sine_wide ( 6.283185307179586 * 440.0 * time ) );
		float right = static_cast < float > ( 0.25 * base::sine_wide ( 6.283185307179586 * 1000.0 * time ) );
		float error_left = decoded.samples [ i * 2 ] - left;
		float error_right = decoded.samples [ i * 2 + 1 ] - right;

		signal += static_cast < double > ( left ) * left + static_cast < double > ( right ) * right;
		noise += static_cast < double > ( error_left ) * error_left + static_cast < double > ( error_right ) * error_right;
	}

	bool clean = read && noise > 0.0 && signal / noise > 200.0;
	bool refused = !media::mp3_is ( mp3_sample_tone + 200, 300 ) && !media::mp3_read ( mp3_sample_tone, 100, decoded );

	return clean && refused;
}