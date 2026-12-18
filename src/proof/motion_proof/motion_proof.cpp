#include "proof/motion_proof/motion_proof.h"
#include "studio/capture/capture.h"
#include "studio/motion/motion.h"
#include "studio/stage/stage.h"
#include "studio/frame/frame.h"
#include "studio/menus/menus.h"
#include "studio/finder/finder.h"
#include "studio/tips/tips.h"
#include "studio/theme/theme.h"
#include "workbench/views/timeline/timeline.h"
#include "workbench/views/inspector/inspector.h"
#include "workbench/views/graph/graph.h"
#include "workbench/views/viewer_tools/viewer_tools.h"
#include "comp/project/project.h"
#include "actions/script/script.h"
#include "base/writer/writer.h"
#include "base/memory/memory.h"

void proof::motion_play ( motion_run& run, double from, int32_t frames, int32_t keep ) {
	for ( int32_t frame = 1; frame <= frames; frame++ ) {
		studio::capture_draw ( run.page, run.width, run.height, from + frame / 120.0 );

		if ( frame == keep )
			run.middle.pixels = run.page.pixels;
	}

	run.settled = !studio::motion_busy ( );
}

void proof::motion_rest ( motion_run& run ) {
	uint64_t focus = studio::stage_now.focus;

	studio::stage_forget ( );
	studio::stage_now.focus = focus;

	for ( int32_t i = 0; i < 3; i++ )
		studio::capture_draw ( run.rest, run.width, run.height, static_cast < double > ( i ) );
}

bool proof::motion_same ( const draw::surface& a, const draw::surface& b ) {
	return a.pixels.count ( ) == b.pixels.count ( ) && base::same ( a.pixels.data ( ), b.pixels.data ( ), a.pixels.count ( ) * 4 );
}

bool proof::motion_landed ( const motion_run& run ) {
	return run.settled && motion_same ( run.page, run.rest ) && !motion_same ( run.middle, run.rest );
}

bool proof::motion_stage ( const char* script, motion_run& run, draw::surface& shut ) {
	base::writer out;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::theme_set ( true );
	studio::motion_shared.level = studio::motion_level::FULL;
	studio::frame_now.active = studio::workspace::EDIT;
	studio::menus_now = studio::menus_state { };
	studio::finder_close ( );
	workbench::inspector_now = workbench::inspector_state { };
	workbench::timeline_now.open.clear ( );

	if ( script && actions::script_run ( script, out ) != 0 )
		return false;

	for ( int32_t i = 0; i < 3; i++ )
		studio::capture_draw ( shut, run.width, run.height, static_cast < double > ( i ) );

	for ( int32_t i = 0; i < 3; i++ )
		studio::capture_draw ( run.page, run.width, run.height, static_cast < double > ( i ) );

	return true;
}

bool proof::timeline_rows_reflow_and_land ( ) {
	studio::frame_state kept = studio::frame_now;
	studio::motion_state motion = studio::motion_shared;
	motion_run run;
	draw::surface shut;

	if ( !motion_stage ( "comp_create name=Rows width=320 height=180 rate=30 duration=4\nlayer_add_solid name=Low\nlayer_add_solid name=Middle\nlayer_add_solid name=High", run, shut ) )
		return false;

	comp::composition* rows = comp::project_find ( "Rows" );
	comp::layer* middle = rows ? comp::composition_find ( *rows, "Middle" ) : nullptr;
	comp::layer* low = rows ? comp::composition_find ( *rows, "Low" ) : nullptr;

	if ( !middle || !low )
		return false;

	uint64_t twirl = workbench::timeline_line_key ( *middle, -1, -1 );
	uint64_t spot = studio::stage_id ( static_cast < int64_t > ( low->id ), studio::stage_id ( "spot_layer" ) );
	draw::rect before;
	draw::rect now;
	bool one_way = studio::stage_find ( spot, before );
	float last = before.y;

	workbench::timeline_twirl ( twirl, true );

	for ( int32_t frame = 1; frame <= 40; frame++ ) {
		studio::capture_draw ( run.page, run.width, run.height, 2.0 + frame / 120.0 );
		one_way = one_way && studio::stage_find ( spot, now ) && now.y >= last && now.y == static_cast < float > ( static_cast < int32_t > ( now.y ) );
		last = now.y;

		if ( frame == 4 )
			run.middle.pixels = run.page.pixels;
	}

	run.settled = !studio::motion_busy ( );
	motion_rest ( run );

	bool opened = motion_landed ( run ) && one_way && last > before.y;

	workbench::timeline_twirl ( twirl, false );
	motion_play ( run, 2.0, 40, 4 );

	bool closed = run.settled && motion_same ( run.page, shut ) && !motion_same ( run.middle, shut );

	workbench::timeline_now.open.clear ( );
	studio::stage_forget ( );
	studio::motion_shared = motion;
	studio::frame_now = kept;
	comp::project_reset ( );

	return opened && closed;
}

void proof::motion_point ( motion_run& run, draw::surface& page, float x, float y, double time ) {
	studio::pointer mouse;

	if ( page.width != run.width || page.height != run.height )
		draw::surface_size ( page, run.width, run.height );

	mouse.inside = true;
	mouse.x = x;
	mouse.y = y;
	studio::stage_begin ( page, mouse, time );
	studio::frame_draw ( );
	studio::stage_end ( );
	run.settled = !studio::motion_busy ( );
}

bool proof::tips_wait_then_fade ( ) {
	studio::frame_state kept = studio::frame_now;
	studio::motion_state motion = studio::motion_shared;
	motion_run run;
	draw::surface shut;
	draw::surface hovered;

	studio::tips_now = studio::tips_state { };

	if ( !motion_stage ( "comp_create name=Tips width=320 height=180 rate=30 duration=4\nlayer_add_solid name=Card", run, shut ) )
		return false;

	comp::composition* tips = comp::project_find ( "Tips" );
	comp::layer* card = tips ? comp::composition_find ( *tips, "Card" ) : nullptr;
	draw::rect row;

	if ( !card || !studio::stage_find ( studio::stage_id ( static_cast < int64_t > ( card->id ), studio::stage_id ( "spot_layer" ) ), row ) )
		return false;

	float x = row.x + 11.0f;
	float y = row.y + row.h * 0.5f;

	motion_point ( run, run.page, x, y, 3.0 );
	motion_point ( run, hovered, x, y, 3.2 );

	bool waiting = !run.settled && motion_same ( run.page, hovered );

	for ( int32_t frame = 0; frame <= 40; frame++ ) {
		motion_point ( run, run.page, x, y, 3.5 + frame / 120.0 );

		if ( frame == 3 )
			run.middle.pixels = run.page.pixels;
	}

	bool shown = run.settled && !motion_same ( run.page, hovered ) && !motion_same ( run.middle, hovered ) && !motion_same ( run.middle, run.page );

	studio::stage_forget ( );
	studio::tips_now = studio::tips_state { };

	for ( int32_t i = 0; i < 3; i++ )
		motion_point ( run, run.rest, x, y, static_cast < double > ( i ) );

	bool landed = motion_same ( run.page, run.rest );

	motion_point ( run, run.page, x, y, 2.0 );
	motion_play ( run, 2.0, 40, 3 );

	bool left = run.settled && motion_same ( run.page, shut ) && !motion_same ( run.middle, shut );

	studio::tips_now = studio::tips_state { };
	studio::stage_forget ( );
	studio::motion_shared = motion;
	studio::frame_now = kept;
	comp::project_reset ( );

	return waiting && shown && landed && left;
}

bool proof::panels_fade_in_and_land ( ) {
	studio::frame_state kept = studio::frame_now;
	studio::motion_state motion = studio::motion_shared;
	motion_run run;
	draw::surface shut;

	workbench::graph_now.on = false;

	if ( !motion_stage ( "comp_create name=Fades width=320 height=180 rate=30 duration=4\nlayer_add_solid name=Under\nlayer_add_solid name=Over\nkey_add layer=Over property=opacity time=0 value=0\nkey_add layer=Over property=opacity time=2 value=100\nlayer_select layer=Over", run, shut ) )
		return false;

	comp::composition* fades = comp::project_find ( "Fades" );
	comp::layer* under = fades ? comp::composition_find ( *fades, "Under" ) : nullptr;

	if ( !under )
		return false;

	comp::project_now.selected = under->id;
	motion_play ( run, 2.0, 40, 3 );
	motion_rest ( run );

	bool selected = motion_landed ( run );

	workbench::graph_now.on = true;
	motion_play ( run, 2.0, 40, 3 );
	motion_rest ( run );

	bool graphed = motion_landed ( run );

	studio::frame_now.active = studio::workspace::MOTION;
	motion_play ( run, 2.0, 60, 4 );
	motion_rest ( run );

	bool switched = motion_landed ( run );

	workbench::graph_now.on = false;
	studio::stage_forget ( );
	studio::motion_shared = motion;
	studio::frame_now = kept;
	comp::project_reset ( );

	return selected && graphed && switched;
}

bool proof::chosen_buttons_fade_and_land ( ) {
	studio::frame_state kept = studio::frame_now;
	studio::motion_state motion = studio::motion_shared;
	motion_run run;
	draw::surface shut;

	workbench::viewer_tool_choose ( "select" );

	if ( !motion_stage ( "comp_create name=Tools width=320 height=180 rate=30 duration=4\nlayer_add_solid name=Card", run, shut ) )
		return false;

	workbench::viewer_tool_choose ( "hand" );
	motion_play ( run, 2.0, 40, 3 );
	motion_rest ( run );

	bool chosen = motion_landed ( run ) && !motion_same ( run.middle, shut );

	workbench::viewer_tool_choose ( "select" );
	motion_play ( run, 2.0, 40, 3 );

	bool back = run.settled && motion_same ( run.page, shut ) && !motion_same ( run.middle, shut );

	studio::stage_forget ( );
	studio::motion_shared = motion;
	studio::frame_now = kept;
	comp::project_reset ( );

	return chosen && back;
}

bool proof::inspector_pickers_reveal_and_land ( ) {
	studio::frame_state kept = studio::frame_now;
	studio::motion_state motion = studio::motion_shared;
	motion_run run;
	draw::surface shut;

	if ( !motion_stage ( "comp_create name=Picks width=320 height=180 rate=30 duration=4\nlayer_add_solid name=Card\nlayer_select layer=Card", run, shut ) )
		return false;

	comp::composition* picks = comp::project_find ( "Picks" );
	comp::layer* card = picks ? comp::composition_find ( *picks, "Card" ) : nullptr;

	if ( !card )
		return false;

	uint64_t blend = studio::stage_id ( "blend", studio::stage_id ( static_cast < int64_t > ( card->id ), studio::stage_id ( "inspector_layer" ) ) );

	workbench::inspector_now.picking = blend;
	motion_play ( run, 2.0, 40, 4 );
	motion_rest ( run );

	bool opened = motion_landed ( run ) && !motion_same ( run.middle, shut );

	workbench::inspector_now.picking = 0;
	motion_play ( run, 2.0, 40, 4 );

	bool closed = run.settled && motion_same ( run.page, shut ) && !motion_same ( run.middle, shut );

	workbench::inspector_now = workbench::inspector_state { };
	studio::stage_forget ( );
	studio::motion_shared = motion;
	studio::frame_now = kept;
	comp::project_reset ( );

	return opened && closed;
}

bool proof::overlays_fade_and_land ( ) {
	studio::frame_state kept = studio::frame_now;
	studio::motion_state motion = studio::motion_shared;
	motion_run run;
	draw::surface shut;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::theme_set ( true );
	studio::motion_shared.level = studio::motion_level::FULL;
	studio::frame_now.active = studio::workspace::EDIT;
	studio::menus_now = studio::menus_state { };
	studio::finder_close ( );

	for ( int32_t i = 0; i < 3; i++ )
		studio::capture_draw ( shut, run.width, run.height, static_cast < double > ( i ) );

	for ( int32_t i = 0; i < 3; i++ )
		studio::capture_draw ( run.page, run.width, run.height, static_cast < double > ( i ) );

	studio::menus_now.open = 1;
	motion_play ( run, 2.0, 40, 3 );

	bool fading_in = !motion_same ( run.middle, shut );

	motion_rest ( run );

	bool menu_opened = motion_landed ( run ) && fading_in;

	studio::menus_now.open = -1;
	motion_play ( run, 2.0, 40, 3 );

	bool lingered = !motion_same ( run.middle, shut ) && !motion_same ( run.middle, run.rest );
	bool menu_closed = run.settled && motion_same ( run.page, shut ) && lingered && studio::menus_now.shown < 0;

	studio::stage_forget ( );

	for ( int32_t i = 0; i < 3; i++ )
		studio::capture_draw ( run.page, run.width, run.height, static_cast < double > ( i ) );

	studio::finder_open ( );
	motion_play ( run, 2.0, 40, 4 );
	motion_rest ( run );

	bool finder_opened = motion_landed ( run ) && !motion_same ( run.middle, shut );

	studio::finder_close ( );
	motion_play ( run, 2.0, 40, 3 );
	lingered = !motion_same ( run.middle, shut ) && !motion_same ( run.middle, run.rest );

	bool finder_closed = run.settled && motion_same ( run.page, shut ) && lingered;

	studio::menus_now = studio::menus_state { };
	studio::finder_close ( );
	studio::stage_forget ( );
	studio::motion_shared = motion;
	studio::frame_now = kept;
	comp::project_reset ( );

	return menu_opened && menu_closed && finder_opened && finder_closed;
}