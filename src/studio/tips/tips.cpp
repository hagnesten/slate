#include "studio/tips/tips.h"
#include "studio/widgets/label/label.h"
#include "studio/stage/stage.h"
#include "studio/veil/veil.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "base/math/math.h"

studio::tips_state studio::tips_now;

void studio::tip ( uint64_t id, draw::rect area, const char* text ) {
	if ( !text || !text [ 0 ] || stage_now.held != 0 || !stage_over ( area ) )
		return;

	tips_now.found = id;
	tips_now.found_area = stage_now.target ? draw::overlap ( area, stage_now.target->clip ) : area;

	if ( !tips_now.found_text.is ( text ) )
		tips_now.found_text = base::text ( text );
}

void studio::tips_draw ( draw::rect window ) {
	if ( !stage_now.target )
		return;

	const pointer& mouse = stage_now.mouse;
	double time = motion_shared.time;
	bool busy = mouse.down || mouse.pressed || mouse.released || mouse.wheel != 0.0f;

	if ( busy && tips_now.found != 0 )
		tips_now.passed = tips_now.found;

	if ( tips_now.found != tips_now.passed )
		tips_now.passed = 0;

	if ( tips_now.found != tips_now.over ) {
		tips_now.over = tips_now.found;
		tips_now.since = time;
	}

	bool waited = time - tips_now.since >= tips_wait || tips_now.since - tips_now.last_shown <= tips_warm;
	bool on = tips_now.over != 0 && tips_now.passed != tips_now.over && waited;

	if ( tips_now.over != 0 && tips_now.passed != tips_now.over && !waited )
		motion_shared.moving++;

	if ( on ) {
		tips_now.area = tips_now.found_area;
		tips_now.text = tips_now.found_text;
		tips_now.last_shown = time;
	}

	tips_now.found = 0;

	float seen = stage_fade ( stage_id ( "tips_seen" ), on, motion_quick );

	if ( seen <= 0.0f || tips_now.text.empty ( ) )
		return;

	draw::surface& target = *stage_now.target;
	float wide = label_width ( tips_now.text.get ( ), draw::type_role::SMALL ) + px ( 16.0f );
	float tall = px ( 24.0f );
	float x = base::clamp ( base::round ( tips_now.area.x + ( tips_now.area.w - wide ) * 0.5f ), window.x + px ( 8.0f ), base::most ( window.x + window.w - wide - px ( 8.0f ), window.x + px ( 8.0f ) ) );
	float y = tips_now.area.y + tips_now.area.h + px ( 4.0f );

	if ( y + tall > window.y + window.h - px ( 8.0f ) )
		y = tips_now.area.y - tall - px ( 4.0f );

	draw::rect panel = snap ( draw::rect { x, y, wide, tall } );

	veil_begin ( panel, seen );
	draw::fill_round ( target, panel, px ( radius_control ), ink ( tone::RAISED ) );
	draw::outline_round ( target, panel, px ( radius_control ), 1.0f, ink ( tone::LINE ) );
	label ( panel, tips_now.text.get ( ), draw::type_role::SMALL, ink ( tone::INK ), align::CENTER );
	veil_end ( seen );
}