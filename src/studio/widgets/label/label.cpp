#include "studio/widgets/label/label.h"
#include "studio/audit/audit.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "base/math/math.h"

float studio::label_width ( const char* text, draw::type_role role ) {
	return base::ceil ( draw::type_measure ( text, role, scale_now ) );
}

void studio::label ( draw::rect area, const char* text, draw::type_role role, draw::color tint, align side ) {
	if ( !stage_now.target || area.w <= 0.0f )
		return;

	float wide = base::least ( label_width ( text, role ), area.w );
	float x = area.x;

	if ( side == align::CENTER )
		x = area.x + base::floor ( ( area.w - wide ) * 0.5f );

	if ( side == align::RIGHT )
		x = area.x + area.w - wide;

	float tall = base::ceil ( draw::type_size_of ( role ) * scale_now );

	audit_text ( draw::rect { base::round ( x ), base::floor ( middle_of ( area ) - tall * 0.5f ), wide, tall }, area, text, label_width ( text, role ) > area.w );
	draw::type_draw ( *stage_now.target, text, role, x, middle_of ( area ), tint, scale_now, area.w );
}