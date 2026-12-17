#include "studio/widgets/button/button.h"
#include "studio/widgets/label/label.h"
#include "studio/audit/audit.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/theme/theme.h"
#include "base/math/math.h"

float studio::button_width ( const char* text, draw::icon mark ) {
	return label_width ( text, draw::type_role::BODY ) + px ( 24.0f ) + ( mark != draw::icon::NONE ? px ( 24.0f ) : 0.0f );
}

void studio::button_face ( draw::rect area, const char* text, draw::icon mark, draw::type_role role, draw::color tint ) {
	if ( mark == draw::icon::NONE ) {
		label ( area, text, role, tint, align::CENTER );

		return;
	}

	float art = px ( 16.0f );
	float words = text && text [ 0 ] ? label_width ( text, role ) + px ( 8.0f ) : 0.0f;
	float left = area.x + base::floor ( ( area.w - art - words ) * 0.5f );

	draw::icon_draw ( *stage_now.target, mark, left, area.y + base::floor ( ( area.h - art ) * 0.5f ), art, tint );

	if ( words > 0.0f )
		label ( draw::rect { left + art + px ( 8.0f ), area.y, words - px ( 8.0f ), area.h }, text, role, tint );
}

bool studio::button ( uint64_t id, draw::rect area, const char* text, button_kind kind, draw::icon mark ) {
	if ( !stage_now.target )
		return false;

	draw::surface& target = *stage_now.target;
	float radius = px ( radius_control );

	audit_box ( area );

	if ( kind == button_kind::IDLE ) {
		draw::fill_round ( target, area, radius, ink ( tone::RAISED, 0.5f ) );
		draw::outline_round ( target, area, radius, 1.0f, ink ( tone::LINE, 0.6f ) );
		button_face ( area, text, mark, draw::type_role::BODY, ink ( tone::INK_FAINT ) );
		stage_now.touched.push ( area );

		return false;
	}

	float glow = stage_glow ( id, area );
	bool sunk = stage_now.held == id && stage_over ( area );
	bool clicked = stage_pressed ( id, area );

	bool primary = kind == button_kind::PRIMARY;
	float lit = stage_fade ( stage_id ( "lit", id ), primary );
	float picked = stage_fade ( stage_id ( "picked", id ), kind == button_kind::CHOSEN );
	bool bright = lit > 0.5f;

	if ( kind == button_kind::PLAIN )
		draw::fill_round ( target, area, radius, ink ( tone::RAISED ) );
	else if ( picked > 0.0f )
		draw::fill_round ( target, area, radius, ink ( tone::RAISED, picked ) );

	if ( !primary )
		draw::fill_round ( target, area, radius, ink ( sunk ? tone::SUNKEN : tone::HOVER, sunk ? 1.0f : glow ) );

	if ( kind == button_kind::PLAIN )
		draw::outline_round ( target, area, radius, 1.0f, ink ( tone::LINE ) );
	else if ( picked > 0.0f )
		draw::outline_round ( target, area, radius, 1.0f, ink ( tone::LINE, picked ) );

	if ( picked > 0.0f )
		draw::fill ( target, draw::rect { area.x + px ( 6.0f ), area.y + area.h - px ( 2.0f ), area.w - px ( 12.0f ), px ( 2.0f ) }, ink ( tone::ACCENT, picked ) );

	if ( lit > 0.0f )
		draw::fill_round ( target, area, radius, ink ( tone::ACCENT, lit ) );

	if ( primary )
		draw::fill_round ( target, area, radius, ink ( sunk ? tone::ACCENT_INK : tone::INK, ( sunk ? 0.16f : glow * 0.12f ) * lit ) );

	button_face ( area, text, mark, bright || picked > 0.5f ? draw::type_role::STRONG : draw::type_role::BODY, ink ( bright ? tone::ACCENT_INK : tone::INK ) );

	return clicked;
}