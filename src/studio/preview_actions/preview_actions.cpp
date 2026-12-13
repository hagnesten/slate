#include "studio/preview_actions/preview_actions.h"
#include "workbench/preview/preview.h"
#include "workbench/views/viewer/viewer.h"
#include "actions/registry/registry.h"
#include "comp/project/project.h"
#include "comp/proxy/proxy.h"
#include "comp/compose/compose.h"
#include "comp/footage/footage.h"
#include "media/video/avc/avc_decode/avc_decode.h"
#include "host/vdec/vdec.h"
#include "host/clock/clock.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

void studio::preview_report ( base::json& result ) {
	base::json_put ( result, "frames", static_cast < double > ( workbench::preview_now.frames.count ( ) ) );
	base::json_put ( result, "megabytes", static_cast < double > ( workbench::preview_bytes ( ) ) / 1048576.0 );
	base::json_put ( result, "budget_mb", static_cast < double > ( workbench::preview_now.budget_mb ) );
	base::json_put ( result, "region", workbench::preview_now.region );
	base::json_put ( result, "proxies", workbench::preview_now.proxies );
	base::json_put ( result, "view_width", static_cast < double > ( workbench::preview_now.view_w ) );
	base::json_put ( result, "view_height", static_cast < double > ( workbench::preview_now.view_h ) );
}

void studio::preview_size ( const comp::composition& open, int32_t& width, int32_t& height ) {
	width = workbench::preview_now.view_w;
	height = workbench::preview_now.view_h;

	if ( width > 0 && height > 0 )
		return;

	draw::rect fitted = workbench::viewer_fit ( draw::rect { 0.0f, 0.0f, 1280.0f, 720.0f }, static_cast < float > ( open.width ), static_cast < float > ( open.height ), 0.0f );

	width = static_cast < int32_t > ( fitted.w );
	height = static_cast < int32_t > ( fitted.h );
	workbench::preview_now.view_w = width;
	workbench::preview_now.view_h = height;
}

bool studio::preview_render ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* open = comp::project_comp ( comp::project_now.active );
	draw::canvas& frame = workbench::preview_now.scratch;
	int32_t width = 0;
	int32_t height = 0;
	int32_t made = 0;

	if ( !open ) {
		error.add ( "no composition is open" );

		return false;
	}

	double from = base::clamp ( base::json_number ( args, "from", comp::composition_work_start ( *open ) ), 0.0, open->duration );
	double to = base::clamp ( base::json_number ( args, "to", comp::composition_work_end ( *open ) ), from, open->duration );
	int64_t first = workbench::preview_index ( *open, from );
	int64_t last = base::most ( workbench::preview_index ( *open, to - 0.5 / open->rate ), first );
	double started = host::seconds_now ( );

	preview_size ( *open, width, height );
	width = static_cast < int32_t > ( base::clamp ( base::json_number ( args, "width", width ), 16.0, 8192.0 ) );
	height = static_cast < int32_t > ( base::clamp ( base::json_number ( args, "height", height ), 16.0, 8192.0 ) );
	workbench::preview_now.view_w = width;
	workbench::preview_now.view_h = height;

	bool quick = base::json_flag ( args, "quick", false );
	int32_t rough = 0;

	for ( int64_t index = first; index <= last; index++ ) {
		if ( workbench::preview_find ( *open, index, width, height ) )
			continue;

		comp::footage_scratch_now.quick = quick;
		comp::footage_scratch_now.rough = false;
		workbench::preview_compose ( *open, static_cast < double > ( index ) / open->rate, frame );
		comp::footage_scratch_now.quick = false;
		made++;

		if ( comp::footage_scratch_now.rough ) {
			rough++;

			continue;
		}

		workbench::preview_store ( *open, index, frame, width, height );
	}

	base::json_put ( result, "rendered", static_cast < double > ( made ) );
	base::json_put ( result, "rough", static_cast < double > ( rough ) );
	base::json_put ( result, "cached_in_range", static_cast < double > ( workbench::preview_cached ( *open, first, last ) ) );
	base::json_put ( result, "range_frames", static_cast < double > ( last - first + 1 ) );
	base::json_put ( result, "seconds", host::seconds_now ( ) - started );
	preview_report ( result );

	return true;
}

bool studio::preview_drop ( const base::json& args, base::json& result, base::writer& error ) {
	workbench::preview_clear ( );
	preview_report ( result );

	return true;
}

bool studio::preview_cache ( const base::json& args, base::json& result, base::writer& error ) {
	double budget = base::json_number ( args, "budget_mb", static_cast < double > ( workbench::preview_now.budget_mb ) );

	if ( budget < 0.0 || budget > 262144.0 ) {
		error.add ( "budget_mb must be between 0 and 262144" );

		return false;
	}

	workbench::preview_now.budget_mb = static_cast < int64_t > ( budget );
	workbench::preview_trim ( );
	preview_report ( result );

	return true;
}

bool studio::viewer_region ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* open = comp::project_comp ( comp::project_now.active );
	bool placed = base::json_find ( args, "x" ) || base::json_find ( args, "y" ) || base::json_find ( args, "width" ) || base::json_find ( args, "height" );
	bool on = base::json_flag ( args, "on", placed || !workbench::preview_now.region );

	if ( on && !open ) {
		error.add ( "no composition is open" );

		return false;
	}

	if ( on ) {
		bool fresh = !workbench::preview_now.region && !placed;
		double x = base::json_number ( args, "x", fresh ? open->width / 4 : workbench::preview_now.region_x );
		double y = base::json_number ( args, "y", fresh ? open->height / 4 : workbench::preview_now.region_y );
		double width = base::json_number ( args, "width", fresh ? open->width / 2 : workbench::preview_now.region_w );
		double height = base::json_number ( args, "height", fresh ? open->height / 2 : workbench::preview_now.region_h );

		if ( width < 8.0 || height < 8.0 || x < 0.0 || y < 0.0 || x + width > open->width || y + height > open->height ) {
			error.add ( "the region must be at least 8 by 8 pixels and inside the composition" );

			return false;
		}

		workbench::preview_now.region_x = static_cast < int32_t > ( x );
		workbench::preview_now.region_y = static_cast < int32_t > ( y );
		workbench::preview_now.region_w = static_cast < int32_t > ( width );
		workbench::preview_now.region_h = static_cast < int32_t > ( height );
	}

	workbench::preview_now.region = on;
	base::json_put ( result, "on", on );
	base::json_put ( result, "x", static_cast < double > ( workbench::preview_now.region_x ) );
	base::json_put ( result, "y", static_cast < double > ( workbench::preview_now.region_y ) );
	base::json_put ( result, "width", static_cast < double > ( workbench::preview_now.region_w ) );
	base::json_put ( result, "height", static_cast < double > ( workbench::preview_now.region_h ) );

	return true;
}

bool studio::preview_proxies ( const base::json& args, base::json& result, base::writer& error ) {
	int32_t ready = 0;

	workbench::preview_now.proxies = base::json_flag ( args, "on", !workbench::preview_now.proxies );

	for ( const comp::footage& each : comp::project_now.media )
		if ( !each.proxy.frames.empty ( ) )
			ready++;

	base::json_put ( result, "on", workbench::preview_now.proxies );
	base::json_put ( result, "footage_with_proxies", static_cast < double > ( ready ) );

	return true;
}

bool studio::preview_drafts ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* open = comp::project_comp ( comp::project_now.active );

	workbench::preview_now.drafts = base::json_flag ( args, "on", !workbench::preview_now.drafts );
	base::json_put ( result, "on", workbench::preview_now.drafts );
	base::json_put ( result, "scale", static_cast < double > ( open ? workbench::preview_draft ( *open ) : 1.0f ) );
	base::json_put ( result, "eligible", open ? comp::compose_draftable ( *open ) : false );

	return true;
}

bool studio::video_hardware ( const base::json& args, base::json& result, base::writer& error ) {
	host::vdec_now.enabled = base::json_flag ( args, "on", host::vdec_now.enabled );

	if ( !host::vdec_now.enabled )
		host::vdec_close ( );

	media::avc_players_now.players.clear ( );
	comp::footage_cache_now.clear ( );
	workbench::preview_clear ( );
	base::json_put ( result, "on", host::vdec_now.enabled );
	base::json_put ( result, "available", host::vdec_available ( ) );
	base::json_put ( result, "decoded", static_cast < double > ( host::vdec_now.decoded ) );
	base::json_put ( result, "kept_on_card", host::vdec_now.kept != nullptr );

	return true;
}

bool studio::footage_proxy ( const base::json& args, base::json& result, base::writer& error ) {
	const char* name = base::json_text ( args, "footage", "" );
	const char* size = base::json_text ( args, "size", "half" );
	comp::footage* source = comp::project_find_footage ( name );
	const int32_t divides [ 4 ] = { 0, 2, 4, 8 };
	const char* const sizes [ 4 ] = { "none", "half", "quarter", "eighth" };
	int32_t picked = -1;
	base::writer path;

	for ( int32_t i = 0; i < 4; i++ )
		if ( base::equal_loose ( size, sizes [ i ] ) )
			picked = i;

	if ( !source ) {
		error.add ( "no footage named '" ).add ( name ).add ( "'" );

		return false;
	}

	if ( picked < 0 ) {
		error.add ( "size must be half, quarter, eighth or none" );

		return false;
	}

	if ( picked == 0 ) {
		comp::proxy_drop ( *source );
		base::json_put ( result, "footage", source->name.get ( ) );
		base::json_put ( result, "proxy", false );

		return true;
	}

	path.add ( base::json_text ( args, "path", "" ) );

	if ( path.size ( ) == 0 )
		path.add ( source->path.get ( ) ).add ( ".proxy.avi" );

	if ( !comp::proxy_make ( *source, divides [ picked ], path.get ( ), error ) )
		return false;

	base::json_put ( result, "footage", source->name.get ( ) );
	base::json_put ( result, "proxy", true );
	base::json_put ( result, "path", source->proxy_path.get ( ) );
	base::json_put ( result, "width", static_cast < double > ( source->proxy.width ) );
	base::json_put ( result, "height", static_cast < double > ( source->proxy.height ) );
	base::json_put ( result, "frames", static_cast < double > ( source->proxy.frames.count ( ) ) );

	return true;
}

void studio::preview_actions_add ( ) {
	actions::action& render = actions::registry_add ( "preview_render", "Render preview", "Composition", "Renders the work area, or from and to, into the preview cache in memory at the viewer's size, so it plays back in real time. Frames already cached are skipped.", preview_render, false );

	actions::with_number ( render, "from", false, "Start time in seconds; the work area start when left out" );
	actions::with_number ( render, "to", false, "End time in seconds; the work area end when left out" );
	actions::with_number ( render, "width", false, "Picture width in pixels; the viewer's when left out" );
	actions::with_number ( render, "height", false, "Picture height in pixels; the viewer's when left out" );
	actions::with_flag ( render, "quick", false, "Renders as while the playhead is dragged: a long-GOP H.264 frame more than six decodes away shows its group's key frame instead, and such rough frames are reported and never cached" );
	actions::with_keys ( render, "Ctrl+0" );
	actions::registry_add ( "preview_clear", "Clear preview cache", "Composition", "Empties the preview cache in memory.", preview_drop, false );
	actions::with_number ( actions::registry_add ( "preview_cache", "Preview cache size", "Composition", "Sets how much memory the preview cache may use and reports what it holds.", preview_cache, false ), "budget_mb", false, "Memory for cached frames in megabytes; 0 turns the cache off" );

	actions::action& region = actions::registry_add ( "viewer_region", "Region of interest", "View", "Renders only a rectangle of the composition in the viewer, which makes heavy compositions preview faster. Effects that spread pixels see only what is inside it. Final renders are never cut.", viewer_region, false );

	actions::with_flag ( region, "on", false, "true uses a region, false the whole frame; switches when nothing is given" );
	actions::with_number ( region, "x", false, "Left edge in composition pixels" );
	actions::with_number ( region, "y", false, "Top edge in composition pixels" );
	actions::with_number ( region, "width", false, "Width in composition pixels" );
	actions::with_number ( region, "height", false, "Height in composition pixels" );
	actions::with_flag ( actions::registry_add ( "preview_proxies", "Use proxies", "View", "Shows movie footage from its smaller proxy files in the viewer when it has them. Final renders always use the full footage.", preview_proxies, false ), "on", false, "true uses proxies, false the full footage; switches when left out" );

	actions::with_flag ( actions::registry_add ( "preview_drafts", "Draft resolution", "View", "Composes the viewer at a half or a quarter of the composition size when the viewer is that much smaller and nothing in the frame is measured in pixels: no effects, masks, paint, pins, roto, fills, 3D or adjustment layers. Final renders are always full size.", preview_drafts, false ), "on", false, "true allows draft resolution, false always composes at full size; switches when left out" );

	actions::with_flag ( actions::registry_add ( "video_hardware", "Hardware video decoding", "View", "Decodes H.264 footage on the graphics card when it can, through Direct3D 11 video decoding, and falls back to the processor for anything it cannot take. Reports whether it is on, whether the card offers it and how many frames it has decoded.", video_hardware, false ), "on", false, "true decodes on the graphics card where possible, false always on the processor; reports the setting when left out" );

	actions::action& proxy = actions::registry_add ( "footage_proxy", "Make proxy", "File", "Writes a smaller Motion-JPEG copy of a movie and links it to the footage, for faster previews. size=none unlinks it.", footage_proxy, true );

	actions::with_text ( proxy, "footage", true, "Footage name" );
	actions::with_text ( proxy, "size", false, "half, quarter, eighth or none; half when left out" );
	actions::with_text ( proxy, "path", false, "Where to write the proxy; next to the footage with .proxy.avi when left out" );
}