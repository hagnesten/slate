#include "workbench/views/viewer/viewer.h"
#include "workbench/timecode/timecode.h"
#include "workbench/playback/playback.h"
#include "studio/command/command.h"
#include "comp/project/project.h"
#include "comp/compose/compose.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/label/label.h"
#include "studio/widgets/button/button.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "draw/strokes/strokes.h"
#include "base/math/math.h"

workbench::viewer_state workbench::viewer_now;

draw::rect workbench::viewer_fit ( draw::rect area, float width, float height, float margin ) {
	float room_w = area.w - margin * 2.0f;
	float room_h = area.h - margin * 2.0f;

	if ( room_w <= 0.0f || room_h <= 0.0f || width <= 0.0f || height <= 0.0f )
		return draw::rect { area.x, area.y, 0.0f, 0.0f };

	float scale = base::least ( room_w / width, room_h / height );

	return studio::center_in ( area, base::floor ( width * scale ), base::floor ( height * scale ) );
}

void workbench::viewer_transport ( draw::rect bar ) {
	draw::surface& target = *studio::stage_now.target;
	base::writer time;
	float cell = studio::px ( 28.0f );
	draw::rect keys = studio::center_in ( bar, cell * 5.0f, cell );
	draw::rect words { bar.x + studio::px ( 12.0f ), bar.y, bar.w - studio::px ( 24.0f ), bar.h };
	draw::color mark = studio::ink ( studio::tone::INK_SOFT );
	uint64_t id = studio::stage_id ( "viewer_transport" );

	const comp::composition* open = comp::project_comp ( comp::project_now.active );
	int32_t rate = open ? static_cast < int32_t > ( open->rate + 0.5 ) : 24;

	timecode_write ( time, open ? static_cast < int64_t > ( open->time * open->rate + 0.5 ) : 0, rate );
	studio::label ( words, time.get ( ), draw::type_role::NUMBERS, studio::ink ( studio::tone::INK ) );
	studio::label ( words, "Fit   Full", draw::type_role::BODY, studio::ink ( studio::tone::INK_SOFT ), studio::align::RIGHT );

	for ( int32_t i = 0; i < 5; i++ ) {
		draw::rect key { keys.x + cell * static_cast < float > ( i ), keys.y, cell, cell };
		float cx = key.x + key.w * 0.5f;
		float cy = key.y + key.h * 0.5f;
		float half = studio::px ( 5.0f );

		const char* const commands [ 5 ] = { "play_start", "play_back", "play_toggle", "comp_step", "play_end" };

		if ( studio::button ( studio::stage_id ( i, id ), key, "", studio::button_kind::QUIET ) ) {
			base::json none;

			none.kind = base::json_kind::OBJECT;
			studio::command_run ( commands [ i ], none );
		}

		if ( i == 0 || i == 4 ) {
			float side = i == 0 ? -1.0f : 1.0f;

			draw::fill ( target, draw::rect { base::round ( cx + side * half - ( side > 0.0f ? 2.0f : 0.0f ) ), cy - half, 2.0f, half * 2.0f }, mark );
			draw::triangle ( target, cx + side * ( half - 3.0f ), cy, cx - side * half, cy - half, cx - side * half, cy + half, mark );
		}

		if ( i == 1 || i == 3 ) {
			float side = i == 1 ? -1.0f : 1.0f;

			draw::fill ( target, draw::rect { base::round ( cx - side * half - ( side < 0.0f ? 2.0f : 0.0f ) ), cy - half, 2.0f, half * 2.0f }, mark );
			draw::triangle ( target, cx + side * half, cy, cx - side * ( half - 3.0f ), cy - half, cx - side * ( half - 3.0f ), cy + half, mark );
		}

		if ( i == 2 && playback_now.playing ) {
			draw::fill ( target, draw::rect { base::round ( cx - half ), cy - half, studio::px ( 3.0f ), half * 2.0f }, studio::ink ( studio::tone::INK ) );
			draw::fill ( target, draw::rect { base::round ( cx + half - studio::px ( 3.0f ) ), cy - half, studio::px ( 3.0f ), half * 2.0f }, studio::ink ( studio::tone::INK ) );
		} else if ( i == 2 ) {
			draw::triangle ( target, cx + half + 1.0f, cy, cx - half + 1.0f, cy - half - 1.0f, cx - half + 1.0f, cy + half + 1.0f, studio::ink ( studio::tone::INK ) );
		}
	}
}

void workbench::viewer_view ( draw::rect area ) {
	draw::surface& target = *studio::stage_now.target;
	const comp::composition* open = comp::project_comp ( comp::project_now.active );
	base::writer note;

	if ( open )
		note.number ( open->width ).add ( " x " ).number ( open->height ).add ( "   " ).fixed ( open->rate, open->rate == static_cast < double > ( static_cast < int64_t > ( open->rate ) ) ? 0 : 2 ).add ( " fps" );

	draw::rect body = studio::pane ( area, open ? open->name.get ( ) : "Viewer", open ? note.get ( ) : nullptr, draw::icon::VIEWER );
	draw::rect bar = studio::cut_bottom ( body, studio::px ( 36.0f ) );
	draw::rect canvas = viewer_fit ( body, open ? static_cast < float > ( open->width ) : 1920.0f, open ? static_cast < float > ( open->height ) : 1080.0f, studio::px ( 16.0f ) );

	draw::fill ( target, body, studio::ink ( studio::tone::SUNKEN ) );

	if ( canvas.w > 0.0f ) {
		draw::fill ( target, canvas, draw::from_hex ( 0x000000 ) );
		draw::outline_round ( target, draw::inset ( canvas, -1.0f ), 0.0f, 1.0f, studio::ink ( studio::tone::LINE ) );

		if ( open ) {
			if ( viewer_now.shown != open->id || viewer_now.stamp != comp::project_stamp || viewer_now.time != open->time ) {
				comp::compose_frame ( *open, open->time, viewer_now.frame );
				viewer_now.shown = open->id;
				viewer_now.stamp = comp::project_stamp;
				viewer_now.time = open->time;
			}

			draw::canvas_show ( viewer_now.frame, target, canvas );
		} else {
			studio::pane_hint_in ( canvas, "No composition open", "Create one from the Bin or drop media here", draw::from_hex ( 0xA3AAB2 ), draw::from_hex ( 0x6B737C ) );
		}
	}

	studio::divider_across ( bar.x, bar.y, bar.w );
	viewer_transport ( bar );
}