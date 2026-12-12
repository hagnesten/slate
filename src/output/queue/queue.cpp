#include "output/queue/queue.h"
#include "comp/compose/compose.h"
#include "media/images/png/png.h"
#include "media/images/jpeg/jpeg.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

output::queue_state output::queue_now;

const char* const output::job_state_names [ 4 ] = { "waiting", "rendering", "done", "failed" };

void output::frame_path ( const char* pattern, int32_t number, base::writer& out ) {
	int32_t marks = 0;
	int32_t first = -1;
	int32_t dot = -1;
	int32_t size = base::length ( pattern );

	for ( int32_t i = 0; i < size; i++ ) {
		if ( pattern [ i ] == '#' ) {
			first = first < 0 ? i : first;
			marks++;
		}

		if ( pattern [ i ] == '.' )
			dot = i;

		if ( pattern [ i ] == '/' || pattern [ i ] == '\\' )
			dot = -1;
	}

	if ( marks > 0 ) {
		out.add ( pattern, first ).padded ( number, marks ).add ( pattern + first + marks );

		return;
	}

	if ( dot < 0 )
		dot = size;

	out.add ( pattern, dot ).add ( "_" ).padded ( number, 4 ).add ( pattern + dot );
}

output::job& output::queue_add ( const comp::composition& from, const char* path, const char* format, double start, double end, int32_t scale ) {
	job& made = queue_now.jobs.emplace ( );

	made.id = queue_now.next_id++;
	made.source = from.id;
	made.name = from.name;
	made.path = base::text ( path );
	made.format = base::text ( format );
	made.from = start;
	made.to = end;
	made.scale = base::clamp ( scale, 5, 100 );
	made.total = base::most ( static_cast < int32_t > ( ( end - start ) * from.rate + 0.5 ), 1 );

	return made;
}

output::job* output::queue_find ( uint64_t id ) {
	for ( job& each : queue_now.jobs )
		if ( each.id == id )
			return &each;

	return nullptr;
}

void output::queue_fail ( job& which, const char* note ) {
	which.state = job_state::FAILED;
	which.note = base::text ( note );
	which.film = media::gif_writer { };
}

bool output::queue_frame ( job& which ) {
	const comp::composition* source = comp::project_comp ( which.source );
	draw::canvas frame;
	draw::canvas small;
	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

	if ( !source ) {
		queue_fail ( which, "The composition no longer exists" );

		return false;
	}

	comp::compose_frame ( *source, which.from + static_cast < double > ( which.done ) / source->rate, frame );

	if ( which.scale < 100 ) {
		float factor = static_cast < float > ( which.scale ) / 100.0f;

		draw::canvas_size ( small, base::most ( static_cast < int32_t > ( static_cast < float > ( frame.width ) * factor + 0.5f ), 1 ), base::most ( static_cast < int32_t > ( static_cast < float > ( frame.height ) * factor + 0.5f ), 1 ) );
		draw::canvas_clear ( small, clear );
		draw::canvas_place ( small, frame, draw::affine_scale ( static_cast < float > ( small.width ) / static_cast < float > ( frame.width ), static_cast < float > ( small.height ) / static_cast < float > ( frame.height ) ) );
		frame.width = small.width;
		frame.height = small.height;
		frame.rgba = small.rgba;
	}

	if ( which.format.is ( "gif" ) ) {
		base::list < uint32_t > pixels;

		if ( which.done == 0 )
			media::gif_begin ( which.film, frame.width, frame.height );

		pixels.resize ( frame.width * frame.height );

		for ( int32_t y = 0; y < frame.height; y++ )
			for ( int32_t x = 0; x < frame.width; x++ )
				pixels [ y * frame.width + x ] = draw::canvas_pixel ( frame, x, y );

		media::gif_frame ( which.film, pixels.data ( ), base::most ( static_cast < int32_t > ( 100.0 / source->rate + 0.5 ), 2 ) );
	} else {
		media::picture image;
		base::list < uint8_t > file;
		base::writer path;

		image.width = frame.width;
		image.height = frame.height;
		draw::canvas_pack ( frame, image.rgba );
		frame_path ( which.path.get ( ), which.done, path );

		media::jpeg_choice choice;

		choice.quality = which.quality;
		choice.half_color = which.quality < 90;
		choice.progressive = which.progressive;

		if ( !( which.format.is ( "jpg" ) ? media::jpeg_write ( image, choice, file ) : media::png_write ( image, true, file ) ) || !host::write_file ( path.get ( ), file.data ( ), file.count ( ) ) ) {
			queue_fail ( which, "Could not write the frame file" );

			return false;
		}
	}

	which.done++;

	if ( which.done < which.total )
		return true;

	if ( which.format.is ( "gif" ) ) {
		media::gif_end ( which.film );

		if ( !host::write_file ( which.path.get ( ), which.film.file.data ( ), which.film.file.count ( ) ) ) {
			queue_fail ( which, "Could not write the file" );

			return false;
		}

		which.film = media::gif_writer { };
	}

	which.state = job_state::DONE;

	return false;
}

int32_t output::queue_start ( ) {
	int32_t started = 0;

	for ( job& each : queue_now.jobs ) {
		if ( each.state != job_state::WAITING )
			continue;

		each.state = job_state::RENDERING;
		each.done = 0;
		started++;
	}

	return started;
}

bool output::queue_step ( int32_t frames ) {
	for ( job& each : queue_now.jobs ) {
		if ( each.state != job_state::RENDERING )
			continue;

		for ( int32_t i = 0; i < frames && each.state == job_state::RENDERING; i++ )
			queue_frame ( each );

		return true;
	}

	return false;
}

void output::queue_reset ( ) {
	queue_now = queue_state { };
}