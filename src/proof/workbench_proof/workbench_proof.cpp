#include "proof/workbench_proof/workbench_proof.h"
#include "workbench/timecode/timecode.h"
#include "workbench/views/viewer/viewer.h"
#include "studio/capture/capture.h"
#include "comp/project/project.h"
#include "actions/script/script.h"
#include "studio/command/command.h"
#include "studio/motion/motion.h"
#include "studio/frame/frame.h"
#include "studio/stage/stage.h"
#include "studio/layout/layout.h"
#include "studio/scale/scale.h"
#include "studio/theme/theme.h"
#include "base/strings/strings.h"
#include "base/memory/memory.h"

bool proof::timecode_counts_frames ( ) {
	base::writer first;
	base::writer second;
	base::writer third;

	workbench::timecode_write ( first, 0, 24 );
	workbench::timecode_write ( second, 24 * 3725 + 7, 24 );
	workbench::timecode_write ( third, -31, 30 );

	if ( !base::equal ( first.get ( ), "00:00:00:00" ) || !base::equal ( second.get ( ), "01:02:05:07" ) || !base::equal ( third.get ( ), "-00:00:01:01" ) )
		return false;

	return workbench::ruler_step ( 96.0f, 96.0f ) == 1.0f && workbench::ruler_step ( 10.0f, 96.0f ) == 10.0f && workbench::ruler_step ( 0.5f, 96.0f ) == 300.0f;
}

bool proof::layout_cuts_stay_on_pixels ( ) {
	draw::rect area { 0.0f, 0.0f, 1101.0f, 701.0f };
	draw::rect top = studio::cut_top ( area, 40.0f );
	draw::rect bottom = studio::cut_bottom ( area, 24.0f );
	draw::rect left = studio::cut_left ( area, 304.0f );
	draw::rect right = studio::cut_right ( area, 320.0f );
	draw::rect middle = studio::center_in ( area, 101.0f, 33.0f );
	draw::rect over = studio::cut_top ( area, 5000.0f );

	if ( top.h != 40.0f || bottom.y != 677.0f || left.w != 304.0f || right.x != 781.0f )
		return false;

	if ( middle.x != static_cast < float > ( static_cast < int32_t > ( middle.x ) ) || middle.y != static_cast < float > ( static_cast < int32_t > ( middle.y ) ) )
		return false;

	return over.h == 637.0f && area.h == 0.0f && area.w == 477.0f;
}

bool proof::frame_draws_the_same_twice ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface first;
	draw::surface second;
	bool same = true;

	for ( int32_t pass = 0; pass < 2 && same; pass++ ) {
		studio::theme_set ( pass == 0 );
		studio::stage_forget ( );
		studio::capture_draw ( first, 1100, 700, 0.0 );
		studio::stage_forget ( );
		studio::capture_draw ( second, 1100, 700, 5.0 );
		same = base::same ( first.pixels.data ( ), second.pixels.data ( ), 1100 * 700 * 4 );
	}

	studio::theme_set ( true );
	studio::stage_forget ( );
	studio::frame_now = kept;

	return same;
}

bool proof::workspace_switch_lands_on_rest ( ) {
	studio::frame_state kept = studio::frame_now;
	studio::motion_state motion = studio::motion_shared;
	draw::surface moved;
	draw::surface rest;
	draw::surface middle;
	bool good = true;

	studio::motion_shared.level = studio::motion_level::FULL;

	for ( int32_t to = 1; to < studio::workspace_count && good; to++ ) {
		studio::stage_forget ( );
		studio::frame_now.active = static_cast < studio::workspace > ( to - 1 );
		studio::capture_draw ( moved, 1440, 900, 0.0 );
		studio::frame_now.active = static_cast < studio::workspace > ( to );

		for ( int32_t frame = 1; frame <= 45; frame++ ) {
			studio::capture_draw ( moved, 1440, 900, frame / 120.0 );

			if ( frame == 8 )
				middle.pixels = moved.pixels;
		}

		bool settled = !studio::motion_busy ( );

		studio::stage_forget ( );
		studio::capture_draw ( rest, 1440, 900, 0.0 );
		good = settled && base::same ( moved.pixels.data ( ), rest.pixels.data ( ), 1440 * 900 * 4 ) && !base::same ( middle.pixels.data ( ), rest.pixels.data ( ), 1440 * 900 * 4 );
	}

	studio::stage_forget ( );
	studio::motion_shared = motion;
	studio::frame_now = kept;

	return good;
}

bool proof::clicks_change_the_workspace ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface page;
	studio::pointer mouse;

	studio::stage_forget ( );
	studio::frame_now.active = studio::workspace::EDIT;
	draw::surface_size ( page, 1920, 1080 );
	mouse.inside = true;
	mouse.x = 32.0f;
	mouse.y = 412.0f;
	mouse.down = true;
	mouse.pressed = true;
	studio::stage_begin ( page, mouse, 0.0 );
	studio::frame_draw ( );
	studio::stage_end ( );

	bool waited = studio::frame_now.active == studio::workspace::EDIT;

	mouse.down = false;
	mouse.pressed = false;
	mouse.released = true;
	studio::stage_begin ( page, mouse, 0.01 );
	studio::frame_draw ( );
	studio::stage_end ( );

	bool switched = studio::frame_now.active == studio::workspace::DELIVER;

	mouse.x = 1896.0f;
	mouse.y = 20.0f;
	mouse.released = false;
	mouse.down = true;
	mouse.pressed = true;
	studio::stage_begin ( page, mouse, 0.02 );
	studio::frame_draw ( );
	studio::stage_end ( );
	mouse.down = false;
	mouse.pressed = false;
	mouse.released = true;
	studio::stage_begin ( page, mouse, 0.03 );
	studio::frame_draw ( );
	studio::stage_end ( );

	bool closing = studio::frame_now.asked == studio::frame_ask::CLOSE;

	studio::stage_forget ( );
	studio::frame_now = kept;

	return waited && switched && closing;
}

void proof::pointer_frame ( draw::surface& page, float x, float y, bool down, bool pressed, bool released, double time ) {
	studio::pointer mouse;

	mouse.inside = true;
	mouse.x = x;
	mouse.y = y;
	mouse.down = down;
	mouse.pressed = pressed;
	mouse.released = released;
	studio::stage_begin ( page, mouse, time );
	studio::frame_draw ( );
	studio::stage_end ( );
}

void proof::pointer_click ( draw::surface& page, float x, float y, double time ) {
	pointer_frame ( page, x, y, true, true, false, time );
	pointer_frame ( page, x, y, false, false, true, time + 0.01 );
}

bool proof::views_edit_the_project ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface page;
	base::writer out;
	float where [ 4 ] = { };

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::frame_now.active = studio::workspace::EDIT;
	draw::surface_size ( page, 1440, 900 );

	if ( actions::script_run ( "comp_create name=Intro width=1920 height=1080 rate=30 duration=5\nlayer_add_solid name=Stripe\nlayer_add_solid name=Card\nlayer_add_solid name=Dot\nproperty_set layer=Dot property=position value=900,400\ncomp_create name=Outro\ncomp_open comp=Intro", out ) != 0 )
		return false;

	comp::composition* intro = comp::project_find ( "Intro" );
	int32_t steps = comp::history_now.past.count ( );

	pointer_frame ( page, 700.0f, 800.0f, false, false, false, 0.0 );
	pointer_click ( page, 200.0f, 626.0f, 0.1 );

	bool selected = intro->layers [ 1 ].name.is ( "Card" ) && comp::project_now.selected == intro->layers [ 1 ].id;

	pointer_click ( page, 80.0f, 598.0f, 0.2 );

	bool hidden = !intro->layers [ 0 ].shown && comp::history_now.past.count ( ) == steps + 1;

	actions::script_run ( "edit_undo", out );
	intro = comp::project_find ( "Intro" );

	bool shown_again = intro->layers [ 0 ].shown;

	pointer_frame ( page, 1000.0f, 570.0f, true, true, false, 0.3 );
	pointer_frame ( page, 1000.0f, 570.0f, true, false, false, 0.31 );
	pointer_frame ( page, 1000.0f, 570.0f, false, false, true, 0.32 );

	bool scrubbed = intro->time > 2.9 && intro->time < 3.1;

	pointer_click ( page, 200.0f, 598.0f, 0.4 );
	steps = comp::history_now.past.count ( );
	pointer_frame ( page, 1327.0f, 182.0f, true, true, false, 0.5 );
	pointer_frame ( page, 1347.0f, 182.0f, true, false, false, 0.51 );
	pointer_frame ( page, 1357.0f, 182.0f, true, false, false, 0.52 );
	pointer_frame ( page, 1357.0f, 182.0f, false, false, true, 0.53 );
	intro = comp::project_find ( "Intro" );
	comp::property_at ( *comp::layer_property ( intro->layers [ 0 ], "position" ), intro->time, where );

	bool dragged = where [ 0 ] == 930.0f && where [ 1 ] == 400.0f && comp::history_now.past.count ( ) == steps + 1;

	pointer_click ( page, 200.0f, 158.0f, 0.6 );

	bool opened = comp::project_comp ( comp::project_now.active )->name.is ( "Outro" );

	pointer_click ( page, 200.0f, 502.0f, 0.7 );

	bool created = comp::project_now.comps.count ( ) == 3;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::frame_now = kept;

	return selected && hidden && shown_again && scrubbed && dragged && opened && created;
}

bool proof::state_changes_land_on_rest ( ) {
	studio::frame_state kept = studio::frame_now;
	studio::motion_state motion = studio::motion_shared;
	draw::surface moved;
	draw::surface rest;
	draw::surface middle;
	base::writer out;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::theme_set ( true );
	studio::motion_shared.level = studio::motion_level::FULL;
	studio::frame_now.active = studio::workspace::EDIT;

	if ( actions::script_run ( "comp_create name=One\nlayer_add_solid name=A color=#e6c34a\nlayer_add_solid name=B color=#e5484d width=300 height=300\ncomp_create name=Two\ncomp_open comp=One\nlayer_select layer=A", out ) != 0 )
		return false;

	comp::composition* one = comp::project_find ( "One" );

	for ( int32_t i = 0; i < 3; i++ )
		studio::capture_draw ( moved, 1440, 900, static_cast < double > ( i ) );

	comp::project_now.selected = one->layers [ 0 ].id;
	one->layers [ 1 ].shown = false;
	comp::project_stamp++;
	comp::project_now.active = comp::project_find ( "Two" )->id;
	comp::project_now.active = one->id;
	studio::theme_fade ( false );
	studio::command_say ( "Changed", false );

	for ( int32_t frame = 1; frame <= 60; frame++ ) {
		studio::capture_draw ( moved, 1440, 900, 2.0 + frame / 120.0 );

		if ( frame == 6 )
			middle.pixels = moved.pixels;
	}

	bool settled = !studio::motion_busy ( ) && !studio::theme_now.fading && !studio::theme_now.dark;

	studio::stage_forget ( );
	studio::theme_set ( false );

	for ( int32_t i = 0; i < 3; i++ )
		studio::capture_draw ( rest, 1440, 900, static_cast < double > ( i ) );

	bool same = base::same ( moved.pixels.data ( ), rest.pixels.data ( ), 1440 * 900 * 4 );
	bool differed = !base::same ( middle.pixels.data ( ), rest.pixels.data ( ), 1440 * 900 * 4 );

	studio::theme_set ( true );
	studio::command_now = studio::command_state { };
	comp::project_reset ( );
	studio::stage_forget ( );
	studio::motion_shared = motion;
	studio::frame_now = kept;

	return settled && same && differed;
}

bool proof::viewer_fits_inside_its_room ( ) {
	draw::rect wide = workbench::viewer_fit ( draw::rect { 10.0f, 20.0f, 1000.0f, 300.0f }, 1920.0f, 1080.0f, 16.0f );
	draw::rect tall = workbench::viewer_fit ( draw::rect { 0.0f, 0.0f, 300.0f, 1000.0f }, 1920.0f, 1080.0f, 16.0f );
	draw::rect none = workbench::viewer_fit ( draw::rect { 0.0f, 0.0f, 20.0f, 20.0f }, 1920.0f, 1080.0f, 16.0f );

	if ( wide.h != 268.0f || wide.w != 476.0f || wide.y != 36.0f )
		return false;

	return tall.w == 268.0f && tall.h == 150.0f && none.w == 0.0f;
}