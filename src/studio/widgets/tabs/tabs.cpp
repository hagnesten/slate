#include "studio/widgets/tabs/tabs.h"
#include "studio/widgets/label/label.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/theme/theme.h"
#include "base/math/math.h"

float studio::tabs_width ( const char* const* names, int32_t count ) {
	float total = 0.0f;

	for ( int32_t i = 0; i < count; i++ )
		total += label_width ( names [ i ], draw::type_role::BODY ) + px ( 24.0f );

	return total;
}

int32_t studio::tabs ( uint64_t id, draw::rect area, const char* const* names, int32_t count, int32_t selected ) {
	if ( !stage_now.target || count <= 0 )
		return selected;

	draw::surface& target = *stage_now.target;
	float pen = area.x;
	float mark_x = area.x;
	float mark_w = 0.0f;
	int32_t chosen = selected;

	for ( int32_t i = 0; i < count; i++ ) {
		float wide = label_width ( names [ i ], draw::type_role::BODY ) + px ( 24.0f );
		draw::rect cell { pen, area.y, wide, area.h };
		draw::rect pad { pen + px ( 4.0f ), area.y + px ( 6.0f ), wide - px ( 8.0f ), area.h - px ( 12.0f ) };
		uint64_t cell_id = stage_id ( i, id );
		float glow = stage_glow ( cell_id, cell );

		if ( i != selected )
			draw::fill_round ( target, pad, px ( radius_control ), ink ( tone::HOVER, glow ) );

		if ( stage_pressed ( cell_id, cell ) )
			chosen = i;

		label ( cell, names [ i ], i == selected ? draw::type_role::STRONG : draw::type_role::BODY, ink ( i == selected ? tone::INK : tone::INK_SOFT ), align::CENTER );

		if ( i == selected ) {
			mark_x = pen + px ( 12.0f );
			mark_w = wide - px ( 24.0f );
		}

		pen += wide;
	}

	motion_value& slide_x = stage_motion ( stage_id ( "mark_x", id ), mark_x );
	motion_value& slide_w = stage_motion ( stage_id ( "mark_w", id ), mark_w );

	motion_aim ( slide_x, mark_x, motion_normal );
	motion_aim ( slide_w, mark_w, motion_normal );

	float left = base::round ( motion_read ( slide_x ) );
	float wide = base::round ( motion_read ( slide_w ) );

	draw::fill ( target, draw::rect { left, area.y + area.h - px ( 2.0f ), wide, px ( 2.0f ) }, ink ( tone::ACCENT ) );

	return chosen;
}