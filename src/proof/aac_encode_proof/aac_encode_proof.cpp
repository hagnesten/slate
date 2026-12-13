#include "proof/aac_encode_proof/aac_encode_proof.h"
#include "media/sound/aac_encode/aac_encode.h"
#include "media/sound/aac/aac.h"
#include "media/video/mov/mov.h"
#include "media/video/avc_encode/avc_encoder/avc_encoder.h"
#include "base/math/math.h"
#include "base/writer/writer.h"
#include "host/files/files.h"
#include "host/environment/environment.h"
#include "base/memory/memory.h"

void proof::aac_test_signal ( base::list < float >& out, int32_t rate, int32_t channels, int32_t frames ) {
	uint32_t seed = 12345u;
	double pi = 3.141592653589793;

	out.resize ( frames * channels );

	for ( int32_t i = 0; i < frames; i++ ) {
		double time = static_cast < double > ( i ) / rate;
		double sweep = 0.12 * base::sine_wide ( 2.0 * pi * ( 220.0 * time + 900.0 * time * time ) );
		double chord = 0.06 * base::sine_wide ( 2.0 * pi * 440.0 * time ) + 0.04 * base::sine_wide ( 2.0 * pi * 660.0 * time );
		int32_t beat = i % ( rate / 2 );
		double click = beat < 400 ? 0.8 * base::exponent_wide ( -static_cast < double > ( beat ) / 60.0 ) * base::sine_wide ( 2.0 * pi * 3000.0 * time ) : 0.0;

		for ( int32_t c = 0; c < channels; c++ ) {
			seed = seed * 1664525u + 1013904223u;

			double noise = ( static_cast < double > ( seed >> 8 ) / 16777216.0 - 0.5 ) * 0.02;

			out [ i * channels + c ] = static_cast < float > ( ( c == 0 ? sweep : chord ) + click + noise );
		}
	}
}

double proof::aac_round_trip ( int32_t rate, int32_t channels, int32_t bitrate, int32_t& short_blocks, int32_t& packets ) {
	base::list < float > input;
	int32_t frames = rate * 2 + 777;
	media::aac_encoder* encoder = new ( base::allocate ( sizeof ( media::aac_encoder ) ) ) media::aac_encoder ( );
	base::list < base::list < uint8_t > > coded;
	uint8_t config [ 2 ] = { };

	aac_test_signal ( input, rate, channels, frames );
	media::aac_encoder_start ( *encoder, rate, channels, bitrate );
	media::aac_specific_config ( *encoder, config );

	for ( int32_t at = 0; at < frames; at += 1500 ) {
		int32_t count = frames - at < 1500 ? frames - at : 1500;

		media::aac_encode_push ( *encoder, input.data ( ) + at * channels, count, coded );
	}

	media::aac_encode_finish ( *encoder, coded );
	encoder->~aac_encoder ( );
	base::release ( encoder );

	base::list < const uint8_t* > pointers;
	base::list < int32_t > sizes;
	media::sound decoded;

	short_blocks = 0;
	packets = coded.count ( );

	for ( const base::list < uint8_t >& packet : coded ) {
		pointers.push ( packet.data ( ) );
		sizes.push ( packet.count ( ) );

		int32_t sequence = channels == 2 ? ( packet [ 1 ] >> 5 ) & 3 : -1;

		short_blocks += sequence == 2 ? 1 : 0;
	}

	char folder [ 512 ] = { };

	if ( host::environment_read ( "SLATE_AAC_OUT", folder, 512 ) && folder [ 0 ] ) {
		base::list < uint8_t > adts;

		for ( const base::list < uint8_t >& packet : coded ) {
			int32_t length = packet.count ( ) + 7;
			int32_t index = media::aac_rate_index ( rate );

			adts.push ( 0xFF );
			adts.push ( 0xF1 );
			adts.push ( static_cast < uint8_t > ( 1 << 6 | index << 2 | channels >> 2 ) );
			adts.push ( static_cast < uint8_t > ( ( channels & 3 ) << 6 | length >> 11 ) );
			adts.push ( static_cast < uint8_t > ( length >> 3 ) );
			adts.push ( static_cast < uint8_t > ( ( length & 7 ) << 5 | 0x1F ) );
			adts.push ( 0xFC );

			for ( uint8_t each : packet )
				adts.push ( each );
		}

		base::writer path;

		path.add ( folder ).add ( "/slate_" ).number ( rate ).add ( "_" ).number ( channels ).add ( ".aac" );
		host::write_file ( path.get ( ), adts.data ( ), adts.count ( ) );
	}

	if ( !media::aac_packets ( config, 2, pointers, sizes, decoded ) || decoded.channels != channels )
		return -1.0;

	double signal = 0.0;
	double noise = 0.0;

	for ( int32_t i = 0; i < frames * channels; i++ ) {
		int32_t at = i + 1024 * channels;

		if ( at >= decoded.samples.count ( ) )
			return -2.0;

		double truth = input [ i ];
		double error = decoded.samples [ at ] - truth;

		signal += truth * truth;
		noise += error * error;
	}

	return noise > 0.0 ? 10.0 * base::logarithm_wide ( signal / noise ) / 2.302585092994046 : 200.0;
}

double proof::aac_transform_trip ( bool shorts ) {
	media::aac_encoder* encoder = new ( base::allocate ( sizeof ( media::aac_encoder ) ) ) media::aac_encoder ( );
	media::aac_history history;
	base::list < float > input;
	float out [ media::aac_frame_lines ] = { };
	double signal = 0.0;
	double noise = 0.0;
	int32_t blocks = 12;

	aac_test_signal ( input, 48000, 1, blocks * media::aac_frame_lines );
	media::aac_encoder_start ( *encoder, 48000, 1, 64000 );

	for ( int32_t b = 0; b < blocks; b++ ) {
		float* chunk = encoder->chunks [ 0 ];

		for ( int32_t i = 0; i < 2 * media::aac_frame_lines; i++ ) {
			int32_t at = ( b - 1 ) * media::aac_frame_lines + i;

			chunk [ i ] = at >= 0 ? input [ at ] : 0.0f;
		}

		int32_t sequence = shorts ? media::aac_eight_short : media::aac_only_long;

		media::aac_analyze ( *encoder, 0, sequence );
		media::aac_bank_run ( encoder->bank, history, sequence, 0, encoder->spectrum [ 0 ], out );

		for ( int32_t i = 0; b > 1 && i < media::aac_frame_lines; i++ ) {
			double truth = input [ ( b - 1 ) * media::aac_frame_lines + i ];
			double error = out [ i ] - truth;

			signal += truth * truth;
			noise += error * error;
		}
	}

	encoder->~aac_encoder ( );
	base::release ( encoder );

	return noise > 0.0 ? 10.0 * base::logarithm_wide ( signal / noise ) / 2.302585092994046 : 200.0;
}

bool proof::mp4_carries_aac ( ) {
	media::avc_encoder* coder = new ( base::allocate ( sizeof ( media::avc_encoder ) ) ) media::avc_encoder ( );
	media::mov_writer made;
	media::picture frame;
	base::list < uint8_t > setup;
	base::list < uint8_t > packed;
	base::list < float > tone;
	int32_t rate = 48000;
	int32_t per_frame = rate / 25;

	frame.width = 64;
	frame.height = 48;
	frame.rgba.resize ( 64 * 48 * 4 );

	for ( int32_t i = 0; i < frame.rgba.count ( ); i++ )
		frame.rgba [ i ] = static_cast < uint8_t > ( ( i * 7 ) & 255 );

	aac_test_signal ( tone, rate, 2, per_frame * 25 );
	media::avc_encode_begin ( *coder, 64, 48, 80 );
	media::avc_encode_setup ( *coder, setup );
	media::mov_begin ( made, coder->width, coder->height, 25.0, rate, true );
	media::mov_coded ( made, setup.data ( ), setup.count ( ) );

	for ( int32_t i = 0; i < 25; i++ ) {
		media::avc_encode_frame ( *coder, frame, packed );
		media::mov_frame ( made, packed.data ( ), packed.count ( ) );

		if ( i > 0 )
			media::mov_not_key ( made );

		media::mov_sound ( made, tone.data ( ) + i * per_frame * 2, per_frame );
	}

	media::mov_end ( made );
	coder->~avc_encoder ( );
	base::release ( coder );

	char folder [ 512 ] = { };

	if ( host::environment_read ( "SLATE_AAC_OUT", folder, 512 ) && folder [ 0 ] ) {
		base::writer path;

		path.add ( folder ).add ( "/slate_sound.mp4" );
		host::write_file ( path.get ( ), made.file.data ( ), made.file.count ( ) );
	}

	media::film read;
	bool named = false;

	for ( int32_t i = 0; i + 8 < made.file.count ( ); i++ )
		named = named || ( media::mov_number ( made.file.data ( ) + i, 4 ) == media::mov_name ( "mp4a" ) && media::mov_number ( made.file.data ( ) + i + 4, 4 ) == 0 );

	read.file = made.file;

	if ( !named || !made.open.empty ( ) || made.sound_coder || !media::mov_read ( read ) || read.audio.rate != rate || read.audio.channels != 2 || read.frames.count ( ) != 25 )
		return false;

	double signal = 0.0;
	double noise = 0.0;
	int32_t expected = per_frame * 25 * 2;

	for ( int32_t i = 0; i < expected && i < read.audio.samples.count ( ); i++ ) {
		double error = read.audio.samples [ i ] - tone [ i ];

		signal += static_cast < double > ( tone [ i ] ) * tone [ i ];
		noise += error * error;
	}

	double quality = noise > 0.0 ? 10.0 * base::logarithm_wide ( signal / noise ) / 2.302585092994046 : 200.0;
	base::writer said;

	said.add ( "mp4 sound: " ).number ( read.audio.samples.count ( ) / 2 ).add ( " frames, " ).fixed ( quality, 1 ).add ( " dB\n" );
	host::print ( said.get ( ) );

	return read.audio.samples.count ( ) == expected && quality > 25.0;
}

bool proof::aac_encodes_and_decodes ( ) {
	const int32_t rates [ 3 ] = { 44100, 48000, 32000 };
	double long_trip = aac_transform_trip ( false );
	double short_trip = aac_transform_trip ( true );
	bool fine = long_trip > 120.0 && short_trip > 120.0;
	base::writer trip;

	trip.add ( "aac transform alone: long " ).fixed ( long_trip, 1 ).add ( " dB, short " ).fixed ( short_trip, 1 ).add ( " dB\n" );
	host::print ( trip.get ( ) );

	for ( int32_t r = 0; r < 3; r++ ) {
		for ( int32_t channels = 1; channels <= 2; channels++ ) {
			int32_t shorts = 0;
			int32_t packets = 0;
			double quality = aac_round_trip ( rates [ r ], channels, 64000 * channels, shorts, packets );
			base::writer said;

			said.add ( "aac " ).number ( rates [ r ] ).add ( " Hz " ).number ( channels ).add ( " channels: " ).number ( packets ).add ( " packets, " ).number ( shorts ).add ( " short, " ).fixed ( quality, 1 ).add ( " dB\n" );
			host::print ( said.get ( ) );
			fine = fine && quality > 14.0;
		}
	}

	int32_t shorts = 0;
	int32_t packets = 0;
	double rich = aac_round_trip ( 48000, 2, 512000, shorts, packets );
	base::writer said;

	said.add ( "aac 48000 Hz at 512 kbps: " ).fixed ( rich, 1 ).add ( " dB\n" );
	host::print ( said.get ( ) );

	return fine && rich > 30.0 && mp4_carries_aac ( );
}