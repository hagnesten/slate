#include "actions/render_actions/render_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "comp/compose/compose.h"
#include "output/queue/queue.h"
#include "output/preset/preset.h"
#include "output/keep/keep.h"
#include "output/handoff/handoff.h"
#include "output/parts/parts.h"
#include "plugins/plugin_export/plugin_export.h"
#include "host/clock/clock.h"
#include "host/process/process.h"
#include "comp/project/project.h"
#include "base/strings/strings.h"
#include "media/images/png/png.h"
#include "media/images/jpeg/jpeg.h"
#include "media/images/tiff/tiff.h"
#include "media/images/exr/exr.h"
#include "media/images/psd/psd.h"
#include "media/images/webp/webp.h"
#include "media/video/vc3/vc3.h"
#include "media/color/spaces/spaces.h"
#include "fx/shading/shading.h"
#include "host/files/files.h"
#include "host/threads/threads.h"
#include "host/stages/stages.h"
#include "base/base64/base64.h"
#include "base/math/math.h"

bool actions::render_device ( const base::json& args, base::json& result, base::writer& error ) {
	const char* wanted = base::json_text ( args, "device", "" );

	double threads = base::json_number ( args, "threads", static_cast < double > ( host::share_now.limit ) );

	if ( wanted [ 0 ] && !base::equal ( wanted, "gpu" ) && !base::equal ( wanted, "processor" ) ) {
		error.add ( "device must be gpu or processor" );

		return false;
	}

	if ( threads < 0.0 || threads > 1024.0 ) {
		error.add ( "threads must be between 0 and 1024" );

		return false;
	}

	host::share_start ( );
	host::share_now.limit = static_cast < int32_t > ( threads );

	if ( base::equal ( wanted, "gpu" ) ) {
		fx::shading_now.software = base::json_flag ( args, "software", false );

		if ( !fx::shading_ready ( ) ) {
			fx::shading_now.device = fx::render_device::PROCESSOR;
			error.add ( "no Direct3D 11 device is available here, so rendering stays on the processor" );

			return false;
		}

		fx::shading_now.device = fx::render_device::GPU;
	} else if ( base::equal ( wanted, "processor" ) ) {
		fx::shading_now.device = fx::render_device::PROCESSOR;
	}

	int32_t shaded = 0;

	fx::catalog_fill ( );

	for ( const fx::kind& each : fx::catalog_now )
		shaded += each.shade ? 1 : 0;

	base::json_put ( result, "device", fx::shading_now.device == fx::render_device::GPU ? "gpu" : "processor" );
	base::json_put ( result, "software", fx::shading_now.device == fx::render_device::GPU && fx::shading_now.software );
	base::json_put ( result, "gpu_effects", static_cast < double > ( shaded ) );
	base::json_put ( result, "threads", static_cast < double > ( host::share_hands ( ) ) );
	base::json_put ( result, "cores", static_cast < double > ( host::share_cores ( ) ) );

	return true;
}

bool actions::render_frame ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	draw::canvas frame;
	media::picture image;
	base::list < uint8_t > file;

	if ( !in )
		return false;

	double number = base::json_number ( args, "frame", -1.0 );
	double time = base::clamp ( number >= 0.0 ? number / in->rate : base::json_number ( args, "time", in->time ), 0.0, in->duration );
	const char* path = base::json_text ( args, "path", "" );
	int32_t space = media::space_find ( base::json_text ( args, "space", "srgb" ) );

	if ( space < 0 ) {
		error.add ( "space must be one of the names color_spaces lists, such as srgb, rec709, rec2020_pq or p3" );

		return false;
	}

	comp::layer_guides_now = base::json_flag ( args, "guides", false );
	comp::compose_frame ( *in, time, frame );
	comp::layer_guides_now = true;
	image.width = frame.width;
	image.height = frame.height;
	draw::canvas_pack_space ( frame, space, image.rgba );

	if ( !media::png_write ( image, true, file ) ) {
		error.add ( "could not encode the frame" );

		return false;
	}

	int32_t size = base::length ( path );
	bool as_jpg = ( size > 4 && base::equal_loose ( path + size - 4, ".jpg" ) ) || ( size > 5 && base::equal_loose ( path + size - 5, ".jpeg" ) );
	base::list < uint8_t > lossy;

	media::jpeg_choice choice;

	choice.quality = static_cast < int32_t > ( base::clamp ( base::json_number ( args, "quality", 90.0 ), 1.0, 100.0 ) );
	choice.half_color = choice.quality < 90;
	choice.progressive = base::json_flag ( args, "progressive", false );

	bool as_tif = ( size > 4 && base::equal_loose ( path + size - 4, ".tif" ) ) || ( size > 5 && base::equal_loose ( path + size - 5, ".tiff" ) );

	if ( as_jpg )
		media::jpeg_write ( image, choice, lossy );

	if ( as_tif )
		media::tiff_write ( image, lossy );

	bool as_exr = size > 4 && base::equal_loose ( path + size - 4, ".exr" );

	if ( as_exr )
		media::exr_write ( frame.rgba.data ( ), frame.width, frame.height, base::json_flag ( args, "full", false ), lossy );

	bool as_psd = size > 4 && base::equal_loose ( path + size - 4, ".psd" );

	if ( as_psd )
		media::psd_write ( image, lossy );

	bool as_webp = size > 5 && base::equal_loose ( path + size - 5, ".webp" );

	if ( as_webp )
		media::webp_write ( image, lossy );

	const base::list < uint8_t >& saved = as_jpg || as_tif || as_exr || as_psd || as_webp ? lossy : file;

	if ( path [ 0 ] && !host::write_file ( path, saved.data ( ), saved.count ( ) ) ) {
		error.add ( "could not write " ).add ( path );

		return false;
	}

	base::json_put ( result, "comp", in->name.get ( ) );
	base::json_put ( result, "time", time );
	base::json_put ( result, "width", static_cast < double > ( frame.width ) );
	base::json_put ( result, "height", static_cast < double > ( frame.height ) );

	if ( path [ 0 ] )
		base::json_put ( result, "path", path );

	if ( base::json_flag ( args, "inline", !path [ 0 ] ) ) {
		base::writer packed;

		base::base64_write ( file.data ( ), file.count ( ), packed );
		base::json_put ( result, "image_png", packed.get ( ) );
	}

	return true;
}

bool actions::render_pixel ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	draw::canvas frame;

	if ( !in )
		return false;

	int32_t x = static_cast < int32_t > ( base::json_number ( args, "x", 0.0 ) );
	int32_t y = static_cast < int32_t > ( base::json_number ( args, "y", 0.0 ) );
	double time = base::clamp ( base::json_number ( args, "time", in->time ), 0.0, in->duration );

	if ( x < 0 || y < 0 || x >= in->width || y >= in->height ) {
		error.add ( "the point is outside the composition" );

		return false;
	}

	comp::layer_guides_now = false;
	comp::compose_frame ( *in, time, frame );
	comp::layer_guides_now = true;

	uint32_t pixel = draw::canvas_pixel ( frame, x, y );
	base::writer hex;

	hex.add ( "#" ).hex ( pixel & 0xFFFFFFu, 6 );
	base::json_put ( result, "color", hex.get ( ) );
	base::json_put ( result, "alpha", static_cast < double > ( pixel >> 24 ) / 255.0 );

	return true;
}

bool actions::render_add ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );

	if ( !in )
		return false;

	const char* given = base::json_text ( args, "path", "" );
	const output::preset_kind& kind = output::preset_kinds [ output::preset_now.kind ];
	bool preset = !given [ 0 ];
	base::writer built;

	if ( preset ) {
		base::writer folder;
		const char* saved = comp::project_now.path.get ( );
		int32_t cut = -1;

		for ( int32_t i = 0; saved [ i ]; i++ )
			if ( saved [ i ] == '/' || saved [ i ] == '\\' )
				cut = i;

		if ( output::preset_now.folder.get ( ) [ 0 ] )
			folder.add ( output::preset_now.folder.get ( ) );

		for ( int32_t i = 0; !output::preset_now.folder.get ( ) [ 0 ] && i < cut; i++ )
			folder.letter ( saved [ i ] );

		if ( !folder.get ( ) [ 0 ] ) {
			error.add ( "give a path, or choose an output folder first with render_preset folder=..., or save the project so movies land beside it" );

			return false;
		}

		output::preset_path ( folder.get ( ), in->name.get ( ), output::preset_now.kind, built );
	}

	const char* path = preset ? built.get ( ) : given;
	int32_t size = base::length ( path );
	bool as_gif = size > 4 && base::equal_loose ( path + size - 4, ".gif" );
	bool as_png = size > 4 && base::equal_loose ( path + size - 4, ".png" );
	bool as_jpg = ( size > 4 && base::equal_loose ( path + size - 4, ".jpg" ) ) || ( size > 5 && base::equal_loose ( path + size - 5, ".jpeg" ) );
	bool as_avi = size > 4 && base::equal_loose ( path + size - 4, ".avi" );
	bool as_mov = size > 4 && base::equal_loose ( path + size - 4, ".mov" );
	bool as_mp4 = size > 4 && base::equal_loose ( path + size - 4, ".mp4" );
	bool as_mkv = size > 4 && base::equal_loose ( path + size - 4, ".mkv" );
	bool as_mxf = size > 4 && base::equal_loose ( path + size - 4, ".mxf" );
	bool as_webm = size > 5 && base::equal_loose ( path + size - 5, ".webm" );
	bool as_exr = size > 4 && base::equal_loose ( path + size - 4, ".exr" );
	bool as_tif = size > 4 && base::equal_loose ( path + size - 4, ".tif" );
	int32_t export_plugin = -1;
	int32_t export_part = -1;
	bool by_plugin = base::json_find ( args, "format" ) ? plugins::exporter_find ( base::json_text ( args, "format", "" ), export_plugin, export_part ) : plugins::exporter_for_path ( path, export_plugin, export_part );
	const char* format = by_plugin ? plugins::plugins_now.loaded [ export_plugin ].table->exporters [ export_part ].name : base::json_text ( args, "format", as_gif ? "gif" : as_jpg ? "jpg" : as_exr ? "exr" : as_tif ? "tif" : as_avi ? "avi" : as_mov ? "mov" : as_mp4 ? "mp4" : as_mkv ? "mkv" : as_mxf ? "mxf" : as_webm ? "webm" : "png" );
	const char* codec = by_plugin ? "plugin" : base::json_text ( args, "codec", preset ? kind.codec : base::equal ( format, "mp4" ) || base::equal ( format, "mkv" ) ? "h264" : base::equal ( format, "mxf" ) ? "dnxhr_hq" : base::equal ( format, "webm" ) ? "vp8" : "jpeg" );
	double from = base::json_number ( args, "from", comp::composition_work_start ( *in ) );
	double to = base::json_number ( args, "to", comp::composition_work_end ( *in ) );
	double scale = base::json_number ( args, "scale", preset ? static_cast < double > ( output::preset_now.scale ) : 100.0 );
	double quality = base::json_number ( args, "quality", preset ? static_cast < double > ( output::preset_now.quality ) : 90.0 );

	if ( by_plugin && !plugins::plugins_now.loaded [ export_plugin ].enabled ) {
		error.add ( "the plugin with the exporter " ).add ( format ).add ( " is turned off" );

		return false;
	}

	if ( by_plugin && !base::ends_loose ( path, plugins::plugins_now.loaded [ export_plugin ].table->exporters [ export_part ].ending ) ) {
		error.add ( "path must end in " ).add ( plugins::plugins_now.loaded [ export_plugin ].table->exporters [ export_part ].ending ).add ( " for the exporter " ).add ( format );

		return false;
	}

	if ( !by_plugin && !base::equal ( format, "gif" ) && !base::equal ( format, "png" ) && !base::equal ( format, "jpg" ) && !base::equal ( format, "exr" ) && !base::equal ( format, "tif" ) && !base::equal ( format, "avi" ) && !base::equal ( format, "mov" ) && !base::equal ( format, "mp4" ) && !base::equal ( format, "mkv" ) && !base::equal ( format, "mxf" ) && !base::equal ( format, "webm" ) ) {
		error.add ( "format must be mp4, mov, mkv, mxf or avi (a movie with sound), webm (VP8 picture only), gif, png, jpg, tif or exr (a numbered picture sequence), or the name of a plugin exporter" );

		return false;
	}

	if ( base::equal ( format, "webm" ) && !base::equal ( codec, "vp8" ) ) {
		error.add ( "webm files are written with codec=vp8" );

		return false;
	}

	if ( !by_plugin && ( ( base::equal ( format, "gif" ) && !as_gif ) || ( base::equal ( format, "png" ) && !as_png ) || ( base::equal ( format, "jpg" ) && !as_jpg ) || ( base::equal ( format, "exr" ) && !as_exr ) || ( base::equal ( format, "tif" ) && !as_tif ) || ( base::equal ( format, "avi" ) && !as_avi ) || ( base::equal ( format, "mov" ) && !as_mov ) || ( base::equal ( format, "mp4" ) && !as_mp4 ) || ( base::equal ( format, "mkv" ) && !as_mkv ) || ( base::equal ( format, "mxf" ) && !as_mxf ) || ( base::equal ( format, "webm" ) && !as_webm ) ) ) {
		error.add ( "path must end in ." ).add ( format ).add ( "; for a sequence, # marks the frame number, as in shot_####.png" );

		return false;
	}

	if ( from < 0.0 || to > in->duration + 0.0001 || to <= from || scale < 5.0 || scale > 100.0 || quality < 1.0 || quality > 100.0 ) {
		error.add ( "'from' and 'to' must lie inside the composition with 'to' after 'from', scale must be 5 to 100 and quality 1 to 100" );

		return false;
	}

	bool coded = base::equal ( codec, "h264" );
	bool vc3 = media::vc3_named ( codec ) > 0;
	bool prores = output::queue_prores ( codec ) >= 0 || vc3;

	bool vp8 = base::equal ( codec, "vp8" );

	if ( !by_plugin && ( ( !coded && !prores && !vp8 && !base::equal ( codec, "jpeg" ) ) || ( coded && !as_mov && !as_mp4 && !as_mkv ) || ( !coded && as_mp4 ) || ( prores && !as_mov && !( vc3 && as_mxf ) ) || ( as_mxf && !vc3 ) || vp8 != as_webm ) ) {
		error.add ( "codec must be jpeg, h264, prores (prores_proxy, prores_lt, prores_422, prores_hq, prores_4444, prores_4444xq), dnxhr (dnxhr_lb, dnxhr_sq, dnxhr_hq, dnxhr_hqx, dnxhr_444) or vp8; h264 goes in mp4, mov or mkv files, prores only in mov, dnxhr in mov or mxf, vp8 only in webm, mp4 files only hold h264 and mxf files only dnxhr" );

		return false;
	}

	int32_t space = media::space_find ( base::json_text ( args, "space", media::spaces [ output::preset_now.space ].name ) );

	if ( space < 0 ) {
		error.add ( "space must be one of the names color_spaces lists, such as srgb, rec709, rec2020_pq or p3" );

		return false;
	}

	int32_t width = preset ? output::preset_now.width : 0;
	int32_t height = preset ? output::preset_now.height : 0;
	double rate = preset ? output::preset_now.rate : 0.0;
	int32_t fit = preset ? output::preset_now.fit : 0;
	bool still = by_plugin || base::equal ( format, "png" ) || base::equal ( format, "jpg" ) || base::equal ( format, "exr" ) || base::equal ( format, "tif" ) || base::equal ( format, "gif" );

	if ( !render_shape_args ( args, width, height, rate, fit, error ) )
		return false;

	if ( !still && ( width % 2 != 0 || height % 2 != 0 ) ) {
		error.add ( "movies need an even width and height" );

		return false;
	}

	output::job& made = output::queue_add ( *in, path, format, from, to, static_cast < int32_t > ( scale ), width, height, rate, fit );

	made.space = space;
	made.codec = base::text ( codec );
	made.quality = static_cast < int32_t > ( quality );
	made.progressive = base::json_flag ( args, "progressive", false );

	base::json_put ( result, "job", static_cast < double > ( made.id ) );
	base::json_put ( result, "comp", in->name.get ( ) );
	base::json_put ( result, "format", format );
	base::json_put ( result, "frames", static_cast < double > ( made.total ) );
	render_shape_put ( result, made.width, made.height, output::queue_rate ( made, *in ), made.fit );
	base::json_put ( result, "path", made.path.get ( ) );

	return true;
}

bool actions::render_shape_args ( const base::json& args, int32_t& width, int32_t& height, double& rate, int32_t& fit, base::writer& error ) {
	if ( base::json_find ( args, "resolution" ) ) {
		int32_t picked = output::resolution_find ( base::json_text ( args, "resolution", "" ) );

		if ( picked < 0 ) {
			error.add ( "resolution must be comp, 4k, 1440p, 1080p, 720p, vertical or square; or give width and height" );

			return false;
		}

		width = output::resolution_choices [ picked ].width;
		height = output::resolution_choices [ picked ].height;
	}

	if ( base::json_find ( args, "width" ) || base::json_find ( args, "height" ) ) {
		width = static_cast < int32_t > ( base::json_number ( args, "width", 0.0 ) );
		height = static_cast < int32_t > ( base::json_number ( args, "height", 0.0 ) );

		if ( width < 16 || height < 16 || width > 8192 || height > 8192 ) {
			error.add ( "width and height go together, each 16 to 8192 pixels" );

			return false;
		}
	}

	rate = base::json_number ( args, "rate", rate );

	if ( rate != 0.0 && ( rate < 1.0 || rate > 240.0 ) ) {
		error.add ( "rate is frames a second, 1 to 240, or 0 for the composition's own rate" );

		return false;
	}

	if ( base::json_find ( args, "fit" ) ) {
		fit = output::fit_find ( base::json_text ( args, "fit", "" ) );

		if ( fit < 0 ) {
			error.add ( "fit must be fit (letterbox), fill (crop) or stretch" );

			return false;
		}
	}

	return true;
}

void actions::render_shape_put ( base::json& result, int32_t width, int32_t height, double rate, int32_t fit ) {
	base::json_put ( result, "width", static_cast < double > ( width ) );
	base::json_put ( result, "height", static_cast < double > ( height ) );
	base::json_put ( result, "rate", rate );
	base::json_put ( result, "fit", output::fit_names [ base::clamp ( fit, 0, 2 ) ] );
}

bool actions::render_preset ( const base::json& args, base::json& result, base::writer& error ) {
	const char* format = base::json_text ( args, "format", output::preset_kinds [ output::preset_now.kind ].key );
	double quality = base::json_number ( args, "quality", static_cast < double > ( output::preset_now.quality ) );
	double scale = base::json_number ( args, "scale", static_cast < double > ( output::preset_now.scale ) );
	int32_t kind = output::preset_find ( format );
	int32_t space = media::space_find ( base::json_text ( args, "space", media::spaces [ output::preset_now.space ].name ) );
	int32_t width = output::preset_now.width;
	int32_t height = output::preset_now.height;
	double rate = output::preset_now.rate;
	int32_t fit = output::preset_now.fit;

	if ( !render_shape_args ( args, width, height, rate, fit, error ) )
		return false;

	if ( kind < 0 || quality < 1.0 || quality > 100.0 || scale < 5.0 || scale > 100.0 || space < 0 ) {
		error.add ( "format must be mp4, mov_h264, mov_prores, mov_prores4444, mov_dnxhr, mkv, webm, mxf_dnxhr, mov_jpeg, avi, gif, png, jpg, exr or tif, quality 1 to 100, scale 5 to 100 and space a name from color_spaces" );

		return false;
	}

	output::preset_now.space = space;
	output::preset_now.kind = kind;
	output::preset_now.quality = static_cast < int32_t > ( quality );
	output::preset_now.scale = static_cast < int32_t > ( scale );
	output::preset_now.width = width;
	output::preset_now.height = height;
	output::preset_now.rate = rate;
	output::preset_now.fit = fit;

	if ( base::json_find ( args, "folder" ) )
		output::preset_now.folder = base::text ( base::json_text ( args, "folder", "" ) );

	base::json_put ( result, "format", output::preset_kinds [ kind ].key );
	base::json_put ( result, "title", output::preset_kinds [ kind ].title );
	base::json_put ( result, "quality", static_cast < double > ( output::preset_now.quality ) );
	base::json_put ( result, "scale", static_cast < double > ( output::preset_now.scale ) );
	render_shape_put ( result, output::preset_now.width, output::preset_now.height, output::preset_now.rate, output::preset_now.fit );
	base::json_put ( result, "folder", output::preset_now.folder.get ( ) );
	base::json_put ( result, "space", media::spaces [ output::preset_now.space ].name );

	return true;
}

bool actions::render_list ( const base::json& args, base::json& result, base::writer& error ) {
	base::json& jobs = base::json_set ( result, "jobs" );

	jobs.kind = base::json_kind::ARRAY;

	for ( const output::job& each : output::queue_now.jobs ) {
		base::json& made = base::json_add ( jobs );

		base::json_put ( made, "job", static_cast < double > ( each.id ) );
		base::json_put ( made, "comp", each.name.get ( ) );
		base::json_put ( made, "path", each.path.get ( ) );
		base::json_put ( made, "format", each.format.get ( ) );
		base::json_put ( made, "state", output::job_state_names [ static_cast < int32_t > ( each.state ) ] );
		base::json_put ( made, "frames_done", static_cast < double > ( each.done ) );
		base::json_put ( made, "frames", static_cast < double > ( each.total ) );

		if ( !each.note.empty ( ) )
			base::json_put ( made, "note", each.note.get ( ) );
	}

	return true;
}

bool actions::render_remove ( const base::json& args, base::json& result, base::writer& error ) {
	uint64_t id = static_cast < uint64_t > ( base::json_number ( args, "job", 0.0 ) );
	bool everything = !base::json_find ( args, "job" );
	int32_t removed = 0;

	for ( const output::job& each : output::queue_now.jobs ) {
		if ( ( everything || each.id == id ) && each.state == output::job_state::RENDERING ) {
			error.add ( "job " ).number ( static_cast < int64_t > ( each.id ) ).add ( " is rendering; cancel it first with render_cancel" );

			return false;
		}
	}

	output::queue_settle ( );

	for ( int32_t i = output::queue_now.jobs.count ( ) - 1; i >= 0; i-- ) {
		if ( !everything && output::queue_now.jobs [ i ].id != id )
			continue;

		output::queue_now.jobs.remove_at ( i );
		removed++;
	}

	if ( removed == 0 && !everything ) {
		error.add ( "no render job " ).number ( static_cast < int64_t > ( id ) );

		return false;
	}

	base::json_put ( result, "removed", static_cast < double > ( removed ) );

	return true;
}

void actions::render_progress ( base::list < int32_t >& states ) {
	for ( int32_t i = 0; i < output::queue_now.jobs.count ( ); i++ ) {
		const output::job& each = output::queue_now.jobs [ i ];
		int32_t now = static_cast < int32_t > ( each.state );

		if ( i >= states.count ( ) )
			states.push ( -1 );

		if ( each.state != output::job_state::RENDERING && states [ i ] == now )
			continue;

		base::writer line;

		line.add ( "progress " ).number ( i ).add ( " " ).number ( each.done ).add ( " " ).number ( each.total ).add ( " " ).add ( output::job_state_names [ now ] ).add ( "\n" );
		host::print ( line.get ( ) );
		states [ i ] = now;
	}
}

bool actions::render_start ( const base::json& args, base::json& result, base::writer& error ) {
	bool here = base::json_flag ( args, "here", false );
	bool processes = base::json_flag ( args, "processes", false ) && host::process_available ( ) && !output::handoff_now.active && !base::json_find ( args, "only" );

	if ( !here && ( output::handoff_ready ( ) || processes ) ) {
		int32_t handed = output::handoff_start ( error );

		if ( handed < 0 )
			return false;

		if ( handed == 0 ) {
			error.add ( "nothing is waiting in the render queue; add a job with render_add" );

			return false;
		}

		base::json_put ( result, "started", static_cast < double > ( handed ) );
		base::json_put ( result, "background", true );

		if ( output::handoff_allowed )
			return true;

		while ( output::handoff_step ( ) )
			host::sleep_for ( 0.05 );

		render_remove_after ( base::json_text ( args, "remove_after", "" ) );

		int32_t failed = 0;

		for ( const output::job& each : output::queue_now.jobs )
			failed += each.state == output::job_state::FAILED ? 1 : 0;

		base::json_put ( result, "failed", static_cast < double > ( failed ) );

		return true;
	}

	int32_t only = static_cast < int32_t > ( base::json_number ( args, "only", -1.0 ) );
	int32_t parts = static_cast < int32_t > ( base::json_number ( args, "parts", 0.0 ) );
	int32_t part = static_cast < int32_t > ( base::json_number ( args, "part", -1.0 ) );
	bool sliced = parts > 0 && only >= 0 && only < output::queue_now.jobs.count ( );
	int32_t started = sliced ? ( output::parts_begin ( output::queue_now.jobs [ only ], part, parts ) ? 1 : 0 ) : only >= 0 ? output::queue_start_one ( only ) : output::queue_start ( );
	int32_t failed = 0;

	if ( started == 0 ) {
		error.add ( "nothing is waiting in the render queue; add a job with render_add" );

		return false;
	}

	bool wait = base::json_flag ( args, "wait", true );
	bool telling = base::json_flag ( args, "progress", false );
	bool timed = wait && base::json_flag ( args, "timing", false );
	base::list < int32_t > states;
	int32_t frames = 0;

	if ( timed )
		host::stages_start ( );

	while ( wait && output::queue_step ( 1 ) ) {
		frames++;

		if ( telling )
			render_progress ( states );
	}

	if ( telling )
		render_progress ( states );

	if ( timed )
		host::stages_stop ( );

	for ( const output::job& each : output::queue_now.jobs )
		if ( each.state == output::job_state::FAILED )
			failed++;

	base::json_put ( result, "started", static_cast < double > ( started ) );
	base::json_put ( result, "failed", static_cast < double > ( failed ) );

	if ( timed )
		render_timing_put ( result, frames );

	return true;
}

void actions::render_timing_put ( base::json& result, int32_t frames ) {
	base::json& timing = base::json_set ( result, "timing" );
	double total = 0.0;

	timing.kind = base::json_kind::OBJECT;

	for ( int32_t i = 0; i < host::stage_count; i++ )
		total += host::stages_now.spent [ i ];

	base::json_put ( timing, "frames", static_cast < double > ( frames ) );
	base::json_put ( timing, "seconds", base::floor_wide ( total * 1000.0 + 0.5 ) / 1000.0 );

	for ( int32_t i = 0; i < host::stage_count; i++ )
		base::json_put ( timing, host::stage_names [ i ], base::floor_wide ( host::stages_now.spent [ i ] * 1000.0 + 0.5 ) / 1000.0 );
}

void actions::render_remove_after ( const char* paths ) {
	base::writer one;

	for ( int32_t i = 0; ; i++ ) {
		if ( paths [ i ] && paths [ i ] != ';' ) {
			one.letter ( paths [ i ] );

			continue;
		}

		if ( one.size ( ) > 0 && base::find ( one.get ( ), "slate_finish_" ) >= 0 )
			host::remove_file ( one.get ( ) );

		one.clear ( );

		if ( !paths [ i ] )
			return;
	}
}

int32_t actions::render_job_index ( const base::json& args, base::writer& error ) {
	uint64_t id = static_cast < uint64_t > ( base::json_number ( args, "job", 0.0 ) );

	for ( int32_t i = 0; i < output::queue_now.jobs.count ( ); i++ )
		if ( output::queue_now.jobs [ i ].id == id )
			return i;

	error.add ( "no render job " ).number ( static_cast < int64_t > ( id ) ).add ( "; render_list shows the jobs" );

	return -1;
}

bool actions::render_cancel ( const base::json& args, base::json& result, base::writer& error ) {
	bool everything = !base::json_find ( args, "job" );
	int32_t canceled = 0;

	if ( !everything ) {
		int32_t index = render_job_index ( args, error );

		if ( index < 0 )
			return false;

		if ( !output::handoff_cancel ( index ) ) {
			error.add ( "job " ).number ( static_cast < int64_t > ( output::queue_now.jobs [ index ].id ) ).add ( " is not waiting, rendering or paused" );

			return false;
		}

		canceled = 1;
	}

	for ( int32_t i = 0; everything && i < output::queue_now.jobs.count ( ); i++ )
		canceled += output::handoff_cancel ( i ) ? 1 : 0;

	base::json_put ( result, "canceled", static_cast < double > ( canceled ) );

	return true;
}

bool actions::render_pause ( const base::json& args, base::json& result, base::writer& error ) {
	bool everything = !base::json_find ( args, "job" );
	int32_t paused = 0;

	if ( !everything ) {
		int32_t index = render_job_index ( args, error );

		if ( index < 0 )
			return false;

		if ( !output::handoff_pause ( index ) ) {
			error.add ( "job " ).number ( static_cast < int64_t > ( output::queue_now.jobs [ index ].id ) ).add ( " is not waiting or rendering" );

			return false;
		}

		paused = 1;
	}

	for ( int32_t i = 0; everything && i < output::queue_now.jobs.count ( ); i++ )
		paused += output::handoff_pause ( i ) ? 1 : 0;

	base::json_put ( result, "paused", static_cast < double > ( paused ) );

	return true;
}

bool actions::render_resume ( const base::json& args, base::json& result, base::writer& error ) {
	bool everything = !base::json_find ( args, "job" );
	int32_t resumed = 0;

	if ( !everything ) {
		int32_t index = render_job_index ( args, error );

		if ( index < 0 || !output::handoff_resume ( index, error ) )
			return false;

		resumed = 1;
	}

	for ( int32_t i = 0; everything && i < output::queue_now.jobs.count ( ); i++ )
		if ( output::queue_now.jobs [ i ].state == output::job_state::PAUSED && output::handoff_resume ( i, error ) )
			resumed++;

	if ( resumed == 0 ) {
		error.add ( "nothing is paused" );

		return false;
	}

	base::json_put ( result, "resumed", static_cast < double > ( resumed ) );

	if ( output::handoff_now.active )
		return true;

	base::json start;

	start.kind = base::json_kind::OBJECT;
	base::json_put ( start, "wait", base::json_flag ( args, "wait", true ) );

	return render_start ( start, result, error );
}

bool actions::render_join ( const base::json& args, base::json& result, base::writer& error ) {
	int32_t only = static_cast < int32_t > ( base::json_number ( args, "only", -1.0 ) );
	int32_t parts = static_cast < int32_t > ( base::json_number ( args, "parts", 0.0 ) );

	if ( only < 0 || only >= output::queue_now.jobs.count ( ) ) {
		error.add ( "no job at that place in the queue" );

		return false;
	}

	output::job& which = output::queue_now.jobs [ only ];
	bool joined = output::parts_join ( which, parts, error );

	if ( base::json_flag ( args, "progress", false ) ) {
		base::writer line;

		line.add ( "progress " ).number ( only ).add ( " " ).number ( which.done ).add ( " " ).number ( which.total ).add ( joined ? " done\n" : " failed\n" );
		host::print ( line.get ( ) );
	}

	if ( !joined )
		return false;

	base::json_put ( result, "path", which.path.get ( ) );
	base::json_put ( result, "frames", static_cast < double > ( which.total ) );

	return true;
}

void actions::render_actions_add ( ) {
	comp::project_more_write = output::queue_keep_write;
	comp::project_more_read = output::queue_keep_read;

	action& add = registry_add ( "render_add", "Add to render queue", "Composition", "Queues a composition for export as an MP4, QuickTime, Matroska, MXF or AVI movie with sound, an animated GIF, or a numbered PNG, JPEG, TIFF or OpenEXR sequence.", render_add, false );

	with_text ( add, "comp", false, "Composition name; the open one when left out" );
	with_text ( add, "path", false, "File to write: movie.mp4, movie.mov, movie.mkv, movie.mxf, movie.webm, movie.avi, movie.gif, or shot_####.png or shot_####.jpg where # is the frame number. Left out, the file is named after the composition and written with the output settings from render_preset" );
	with_text ( add, "format", false, "mp4, mov, mkv, mxf, webm, avi, gif, png, jpg, tif, exr or a plugin exporter's name; taken from the path when left out" );
	with_text ( add, "codec", false, "Picture coding for movies: jpeg, h264, or for mov prores_proxy, prores_lt, prores_422, prores_hq, prores_4444, prores_4444xq, and for mov or mxf dnxhr_lb, dnxhr_sq, dnxhr_hq, dnxhr_hqx or dnxhr_444, and vp8 for webm; h264 for mp4 and mkv, dnxhr_hq for mxf, vp8 for webm, jpeg otherwise when left out" );
	with_number ( add, "quality", false, "Picture quality for movies and jpg, 1 to 100; 90 when left out" );
	with_flag ( add, "progressive", false, "true writes progressive JPEG files that sharpen as they load" );
	with_number ( add, "from", false, "Start time in seconds; the work area's start when left out" );
	with_number ( add, "to", false, "End time in seconds; the work area's end when left out" );
	with_number ( add, "scale", false, "Output size in percent, 5 to 100" );
	with_text ( add, "resolution", false, "comp, 4k, 1440p, 1080p, 720p, vertical (1080 x 1920) or square (1080 x 1080)" );
	with_number ( add, "width", false, "Output width in pixels, with height; overrides resolution" );
	with_number ( add, "height", false, "Output height in pixels, with width" );
	with_number ( add, "rate", false, "Output frames a second, such as 23.976, 25, 29.97 or 60; the composition's rate when left out" );
	with_text ( add, "fit", false, "How a different shape is filled: fit (letterbox, the default), fill (crop) or stretch" );
	with_text ( add, "space", false, "Output color space from color_spaces, such as srgb, rec709, rec2020_pq or p3; the output settings' space when left out. OpenEXR keeps the working space" );
	with_keys ( add, "Ctrl+M" );

	action& preset = registry_add ( "render_preset", "Output settings", "Composition", "Sets or reads the output settings the render queue uses when a job is added without a path: format, quality, size and folder.", render_preset, false );

	with_text ( preset, "format", false, "mp4, mov_h264, mov_prores, mov_prores4444, mov_dnxhr, mkv, webm, mxf_dnxhr, mov_jpeg, avi, gif, png, jpg, exr or tif" );
	with_number ( preset, "quality", false, "Picture quality, 1 to 100" );
	with_number ( preset, "scale", false, "Output size in percent, 5 to 100" );
	with_text ( preset, "resolution", false, "comp, 4k, 1440p, 1080p, 720p, vertical (1080 x 1920) or square (1080 x 1080)" );
	with_number ( preset, "width", false, "Output width in pixels, with height" );
	with_number ( preset, "height", false, "Output height in pixels, with width" );
	with_number ( preset, "rate", false, "Output frames a second; 0 keeps the composition's rate" );
	with_text ( preset, "fit", false, "fit (letterbox), fill (crop) or stretch" );
	with_text ( preset, "folder", false, "Folder the files are written to; empty writes beside the saved project" );
	with_text ( preset, "space", false, "Output color space for new jobs, such as srgb, rec709, rec2020, rec2020_pq or p3" );
	registry_add ( "render_list", "List render queue", "Composition", "Lists the render jobs with their state and progress.", render_list, false );
	with_number ( registry_add ( "render_remove", "Remove from render queue", "Composition", "Removes one render job, or every job when no number is given.", render_remove, false ), "job", false, "Job number from render_list" );
	action& start = registry_add ( "render_start", "Render", "Composition", "Renders every waiting job in the queue. With the Slate window open the render runs in a separate background process, so the window never stalls; without a window it renders here and returns when done.", render_start, false );

	with_flag ( start, "wait", false, "Without a window: true returns when rendering has finished (the default); false renders while the interface stays live" );
	with_flag ( start, "progress", false, "Without a window: print a progress line after every frame" );
	with_flag ( start, "timing", false, "Without a window: true adds the seconds spent per stage (decode, draw, effects, blend, convert, encode, write, sound, other) to the result; H.264 frames are encoded on another thread while the next frame is drawn, so encode is the time the render waited for it" );
	with_flag ( start, "here", false, "true renders in this process even when the window is open" );
	with_number ( start, "only", false, "Render only the job at this place in the queue, counting from 0" );
	with_number ( start, "parts", false, "With only and part: split an H.264 movie job into this many slices of frames" );
	with_number ( start, "part", false, "With only and parts: encode just this slice, counting from 0, into a part file beside the movie for render_join" );
	with_flag ( start, "processes", false, "Without a window: true renders in background processes on every core, splitting H.264 movies into slices, and returns when done" );
	with_text ( start, "remove_after", false, "With processes: the window's own hand-off files (slate_finish_ project and script, separated by ;) to delete when the render ends" );

	action& cancel = registry_add ( "render_cancel", "Cancel render", "Composition", "Stops a waiting, rendering or paused job, ends its background processes and deletes its part files and the unfinished movie or frames. Every job when job is left out.", render_cancel, false );

	with_number ( cancel, "job", false, "The job's id from render_list; every job when left out" );

	action& pause = registry_add ( "render_pause", "Pause render", "Composition", "Pauses a waiting or rendering job. Finished slices of a split movie are kept, so render_resume only encodes the rest, as long as the project has not changed in between. Every job when job is left out.", render_pause, false );

	with_number ( pause, "job", false, "The job's id from render_list; every job when left out" );

	action& resume = registry_add ( "render_resume", "Resume render", "Composition", "Carries on with paused jobs, reusing the slices that were already finished.", render_resume, false );

	with_number ( resume, "job", false, "The job's id from render_list; every paused job when left out" );
	with_flag ( resume, "wait", false, "Without a window: true (the default) returns when rendering has finished" );

	action& join = registry_add ( "render_join", "Join render parts", "Composition", "Joins the slices that render_start part= wrote for an H.264 movie job into the finished movie, mixing its sound once, and removes the part files. The window's background render uses this to encode one movie on every core.", render_join, false );

	with_number ( join, "only", true, "The job's place in the queue, counting from 0" );
	with_number ( join, "parts", true, "How many slices the job was split into" );
	with_flag ( join, "progress", false, "Print a progress line when the movie is written" );

	action& frame = registry_add ( "render_frame", "Render frame", "Composition", "Renders one frame of a composition to a PNG, JPEG, TIFF, OpenEXR, Photoshop or lossless WebP file, or returns the picture to the caller when no path is given.", render_frame, false );

	with_text ( frame, "comp", false, "Composition name; the open one when left out" );
	with_number ( frame, "time", false, "Time in seconds; the playhead when left out" );
	with_number ( frame, "frame", false, "Frame number, starting at 0" );
	with_text ( frame, "path", false, "File to write, ending in .png, .jpg, .tif, .exr, .psd or .webp" );
	with_flag ( frame, "guides", false, "true keeps guide layers in the picture; they are left out by default, as in a render" );
	with_flag ( frame, "full", false, "true writes an .exr with 32-bit float channels instead of 16-bit half" );
	with_number ( frame, "quality", false, "JPEG quality, 1 to 100; 90 when left out" );
	with_flag ( frame, "progressive", false, "true writes a progressive JPEG" );
	with_flag ( frame, "inline", false, "Return the picture itself; on by default when there is no path" );
	with_text ( frame, "space", false, "Output color space from color_spaces; srgb when left out" );

	action& device = registry_add ( "render_device", "Render device", "Composition", "Chooses whether effects that have a GPU version run on the graphics card or on the processor, and reports the choice. Both give the same picture within a small tolerance.", render_device, false );

	with_text ( device, "device", false, "gpu or processor; reports the current choice when left out" );
	with_flag ( device, "software", false, "true uses Direct3D's software device, the same on every machine" );
	with_number ( device, "threads", false, "Most processor threads for drawing and blending; 0 uses every core, 1 draws on one thread" );

	action& pixel = registry_add ( "render_pixel", "Read pixel", "Composition", "Reads the color of one pixel of a rendered frame, for checking results without looking at a picture.", render_pixel, false );

	with_text ( pixel, "comp", false, "Composition name; the open one when left out" );
	with_number ( pixel, "x", true, "Pixels from the left" );
	with_number ( pixel, "y", true, "Pixels from the top" );
	with_number ( pixel, "time", false, "Time in seconds; the playhead when left out" );
}