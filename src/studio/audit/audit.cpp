#include "studio/audit/audit.h"
#include "studio/capture/capture.h"
#include "studio/frame/frame.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/theme/theme.h"
#include "base/math/math.h"

studio::audit_state studio::audit_now;

void studio::audit_text ( draw::rect text, draw::rect room, const char* words, bool trimmed ) {
	if ( !audit_now.on || audit_now.loose || !words || !words [ 0 ] || !stage_now.target )
		return;

	draw::rect seen = draw::overlap ( text, stage_now.target->clip );
	audit_mark made;

	if ( seen.w < text.w || seen.h < text.h )
		trimmed = true;

	made.text = text;
	made.room = room;
	made.words = words;
	made.trimmed = trimmed;
	audit_now.marks.push ( made );
}

void studio::audit_box ( draw::rect box ) {
	if ( audit_now.on )
		audit_now.boxes.push ( box );
}

int32_t studio::audit_check ( int32_t width, int32_t height, base::writer& report ) {
	draw::surface frame;
	int32_t found = 0;
	float step = px ( unit );

	audit_now.marks.clear ( );
	audit_now.boxes.clear ( );
	audit_now.on = true;
	stage_forget ( );
	capture_draw ( frame, width, height, 0.0 );
	audit_now.on = false;

	for ( int32_t i = 0; i < audit_now.marks.count ( ); i++ ) {
		const audit_mark& mark = audit_now.marks [ i ];

		if ( mark.trimmed ) {
			report.add ( "  clipped text: " ).add ( mark.words ).add ( "\n" );
			found++;
		}

		if ( mark.text.x != base::round ( mark.text.x ) ) {
			report.add ( "  text off the pixel grid: " ).add ( mark.words ).add ( "\n" );
			found++;
		}

		if ( mark.text.x < 0.0f || mark.text.x + mark.text.w > static_cast < float > ( width ) || mark.text.y < 0.0f || mark.text.y + mark.text.h > static_cast < float > ( height ) ) {
			report.add ( "  text outside the window: " ).add ( mark.words ).add ( "\n" );
			found++;
		}

		for ( int32_t k = i + 1; k < audit_now.marks.count ( ); k++ ) {
			draw::rect shared = draw::overlap ( draw::inset ( mark.text, -px ( 2.0f ) ), audit_now.marks [ k ].text );

			if ( shared.w > 0.0f && shared.h > 0.0f ) {
				report.add ( "  text collides: " ).add ( mark.words ).add ( " / " ).add ( audit_now.marks [ k ].words ).add ( "\n" );
				found++;
			}
		}
	}

	for ( const draw::rect& box : audit_now.boxes ) {
		bool whole = box.x == base::round ( box.x ) && box.y == base::round ( box.y ) && box.w == base::round ( box.w ) && box.h == base::round ( box.h );
		bool on_grid = base::round ( box.h / step ) * step == box.h;

		if ( !whole || !on_grid ) {
			report.add ( "  box off the grid at " ).number ( static_cast < int64_t > ( box.x ) ).add ( ", " ).number ( static_cast < int64_t > ( box.y ) ).add ( " size " ).fixed ( box.w, 2 ).add ( " x " ).fixed ( box.h, 2 ).add ( "\n" );
			found++;
		}
	}

	return found;
}

int32_t studio::audit_all ( base::writer& report ) {
	const int32_t widths [ 3 ] = { 1920, 1440, 1100 };
	const int32_t heights [ 3 ] = { 1080, 900, 700 };
	const float scales [ 3 ] = { 1.0f, 1.25f, 1.5f };
	frame_state kept = frame_now;
	float kept_scale = scale_now;
	bool kept_dark = theme_now.dark;
	int32_t found = 0;

	for ( int32_t size = 0; size < 3; size++ ) {
		for ( int32_t zoom = 0; zoom < 3; zoom++ ) {
			for ( int32_t dark = 0; dark < 2; dark++ ) {
				for ( int32_t space = 0; space < workspace_count; space++ ) {
					base::writer part;

					scale_set ( scales [ zoom ] );
					theme_set ( dark == 1 );
					frame_now.active = static_cast < workspace > ( space );

					int32_t here = audit_check ( widths [ size ], heights [ size ], part );

					if ( here > 0 ) {
						report.number ( widths [ size ] ).add ( " x " ).number ( heights [ size ] ).add ( " at " ).number ( static_cast < int64_t > ( scales [ zoom ] * 100.0f ) ).add ( "% " ).add ( dark == 1 ? "dark " : "light " ).add ( workspace_names [ space ] ).add ( "\n" ).add ( part.get ( ) );
						found += here;
					}
				}
			}
		}
	}

	scale_set ( kept_scale );
	theme_set ( kept_dark );
	frame_now = kept;
	stage_forget ( );

	return found;
}