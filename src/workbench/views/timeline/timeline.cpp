#include "workbench/views/timeline/timeline.h"
#include "workbench/timecode/timecode.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/label/label.h"
#include "studio/audit/audit.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "draw/strokes/strokes.h"
#include "base/math/math.h"

void workbench::timeline_ruler ( draw::rect area, float pixels_per_second, int32_t rate ) {
	draw::surface& target = *studio::stage_now.target;
	draw::rect kept = target.clip;
	float step = ruler_step ( pixels_per_second, studio::px ( 96.0f ) );
	float part = step / 4.0f;

	target.clip = draw::overlap ( kept, area );
	studio::audit_now.loose = true;

	for ( int32_t i = 0; static_cast < float > ( i ) * part * pixels_per_second < area.w; i++ ) {
		float x = base::round ( area.x + static_cast < float > ( i ) * part * pixels_per_second );
		bool whole = i % 4 == 0;
		float tall = whole ? studio::px ( 8.0f ) : studio::px ( 4.0f );

		draw::fill ( target, draw::rect { x, area.y + area.h - tall - 1.0f, 1.0f, tall }, studio::ink ( whole ? studio::tone::INK_FAINT : studio::tone::LINE ) );

		if ( whole ) {
			base::writer mark;

			timecode_write ( mark, static_cast < int64_t > ( static_cast < float > ( i / 4 ) * step ) * rate, rate );
			studio::label ( draw::rect { x + studio::px ( 4.0f ), area.y, studio::px ( 88.0f ), area.h - studio::px ( 4.0f ) }, mark.get ( ), draw::type_role::NUMBERS, studio::ink ( studio::tone::INK_FAINT ) );
		}
	}

	studio::audit_now.loose = false;
	target.clip = kept;
}

void workbench::timeline_playhead ( draw::rect ruler, draw::rect lanes, float x ) {
	draw::surface& target = *studio::stage_now.target;
	draw::color red = studio::ink ( studio::tone::RECORD );
	float half = studio::px ( 5.0f );
	float top = ruler.y + ruler.h - studio::px ( 12.0f );

	x = base::round ( x );
	draw::fill ( target, draw::rect { x - half, top, half * 2.0f + 1.0f, studio::px ( 6.0f ) }, red );
	draw::triangle ( target, x - half, top + studio::px ( 6.0f ), x + half + 1.0f, top + studio::px ( 6.0f ), x + 0.5f, top + studio::px ( 11.0f ), red );
	draw::fill ( target, draw::rect { x, top + studio::px ( 6.0f ), 1.0f, lanes.y + lanes.h - top - studio::px ( 6.0f ) }, red );
}

void workbench::timeline_view ( draw::rect area ) {
	draw::surface& target = *studio::stage_now.target;
	draw::rect body = studio::pane ( area, "Timeline", "No sequence", draw::icon::TIMELINE );
	draw::rect names = studio::cut_left ( body, studio::px ( 240.0f ) );
	draw::rect clock = studio::cut_top ( names, studio::px ( 28.0f ) );
	draw::rect ruler = studio::cut_top ( body, studio::px ( 28.0f ) );
	base::writer time;

	draw::fill ( target, body, studio::ink ( studio::tone::SUNKEN ) );
	draw::fill ( target, ruler, studio::ink ( studio::tone::PANEL ) );
	timecode_write ( time, 0, 24 );
	studio::label ( draw::rect { clock.x + studio::px ( 12.0f ), clock.y, clock.w - studio::px ( 24.0f ), clock.h }, time.get ( ), draw::type_role::NUMBERS, studio::ink ( studio::tone::ACCENT ) );
	studio::label ( draw::rect { clock.x + studio::px ( 12.0f ), clock.y, clock.w - studio::px ( 24.0f ), clock.h }, "24 fps", draw::type_role::NUMBERS, studio::ink ( studio::tone::INK_FAINT ), studio::align::RIGHT );
	studio::divider_across ( clock.x, clock.y + clock.h - 1.0f, clock.w );
	studio::divider_across ( ruler.x, ruler.y + ruler.h - 1.0f, ruler.w );
	studio::divider_down ( names.x + names.w - 1.0f, clock.y, clock.h + names.h );
	timeline_ruler ( ruler, studio::px ( 96.0f ), 24 );
	studio::pane_hint ( names, "No tracks", "Tracks appear with a sequence" );
	studio::pane_hint ( body, "Nothing on the timeline yet", "Drop clips here or press N for a new sequence" );
	timeline_playhead ( ruler, body, ruler.x );
}