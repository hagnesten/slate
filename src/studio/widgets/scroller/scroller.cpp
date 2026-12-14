#include "studio/widgets/scroller/scroller.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/theme/theme.h"
#include "base/math/math.h"

float studio::scroll_wheel ( draw::rect area, scroll_way way ) {
	const pointer& mouse = stage_now.mouse;

	if ( mouse.wheel_ctrl && mouse.wheel != 0.0f )
		return 0.0f;

	if ( !stage_over ( area ) )
		return 0.0f;

	if ( way == scroll_way::DOWN )
		return mouse.wheel_shift ? 0.0f : -mouse.wheel * px ( scroll_step );

	return ( mouse.wheel_across + ( mouse.wheel_shift ? -mouse.wheel : 0.0f ) ) * px ( scroll_step );
}

float studio::scroll_bar ( uint64_t id, draw::rect view, float content, float& offset, scroll_way way ) {
	bool down = way == scroll_way::DOWN;
	float length = down ? view.h : view.w;
	float most = base::most ( content - length, 0.0f );
	motion_value& aim = stage_motion ( stage_id ( "aim", id ), offset );
	motion_value& last = stage_motion ( stage_id ( "last", id ), offset );
	motion_value& grab = stage_motion ( stage_id ( "grab", id ), 0.0f );

	if ( last.to != offset )
		motion_snap ( aim, offset );

	if ( most <= 0.0f || length <= 0.0f ) {
		motion_snap ( aim, 0.0f );
		motion_snap ( last, 0.0f );
		offset = 0.0f;

		return 0.0f;
	}

	draw::surface& target = *stage_now.target;
	float thick = px ( scroll_thick );
	draw::rect track = down ? draw::rect { view.x + view.w - thick, view.y, thick, view.h } : draw::rect { view.x, view.y + view.h - thick, view.w, thick };
	float thumb = base::clamp ( length * length / content, px ( 24.0f ), length );
	float room = base::most ( length - thumb, 1.0f );
	float goal = base::clamp ( aim.to + scroll_wheel ( view, way ), 0.0f, most );
	float start = down ? track.y : track.x;
	float mouse = down ? stage_now.mouse.y : stage_now.mouse.x;
	float place = start + room * base::clamp ( aim.now, 0.0f, most ) / most;
	uint64_t hold = stage_id ( "thumb", id );

	if ( stage_over ( track ) && stage_now.mouse.pressed )
		stage_now.held = hold;

	bool dragging = stage_drag ( hold, track );

	if ( dragging && stage_now.mouse.pressed )
		motion_snap ( grab, mouse >= place && mouse <= place + thumb ? mouse - place : thumb * 0.5f );

	if ( dragging ) {
		goal = base::clamp ( ( mouse - start - grab.to ) / room * most, 0.0f, most );
		motion_snap ( aim, goal );
	} else {
		motion_aim ( aim, goal, motion_quick );
	}

	offset = base::clamp ( base::round ( motion_read ( aim ) ), 0.0f, most );
	motion_snap ( last, offset );
	place = base::round ( start + room * offset / most );

	float glow = stage_glow ( stage_id ( "glow", id ), track );
	float inset = px ( 2.0f );
	draw::rect bar = down ? draw::rect { track.x + inset, place, track.w - inset * 2.0f, base::round ( thumb ) } : draw::rect { place, track.y + inset, base::round ( thumb ), track.h - inset * 2.0f };

	draw::fill_round ( target, bar, px ( 2.0f ), ink ( tone::INK_FAINT, dragging ? 1.0f : 0.6f + 0.3f * glow ) );

	return offset;
}