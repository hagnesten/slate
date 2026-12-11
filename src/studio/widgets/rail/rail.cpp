#include "studio/widgets/rail/rail.h"
#include "studio/widgets/label/label.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/theme/theme.h"
#include "base/math/math.h"

int32_t studio::rail ( uint64_t id, draw::rect area, const char* const* names, const draw::icon* icons, int32_t count, int32_t selected ) {
	if ( !stage_now.target || count <= 0 )
		return selected;

	draw::surface& target = *stage_now.target;
	float tall = px ( rail_item );
	float art = px ( 20.0f );
	float top = area.y + px ( 8.0f );
	int32_t chosen = selected;

	draw::fill ( target, area, ink ( tone::WINDOW ) );

	for ( int32_t i = 0; i < count; i++ ) {
		draw::rect cell { area.x, top + tall * static_cast < float > ( i ), area.w, tall };
		draw::rect pad { cell.x + px ( 4.0f ), cell.y + px ( 2.0f ), cell.w - px ( 8.0f ), cell.h - px ( 4.0f ) };
		draw::rect words { cell.x, cell.y + px ( 32.0f ), cell.w, px ( 16.0f ) };
		uint64_t cell_id = stage_id ( i, id );
		bool active = i == selected;
		float glow = stage_glow ( cell_id, pad );

		if ( cell.y + cell.h > area.y + area.h )
			break;

		draw::fill_round ( target, pad, px ( radius_control ), ink ( active ? tone::RAISED : tone::HOVER, active ? 1.0f : glow ) );

		if ( stage_pressed ( cell_id, pad ) )
			chosen = i;

		draw::icon_draw ( target, icons [ i ], cell.x + base::floor ( ( cell.w - art ) * 0.5f ), cell.y + px ( 9.0f ), art, ink ( active ? tone::INK : tone::INK_SOFT ) );
		label ( words, names [ i ], draw::type_role::SMALL, ink ( active ? tone::INK : tone::INK_SOFT ), align::CENTER );
	}

	float mark_goal = top + tall * static_cast < float > ( selected ) + px ( 14.0f );
	motion_value& slide = stage_motion ( stage_id ( "mark", id ), mark_goal );

	motion_aim ( slide, mark_goal, motion_normal );
	draw::fill ( target, draw::rect { area.x, base::round ( motion_read ( slide ) ), px ( 2.0f ), tall - px ( 28.0f ) }, ink ( tone::ACCENT ) );

	return chosen;
}