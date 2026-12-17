#include "studio/widgets/tool/tool.h"
#include "studio/stage/stage.h"
#include "studio/tips/tips.h"
#include "studio/scale/scale.h"
#include "studio/theme/theme.h"
#include "base/math/math.h"

bool studio::tool ( uint64_t id, draw::rect area, draw::icon mark, draw::color tint, const char* hint ) {
	if ( !stage_now.target )
		return false;

	float art = px ( 16.0f );
	draw::rect pad { area.x + px ( 2.0f ), area.y + px ( 2.0f ), area.w - px ( 4.0f ), area.h - px ( 4.0f ) };

	tip ( id, pad, hint );

	draw::fill_round ( *stage_now.target, pad, px ( radius_control ), ink ( tone::HOVER, stage_glow ( id, pad ) ) );
	draw::icon_draw ( *stage_now.target, mark, area.x + base::floor ( ( area.w - art ) * 0.5f ), area.y + base::floor ( ( area.h - art ) * 0.5f ), art, tint );

	return stage_pressed ( id, pad );
}

void studio::number_text ( base::writer& out, float value ) {
	float rounded = base::round ( value * 10.0f ) / 10.0f;

	if ( rounded == base::round ( rounded ) )
		out.number ( static_cast < int64_t > ( rounded ) );
	else
		out.fixed ( rounded, 1 );
}