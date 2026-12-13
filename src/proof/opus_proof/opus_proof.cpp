#include "proof/opus_proof/opus_proof.h"
#include "proof/opus_samples/opus_samples.h"
#include "media/sound/ogg/ogg.h"
#include "media/sound/opus/opus.h"
#include "media/video/mkv/mkv.h"
#include "base/math/math.h"
#include "host/files/files.h"
#include "host/environment/environment.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/memory/memory.h"

int32_t proof::opus_stream_channels ( const uint8_t* data, int64_t size ) {
	base::list < uint8_t > joined;
	base::list < media::ogg_packet > packets;
	media::opus_head head;

	if ( !media::ogg_packets ( data, size, joined, packets ) || !media::opus_head_read ( joined.data ( ) + packets [ 0 ].at, packets [ 0 ].size, head ) )
		return 2;

	return head.channels;
}

int32_t proof::opus_compare_folder ( const char* folder ) {
	base::list < host::folder_entry > entries;
	int32_t failed = 0;

	if ( !host::list_folder ( folder, entries ) )
		return 1;

	for ( const host::folder_entry& each : entries ) {
		bool ogg = base::ends ( each.name.get ( ), ".ogg" ) || base::ends ( each.name.get ( ), ".opus" );
		bool boxed = base::ends ( each.name.get ( ), ".mka" ) || base::ends ( each.name.get ( ), ".webm" );

		if ( !ogg && !boxed )
			continue;

		base::writer path;
		base::writer reference;
		base::list < uint8_t > file;
		base::list < uint8_t > expected;
		base::list < float > truths;
		media::sound decoded;
		const char* name = each.name.get ( );
		int32_t length = base::length ( name );
		int32_t cut = base::ends ( name, ".webm" ) || base::ends ( name, ".opus" ) ? 5 : 4;
		double signal = 0.0;
		double noise = 0.0;
		float worst = 0.0f;
		int32_t channels = 2;

		path.add ( folder ).letter ( '/' ).add ( name );
		reference.add ( folder ).letter ( '/' );

		for ( int32_t i = 0; i < length - cut; i++ )
			reference.letter ( name [ i ] );

		reference.add ( ".raw" );

		bool read = host::read_file ( path.get ( ), file ) && host::read_file ( reference.get ( ), expected );

		if ( read && ogg ) {
			channels = opus_stream_channels ( file.data ( ), file.count ( ) );
			read = media::ogg_read ( file.data ( ), file.count ( ), decoded );
		} else if ( read ) {
			media::film movie;

			movie.file = static_cast < base::list < uint8_t >&& > ( file );
			media::mkv_read ( movie );
			decoded = static_cast < media::sound&& > ( movie.audio );
			channels = decoded.channels;
			read = !decoded.samples.empty ( );
		}

		int32_t values = expected.count ( ) / 4;
		int32_t frames = values / base::most ( 1, channels );
		float* raw = reinterpret_cast < float* > ( expected.data ( ) );

		if ( channels == 6 )
			for ( int32_t f = 0; f < frames; f++ ) {
				float* at = raw + f * 6;
				float ordered [ 6 ] = { at [ 0 ], at [ 2 ], at [ 1 ], at [ 4 ], at [ 5 ], at [ 3 ] };

				for ( int32_t c = 0; c < 6; c++ )
					at [ c ] = ordered [ c ];
			}

		media::sound_fold ( raw, frames, channels, channels == 1 ? 1 : 2, truths );

		int32_t wanted = truths.count ( );

		for ( int32_t i = 0; read && i < wanted && i < decoded.samples.count ( ); i++ ) {
			float truth = truths [ i ];
			float error = decoded.samples [ i ] - truth;

			signal += static_cast < double > ( truth ) * truth;
			noise += static_cast < double > ( error ) * error;
			worst = base::most ( worst, base::absolute ( error ) );
		}

		double ratio = noise > 0.0 ? 10.0 * base::logarithm_wide ( signal / noise ) / 2.302585092994046 : 200.0;
		bool close = read && decoded.samples.count ( ) == wanted && worst < 1.0e-3f && ratio > 60.0;
		base::writer said;

		said.add ( name ).add ( read ? " decoded " : " failed " ).number ( decoded.samples.count ( ) ).add ( " of " ).number ( wanted ).add ( " samples at " ).number ( decoded.rate ).add ( " Hz, worst " ).fixed ( worst, 7 ).add ( ", " ).fixed ( ratio, 1 ).add ( " dB\n" );
		host::print ( said.get ( ) );
		failed += close ? 0 : 1;
	}

	return failed;
}

bool proof::opus_framing_splits ( ) {
	const uint8_t single [ 4 ] = { 0xFC, 1, 2, 3 };
	const uint8_t pair [ 5 ] = { 0xFD, 1, 2, 3, 4 };
	const uint8_t sized [ 6 ] = { 0xFE, 1, 9, 8, 7, 6 };
	const uint8_t padded [ 8 ] = { 0xFF, 0x43, 2, 1, 2, 3, 0, 0 };
	const uint8_t varied [ 8 ] = { 0xFF, 0x83, 1, 2, 9, 8, 8, 7 };
	const uint8_t delimited [ 6 ] = { 0xFC, 3, 1, 2, 3, 0xAA };
	const uint8_t odd [ 4 ] = { 0xFD, 1, 2, 3 };
	media::opus_frames frames;
	bool fine = true;

	fine = fine && media::opus_frames_read ( single, 4, false, frames ) && frames.count == 1 && frames.sizes [ 0 ] == 3 && frames.used == 4;
	fine = fine && media::opus_frames_read ( pair, 5, false, frames ) && frames.count == 2 && frames.sizes [ 1 ] == 2 && frames.data [ 1 ] [ 0 ] == 3;
	fine = fine && media::opus_frames_read ( sized, 6, false, frames ) && frames.sizes [ 0 ] == 1 && frames.sizes [ 1 ] == 3 && frames.data [ 1 ] [ 0 ] == 8;
	fine = fine && media::opus_frames_read ( padded, 8, false, frames ) && frames.count == 3 && frames.sizes [ 2 ] == 1 && frames.used == 8;
	fine = fine && media::opus_frames_read ( varied, 8, false, frames ) && frames.count == 3 && frames.sizes [ 0 ] == 1 && frames.sizes [ 1 ] == 2 && frames.sizes [ 2 ] == 1;
	fine = fine && media::opus_frames_read ( delimited, 6, true, frames ) && frames.count == 1 && frames.sizes [ 0 ] == 3 && frames.used == 5;
	fine = fine && !media::opus_frames_read ( odd, 4, false, frames );
	fine = fine && media::opus_frame_samples ( 0xFC ) == 960 && media::opus_frame_samples ( 0x80 ) == 120 && media::opus_frame_samples ( 0x18 ) == 2880 && media::opus_frame_samples ( 0x60 ) == 480;

	return fine;
}

bool proof::opus_decodes_like_libopus ( ) {
	char folder [ 512 ] = { };

	media::sound decoded;

	if ( host::environment_read ( "SLATE_OPUS_DIR", folder, 512 ) && folder [ 0 ] && opus_compare_folder ( folder ) != 0 )
		return false;

	bool read = media::ogg_is ( opus_sample, opus_sample_size ) && media::ogg_read ( opus_sample, opus_sample_size, decoded ) && decoded.rate == 48000 && decoded.channels == 2 && decoded.samples.count ( ) == opus_sample_values;
	bool close = read;
	double energy = 0.0;

	for ( int32_t i = 0; close && i < 6; i++ )
		close = base::absolute ( decoded.samples [ opus_sample_picks [ i ] ] - opus_sample_expected [ i ] ) < 1.0e-5f;

	for ( int32_t i = 0; read && i < decoded.samples.count ( ); i++ )
		energy += static_cast < double > ( decoded.samples [ i ] ) * decoded.samples [ i ];

	bool level = read && base::absolute ( static_cast < float > ( energy / opus_sample_energy - 1.0 ) ) < 1.0e-4f;
	bool refused = !media::ogg_read ( opus_sample, 120, decoded );

	return close && level && refused && opus_framing_splits ( );
}