#include "draw/icons/icons.h"
#include "draw/strokes/strokes.h"
#include "base/math/math.h"

void draw::icon_line ( const icon_pen& pen, float x0, float y0, float x1, float y1 ) {
	line ( *pen.target, pen.x + x0 * pen.unit, pen.y + y0 * pen.unit, pen.x + x1 * pen.unit, pen.y + y1 * pen.unit, pen.width, pen.tint );
}

void draw::icon_curve ( const icon_pen& pen, float x0, float y0, float cx, float cy, float x1, float y1 ) {
	float last_x = x0;
	float last_y = y0;

	for ( int32_t i = 1; i <= 10; i++ ) {
		float t = static_cast < float > ( i ) / 10.0f;
		float inv = 1.0f - t;
		float next_x = inv * inv * x0 + 2.0f * inv * t * cx + t * t * x1;
		float next_y = inv * inv * y0 + 2.0f * inv * t * cy + t * t * y1;

		icon_line ( pen, last_x, last_y, next_x, next_y );
		last_x = next_x;
		last_y = next_y;
	}
}

void draw::icon_box ( const icon_pen& pen, float x0, float y0, float x1, float y1 ) {
	icon_line ( pen, x0, y0, x1, y0 );
	icon_line ( pen, x1, y0, x1, y1 );
	icon_line ( pen, x1, y1, x0, y1 );
	icon_line ( pen, x0, y1, x0, y0 );
}

void draw::icon_ring ( const icon_pen& pen, float x, float y, float radius ) {
	ring ( *pen.target, pen.x + x * pen.unit, pen.y + y * pen.unit, radius * pen.unit, pen.width, pen.tint );
}

void draw::icon_dot ( const icon_pen& pen, float x, float y, float radius ) {
	dot ( *pen.target, pen.x + x * pen.unit, pen.y + y * pen.unit, radius * pen.unit, pen.tint );
}

void draw::icon_bar ( const icon_pen& pen, float x, float y, float w, float h ) {
	rect area { base::round ( pen.x + x * pen.unit ), base::round ( pen.y + y * pen.unit ), base::round ( w * pen.unit ), base::round ( h * pen.unit ) };

	fill_round ( *pen.target, area, base::least ( pen.unit, area.h * 0.5f ), pen.tint );
}

void draw::icon_diamond ( const icon_pen& pen, float x, float y, float radius ) {
	float cx = pen.x + x * pen.unit;
	float cy = pen.y + y * pen.unit;
	float r = radius * pen.unit;

	triangle ( *pen.target, cx - r, cy, cx + r, cy, cx, cy - r, pen.tint );
	triangle ( *pen.target, cx - r, cy, cx + r, cy, cx, cy + r, pen.tint );
}

void draw::icon_draw ( surface& target, icon which, float x, float y, float size, color tint ) {
	icon_pen pen;

	pen.target = &target;
	pen.x = base::round ( x );
	pen.y = base::round ( y );
	pen.unit = size / 16.0f;
	pen.width = base::most ( 1.0f, base::round ( pen.unit * 1.5f * 2.0f ) * 0.5f );
	pen.tint = tint;

	if ( which == icon::EDIT ) {
		icon_bar ( pen, 1.0f, 3.5f, 6.0f, 3.5f );
		icon_bar ( pen, 9.0f, 3.5f, 6.0f, 3.5f );
		icon_bar ( pen, 1.0f, 9.0f, 9.0f, 3.5f );
		icon_bar ( pen, 12.0f, 9.0f, 3.0f, 3.5f );
		icon_line ( pen, 8.0f, 1.5f, 8.0f, 8.0f );
	}

	if ( which == icon::MOTION ) {
		float last_x = 3.0f;
		float last_y = 12.5f;

		for ( int32_t i = 1; i <= 12; i++ ) {
			float t = static_cast < float > ( i ) / 12.0f;
			float inv = 1.0f - t;
			float next_x = inv * inv * inv * 3.0f + 3.0f * inv * inv * t * 9.0f + 3.0f * inv * t * t * 7.0f + t * t * t * 13.0f;
			float next_y = inv * inv * inv * 12.5f + 3.0f * inv * inv * t * 12.5f + 3.0f * inv * t * t * 3.5f + t * t * t * 3.5f;

			icon_line ( pen, last_x, last_y, next_x, next_y );
			last_x = next_x;
			last_y = next_y;
		}

		icon_diamond ( pen, 3.0f, 12.5f, 2.25f );
		icon_diamond ( pen, 13.0f, 3.5f, 2.25f );
	}

	if ( which == icon::COLOR ) {
		icon_ring ( pen, 8.0f, 5.5f, 3.5f );
		icon_ring ( pen, 5.0f, 10.5f, 3.5f );
		icon_ring ( pen, 11.0f, 10.5f, 3.5f );
	}

	if ( which == icon::AUDIO ) {
		const float tall [ 5 ] = { 4.0f, 10.0f, 6.0f, 12.0f, 5.0f };

		for ( int32_t i = 0; i < 5; i++ )
			icon_line ( pen, 2.5f + static_cast < float > ( i ) * 2.75f, 8.0f - tall [ i ] * 0.5f, 2.5f + static_cast < float > ( i ) * 2.75f, 8.0f + tall [ i ] * 0.5f );
	}

	if ( which == icon::TEXT ) {
		icon_line ( pen, 3.0f, 3.5f, 13.0f, 3.5f );
		icon_line ( pen, 8.0f, 3.5f, 8.0f, 12.5f );
		icon_line ( pen, 6.0f, 12.5f, 10.0f, 12.5f );
	}

	if ( which == icon::TRACK ) {
		icon_ring ( pen, 8.0f, 8.0f, 4.5f );
		icon_line ( pen, 8.0f, 1.0f, 8.0f, 4.0f );
		icon_line ( pen, 8.0f, 12.0f, 8.0f, 15.0f );
		icon_line ( pen, 1.0f, 8.0f, 4.0f, 8.0f );
		icon_line ( pen, 12.0f, 8.0f, 15.0f, 8.0f );
		icon_dot ( pen, 8.0f, 8.0f, 1.25f );
	}

	if ( which == icon::DELIVER || which == icon::IMPORT ) {
		float tip = which == icon::DELIVER ? 2.0f : 10.5f;
		float tail = which == icon::DELIVER ? 10.5f : 2.0f;
		float wing = which == icon::DELIVER ? 5.5f : 7.0f;

		icon_line ( pen, 8.0f, tail, 8.0f, tip );
		icon_line ( pen, 4.5f, wing, 8.0f, tip );
		icon_line ( pen, 11.5f, wing, 8.0f, tip );
		icon_line ( pen, 2.5f, 10.5f, 2.5f, 13.5f );
		icon_line ( pen, 2.5f, 13.5f, 13.5f, 13.5f );
		icon_line ( pen, 13.5f, 13.5f, 13.5f, 10.5f );
	}

	if ( which == icon::SEARCH ) {
		icon_ring ( pen, 7.0f, 7.0f, 4.25f );
		icon_line ( pen, 10.25f, 10.25f, 14.0f, 14.0f );
	}

	if ( which == icon::BIN ) {
		icon_line ( pen, 2.0f, 3.5f, 6.0f, 3.5f );
		icon_line ( pen, 6.0f, 3.5f, 7.5f, 5.5f );
		icon_line ( pen, 7.5f, 5.5f, 14.0f, 5.5f );
		icon_line ( pen, 14.0f, 5.5f, 14.0f, 12.5f );
		icon_line ( pen, 14.0f, 12.5f, 2.0f, 12.5f );
		icon_line ( pen, 2.0f, 12.5f, 2.0f, 3.5f );
	}

	if ( which == icon::VIEWER ) {
		icon_line ( pen, 2.0f, 3.0f, 14.0f, 3.0f );
		icon_line ( pen, 14.0f, 3.0f, 14.0f, 11.0f );
		icon_line ( pen, 14.0f, 11.0f, 2.0f, 11.0f );
		icon_line ( pen, 2.0f, 11.0f, 2.0f, 3.0f );
		icon_line ( pen, 5.5f, 13.5f, 10.5f, 13.5f );
		triangle ( target, pen.x + 6.75f * pen.unit, pen.y + 5.0f * pen.unit, pen.x + 6.75f * pen.unit, pen.y + 9.0f * pen.unit, pen.x + 10.0f * pen.unit, pen.y + 7.0f * pen.unit, tint );
	}

	if ( which == icon::INSPECTOR || which == icon::MIXER ) {
		const float knob [ 3 ] = { 10.0f, 5.0f, 11.0f };

		for ( int32_t i = 0; i < 3; i++ ) {
			float across = 4.0f + static_cast < float > ( i ) * 4.0f;

			if ( which == icon::INSPECTOR ) {
				icon_line ( pen, 2.0f, across, 14.0f, across );
				icon_dot ( pen, knob [ i ], across, 1.75f );
			} else {
				icon_line ( pen, across, 2.0f, across, 14.0f );
				icon_dot ( pen, across, knob [ i ], 1.75f );
			}
		}
	}

	if ( which == icon::TIMELINE ) {
		icon_bar ( pen, 1.0f, 2.5f, 8.0f, 3.0f );
		icon_bar ( pen, 5.0f, 6.5f, 10.0f, 3.0f );
		icon_bar ( pen, 2.0f, 10.5f, 9.0f, 3.0f );
	}

	if ( which == icon::EFFECTS ) {
		icon_diamond ( pen, 6.5f, 9.0f, 1.5f );
		icon_line ( pen, 6.5f, 3.5f, 6.5f, 14.5f );
		icon_line ( pen, 1.0f, 9.0f, 12.0f, 9.0f );
		icon_line ( pen, 12.5f, 1.5f, 12.5f, 5.5f );
		icon_line ( pen, 10.5f, 3.5f, 14.5f, 3.5f );
	}

	if ( which == icon::SCOPES ) {
		icon_line ( pen, 2.0f, 2.0f, 2.0f, 14.0f );
		icon_line ( pen, 2.0f, 14.0f, 14.0f, 14.0f );
		icon_line ( pen, 4.0f, 11.0f, 6.5f, 6.0f );
		icon_line ( pen, 6.5f, 6.0f, 9.0f, 9.5f );
		icon_line ( pen, 9.0f, 9.5f, 11.5f, 3.5f );
		icon_line ( pen, 11.5f, 3.5f, 13.5f, 7.0f );
	}

	if ( which == icon::TEMPLATES ) {
		for ( int32_t i = 0; i < 4; i++ ) {
			float left = i % 2 == 0 ? 2.0f : 9.0f;
			float top = i < 2 ? 2.0f : 9.0f;

			icon_line ( pen, left, top, left + 5.0f, top );
			icon_line ( pen, left + 5.0f, top, left + 5.0f, top + 5.0f );
			icon_line ( pen, left + 5.0f, top + 5.0f, left, top + 5.0f );
			icon_line ( pen, left, top + 5.0f, left, top );
		}
	}

	if ( which == icon::CHARACTER ) {
		icon_line ( pen, 3.0f, 13.0f, 8.0f, 3.0f );
		icon_line ( pen, 8.0f, 3.0f, 13.0f, 13.0f );
		icon_line ( pen, 5.0f, 9.5f, 11.0f, 9.5f );
	}

	if ( which == icon::QUEUE ) {
		for ( int32_t i = 0; i < 3; i++ ) {
			float across = 4.0f + static_cast < float > ( i ) * 4.0f;

			icon_dot ( pen, 3.0f, across, 1.25f );
			icon_line ( pen, 6.5f, across, 14.0f, across );
		}
	}

	if ( which == icon::INFO ) {
		icon_ring ( pen, 8.0f, 8.0f, 6.0f );
		icon_line ( pen, 8.0f, 7.5f, 8.0f, 11.5f );
		icon_dot ( pen, 8.0f, 4.75f, 1.0f );
	}

	if ( which == icon::EYE || which == icon::EYE_OFF ) {
		icon_curve ( pen, 1.5f, 8.0f, 8.0f, 1.5f, 14.5f, 8.0f );
		icon_curve ( pen, 1.5f, 8.0f, 8.0f, 14.5f, 14.5f, 8.0f );

		if ( which == icon::EYE )
			icon_dot ( pen, 8.0f, 8.0f, 2.0f );
		else
			icon_line ( pen, 3.0f, 13.5f, 13.0f, 2.5f );
	}

	if ( which == icon::GUIDE ) {
		icon_line ( pen, 1.5f, 4.5f, 4.5f, 4.5f );
		icon_line ( pen, 6.5f, 4.5f, 9.5f, 4.5f );
		icon_line ( pen, 11.5f, 4.5f, 14.5f, 4.5f );
		icon_line ( pen, 1.5f, 11.5f, 4.5f, 11.5f );
		icon_line ( pen, 6.5f, 11.5f, 9.5f, 11.5f );
		icon_line ( pen, 11.5f, 11.5f, 14.5f, 11.5f );
		icon_line ( pen, 8.0f, 1.5f, 8.0f, 14.5f );
	}

	if ( which == icon::LOCK ) {
		icon_box ( pen, 3.5f, 7.5f, 12.5f, 13.5f );
		icon_line ( pen, 5.5f, 7.5f, 5.5f, 5.0f );
		icon_line ( pen, 10.5f, 7.5f, 10.5f, 5.0f );
		icon_curve ( pen, 5.5f, 5.0f, 8.0f, 0.5f, 10.5f, 5.0f );
	}

	if ( which == icon::KEY )
		icon_diamond ( pen, 8.0f, 8.0f, 4.0f );

	if ( which == icon::TWIRL_OPEN ) {
		icon_line ( pen, 4.5f, 6.5f, 8.0f, 10.0f );
		icon_line ( pen, 8.0f, 10.0f, 11.5f, 6.5f );
	}

	if ( which == icon::TWIRL_SHUT ) {
		icon_line ( pen, 6.5f, 4.5f, 10.0f, 8.0f );
		icon_line ( pen, 10.0f, 8.0f, 6.5f, 11.5f );
	}

	if ( which == icon::STOPWATCH ) {
		icon_ring ( pen, 8.0f, 9.0f, 5.0f );
		icon_line ( pen, 8.0f, 2.0f, 8.0f, 4.0f );
		icon_line ( pen, 6.5f, 1.5f, 9.5f, 1.5f );
		icon_line ( pen, 8.0f, 9.0f, 10.5f, 6.5f );
	}

	if ( which == icon::SOLO ) {
		icon_ring ( pen, 8.0f, 8.0f, 5.5f );
		icon_dot ( pen, 8.0f, 8.0f, 2.5f );
	}

	if ( which == icon::SHY ) {
		icon_curve ( pen, 3.0f, 10.0f, 8.0f, 2.0f, 13.0f, 10.0f );
		icon_line ( pen, 1.5f, 10.5f, 14.5f, 10.5f );
		icon_dot ( pen, 6.5f, 8.0f, 1.0f );
		icon_dot ( pen, 9.5f, 8.0f, 1.0f );
	}

	if ( which == icon::COLLAPSE ) {
		icon_line ( pen, 8.0f, 2.0f, 8.0f, 14.0f );
		icon_line ( pen, 2.8f, 5.0f, 13.2f, 11.0f );
		icon_line ( pen, 2.8f, 11.0f, 13.2f, 5.0f );
	}

	if ( which == icon::QUALITY_BEST )
		icon_line ( pen, 3.0f, 13.0f, 13.0f, 3.0f );

	if ( which == icon::QUALITY_DRAFT ) {
		icon_line ( pen, 3.0f, 13.0f, 6.5f, 13.0f );
		icon_line ( pen, 6.5f, 13.0f, 6.5f, 8.0f );
		icon_line ( pen, 6.5f, 8.0f, 11.0f, 8.0f );
		icon_line ( pen, 11.0f, 8.0f, 11.0f, 3.0f );
		icon_line ( pen, 11.0f, 3.0f, 13.0f, 3.0f );
	}

	if ( which == icon::FX ) {
		icon_curve ( pen, 7.5f, 2.5f, 4.0f, 1.5f, 4.5f, 6.0f );
		icon_line ( pen, 4.5f, 6.0f, 3.5f, 13.5f );
		icon_line ( pen, 2.5f, 7.0f, 7.0f, 7.0f );
		icon_line ( pen, 8.5f, 7.5f, 13.5f, 13.5f );
		icon_line ( pen, 13.5f, 7.5f, 8.5f, 13.5f );
	}

	if ( which == icon::FRAME_BLEND ) {
		icon_box ( pen, 2.5f, 2.5f, 10.5f, 10.5f );
		icon_box ( pen, 5.5f, 5.5f, 13.5f, 13.5f );
	}

	if ( which == icon::MOTION_BLUR ) {
		icon_dot ( pen, 11.0f, 8.0f, 3.0f );
		icon_line ( pen, 1.5f, 5.5f, 6.5f, 5.5f );
		icon_line ( pen, 0.5f, 8.0f, 6.5f, 8.0f );
		icon_line ( pen, 1.5f, 10.5f, 6.5f, 10.5f );
	}

	if ( which == icon::ADJUST ) {
		icon_ring ( pen, 8.0f, 8.0f, 5.5f );
		icon_bar ( pen, 8.0f, 3.0f, 5.0f, 10.0f );
	}

	if ( which == icon::CUBE ) {
		icon_box ( pen, 2.5f, 5.5f, 10.5f, 13.5f );
		icon_line ( pen, 2.5f, 5.5f, 5.5f, 2.5f );
		icon_line ( pen, 10.5f, 5.5f, 13.5f, 2.5f );
		icon_line ( pen, 10.5f, 13.5f, 13.5f, 10.5f );
		icon_line ( pen, 5.5f, 2.5f, 13.5f, 2.5f );
		icon_line ( pen, 13.5f, 2.5f, 13.5f, 10.5f );
	}

	if ( which == icon::WHIP ) {
		icon_ring ( pen, 8.0f, 8.0f, 5.5f );
		icon_ring ( pen, 8.0f, 8.0f, 2.5f );
		icon_line ( pen, 8.0f, 8.0f, 14.5f, 1.5f );
	}

	if ( which == icon::KEY_PREV ) {
		icon_line ( pen, 10.0f, 4.0f, 6.0f, 8.0f );
		icon_line ( pen, 6.0f, 8.0f, 10.0f, 12.0f );
	}

	if ( which == icon::KEY_NEXT ) {
		icon_line ( pen, 6.0f, 4.0f, 10.0f, 8.0f );
		icon_line ( pen, 10.0f, 8.0f, 6.0f, 12.0f );
	}

	if ( which == icon::PRESERVE ) {
		icon_box ( pen, 2.5f, 2.5f, 13.5f, 13.5f );
		icon_bar ( pen, 2.5f, 2.5f, 5.5f, 5.5f );
		icon_bar ( pen, 8.0f, 8.0f, 5.5f, 5.5f );
	}

	if ( which == icon::SCRIPT ) {
		icon_line ( pen, 5.0f, 4.0f, 1.5f, 8.0f );
		icon_line ( pen, 1.5f, 8.0f, 5.0f, 12.0f );
		icon_line ( pen, 11.0f, 4.0f, 14.5f, 8.0f );
		icon_line ( pen, 14.5f, 8.0f, 11.0f, 12.0f );
		icon_line ( pen, 9.5f, 3.0f, 6.5f, 13.0f );
	}

	if ( which == icon::PLAY ) {
		icon_line ( pen, 4.5f, 3.0f, 12.5f, 8.0f );
		icon_line ( pen, 12.5f, 8.0f, 4.5f, 13.0f );
		icon_line ( pen, 4.5f, 13.0f, 4.5f, 3.0f );
	}

	if ( which == icon::COMP ) {
		icon_box ( pen, 2.0f, 3.0f, 14.0f, 13.0f );
		icon_line ( pen, 5.0f, 3.0f, 5.0f, 13.0f );
		icon_line ( pen, 11.0f, 3.0f, 11.0f, 13.0f );
	}

	if ( which == icon::SOLID )
		icon_bar ( pen, 3.0f, 3.0f, 10.0f, 10.0f );

	if ( which == icon::EMPTY ) {
		icon_box ( pen, 3.0f, 3.0f, 13.0f, 13.0f );
		icon_line ( pen, 8.0f, 5.5f, 8.0f, 10.5f );
		icon_line ( pen, 5.5f, 8.0f, 10.5f, 8.0f );
	}

	if ( which == icon::SHAPE ) {
		icon_ring ( pen, 6.0f, 6.0f, 4.0f );
		icon_box ( pen, 7.5f, 7.5f, 14.0f, 14.0f );
	}

	if ( which == icon::PLUS ) {
		icon_line ( pen, 8.0f, 3.0f, 8.0f, 13.0f );
		icon_line ( pen, 3.0f, 8.0f, 13.0f, 8.0f );
	}

	icon_tools ( pen, which );
}

void draw::icon_tools ( const icon_pen& pen, icon which ) {
	if ( which == icon::TOOL_SELECT ) {
		icon_line ( pen, 4.5f, 2.5f, 4.5f, 12.5f );
		icon_line ( pen, 4.5f, 2.5f, 11.5f, 9.5f );
		icon_line ( pen, 4.5f, 12.5f, 7.0f, 9.5f );
		icon_line ( pen, 7.0f, 9.5f, 11.5f, 9.5f );
		icon_line ( pen, 7.5f, 10.0f, 9.5f, 14.0f );
	}

	if ( which == icon::TOOL_HAND ) {
		icon_line ( pen, 8.0f, 2.0f, 8.0f, 14.0f );
		icon_line ( pen, 2.0f, 8.0f, 14.0f, 8.0f );
		icon_line ( pen, 6.0f, 4.0f, 8.0f, 2.0f );
		icon_line ( pen, 10.0f, 4.0f, 8.0f, 2.0f );
		icon_line ( pen, 6.0f, 12.0f, 8.0f, 14.0f );
		icon_line ( pen, 10.0f, 12.0f, 8.0f, 14.0f );
		icon_line ( pen, 4.0f, 6.0f, 2.0f, 8.0f );
		icon_line ( pen, 4.0f, 10.0f, 2.0f, 8.0f );
		icon_line ( pen, 12.0f, 6.0f, 14.0f, 8.0f );
		icon_line ( pen, 12.0f, 10.0f, 14.0f, 8.0f );
	}

	if ( which == icon::TOOL_ZOOM ) {
		icon_ring ( pen, 7.0f, 7.0f, 4.5f );
		icon_line ( pen, 10.5f, 10.5f, 14.0f, 14.0f );
		icon_line ( pen, 5.0f, 7.0f, 9.0f, 7.0f );
		icon_line ( pen, 7.0f, 5.0f, 7.0f, 9.0f );
	}

	if ( which == icon::TOOL_ROTATE ) {
		icon_curve ( pen, 13.0f, 8.0f, 13.0f, 3.0f, 8.0f, 3.0f );
		icon_curve ( pen, 8.0f, 3.0f, 3.0f, 3.0f, 3.0f, 8.0f );
		icon_curve ( pen, 3.0f, 8.0f, 3.0f, 13.0f, 8.0f, 13.0f );
		icon_line ( pen, 9.0f, 13.0f, 6.5f, 10.5f );
		icon_line ( pen, 9.0f, 13.0f, 6.5f, 15.0f );
	}

	if ( which == icon::TOOL_ANCHOR ) {
		icon_ring ( pen, 8.0f, 8.0f, 3.5f );
		icon_dot ( pen, 8.0f, 8.0f, 1.0f );
		icon_line ( pen, 8.0f, 1.5f, 8.0f, 4.5f );
		icon_line ( pen, 8.0f, 11.5f, 8.0f, 14.5f );
		icon_line ( pen, 1.5f, 8.0f, 4.5f, 8.0f );
		icon_line ( pen, 11.5f, 8.0f, 14.5f, 8.0f );
	}

	if ( which == icon::TOOL_RECTANGLE )
		icon_box ( pen, 2.5f, 4.0f, 13.5f, 12.0f );

	if ( which == icon::TOOL_ELLIPSE )
		icon_ring ( pen, 8.0f, 8.0f, 5.5f );

	if ( which == icon::TOOL_PEN ) {
		icon_line ( pen, 8.0f, 2.0f, 4.5f, 9.0f );
		icon_line ( pen, 8.0f, 2.0f, 11.5f, 9.0f );
		icon_line ( pen, 4.5f, 9.0f, 8.0f, 14.0f );
		icon_line ( pen, 11.5f, 9.0f, 8.0f, 14.0f );
		icon_line ( pen, 8.0f, 14.0f, 8.0f, 9.5f );
		icon_dot ( pen, 8.0f, 8.0f, 1.25f );
	}

	if ( which == icon::TOOL_BRUSH ) {
		icon_line ( pen, 13.5f, 2.5f, 8.0f, 8.0f );
		icon_line ( pen, 6.5f, 7.0f, 9.0f, 9.5f );
		icon_curve ( pen, 6.5f, 7.0f, 3.0f, 8.0f, 2.5f, 13.5f );
		icon_curve ( pen, 2.5f, 13.5f, 8.0f, 13.0f, 9.0f, 9.5f );
	}

	if ( which == icon::TOOL_CLONE ) {
		icon_box ( pen, 6.0f, 2.5f, 10.0f, 6.5f );
		icon_line ( pen, 8.0f, 6.5f, 8.0f, 9.0f );
		icon_box ( pen, 3.0f, 9.0f, 13.0f, 11.5f );
		icon_line ( pen, 3.0f, 14.0f, 13.0f, 14.0f );
	}

	if ( which == icon::TOOL_ERASER ) {
		icon_line ( pen, 9.5f, 2.5f, 13.5f, 6.5f );
		icon_line ( pen, 13.5f, 6.5f, 7.5f, 12.5f );
		icon_line ( pen, 7.5f, 12.5f, 3.5f, 8.5f );
		icon_line ( pen, 3.5f, 8.5f, 9.5f, 2.5f );
		icon_line ( pen, 6.5f, 5.5f, 10.5f, 9.5f );
		icon_line ( pen, 3.0f, 14.0f, 13.0f, 14.0f );
	}

	if ( which == icon::TOOL_PUPPET ) {
		icon_ring ( pen, 8.0f, 5.5f, 3.0f );
		icon_dot ( pen, 8.0f, 5.5f, 1.0f );
		icon_line ( pen, 8.0f, 8.5f, 8.0f, 14.5f );
	}
}