#include "output/parts/parts.h"
#include "comp/compose/compose.h"
#include "comp/mix/mix.h"
#include "host/files/files.h"
#include "host/stages/stages.h"
#include "base/bytes/bytes.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool output::parts_fit ( const job& which ) {
	bool movie = which.format.is ( "mp4" ) || which.format.is ( "mov" ) || which.format.is ( "mkv" );

	return movie && which.codec.is ( "h264" ) && which.total >= parts_least_frames * 2;
}

int32_t output::parts_count ( const job& which, int32_t cores ) {
	if ( !parts_fit ( which ) )
		return 1;

	return base::clamp ( base::least ( cores, which.total / parts_least_frames ), 1, parts_most );
}

void output::parts_range ( const job& which, int32_t part, int32_t parts, int32_t& first, int32_t& last ) {
	int64_t total = which.total;

	first = static_cast < int32_t > ( total * part / parts );
	last = static_cast < int32_t > ( total * ( part + 1 ) / parts );
}

void output::parts_path ( const job& which, int32_t part, base::writer& out ) {
	out.add ( which.path.get ( ) ).add ( ".part" ).number ( part );
}

bool output::parts_ready ( const job& which, int32_t part ) {
	base::writer path;
	base::list < uint8_t > head;
	int32_t at = 0;
	uint32_t magic = 0;

	parts_path ( which, part, path );

	return host::read_part ( path.get ( ), 0, 16, head ) && base::bytes_get32 ( head, at, magic ) && magic == parts_magic;
}

void output::parts_clear ( const job& which ) {
	for ( int32_t k = 0; k < parts_most; k++ ) {
		base::writer path;

		parts_path ( which, k, path );
		host::remove_file ( path.get ( ) );
	}
}

bool output::parts_begin ( job& which, int32_t part, int32_t parts ) {
	if ( which.state != job_state::WAITING || !parts_fit ( which ) || parts < 1 || part < 0 || part >= parts )
		return false;

	int32_t first = 0;
	int32_t last = 0;

	parts_range ( which, part, parts, first, last );

	if ( last <= first )
		return false;

	which.part = part;
	which.first = first;
	which.span = last - first;
	which.done = 0;
	which.state = job_state::RENDERING;

	return true;
}

void output::parts_put ( job& which, const base::list < media::avc_access >& units ) {
	for ( const media::avc_access& unit : units ) {
		base::bytes_put32 ( which.units, static_cast < uint32_t > ( unit.bytes.count ( ) ) );
		base::bytes_put32 ( which.units, static_cast < uint32_t > ( unit.display ) );
		base::bytes_put32 ( which.units, unit.key ? 1u : 0u );
		base::bytes_put ( which.units, unit.bytes.data ( ), unit.bytes.count ( ) );
	}
}

bool output::parts_frame ( job& which ) {
	const comp::composition* source = comp::project_comp ( which.source );
	draw::canvas& frame = queue_now.frame;
	media::picture& image = queue_now.image;
	base::list < media::avc_access > units;

	if ( !source ) {
		queue_fail ( which, "The composition no longer exists" );

		return false;
	}

	double rate = queue_rate ( which, *source );

	comp::layer_guides_now = false;
	comp::compose_frame ( *source, which.from + static_cast < double > ( which.first + which.done ) / rate, frame );
	comp::layer_guides_now = true;
	queue_shape ( which, frame );
	image.width = frame.width;
	image.height = frame.height;
	host::stage_begin ( host::stage::CONVERT );
	draw::canvas_pack_space ( frame, which.space, image.rgba );
	host::stage_end ( );

	if ( which.done == 0 ) {
		base::list < uint8_t > setup;

		media::avc_encode_open ( which.coder, frame.width, frame.height, which.quality, true );
		media::avc_encode_setup ( which.coder, setup );
		which.units.clear ( );
		base::bytes_put32 ( which.units, parts_magic );
		base::bytes_put32 ( which.units, static_cast < uint32_t > ( which.coder.width ) );
		base::bytes_put32 ( which.units, static_cast < uint32_t > ( which.coder.height ) );
		base::bytes_put32 ( which.units, static_cast < uint32_t > ( setup.count ( ) ) );
		base::bytes_put ( which.units, setup.data ( ), setup.count ( ) );
	}

	host::stage_begin ( host::stage::ENCODE );
	media::avc_encode_push ( which.coder, image, units );
	host::stage_end ( );
	host::stage_begin ( host::stage::WRITE );
	parts_put ( which, units );
	host::stage_end ( );
	which.done++;

	if ( which.done < which.span )
		return true;

	base::writer path;

	units.clear ( );
	media::avc_encode_flush ( which.coder, units );
	parts_put ( which, units );
	parts_path ( which, which.part, path );
	which.coder = media::avc_encoder { };

	if ( !host::write_file ( path.get ( ), which.units.data ( ), which.units.count ( ) ) ) {
		which.units.clear ( );
		queue_fail ( which, "Could not write the part file" );

		return false;
	}

	which.units.clear ( );
	which.part = -1;
	which.state = job_state::DONE;

	return false;
}

bool output::parts_take ( const base::list < uint8_t >& file, int32_t& at, int32_t& size, int32_t& display, bool& key ) {
	uint32_t words [ 3 ] = { };

	for ( int32_t i = 0; i < 3; i++ )
		if ( !base::bytes_get32 ( file, at, words [ i ] ) )
			return false;

	size = static_cast < int32_t > ( words [ 0 ] );
	display = static_cast < int32_t > ( words [ 1 ] );
	key = words [ 2 ] != 0;

	return size > 0 && at + size <= file.count ( );
}

bool output::parts_join ( job& which, int32_t parts, base::writer& error ) {
	const comp::composition* source = comp::project_comp ( which.source );

	if ( !source || !parts_fit ( which ) || parts < 1 ) {
		error.add ( "this job cannot be joined from parts" );

		return false;
	}

	double rate = queue_rate ( which, *source );
	double per_frame = static_cast < double > ( comp::footage_rate ) / rate;
	bool boxed = which.format.is ( "mkv" );
	bool loud = comp::mix_heard ( *source );
	bool begun = false;

	which.state = job_state::RENDERING;
	which.done = 0;

	for ( int32_t part = 0; part < parts; part++ ) {
		base::writer path;
		base::list < uint8_t > file;
		uint32_t head [ 4 ] = { };
		int32_t at = 0;
		int32_t first = 0;
		int32_t last = 0;

		parts_path ( which, part, path );
		parts_range ( which, part, parts, first, last );

		bool read = host::read_file ( path.get ( ), file );

		for ( int32_t i = 0; read && i < 4; i++ )
			read = base::bytes_get32 ( file, at, head [ i ] );

		if ( !read || head [ 0 ] != parts_magic || at + static_cast < int32_t > ( head [ 3 ] ) > file.count ( ) ) {
			queue_fail ( which, "A part of the render is missing" );
			error.add ( "could not read " ).add ( path.get ( ) );

			return false;
		}

		if ( !begun ) {
			int32_t wide = static_cast < int32_t > ( head [ 1 ] );
			int32_t tall = static_cast < int32_t > ( head [ 2 ] );
			const uint8_t* setup = file.data ( ) + at;
			int32_t setup_size = static_cast < int32_t > ( head [ 3 ] );

			if ( boxed ) {
				media::mkv_begin ( which.bundle, wide, tall, rate, loud ? comp::footage_rate : 0, setup, setup_size );
			} else {
				media::mov_begin ( which.reel, wide, tall, rate, loud ? comp::footage_rate : 0, which.format.is ( "mp4" ) );
				media::mov_coded ( which.reel, setup, setup_size );
			}

			if ( !media::spill_start ( boxed ? which.bundle.disk : which.reel.disk, which.path.get ( ) ) ) {
				queue_fail ( which, "Could not create the file" );
				error.add ( "could not create " ).add ( which.path.get ( ) );

				return false;
			}

			begun = true;
		}

		at += static_cast < int32_t > ( head [ 3 ] );

		int32_t size = 0;
		int32_t display = 0;
		bool key = false;

		while ( at < file.count ( ) && parts_take ( file, at, size, display, key ) ) {
			if ( boxed ) {
				media::mkv_frame_shown ( which.bundle, file.data ( ) + at, size, first + display );

				if ( !key )
					media::mkv_not_key ( which.bundle );
			} else {
				media::mov_frame_shown ( which.reel, file.data ( ) + at, size, first + display );

				if ( !key )
					media::mov_not_key ( which.reel );
			}

			at += size;
		}

		if ( at != file.count ( ) ) {
			queue_fail ( which, "A part of the render is damaged" );
			error.add ( "could not read every frame of " ).add ( path.get ( ) );

			return false;
		}

		if ( loud ) {
			media::sound mixed;
			int64_t from = static_cast < int64_t > ( static_cast < double > ( first ) * per_frame + 0.5 );
			int64_t to = static_cast < int64_t > ( static_cast < double > ( last ) * per_frame + 0.5 );

			comp::layer_guides_now = false;
			comp::mix_range ( *source, which.from + static_cast < double > ( from ) / static_cast < double > ( comp::footage_rate ), which.from + static_cast < double > ( to ) / static_cast < double > ( comp::footage_rate ), mixed );
			comp::layer_guides_now = true;

			if ( boxed )
				media::mkv_sound ( which.bundle, mixed.samples.data ( ), media::sound_frames ( mixed ) );
			else
				media::mov_sound ( which.reel, mixed.samples.data ( ), media::sound_frames ( mixed ) );
		}

		which.done = last;
	}

	bool written = false;

	if ( boxed ) {
		media::mkv_end ( which.bundle );
		written = media::spill_finish ( which.bundle.disk, which.bundle.file );
		which.bundle = media::mkv_writer { };
	} else {
		media::mov_end ( which.reel );
		written = media::spill_finish ( which.reel.disk, which.reel.file );
		media::mov_release ( which.reel );
		which.reel = media::mov_writer { };
	}

	if ( !written ) {
		queue_fail ( which, "Could not write the file" );
		error.add ( "could not write " ).add ( which.path.get ( ) );

		return false;
	}

	for ( int32_t part = 0; part < parts; part++ ) {
		base::writer path;

		parts_path ( which, part, path );
		host::remove_file ( path.get ( ) );
	}

	which.state = job_state::DONE;

	return true;
}