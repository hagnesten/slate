#include "output/queue/queue.h"
#include "output/parts/parts.h"
#include "comp/compose/compose.h"
#include "comp/mix/mix.h"
#include "media/images/png/png.h"
#include "media/images/jpeg/jpeg.h"
#include "media/images/tiff/tiff.h"
#include "media/images/exr/exr.h"
#include "media/video/prores/prores.h"
#include "media/video/vc3/vc3.h"
#include "media/video/vp8_encode/vp8_encode.h"
#include "plugins/plugin_export/plugin_export.h"
#include "host/files/files.h"
#include "host/stages/stages.h"
#include "host/threads/threads.h"
#include "host/gpu/gpu.h"
#include "draw/gpu_compose/gpu_compose.h"
#include "fx/shading/shading.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

output::queue_state output::queue_now;

const char* const output::job_state_names [ job_state_count ] = { "waiting", "rendering", "done", "failed", "canceled", "paused" };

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

int32_t output::queue_prores ( const char* codec ) {
	const char* const names [ 6 ] = { "prores_proxy", "prores_lt", "prores_422", "prores_hq", "prores_4444", "prores_4444xq" };

	if ( base::equal ( codec, "prores" ) )
		return 3;

	for ( int32_t i = 0; i < 6; i++ )
		if ( base::equal ( codec, names [ i ] ) )
			return i;

	return -1;
}

output::job& output::queue_add ( const comp::composition& from, const char* path, const char* format, double start, double end, int32_t scale, int32_t width, int32_t height, double rate, int32_t fit ) {
	queue_settle ( );

	job& made = queue_now.jobs.emplace ( );

	made.id = queue_now.next_id++;
	made.source = from.id;
	made.name = from.name;
	made.path = base::text ( path );
	made.format = base::text ( format );
	made.from = start;
	made.to = end;
	made.scale = base::clamp ( scale, 5, 100 );
	made.width = width > 0 && height > 0 ? base::clamp ( width, 16, 8192 ) : 0;
	made.height = width > 0 && height > 0 ? base::clamp ( height, 16, 8192 ) : 0;
	made.rate = rate > 0.0 ? base::clamp ( rate, 1.0, 240.0 ) : 0.0;
	made.fit = base::clamp ( fit, 0, 2 );
	made.total = base::most ( static_cast < int32_t > ( ( end - start ) * queue_rate ( made, from ) + 0.5 ), 1 );

	return made;
}

double output::queue_rate ( const job& which, const comp::composition& source ) {
	return which.rate > 0.0 ? which.rate : source.rate;
}

void output::queue_shape ( const job& which, draw::canvas& frame ) {
	draw::canvas small;
	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
	int32_t wide = which.width;
	int32_t tall = which.height;

	if ( wide <= 0 || tall <= 0 ) {
		if ( which.scale >= 100 )
			return;

		float factor = static_cast < float > ( which.scale ) / 100.0f;

		wide = base::most ( static_cast < int32_t > ( static_cast < float > ( frame.width ) * factor + 0.5f ), 1 );
		tall = base::most ( static_cast < int32_t > ( static_cast < float > ( frame.height ) * factor + 0.5f ), 1 );
	}

	if ( wide == frame.width && tall == frame.height )
		return;

	float across = static_cast < float > ( wide ) / static_cast < float > ( frame.width );
	float down = static_cast < float > ( tall ) / static_cast < float > ( frame.height );

	if ( which.width > 0 && which.fit == 0 )
		across = down = base::least ( across, down );
	else if ( which.width > 0 && which.fit == 1 )
		across = down = base::most ( across, down );

	float left = ( static_cast < float > ( wide ) - static_cast < float > ( frame.width ) * across ) * 0.5f;
	float top = ( static_cast < float > ( tall ) - static_cast < float > ( frame.height ) * down ) * 0.5f;

	draw::canvas_size ( small, wide, tall );
	draw::canvas_clear ( small, clear );
	draw::canvas_place ( small, frame, draw::affine_join ( draw::affine_move ( left, top ), draw::affine_scale ( across, down ) ) );
	frame.width = small.width;
	frame.height = small.height;
	frame.rgba = static_cast < base::list < float >&& > ( small.rgba );
}

output::job* output::queue_find ( uint64_t id ) {
	for ( job& each : queue_now.jobs )
		if ( each.id == id )
			return &each;

	return nullptr;
}

void output::queue_write_units ( job& which, const base::list < media::avc_access >& units ) {
	bool boxed = which.format.is ( "mkv" );

	for ( const media::avc_access& unit : units ) {
		if ( boxed ) {
			media::mkv_frame_shown ( which.bundle, unit.bytes.data ( ), unit.bytes.count ( ), unit.display );

			if ( !unit.key )
				media::mkv_not_key ( which.bundle );
		} else {
			media::mov_frame_shown ( which.reel, unit.bytes.data ( ), unit.bytes.count ( ), unit.display );

			if ( !unit.key )
				media::mov_not_key ( which.reel );
		}
	}
}

bool output::queue_sequence ( const job& which ) {
	return which.format.is ( "png" ) || which.format.is ( "jpg" ) || which.format.is ( "tif" ) || which.format.is ( "exr" );
}

void output::queue_remove_output ( const job& which ) {
	if ( !queue_sequence ( which ) ) {
		host::remove_file ( which.path.get ( ) );

		return;
	}

	for ( int32_t i = 0; i < which.total; i++ ) {
		base::writer path;

		frame_path ( which.path.get ( ), i, path );
		host::remove_file ( path.get ( ) );
	}
}

void output::queue_halt ( job& which, job_state state, const char* note ) {
	bool partial = which.state != job_state::DONE;

	queue_fail ( which, note );
	which.state = state;

	if ( partial )
		queue_remove_output ( which );

	which.done = 0;
	which.part = -1;
	which.units.clear ( );
}

void output::queue_fail ( job& which, const char* note ) {
	bool wrote = which.state == job_state::RENDERING && which.done > 0;

	queue_settle ( );

	which.state = job_state::FAILED;
	which.note = base::text ( note );
	plugins::export_drop ( which.id );
	host::stream_close ( which.film.disk.out );
	host::stream_close ( which.movie.disk.out );
	host::stream_close ( which.reel.disk.out );
	host::stream_close ( which.bundle.disk.out );
	host::stream_close ( which.package.disk.out );
	which.film = media::gif_writer { };
	which.movie = media::avi_writer { };
	media::mov_release ( which.reel );
	which.reel = media::mov_writer { };
	which.coder = media::avc_encoder { };
	which.bundle = media::mkv_writer { };
	which.package = media::mxf_writer { };

	if ( wrote && which.part < 0 )
		queue_remove_output ( which );
}

void output::queue_coded ( job& which, const media::picture& image, const media::sound& mixed, bool loud ) {
	base::list < media::avc_access > units;

	media::avc_encode_push ( which.coder, image, units );
	queue_write_units ( which, units );

	if ( !loud )
		return;

	if ( which.format.is ( "mkv" ) )
		media::mkv_sound ( which.bundle, mixed.samples.data ( ), media::sound_frames ( mixed ) );
	else
		media::mov_sound ( which.reel, mixed.samples.data ( ), media::sound_frames ( mixed ) );
}

void output::queue_side_work ( void* context, int32_t first, int32_t last ) {
	queue_side& side = queue_now.side;

	queue_coded ( *side.which, side.image, side.mixed, side.loud );
}

void output::queue_settle ( ) {
	if ( !queue_now.side.running )
		return;

	host::share_side_wait ( );
	queue_now.side.running = false;
}

bool output::queue_frame ( job& which ) {
	if ( which.part >= 0 )
		return parts_frame ( which );

	const comp::composition* source = comp::project_comp ( which.source );
	draw::canvas& frame = queue_now.frame;

	if ( !source ) {
		queue_fail ( which, "The composition no longer exists" );

		return false;
	}

	double rate = queue_rate ( which, *source );

	int32_t failed = host::gpu_now.failures;
	double when = which.from + static_cast < double > ( which.done ) / rate;

	comp::layer_guides_now = false;
	comp::compose_frame ( *source, when, frame );

	if ( host::gpu_now.failures != failed && fx::shading_now.device == fx::render_device::GPU ) {
		draw::gpu_let_go ( frame );
		fx::shading_now.device = fx::render_device::PROCESSOR;
		host::gpu_close ( );
		which.note = base::text ( "The graphics card stopped answering, so the render finished on the processor" );
		comp::compose_frame ( *source, when, frame );
	}

	comp::layer_guides_now = true;
	queue_shape ( which, frame );

	if ( which.codec.is ( "plugin" ) ) {
		base::writer note;

		if ( !plugins::export_frame ( which.id, which.format.get ( ), which.path.get ( ), which.done, which.total, rate, frame, which.space, note ) ) {
			queue_fail ( which, note.get ( ) );

			return false;
		}
	} else if ( which.format.is ( "gif" ) ) {
		base::list < uint32_t > pixels;

		if ( which.done == 0 ) {
			media::gif_begin ( which.film, frame.width, frame.height );

			if ( !media::spill_start ( which.film.disk, which.path.get ( ) ) ) {
				queue_fail ( which, "Could not create the file" );

				return false;
			}
		}

		pixels.resize ( frame.width * frame.height );

		for ( int32_t y = 0; y < frame.height; y++ )
			for ( int32_t x = 0; x < frame.width; x++ )
				pixels [ y * frame.width + x ] = draw::canvas_pixel ( frame, x, y );

		media::gif_frame ( which.film, pixels.data ( ), base::most ( static_cast < int32_t > ( 100.0 / rate + 0.5 ), 2 ) );
	} else if ( which.format.is ( "mxf" ) ) {
		int32_t cid = media::vc3_named ( which.codec.get ( ) );
		bool loud = comp::mix_heard ( *source );
		media::picture image;
		media::vc3_frame planes;
		media::sound mixed;
		base::list < uint8_t > file;
		double per_frame = static_cast < double > ( comp::footage_rate ) / rate;
		int64_t first = static_cast < int64_t > ( static_cast < double > ( which.done ) * per_frame + 0.5 );
		int64_t last = static_cast < int64_t > ( static_cast < double > ( which.done + 1 ) * per_frame + 0.5 );

		if ( which.done == 0 ) {
			media::mxf_begin ( which.package, frame.width, frame.height, rate, loud ? comp::footage_rate : 0, cid );

			if ( !media::spill_start ( which.package.disk, which.path.get ( ) ) ) {
				queue_fail ( which, "Could not create the file" );

				return false;
			}
		}

		image.width = frame.width;
		image.height = frame.height;
		draw::canvas_pack_space ( frame, which.space, image.rgba );
		media::vc3_from_picture ( image, cid, planes );
		media::vc3_write ( planes, file );

		if ( file.empty ( ) ) {
			queue_fail ( which, "Could not encode the frame" );

			return false;
		}

		if ( loud ) {
			comp::layer_guides_now = false;
			comp::mix_range ( *source, which.from + static_cast < double > ( first ) / static_cast < double > ( comp::footage_rate ), which.from + static_cast < double > ( last ) / static_cast < double > ( comp::footage_rate ), mixed );
			comp::layer_guides_now = true;
		}

		media::mxf_frame ( which.package, file.data ( ), file.count ( ), loud ? mixed.samples.data ( ) : nullptr, loud ? media::sound_frames ( mixed ) : 0 );
	} else if ( which.format.is ( "avi" ) || which.format.is ( "mov" ) || which.format.is ( "mp4" ) || which.format.is ( "mkv" ) || which.format.is ( "webm" ) ) {
		bool webbed = which.format.is ( "webm" );
		bool boxed = which.format.is ( "mkv" ) || webbed;
		bool quick = which.format.is ( "mov" ) || which.format.is ( "mp4" );
		bool coded = ( quick || boxed ) && which.codec.is ( "h264" );
		int32_t profile = quick ? queue_prores ( which.codec.get ( ) ) : -1;
		int32_t cid = quick ? media::vc3_named ( which.codec.get ( ) ) : 0;
		bool loud = comp::mix_heard ( *source ) && !webbed;
		media::picture& image = queue_now.image;
		media::jpeg_choice choice;
		base::list < uint8_t > file;
		double per_frame = static_cast < double > ( comp::footage_rate ) / rate;
		int64_t first = static_cast < int64_t > ( static_cast < double > ( which.done ) * per_frame + 0.5 );
		int64_t last = static_cast < int64_t > ( static_cast < double > ( which.done + 1 ) * per_frame + 0.5 );

		if ( which.done == 0 && coded ) {
			base::list < uint8_t > setup;

			media::avc_encode_open ( which.coder, frame.width, frame.height, which.quality, true );
			media::avc_encode_setup ( which.coder, setup );

			if ( boxed ) {
				media::mkv_begin ( which.bundle, which.coder.width, which.coder.height, rate, loud ? comp::footage_rate : 0, setup.data ( ), setup.count ( ) );
			} else {
				media::mov_begin ( which.reel, which.coder.width, which.coder.height, rate, loud ? comp::footage_rate : 0, which.format.is ( "mp4" ) );
				media::mov_coded ( which.reel, setup.data ( ), setup.count ( ) );
			}
		}

		if ( which.done == 0 && boxed && !coded )
			media::mkv_begin ( which.bundle, frame.width, frame.height, rate, loud ? comp::footage_rate : 0, nullptr, 0, webbed );

		if ( which.done == 0 && quick && !coded ) {
			media::mov_begin ( which.reel, frame.width, frame.height, rate, loud ? comp::footage_rate : 0, false );
			which.reel.prores = profile;
			which.reel.vc3 = cid;
		}

		if ( which.done == 0 && !quick && !boxed )
			media::avi_begin ( which.movie, frame.width, frame.height, rate, loud ? comp::footage_rate : 0 );

		if ( which.done == 0 && !media::spill_start ( boxed ? which.bundle.disk : quick ? which.reel.disk : which.movie.disk, which.path.get ( ) ) ) {
			queue_fail ( which, "Could not create the file" );

			return false;
		}

		image.width = frame.width;
		image.height = frame.height;
		host::stage_begin ( host::stage::CONVERT );
		draw::canvas_pack_space ( frame, which.space, image.rgba );
		host::stage_end ( );
		choice.quality = which.quality;
		choice.half_color = which.quality < 95;

		if ( coded ) {
			queue_side& side = queue_now.side;

			if ( loud ) {
				host::stage_begin ( host::stage::SOUND );
				comp::layer_guides_now = false;
				comp::mix_range ( *source, which.from + static_cast < double > ( first ) / static_cast < double > ( comp::footage_rate ), which.from + static_cast < double > ( last ) / static_cast < double > ( comp::footage_rate ), queue_now.mixed );
				comp::layer_guides_now = true;
				host::stage_end ( );
			}

			host::stage_begin ( host::stage::ENCODE );
			queue_settle ( );
			side.image.width = image.width;
			side.image.height = image.height;
			side.image.rgba.swap ( image.rgba );
			side.mixed.rate = queue_now.mixed.rate;
			side.mixed.channels = queue_now.mixed.channels;
			side.mixed.samples.swap ( queue_now.mixed.samples );
			side.which = &which;
			side.loud = loud;

			if ( host::share_side ( queue_side_work, nullptr ) )
				side.running = true;
			else
				queue_coded ( which, side.image, side.mixed, loud );

			host::stage_end ( );
		}

		if ( profile >= 0 ) {
			media::prores_frame planes;

			media::prores_from_picture ( image, profile >= 4, planes );
			media::prores_write ( planes, profile, file );
		}

		if ( cid > 0 ) {
			media::vc3_frame planes;

			media::vc3_from_picture ( image, cid, planes );
			media::vc3_write ( planes, file );
		}

		if ( webbed && !media::vp8_encode ( image, which.quality, file ) )
			file.clear ( );

		if ( coded ? false : profile >= 0 || cid > 0 || webbed ? file.empty ( ) : !media::jpeg_write ( image, choice, file ) ) {
			queue_fail ( which, "Could not encode the frame" );

			return false;
		}

		if ( !coded && boxed )
			media::mkv_frame ( which.bundle, file.data ( ), file.count ( ) );
		else if ( !coded && quick )
			media::mov_frame ( which.reel, file.data ( ), file.count ( ) );
		else if ( !coded )
			media::avi_frame ( which.movie, file.data ( ), file.count ( ) );

		if ( loud && !coded ) {
			media::sound mixed;

			host::stage_begin ( host::stage::SOUND );
			comp::layer_guides_now = false;
			comp::mix_range ( *source, which.from + static_cast < double > ( first ) / static_cast < double > ( comp::footage_rate ), which.from + static_cast < double > ( last ) / static_cast < double > ( comp::footage_rate ), mixed );
			comp::layer_guides_now = true;

			if ( boxed )
				media::mkv_sound ( which.bundle, mixed.samples.data ( ), media::sound_frames ( mixed ) );
			else if ( quick )
				media::mov_sound ( which.reel, mixed.samples.data ( ), media::sound_frames ( mixed ) );
			else
				media::avi_sound ( which.movie, mixed.samples.data ( ), media::sound_frames ( mixed ) );

			host::stage_end ( );
		}
	} else {
		media::picture image;
		base::list < uint8_t > file;
		base::writer path;

		image.width = frame.width;
		image.height = frame.height;
		draw::canvas_pack_space ( frame, which.space, image.rgba );
		frame_path ( which.path.get ( ), which.done, path );

		media::jpeg_choice choice;

		choice.quality = which.quality;
		choice.half_color = which.quality < 90;
		choice.progressive = which.progressive;

		bool made = which.format.is ( "exr" ) ? media::exr_write ( frame.rgba.data ( ), frame.width, frame.height, false, file ) : which.format.is ( "tif" ) ? media::tiff_write ( image, file ) : which.format.is ( "jpg" ) ? media::jpeg_write ( image, choice, file ) : media::png_write ( image, true, file );

		if ( !made || !host::write_file ( path.get ( ), file.data ( ), file.count ( ) ) ) {
			queue_fail ( which, "Could not write the frame file" );

			return false;
		}
	}

	which.done++;

	if ( which.done < which.total )
		return true;

	queue_settle ( );

	if ( which.codec.is ( "plugin" ) ) {
		base::writer note;

		if ( !plugins::export_finish ( which.id, note ) ) {
			queue_fail ( which, note.get ( ) );

			return false;
		}
	}

	if ( which.format.is ( "gif" ) ) {
		media::gif_end ( which.film );

		if ( !media::spill_finish ( which.film.disk, which.film.file ) ) {
			queue_fail ( which, "Could not write the file" );

			return false;
		}

		which.film = media::gif_writer { };
	}

	if ( which.format.is ( "avi" ) ) {
		media::avi_end ( which.movie );

		if ( !media::spill_finish ( which.movie.disk, which.movie.file ) ) {
			queue_fail ( which, "Could not write the file" );

			return false;
		}

		which.movie = media::avi_writer { };
	}

	if ( which.format.is ( "mxf" ) ) {
		media::mxf_end ( which.package );

		if ( !media::spill_finish ( which.package.disk, which.package.file ) ) {
			queue_fail ( which, "Could not write the file" );

			return false;
		}

		which.package = media::mxf_writer { };
	}

	if ( ( which.format.is ( "mkv" ) || which.format.is ( "mov" ) || which.format.is ( "mp4" ) ) && which.codec.is ( "h264" ) ) {
		base::list < media::avc_access > units;

		media::avc_encode_flush ( which.coder, units );
		queue_write_units ( which, units );
	}

	if ( which.format.is ( "mkv" ) || which.format.is ( "webm" ) ) {
		media::mkv_end ( which.bundle );
		which.coder = media::avc_encoder { };

		if ( !media::spill_finish ( which.bundle.disk, which.bundle.file ) ) {
			queue_fail ( which, "Could not write the file" );

			return false;
		}

		which.bundle = media::mkv_writer { };
	}

	if ( which.format.is ( "mov" ) || which.format.is ( "mp4" ) ) {
		media::mov_end ( which.reel );
		which.coder = media::avc_encoder { };

		if ( !media::spill_finish ( which.reel.disk, which.reel.file ) ) {
			queue_fail ( which, "Could not write the file" );

			return false;
		}

		which.reel = media::mov_writer { };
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

int32_t output::queue_start_one ( int32_t index ) {
	if ( index < 0 || index >= queue_now.jobs.count ( ) || queue_now.jobs [ index ].state != job_state::WAITING )
		return 0;

	queue_now.jobs [ index ].state = job_state::RENDERING;
	queue_now.jobs [ index ].done = 0;

	return 1;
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
	queue_settle ( );

	for ( job& each : queue_now.jobs ) {
		host::stream_close ( each.film.disk.out );
		host::stream_close ( each.movie.disk.out );
		host::stream_close ( each.reel.disk.out );
		host::stream_close ( each.bundle.disk.out );
	}

	queue_now = queue_state { };
}