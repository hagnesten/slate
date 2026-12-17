#include "proof/preview_proof/preview_proof.h"
#include "proof/matte_proof/matte_proof.h"
#include "proof/media_proof/media_proof.h"
#include "comp/footage/footage.h"
#include "host/clock/clock.h"
#include "workbench/preview/preview.h"
#include "comp/compose/compose.h"
#include "comp/project/project.h"
#include "comp/proxy/proxy.h"
#include "actions/script/script.h"
#include "media/video/avi/avi.h"
#include "media/images/jpeg/jpeg.h"
#include "media/spill/spill.h"
#include "host/files/files.h"
#include "host/vdec/vdec.h"
#include "base/writer/writer.h"
#include "base/math/math.h"
#include "fx/catalog/catalog.h"
#include "fx/shading/shading.h"
#include "host/gpu/gpu.h"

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

bool proof::drafts_compose_smaller ( ) {
	base::writer out;
	draw::canvas whole;
	draw::canvas half;
	draw::canvas full;
	int32_t kept_w = workbench::preview_now.view_w;
	int32_t kept_h = workbench::preview_now.view_h;
	bool kept_drafts = workbench::preview_now.drafts;

	comp::project_reset ( );

	bool built = actions::script_run ( "comp_create name=Draft width=400 height=200\nlayer_add_solid name=Back color=#203040\nlayer_add_shape name=Disc shape=ellipse width=120 color=#e6c34a\nproperty_set property=position value=\"150,90\"", out ) == 0;
	comp::composition* open = comp::project_find ( "Draft" );

	if ( !built || !open )
		return false;

	workbench::preview_now.view_w = 200;
	workbench::preview_now.view_h = 100;
	workbench::preview_now.drafts = true;
	comp::compose_frame ( *open, 0.0, whole );
	workbench::preview_compose ( *open, 0.0, half );

	bool sized = half.width == 200 && half.height == 100 && whole.width == 400 && comp::compose_now.draft == 1.0f;
	float worst = 0.0f;

	for ( int32_t y = 0; sized && y < 100; y++ ) {
		for ( int32_t x = 0; x < 200; x++ ) {
			for ( int32_t c = 0; c < 4; c++ ) {
				float mean = 0.0f;

				for ( int32_t k = 0; k < 4; k++ )
					mean += whole.rgba [ ( ( y * 2 + k / 2 ) * 400 + x * 2 + k % 2 ) * 4 + c ] * 0.25f;

				float gap = base::absolute ( mean - half.rgba [ ( y * 200 + x ) * 4 + c ] );

				worst = gap > worst ? gap : worst;
			}
		}
	}

	bool close = sized && worst < 0.2f;
	int32_t edges = 0;

	for ( int32_t i = 0; close && i < 200 * 100; i++ ) {
		float mean = 0.0f;
		int32_t x = i % 200;
		int32_t y = i / 200;

		for ( int32_t k = 0; k < 4; k++ )
			mean += whole.rgba [ ( ( y * 2 + k / 2 ) * 400 + x * 2 + k % 2 ) * 4 + 2 ] * 0.25f;

		edges += base::absolute ( mean - half.rgba [ i * 4 + 2 ] ) > 0.01f ? 1 : 0;
	}

	bool faithful = close && edges < 600;
	bool reported = actions::script_run ( "preview_drafts on=false", out ) == 0 && !workbench::preview_now.drafts;

	workbench::preview_compose ( *open, 0.0, full );

	bool off_full = full.width == 400 && full.height == 200;

	actions::script_run ( "preview_drafts on=true\neffect_add effect=gaussian_blur layer=Disc", out );
	workbench::preview_compose ( *open, 0.0, full );

	bool refused = full.width == 400 && !comp::compose_draftable ( *open );

	workbench::preview_now.view_w = kept_w;
	workbench::preview_now.view_h = kept_h;
	workbench::preview_now.drafts = kept_drafts;
	comp::project_reset ( );

	return faithful && reported && off_full && refused;
}

bool proof::moving_previews_adapt_and_slice ( ) {
	base::writer out;
	draw::canvas whole;
	draw::canvas sliced;
	workbench::preview_state kept = workbench::preview_now;
	const fx::kind* wave = fx::catalog_find ( "wave" );

	comp::project_reset ( );

	if ( !wave || !wave->params [ 0 ].pixels || !wave->params [ 1 ].pixels || wave->params [ 2 ].pixels || wave->params [ 3 ].pixels )
		return false;

	comp::composition* open = actions::script_run ( "comp_create name=Moving width=640 height=360 duration=2 rate=30\nlayer_add_solid name=Back color=#203040\nlayer_add_solid name=Plate color=#e6c34a width=300 height=200\nproperty_set property=rotation value=20\neffect_add effect=wave layer=Plate height=24\nlayer_add_text text=Slices name=Title size=80 color=#ffffff\nlayer_add_shape name=Ring shape=ellipse width=160 color=#40a0ff\nproperty_set property=position value=480,250\nrender_device device=processor", out ) == 0 ? comp::project_find ( "Moving" ) : nullptr;

	if ( !open || open->layers.count ( ) != 4 )
		return false;

	workbench::preview_now.view_w = 640;
	workbench::preview_now.view_h = 360;
	workbench::preview_now.region = false;
	workbench::preview_now.proxies = false;
	workbench::preview_now.drafts = true;
	workbench::preview_now.moving = true;
	workbench::preview_now.adaptive = 0.5f;
	workbench::preview_now.slice = workbench::preview_slice ( );

	bool allowed = workbench::preview_slicing ( *open, false ) && !workbench::preview_slicing ( *open, true ) && !comp::compose_draftable ( *open ) && comp::compose_draftable ( *open, true );
	double shown = -1.0;
	int32_t steps = 0;

	while ( steps < 1000 ) {
		steps++;

		if ( workbench::preview_slice_run ( *open, 0.5, sliced, shown ) )
			break;
	}

	comp::compose_now.draft = 0.5f;
	comp::compose_frame ( *open, 0.5, whole );
	comp::compose_now.draft = 1.0f;

	bool same = allowed && shown == 0.5 && sliced.width == 320 && sliced.height == 180 && whole.width == sliced.width && whole.height == sliced.height;

	for ( int32_t i = 0; same && i < whole.rgba.count ( ); i++ )
		same = whole.rgba [ i ] == sliced.rgba [ i ];

	draw::canvas final_frame;
	draw::canvas final_whole;
	double final_shown = -1.0;

	workbench::preview_now.slice = workbench::preview_slice ( );
	workbench::preview_now.moving = false;
	workbench::preview_now.live = true;

	for ( int32_t i = 0; i < 1000 && workbench::preview_slicing ( *open, true ); i++ )
		if ( workbench::preview_slice_run ( *open, 1.0, final_frame, final_shown ) )
			break;

	comp::compose_frame ( *open, 1.0, final_whole );

	bool final_same = final_shown == 1.0 && workbench::preview_now.slice.final && final_frame.width == 640 && final_whole.width == 640 && final_frame.rgba.count ( ) == final_whole.rgba.count ( );

	for ( int32_t i = 0; final_same && i < final_whole.rgba.count ( ); i++ )
		final_same = final_whole.rgba [ i ] == final_frame.rgba [ i ];

	workbench::preview_now.slice = workbench::preview_slice ( );
	workbench::preview_now.moving = true;
	workbench::preview_now.adaptive = 1.0f;
	workbench::preview_now.full_cost = 0.1;
	workbench::preview_adapt ( 0.1 );

	bool dropped = workbench::preview_now.adaptive == workbench::preview_adapt_least;

	workbench::preview_adapt ( 0.0001 );

	bool climbed = workbench::preview_now.adaptive == workbench::preview_adapt_least * 2.0f;

	workbench::preview_now = kept;
	comp::project_reset ( );
	actions::script_run ( "render_device device=processor", out );

	return same && final_same && steps >= 1 && dropped && climbed;
}

bool proof::speed_budget_gpu_preview ( ) {
	base::writer out;
	base::writer said;
	draw::canvas frame;
	int32_t kept_w = workbench::preview_now.view_w;
	int32_t kept_h = workbench::preview_now.view_h;

	comp::project_reset ( );

	comp::composition* open = actions::script_run ( twenty_layers ( ), out ) == 0 ? comp::project_find ( "Twenty" ) : nullptr;

	if ( !open || open->layers.count ( ) != 20 )
		return false;

	if ( actions::script_run ( "render_device device=gpu", out ) != 0 || fx::shading_now.device != fx::render_device::GPU ) {
		fx::shading_forget ( );
		fx::shading_now = fx::shading_state { };
		comp::project_reset ( );
		host::print ( "20-layer 1080p preview on the graphics card: no graphics card here\n" );

		return true;
	}

	workbench::preview_now.view_w = 1920;
	workbench::preview_now.view_h = 1080;

	for ( int32_t i = 0; i < 3; i++ )
		workbench::preview_compose ( *open, static_cast < double > ( i ) / 30.0, frame );

	int32_t failed = host::gpu_now.failures;
	double started = host::seconds_now ( );

	for ( int32_t i = 0; i < 30; i++ ) {
		workbench::preview_compose ( *open, static_cast < double > ( i ) / 30.0, frame );
		workbench::preview_store ( *open, i, frame, 1920, 1080 );
	}

	double each = ( host::seconds_now ( ) - started ) / 30.0 * 1000.0;
	bool steady = host::gpu_now.failures == failed;

	workbench::preview_clear ( );
	workbench::preview_now.view_w = kept_w;
	workbench::preview_now.view_h = kept_h;
	comp::project_reset ( );
	fx::shading_forget ( );
	fx::shading_now = fx::shading_state { };
	said.add ( "20-layer 1080p preview on the graphics card: " ).fixed ( each, 1 ).add ( " ms a frame, " ).fixed ( 1000.0 / base::most ( each, 0.001 ), 0 ).add ( " frames a second against the 30 a second budget" );
#if defined ( SLATE_RELEASE ) && defined ( _WIN32 )
	said.add ( "\n" );
	host::print ( said.get ( ) );

	return steady && each < 33.3;
#else
	said.add ( ", held in release builds on Windows\n" );
	host::print ( said.get ( ) );

	return steady;
#endif
}

const char* proof::twenty_layers ( ) {
	return "comp_create name=Twenty width=1920 height=1080 duration=2 rate=30\nlayer_add_solid name=L1 color=#203040 width=1920 height=1080\nlayer_add_solid name=L2 color=#e6c34a width=400 height=300\nproperty_set property=rotation value=12\nlayer_add_shape name=L3 shape=ellipse width=500 color=#40a0ff\nproperty_set property=position value=600,400\nlayer_add_text text=Twenty name=L4 size=160 color=#ffffff\nlayer_add_solid name=L5 color=#ff4060 width=300 height=300\nproperty_set property=opacity value=60\nlayer_add_shape name=L6 shape=rectangle width=700 color=#30c080\nproperty_set property=position value=1300,700\nlayer_add_solid name=L7 color=#8040ff width=200 height=600\nlayer_set blend=screen\nlayer_add_shape name=L8 shape=ellipse width=300 color=#ffffff\nproperty_set property=scale value=150,80\nlayer_add_solid name=L9 color=#00ffff width=500 height=100\nproperty_set property=rotation value=-20\nlayer_add_text text=layers name=L10 size=90 color=#e6c34a\nproperty_set property=position value=960,800\nlayer_add_solid name=L11 color=#ff8800 width=150 height=150\nlayer_add_shape name=L12 shape=ellipse width=220 color=#ff00aa\nproperty_set property=position value=300,300\nlayer_add_solid name=L13 color=#0080ff width=900 height=80\nlayer_set blend=multiply\nlayer_add_shape name=L14 shape=rectangle width=240 color=#ffff00\nproperty_set property=rotation value=45\nlayer_add_solid name=L15 color=#22aa44 width=640 height=360\nproperty_set property=opacity value=40\nlayer_add_text text=60 name=L16 size=200 color=#ffffff\nproperty_set property=position value=1500,300\nlayer_add_solid name=L17 color=#aa2222 width=120 height=700\nlayer_add_shape name=L18 shape=ellipse width=800 color=#334455\nproperty_set property=opacity value=30\nlayer_add_solid name=L19 color=#ffffff width=1920 height=40\nlayer_add_shape name=L20 shape=rectangle width=100 color=#e6c34a\nkey_add property=position time=0 value=100,100\nkey_add property=position time=2 value=1800,900";
}

bool proof::speed_budget_composition ( ) {
	base::writer out;
	base::writer said;
	draw::canvas frame;
	int32_t kept_w = workbench::preview_now.view_w;
	int32_t kept_h = workbench::preview_now.view_h;

	comp::project_reset ( );

	comp::composition* open = actions::script_run ( twenty_layers ( ), out ) == 0 && actions::script_run ( "render_device device=processor", out ) == 0 ? comp::project_find ( "Twenty" ) : nullptr;

	if ( !open || open->layers.count ( ) != 20 )
		return false;

	workbench::preview_now.view_w = 1920;
	workbench::preview_now.view_h = 1080;

	for ( int32_t i = 0; i < 2; i++ )
		workbench::preview_compose ( *open, static_cast < double > ( i ) / 30.0, frame );

	double started = host::seconds_now ( );

	for ( int32_t i = 0; i < 30; i++ ) {
		workbench::preview_compose ( *open, static_cast < double > ( i ) / 30.0, frame );
		workbench::preview_store ( *open, i, frame, 1920, 1080 );
	}

	double each = ( host::seconds_now ( ) - started ) / 30.0 * 1000.0;

	workbench::preview_clear ( );
	workbench::preview_now.view_w = kept_w;
	workbench::preview_now.view_h = kept_h;
	comp::project_reset ( );
	said.add ( "20-layer 1080p composition: " ).fixed ( each, 1 ).add ( " ms a frame against the 16.7 ms budget" );
#if defined ( SLATE_RELEASE )
	said.add ( "\n" );
	host::print ( said.get ( ) );

	return each < 16.7;
#else
	said.add ( ", held in release builds\n" );
	host::print ( said.get ( ) );

	return true;
#endif
}

double proof::scrub_step ( comp::composition& open, int32_t index, bool quick, bool& rough, draw::canvas& frame ) {
	double started = host::seconds_now ( );

	comp::footage_scratch_now.quick = quick;
	comp::footage_scratch_now.rough = false;
	workbench::preview_compose ( open, static_cast < double > ( index ) / open.rate, frame );
	comp::footage_scratch_now.quick = false;
	rough = comp::footage_scratch_now.rough;

	if ( !rough )
		workbench::preview_store ( open, index, frame, 1920, 1080 );

	return host::seconds_now ( ) - started;
}

bool proof::speed_budget_scrub ( ) {
	const int32_t steps [ 8 ] = { 2, 4, 6, 22, 9, 11, 20, 3 };
	base::writer path;
	base::writer script;
	base::writer out;
	base::writer said;
	media::film movie;
	draw::canvas frame;
	draw::canvas rough_frame;
	int32_t kept_w = workbench::preview_now.view_w;
	int32_t kept_h = workbench::preview_now.view_h;
	double worst = 0.0;
	int32_t roughs = 0;
	bool rough = false;
	bool rough_late = false;

	avc_test_movie ( 3840, 2160, 24, movie, 12, true );
	temp_path ( "slate_proof_scrub.mp4", path );

	if ( movie.frames.count ( ) != 24 || !host::write_file ( path.get ( ), movie.file.data ( ), movie.file.count ( ) ) )
		return false;

	comp::project_reset ( );
	workbench::preview_clear ( );
	script.add ( "comp_create name=Scrub width=3840 height=2160 duration=0.96 rate=25\nfootage_import path=\"" ).add ( path.get ( ) ).add ( "\"\nlayer_add_footage footage=slate_proof_scrub.mp4" );

	comp::composition* open = actions::script_run ( script.get ( ), out ) == 0 ? comp::project_find ( "Scrub" ) : nullptr;

	if ( !open ) {
		host::remove_file ( path.get ( ) );

		return false;
	}

	workbench::preview_now.view_w = 1920;
	workbench::preview_now.view_h = 1080;
	for ( int32_t warm = 12; warm < 18; warm++ )
		scrub_step ( *open, warm, false, rough, frame );

	for ( int32_t i = 0; i < 8; i++ ) {
		worst = base::most ( worst, scrub_step ( *open, steps [ i ], true, rough, frame ) );
		roughs += rough ? 1 : 0;

		if ( steps [ i ] == 22 ) {
			rough_late = rough;
			rough_frame = frame;
		}
	}

	bool kept_out = workbench::preview_find ( *open, 22, 1920, 1080 ) == nullptr;
	bool exact_rough = true;

	scrub_step ( *open, 22, false, exact_rough, frame );

	float moved = 0.0f;

	for ( int32_t i = 0; i < frame.rgba.count ( ) && i < rough_frame.rgba.count ( ); i++ )
		moved = base::most ( moved, base::absolute ( frame.rgba [ i ] - rough_frame.rgba [ i ] ) );

	bool refined = !exact_rough && moved > 0.05f && workbench::preview_find ( *open, 22, 1920, 1080 ) != nullptr;
	bool hardware = host::vdec_available ( );
	double proxied = 0.0;
	bool proxy_made = hardware;
	bool kept_proxies = workbench::preview_now.proxies;
	base::writer proxy_path;

	proxy_path.add ( path.get ( ) ).add ( ".proxy.avi" );

	if ( !hardware ) {
		proxy_made = actions::script_run ( "footage_proxy footage=slate_proof_scrub.mp4 size=quarter", out ) == 0;
		workbench::preview_clear ( );
		workbench::preview_now.proxies = true;

		for ( int32_t warm = 12; warm < 18 && proxy_made; warm++ )
			scrub_step ( *open, warm, false, rough, frame );

		for ( int32_t i = 0; i < 8 && proxy_made; i++ )
			proxied = base::most ( proxied, scrub_step ( *open, steps [ i ], true, rough, frame ) );

		workbench::preview_now.proxies = kept_proxies;
	}

	workbench::preview_clear ( );
	workbench::preview_now.view_w = kept_w;
	workbench::preview_now.view_h = kept_h;
	comp::project_reset ( );
	host::remove_file ( path.get ( ) );
	host::remove_file ( proxy_path.get ( ) );
	said.add ( "4K H.264 scrub: slowest step " ).fixed ( worst * 1000.0, 1 ).add ( " ms against the 50 ms budget, " ).number ( roughs ).add ( " of 8 steps shown from the key frame" );

	if ( !hardware )
		said.add ( "; no hardware decoder here, so through a quarter-size proxy: slowest step " ).fixed ( proxied * 1000.0, 1 ).add ( " ms" );

	bool behaved = rough_late && roughs >= 2 && kept_out && refined && proxy_made;
#if defined ( SLATE_RELEASE )
	bool held = hardware ? worst < 0.05 : proxied < 0.05;

	said.add ( hardware ? " with hardware decoding\n" : "\n" );
	host::print ( said.get ( ) );

	return behaved && held;
#else
	said.add ( ", held in release builds\n" );
	host::print ( said.get ( ) );

	return behaved;
#endif
}

bool proof::drafts_halve_footage ( ) {
	base::writer path;
	base::writer script;
	base::writer out;
	media::film movie;
	draw::canvas whole;
	draw::canvas half;
	int32_t kept_w = workbench::preview_now.view_w;
	int32_t kept_h = workbench::preview_now.view_h;
	bool kept_drafts = workbench::preview_now.drafts;

	avc_test_movie ( 320, 176, 6, movie );
	temp_path ( "slate_proof_draft_movie.mp4", path );

	if ( movie.frames.count ( ) != 6 || !host::write_file ( path.get ( ), movie.file.data ( ), movie.file.count ( ) ) )
		return false;

	comp::project_reset ( );
	script.add ( "comp_create name=Halves width=320 height=176 duration=0.2 rate=25\nfootage_import path=\"" ).add ( path.get ( ) ).add ( "\"\nlayer_add_footage footage=slate_proof_draft_movie.mp4" );

	comp::composition* open = actions::script_run ( script.get ( ), out ) == 0 ? comp::project_find ( "Halves" ) : nullptr;

	if ( !open )
		return false;

	workbench::preview_now.view_w = 160;
	workbench::preview_now.view_h = 88;
	workbench::preview_now.drafts = true;
	comp::compose_frame ( *open, 0.1, whole );
	workbench::preview_compose ( *open, 0.1, half );

	bool sized = whole.width == 320 && half.width == 160 && half.height == 88;
	bool halved = false;
	float worst = 0.0f;

	for ( const comp::footage_shown& each : comp::footage_cache_now )
		halved = halved || ( each.half && each.pixels.width == 160 );

	for ( int32_t y = 0; sized && y < 88; y++ ) {
		for ( int32_t x = 0; x < 160; x++ ) {
			for ( int32_t c = 0; c < 4; c++ ) {
				float mean = 0.0f;

				for ( int32_t k = 0; k < 4; k++ )
					mean += whole.rgba [ ( ( y * 2 + k / 2 ) * 320 + x * 2 + k % 2 ) * 4 + c ] * 0.25f;

				worst = base::most ( worst, base::absolute ( mean - half.rgba [ ( y * 160 + x ) * 4 + c ] ) );
			}
		}
	}

	workbench::preview_now.view_w = kept_w;
	workbench::preview_now.view_h = kept_h;
	workbench::preview_now.drafts = kept_drafts;
	comp::project_reset ( );
	host::remove_file ( path.get ( ) );

	return sized && halved && worst < 0.001f;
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