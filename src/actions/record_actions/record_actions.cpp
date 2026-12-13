#include "actions/record_actions/record_actions.h"
#include "actions/footage_actions/footage_actions.h"
#include "actions/registry/registry.h"
#include "media/images/jpeg/jpeg.h"
#include "media/video/avi/avi.h"
#include "media/spill/spill.h"
#include "host/clock/clock.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void actions::record_shrink ( const host::screen_shot& from, int32_t width, int32_t height, media::picture& out ) {
	out.width = width;
	out.height = height;
	out.rgba.resize ( width * height * 4 );

	for ( int32_t y = 0; y < height; y++ ) {
		int32_t y0 = y * from.height / height;
		int32_t y1 = base::most ( y0 + 1, ( y + 1 ) * from.height / height );

		for ( int32_t x = 0; x < width; x++ ) {
			int32_t x0 = x * from.width / width;
			int32_t x1 = base::most ( x0 + 1, ( x + 1 ) * from.width / width );
			int32_t sums [ 3 ] = { };
			int32_t count = 0;

			for ( int32_t sy = y0; sy < y1; sy++ ) {
				for ( int32_t sx = x0; sx < x1; sx++ ) {
					const uint8_t* pixel = from.rgba.data ( ) + ( sy * from.width + sx ) * 4;

					sums [ 0 ] += pixel [ 0 ];
					sums [ 1 ] += pixel [ 1 ];
					sums [ 2 ] += pixel [ 2 ];
					count++;
				}
			}

			uint8_t* put = out.rgba.data ( ) + ( y * width + x ) * 4;

			for ( int32_t c = 0; c < 3; c++ )
				put [ c ] = static_cast < uint8_t > ( sums [ c ] / count );

			put [ 3 ] = 255;
		}
	}
}

bool actions::screen_record ( const base::json& args, base::json& result, base::writer& error ) {
	const char* path = base::json_text ( args, "path", "" );
	double seconds = base::json_number ( args, "seconds", 3.0 );
	double rate = base::json_number ( args, "rate", 15.0 );
	double scale = base::json_number ( args, "scale", 50.0 );
	bool bring = base::json_flag ( args, "import", true );
	host::screen_shot shot;

	if ( !base::ends_loose ( path, ".avi" ) || seconds <= 0.0 || seconds > 600.0 || rate < 1.0 || rate > 60.0 || scale < 5.0 || scale > 100.0 ) {
		error.add ( "path must end in .avi, seconds must be up to 600, rate 1 to 60 and scale 5 to 100 percent" );

		return false;
	}

	if ( !host::screen_grab ( shot ) || shot.width < 2 || shot.height < 2 ) {
		error.add ( "the screen could not be read; on Linux Slate needs an X11 display, and on macOS screen recording must be allowed for it" );

		return false;
	}

	int32_t width = base::most ( 2, static_cast < int32_t > ( shot.width * scale / 100.0 ) & ~1 );
	int32_t height = base::most ( 2, static_cast < int32_t > ( shot.height * scale / 100.0 ) & ~1 );
	int32_t frames = base::most ( 1, static_cast < int32_t > ( seconds * rate + 0.5 ) );
	media::avi_writer movie;
	media::jpeg_choice choice;
	media::picture small;
	base::list < uint8_t > encoded;
	double start = host::seconds_now ( );
	int32_t late = 0;

	choice.quality = 85;
	media::avi_begin ( movie, width, height, rate, 0 );

	if ( !media::spill_start ( movie.disk, path ) ) {
		error.add ( "could not create '" ).add ( path ).add ( "'" );

		return false;
	}

	for ( int32_t f = 0; f < frames; f++ ) {
		double due = start + f / rate;
		double now = host::seconds_now ( );

		if ( now < due )
			host::sleep_for ( due - now );
		else if ( now - due > 1.0 / rate )
			late++;

		if ( f > 0 && !host::screen_grab ( shot ) )
			break;

		record_shrink ( shot, width, height, small );
		encoded.clear ( );

		if ( !media::jpeg_write ( small, choice, encoded ) )
			break;

		media::avi_frame ( movie, encoded.data ( ), encoded.count ( ) );
	}

	int32_t written = movie.frames;

	media::avi_end ( movie );

	if ( !media::spill_finish ( movie.disk, movie.file ) ) {
		error.add ( "could not write '" ).add ( path ).add ( "'" );

		return false;
	}

	base::json_put ( result, "path", path );
	base::json_put ( result, "frames", static_cast < double > ( written ) );
	base::json_put ( result, "width", static_cast < double > ( width ) );
	base::json_put ( result, "height", static_cast < double > ( height ) );
	base::json_put ( result, "late_frames", static_cast < double > ( late ) );

	if ( !bring )
		return true;

	base::json ask;
	base::json brought;

	ask.kind = base::json_kind::OBJECT;
	base::json_put ( ask, "path", path );

	if ( !footage_import ( ask, brought, error ) )
		return false;

	base::json_put ( result, "footage", base::json_text ( brought, "name", "" ) );

	return true;
}

void actions::record_actions_add ( ) {
	action& record = registry_add ( "screen_record", "Record screen", "File", "Records the whole screen to a Motion-JPEG movie for a number of seconds and brings it into the project as footage.", screen_record, true );

	with_text ( record, "path", true, "Movie file to write, ending in .avi" );
	with_number ( record, "seconds", false, "How long to record; 3 when left out, at most 600" );
	with_number ( record, "rate", false, "Frames per second, 1 to 60; 15 when left out" );
	with_number ( record, "scale", false, "Size in percent of the screen, 5 to 100; 50 when left out" );
	with_flag ( record, "import", false, "false only writes the movie without adding it to the project" );
}