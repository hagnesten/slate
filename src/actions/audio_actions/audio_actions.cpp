#include "actions/audio_actions/audio_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "comp/mix/mix.h"
#include "media/sound/wav/wav.h"
#include "media/sound/flac/flac.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool actions::audio_range ( const base::json& args, comp::composition*& in, double& from, double& to, base::writer& error ) {
	in = args_comp ( args, error );

	if ( !in )
		return false;

	from = base::json_number ( args, "from", 0.0 );
	to = base::json_number ( args, "to", in->duration );

	if ( from < 0.0 || to > in->duration + 0.0001 || to <= from ) {
		error.add ( "'from' and 'to' must lie inside the composition with 'to' after 'from'" );

		return false;
	}

	return true;
}

bool actions::audio_export ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	double from = 0.0;
	double to = 0.0;
	const char* path = base::json_text ( args, "path", "" );
	int32_t size = base::length ( path );
	int32_t bits = static_cast < int32_t > ( base::json_number ( args, "bits", 24.0 ) );
	int32_t rate = static_cast < int32_t > ( base::json_number ( args, "rate", static_cast < double > ( comp::footage_rate ) ) );
	media::sound mixed;
	media::sound paced;
	base::list < uint8_t > file;

	if ( !audio_range ( args, in, from, to, error ) )
		return false;

	bool lossless = size > 5 && base::equal_loose ( path + size - 5, ".flac" );

	if ( !lossless && ( size < 5 || !base::equal_loose ( path + size - 4, ".wav" ) ) ) {
		error.add ( "path must end in .wav or .flac; other sound formats are not built yet" );

		return false;
	}

	if ( ( bits != 16 && bits != 24 && bits != 32 ) || ( lossless && bits == 32 ) || rate < 8000 || rate > 192000 ) {
		error.add ( "bits must be 16, 24 or 32 (32 is floating point, for .wav only), and rate 8000 to 192000" );

		return false;
	}

	comp::mix_range ( *in, from, to, mixed );
	media::sound_resample ( mixed, rate, paced );

	media::sound_level level = media::sound_measure ( paced, 0, media::sound_frames ( paced ) );

	if ( !( lossless ? media::flac_write ( paced, bits, file ) : media::wav_write ( paced, bits, file ) ) || !host::write_file ( path, file.data ( ), file.count ( ) ) ) {
		error.add ( "could not write " ).add ( path );

		return false;
	}

	base::json_put ( result, "comp", in->name.get ( ) );
	base::json_put ( result, "path", path );
	base::json_put ( result, "seconds", media::sound_length ( paced ) );
	base::json_put ( result, "rate", static_cast < double > ( rate ) );
	base::json_put ( result, "bits", static_cast < double > ( bits ) );
	base::json_put ( result, "peak_db", static_cast < double > ( media::sound_decibels ( level.peak ) ) );
	base::json_put ( result, "clipped", level.peak > 1.0f && bits != 32 );

	return true;
}

bool actions::audio_level ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	double from = 0.0;
	double to = 0.0;
	media::sound mixed;

	if ( !audio_range ( args, in, from, to, error ) )
		return false;

	comp::mix_range ( *in, from, to, mixed );

	media::sound_level level = media::sound_measure ( mixed, 0, media::sound_frames ( mixed ) );

	base::json_put ( result, "comp", in->name.get ( ) );
	base::json_put ( result, "from", from );
	base::json_put ( result, "to", to );
	base::json_put ( result, "silent", level.peak <= 0.000001f );
	base::json_put ( result, "peak", static_cast < double > ( level.peak ) );
	base::json_put ( result, "peak_left", static_cast < double > ( level.peak_left ) );
	base::json_put ( result, "peak_right", static_cast < double > ( level.peak_right ) );
	base::json_put ( result, "peak_db", static_cast < double > ( media::sound_decibels ( level.peak ) ) );
	base::json_put ( result, "average_db", static_cast < double > ( media::sound_decibels ( level.average ) ) );
	base::json_put ( result, "clipping", level.peak > 1.0f );

	return true;
}

void actions::audio_actions_add ( ) {
	action& save = registry_add ( "audio_export", "Export audio", "Composition", "Mixes the sound of a composition and writes it as a WAV or FLAC file.", audio_export, false );

	with_text ( save, "comp", false, "Composition name; the open one when left out" );
	with_text ( save, "path", true, "File to write, ending in .wav or .flac" );
	with_number ( save, "from", false, "Start time in seconds" );
	with_number ( save, "to", false, "End time in seconds" );
	with_number ( save, "bits", false, "16, 24 or 32 (floating point); 24 when left out" );
	with_number ( save, "rate", false, "Samples per second; 48000 when left out" );

	action& level = registry_add ( "audio_level", "Measure audio level", "Composition", "Reports the peak and average level of a composition's mixed sound over a time range, for checking a mix without listening.", audio_level, false );

	with_text ( level, "comp", false, "Composition name; the open one when left out" );
	with_number ( level, "from", false, "Start time in seconds" );
	with_number ( level, "to", false, "End time in seconds" );
}