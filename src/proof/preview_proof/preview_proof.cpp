#include "proof/preview_proof/preview_proof.h"
#include "proof/matte_proof/matte_proof.h"
#include "workbench/preview/preview.h"
#include "comp/compose/compose.h"
#include "comp/project/project.h"
#include "comp/proxy/proxy.h"
#include "actions/script/script.h"
#include "media/video/avi/avi.h"
#include "media/images/jpeg/jpeg.h"
#include "media/spill/spill.h"
#include "host/files/files.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool proof::preview_caches_frames ( ) {
	base::writer out;
	draw::canvas frame;

	comp::project_reset ( );
	workbench::preview_clear ( );
	workbench::preview_now.view_w = 64;
	workbench::preview_now.view_h = 36;

	bool built = actions::script_run ( "comp_create name=Cache width=128 height=72 rate=10 duration=2\nlayer_add_solid name=Back color=#3e7bd6\nlayer_add_shape name=Dot shape=ellipse width=20 color=#e6c34a\nkey_add property=position time=0 value=10,36\nkey_add property=position time=2 value=118,36", out ) == 0;
	comp::composition* open = comp::project_find ( "Cache" );

	if ( !built || !open )
		return false;

	bool first = actions::script_run ( "preview_render from=0 to=1", out ) == 0 && workbench::preview_cached ( *open, 0, 9 ) == 10;
	int32_t kept = workbench::preview_now.frames.count ( );
	bool again = actions::script_run ( "preview_render from=0 to=1", out ) == 0 && workbench::preview_now.frames.count ( ) == kept;
	workbench::preview_frame* cached = workbench::preview_find ( *open, 5, 64, 36 );
	draw::surface direct;

	comp::compose_frame ( *open, 0.5, frame );
	draw::surface_size ( direct, 64, 36 );
	direct.clip = draw::rect { 0.0f, 0.0f, 64.0f, 36.0f };
	draw::canvas_show ( frame, direct, direct.clip );

	bool same = cached && base::same ( cached->pixels.data ( ), direct.pixels.data ( ), 64 * 36 * 4 );
	bool stale = actions::script_run ( "layer_set layer=Back shown=false", out ) == 0 && workbench::preview_cached ( *open, 0, 9 ) == 0;
	bool refilled = actions::script_run ( "preview_render from=0 to=1", out ) == 0 && workbench::preview_cached ( *open, 0, 9 ) == 10 && workbench::preview_now.frames.count ( ) == 10;
	bool emptied = actions::script_run ( "preview_cache budget_mb=0", out ) == 0 && workbench::preview_now.frames.empty ( );

	actions::script_run ( "preview_cache budget_mb=2048\npreview_clear", out );
	workbench::preview_now.view_w = 0;
	workbench::preview_now.view_h = 0;
	comp::project_reset ( );

	return first && again && same && stale && refilled && emptied;
}

bool proof::region_renders_only_inside ( ) {
	base::writer out;
	draw::canvas whole;
	draw::canvas part;

	comp::project_reset ( );

	bool built = actions::script_run ( "comp_create name=Inner width=100 height=100\nlayer_add_solid name=Green color=#00ff00\ncomp_create name=Outer width=100 height=100\nlayer_add_solid name=Red color=#ff0000\nlayer_add_comp source=Inner\nproperty_set property=opacity value=50", out ) == 0;
	comp::composition* open = comp::project_find ( "Outer" );

	if ( !built || !open )
		return false;

	bool placed = actions::script_run ( "viewer_region x=20 y=30 width=40 height=20", out ) == 0 && workbench::preview_now.region;

	comp::compose_frame ( *open, 0.0, whole );
	workbench::preview_compose ( *open, 0.0, part );

	const float* inside = part.rgba.data ( ) + ( 40 * 100 + 30 ) * 4;
	const float* also = whole.rgba.data ( ) + ( 40 * 100 + 30 ) * 4;
	const float* outside = part.rgba.data ( ) + ( 10 * 100 + 10 ) * 4;
	bool matched = base::absolute ( inside [ 0 ] - also [ 0 ] ) < 0.0001f && base::absolute ( inside [ 1 ] - also [ 1 ] ) < 0.0001f && inside [ 1 ] > 0.1f;
	bool skipped = outside [ 0 ] == 0.0f && outside [ 1 ] == 0.0f && whole.rgba [ ( 10 * 100 + 10 ) * 4 ] > 0.1f;
	bool restored = !draw::region_now.on;
	bool refused = actions::script_run ( "viewer_region x=90 y=0 width=40 height=20", out ) == 1 && actions::script_run ( "viewer_region width=4 height=4", out ) == 1;
	bool off = actions::script_run ( "viewer_region on=false", out ) == 0 && !workbench::preview_now.region;

	comp::project_reset ( );

	return placed && matched && skipped && restored && refused && off;
}

bool proof::proxies_stand_in_for_footage ( ) {
	base::writer movie_path;
	base::writer proxy_path;
	base::writer script;
	base::writer out;
	media::avi_writer movie;
	media::picture image;
	media::jpeg_choice choice;
	base::list < uint8_t > jpeg;
	const uint8_t shades [ 4 ] [ 3 ] = { { 230, 60, 40 }, { 40, 200, 90 }, { 50, 90, 230 }, { 230, 200, 60 } };

	temp_path ( "slate_proof_proxy_source.avi", movie_path );
	temp_path ( "slate_proof_proxy_half.avi", proxy_path );
	media::avi_begin ( movie, 64, 48, 10.0, 0 );

	if ( !media::spill_start ( movie.disk, movie_path.get ( ) ) )
		return false;

	for ( int32_t f = 0; f < 4; f++ ) {
		image.width = 64;
		image.height = 48;
		image.rgba.resize ( 64 * 48 * 4 );

		for ( int32_t p = 0; p < 64 * 48; p++ ) {
			image.rgba [ p * 4 ] = shades [ f ] [ 0 ];
			image.rgba [ p * 4 + 1 ] = shades [ f ] [ 1 ];
			image.rgba [ p * 4 + 2 ] = shades [ f ] [ 2 ];
			image.rgba [ p * 4 + 3 ] = 255;
		}

		jpeg.clear ( );
		media::jpeg_write ( image, choice, jpeg );
		media::avi_frame ( movie, jpeg.data ( ), jpeg.count ( ) );
	}

	media::avi_end ( movie );

	if ( !media::spill_finish ( movie.disk, movie.file ) )
		return false;

	comp::project_reset ( );
	script.add ( "footage_import path=\"" ).add ( movie_path.get ( ) ).add ( "\"\ncomp_create name=Prox width=64 height=48 rate=10 duration=0.4\nlayer_add_footage footage=slate_proof_proxy_source.avi\nfootage_proxy footage=slate_proof_proxy_source.avi size=half path=\"" ).add ( proxy_path.get ( ) ).add ( "\"" );

	bool built = actions::script_run ( script.get ( ), out ) == 0;
	comp::footage* source = comp::project_find_footage ( "slate_proof_proxy_source.avi" );
	comp::composition* open = comp::project_find ( "Prox" );
	bool made = built && source && open && source->proxy.width == 32 && source->proxy.height == 24 && source->proxy.frames.count ( ) == 4;
	draw::canvas full;
	draw::canvas small;
	bool close = false;
	bool used = false;

	if ( made ) {
		const draw::canvas* stand_in = comp::footage_proxy_frame ( *source, 0.25 );

		used = stand_in && stand_in->width == 32;
		actions::script_run ( "preview_proxies on=true", out );
		comp::compose_frame ( *open, 0.25, full );
		workbench::preview_compose ( *open, 0.25, small );
		close = full.width == small.width && !comp::footage_proxies_now;

		for ( int32_t c = 0; c < 3 && close; c++ )
			close = base::absolute ( full.rgba [ ( 24 * 64 + 32 ) * 4 + c ] - small.rgba [ ( 24 * 64 + 32 ) * 4 + c ] ) < 0.04f;

		actions::script_run ( "preview_proxies on=false", out );
	}

	base::json saved;
	comp::footage back;

	if ( source )
		comp::footage_write ( *source, saved );

	comp::footage_read ( saved, back );

	bool kept = made && back.proxy.frames.count ( ) == 4 && back.proxy_size == 2;
	bool refused = actions::script_run ( "footage_proxy footage=slate_proof_proxy_source.avi size=tiny", out ) == 1 && actions::script_run ( "footage_proxy footage=Nope", out ) == 1;
	bool dropped = actions::script_run ( "footage_proxy footage=slate_proof_proxy_source.avi size=none", out ) == 0 && source && source->proxy.frames.empty ( );

	comp::project_reset ( );
	host::remove_file ( movie_path.get ( ) );
	host::remove_file ( proxy_path.get ( ) );

	return made && used && close && kept && refused && dropped;
}