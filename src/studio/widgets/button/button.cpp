#include "studio/widgets/button/button.h"
#include "studio/widgets/label/label.h"
#include "studio/audit/audit.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/theme/theme.h"

float studio::button_width ( const char* text ) {
	return label_width ( text, draw::type_role::BODY ) + px ( 24.0f );
}

bool studio::button ( uint64_t id, draw::rect area, const char* text, button_kind kind ) {
	if ( !stage_now.target )
		return false;

	draw::surface& target = *stage_now.target;
	float glow = stage_glow ( id, area );
	bool sunk = stage_now.held == id && stage_over ( area );
	bool clicked = stage_pressed ( id, area );
	float radius = px ( radius_control );

	audit_box ( area );

	if ( kind == button_kind::PRIMARY ) {
		draw::fill_round ( target, area, radius, ink ( tone::ACCENT ) );
		draw::fill_round ( target, area, radius, ink ( sunk ? tone::ACCENT_INK : tone::INK, sunk ? 0.16f : glow * 0.12f ) );
		label ( area, text, draw::type_role::STRONG, ink ( tone::ACCENT_INK ), align::CENTER );

		return clicked;
	}

	if ( kind == button_kind::PLAIN )
		draw::fill_round ( target, area, radius, ink ( tone::RAISED ) );

	draw::fill_round ( target, area, radius, ink ( sunk ? tone::SUNKEN : tone::HOVER, sunk ? 1.0f : glow ) );

	if ( kind == button_kind::PLAIN )
		draw::outline_round ( target, area, radius, 1.0f, ink ( tone::LINE ) );

	label ( area, text, draw::type_role::BODY, ink ( tone::INK ), align::CENTER );

	return clicked;
}