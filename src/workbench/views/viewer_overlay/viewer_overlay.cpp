#include "workbench/views/viewer_overlay/viewer_overlay.h"
#include "workbench/views/viewer/viewer.h"
#include "workbench/views/viewer_display/viewer_display.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/theme/theme.h"
#include "studio/widgets/label/label.h"
#include "draw/strokes/strokes.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

float workbench::viewer_tick_step ( float scale ) {
	const float steps [ 9 ] = { 1.0f, 2.0f, 5.0f, 10.0f, 20.0f, 50.0f, 100.0f, 200.0f, 500.0f };

	for ( float step : steps )
		if ( step * scale >= studio::px ( 48.0f ) )
			return step;

	return 1000.0f;
}

void workbench::viewer_ruler_across ( draw::rect band, const comp::composition& open ) {
	draw::surface& target = *studio::stage_now.target;
	draw::rect kept = target.clip;
	float step = viewer_tick_step ( viewer_now.scale );
	float first = base::floor ( ( band.x - viewer_now.canvas.x ) / viewer_now.scale / step ) * step;

	target.clip = draw::overlap ( kept, band );
	draw::fill ( target, band, studio::ink ( studio::tone::PANEL ) );

	for ( float at = first; viewer_screen_x ( at ) < band.x + band.w; at += step ) {
		float x = base::round ( viewer_screen_x ( at ) );
		base::writer text;

		for ( int32_t k = 1; k < 10; k++ ) {
			float minor = base::round ( viewer_screen_x ( at + step * static_cast < float > ( k ) / 10.0f ) );

			draw::fill ( target, draw::rect { minor, band.y + band.h - studio::px ( k == 5 ? 6.0f : 3.0f ), 1.0f, studio::px ( k == 5 ? 6.0f : 3.0f ) }, studio::ink ( studio::tone::INK_FAINT ) );
		}

		draw::fill ( target, draw::rect { x, band.y + studio::px ( 4.0f ), 1.0f, band.h - studio::px ( 4.0f ) }, studio::ink ( studio::tone::INK_FAINT ) );
		text.number ( static_cast < int64_t > ( at ) );
		studio::label ( draw::rect { x + studio::px ( 3.0f ), band.y, studio::px ( 44.0f ), band.h - studio::px ( 4.0f ) }, text.get ( ), draw::type_role::SMALL, studio::ink ( studio::tone::INK_FAINT ) );
	}

	target.clip = kept;
	draw::fill ( target, draw::rect { band.x, band.y + band.h - 1.0f, band.w, 1.0f }, studio::ink ( studio::tone::LINE ) );
}

void workbench::viewer_ruler_down ( draw::rect band, const comp::composition& open ) {
	draw::surface& target = *studio::stage_now.target;
	draw::rect kept = target.clip;
	float step = viewer_tick_step ( viewer_now.scale );
	float first = base::floor ( ( band.y - viewer_now.canvas.y ) / viewer_now.scale / step ) * step;

	target.clip = draw::overlap ( kept, band );
	draw::fill ( target, band, studio::ink ( studio::tone::PANEL ) );

	for ( float at = first; viewer_screen_y ( at ) < band.y + band.h; at += step ) {
		float y = base::round ( viewer_screen_y ( at ) );
		base::writer text;

		for ( int32_t k = 1; k < 10; k++ ) {
			float minor = base::round ( viewer_screen_y ( at + step * static_cast < float > ( k ) / 10.0f ) );

			draw::fill ( target, draw::rect { band.x + band.w - studio::px ( k == 5 ? 6.0f : 3.0f ), minor, studio::px ( k == 5 ? 6.0f : 3.0f ), 1.0f }, studio::ink ( studio::tone::INK_FAINT ) );
		}

		draw::fill ( target, draw::rect { band.x + studio::px ( 4.0f ), y, band.w - studio::px ( 4.0f ), 1.0f }, studio::ink ( studio::tone::INK_FAINT ) );
		text.number ( static_cast < int64_t > ( at ) );

		const char* digits = text.get ( );

		for ( int32_t k = 0; digits [ k ]; k++ ) {
			char one [ 2 ] = { digits [ k ], 0 };

			studio::label ( draw::rect { band.x, y + studio::px ( 2.0f + 9.0f * static_cast < float > ( k ) ), band.w - studio::px ( 6.0f ), studio::px ( 10.0f ) }, one, draw::type_role::SMALL, studio::ink ( studio::tone::INK_FAINT ), studio::align::CENTER );
		}
	}

	target.clip = kept;
	draw::fill ( target, draw::rect { band.x + band.w - 1.0f, band.y, 1.0f, band.h }, studio::ink ( studio::tone::LINE ) );
}

void workbench::viewer_guides ( draw::rect stage, draw::rect across, draw::rect down ) {
	draw::surface& target = *studio::stage_now.target;
	viewer_state& now = viewer_now;
	const studio::pointer& mouse = studio::stage_now.mouse;
	uint64_t id = studio::stage_id ( "viewer_guide" );
	float comp_x = 0.0f;
	float comp_y = 0.0f;
	float reach = studio::px ( viewer_guide_reach );
	draw::color tint = draw::from_hex ( 0x3FC8E8 );

	viewer_comp_point ( mouse.x, mouse.y, comp_x, comp_y );

	if ( now.dragging_guide < 0 && mouse.pressed && now.rulers ) {
		if ( across.w > 0.0f && draw::inside ( across, mouse.x, mouse.y ) ) {
			now.guides_y.push ( comp_y );
			now.dragging_guide = now.guides_y.count ( ) - 1;
			now.dragging_across = true;
			studio::stage_now.held = id;
		} else if ( down.w > 0.0f && draw::inside ( down, mouse.x, mouse.y ) ) {
			now.guides_x.push ( comp_x );
			now.dragging_guide = now.guides_x.count ( ) - 1;
			now.dragging_across = false;
			studio::stage_now.held = id;
		}
	}

	if ( now.dragging_guide < 0 && mouse.pressed && studio::stage_now.held == 0 && now.guides_shown && draw::inside ( stage, mouse.x, mouse.y ) ) {
		for ( int32_t i = 0; i < now.guides_y.count ( ) && now.dragging_guide < 0; i++ ) {
			if ( base::absolute ( viewer_screen_y ( now.guides_y [ i ] ) - mouse.y ) <= reach ) {
				now.dragging_guide = i;
				now.dragging_across = true;
				studio::stage_now.held = id;
			}
		}

		for ( int32_t i = 0; i < now.guides_x.count ( ) && now.dragging_guide < 0; i++ ) {
			if ( base::absolute ( viewer_screen_x ( now.guides_x [ i ] ) - mouse.x ) <= reach ) {
				now.dragging_guide = i;
				now.dragging_across = false;
				studio::stage_now.held = id;
			}
		}
	}

	if ( now.dragging_guide >= 0 ) {
		base::list < float >& list = now.dragging_across ? now.guides_y : now.guides_x;

		if ( now.dragging_guide < list.count ( ) )
			list [ now.dragging_guide ] = base::round ( now.dragging_across ? comp_y : comp_x );

		if ( mouse.released || !mouse.down ) {
			bool dropped = ( now.dragging_across && across.h > 0.0f && mouse.y < across.y + across.h ) || ( !now.dragging_across && down.w > 0.0f && mouse.x < down.x + down.w );

			if ( dropped && now.dragging_guide < list.count ( ) )
				list.remove_at ( now.dragging_guide );

			now.dragging_guide = -1;
		}
	}

	if ( !now.guides_shown )
		return;

	draw::rect kept = target.clip;

	target.clip = draw::overlap ( kept, stage );

	for ( float y : now.guides_y )
		draw::fill ( target, draw::rect { stage.x, base::round ( viewer_screen_y ( y ) ), stage.w, 1.0f }, tint );

	for ( float x : now.guides_x )
		draw::fill ( target, draw::rect { base::round ( viewer_screen_x ( x ) ), stage.y, 1.0f, stage.h }, tint );

	target.clip = kept;
}

void workbench::viewer_grid ( const comp::composition& open ) {
	draw::surface& target = *studio::stage_now.target;
	float step = base::most ( viewer_now.grid_step, 1.0f );
	draw::color line = draw::color { 0.55f, 0.6f, 0.65f, 0.28f };

	if ( step * viewer_now.scale < 4.0f )
		return;

	for ( float x = step; x < static_cast < float > ( open.width ); x += step )
		draw::fill ( target, draw::rect { base::round ( viewer_screen_x ( x ) ), viewer_now.canvas.y, 1.0f, viewer_now.canvas.h }, line );

	for ( float y = step; y < static_cast < float > ( open.height ); y += step )
		draw::fill ( target, draw::rect { viewer_now.canvas.x, base::round ( viewer_screen_y ( y ) ), viewer_now.canvas.w, 1.0f }, line );
}

void workbench::viewer_thirds ( const comp::composition& open ) {
	draw::surface& target = *studio::stage_now.target;
	draw::color line = draw::color { 0.8f, 0.82f, 0.85f, 0.45f };

	for ( int32_t k = 1; k < 3; k++ ) {
		float part = static_cast < float > ( k ) / 3.0f;

		draw::fill ( target, draw::rect { base::round ( viewer_now.canvas.x + viewer_now.canvas.w * part ), viewer_now.canvas.y, 1.0f, viewer_now.canvas.h }, line );
		draw::fill ( target, draw::rect { viewer_now.canvas.x, base::round ( viewer_now.canvas.y + viewer_now.canvas.h * part ), viewer_now.canvas.w, 1.0f }, line );
	}
}

void workbench::viewer_safe ( const comp::composition& open ) {
	draw::surface& target = *studio::stage_now.target;
	draw::rect frame = viewer_now.canvas;
	draw::color line = draw::color { 0.85f, 0.87f, 0.9f, 0.55f };
	float cx = base::round ( frame.x + frame.w * 0.5f );
	float cy = base::round ( frame.y + frame.h * 0.5f );
	float arm = studio::px ( 10.0f );
	const float shares [ 2 ] = { 0.05f, 0.1f };

	for ( float share : shares ) {
		draw::rect box { base::round ( frame.x + frame.w * share ), base::round ( frame.y + frame.h * share ), base::round ( frame.w * ( 1.0f - share * 2.0f ) ), base::round ( frame.h * ( 1.0f - share * 2.0f ) ) };

		draw::outline_round ( target, box, 0.0f, 1.0f, line );
	}

	draw::fill ( target, draw::rect { cx - arm, cy, arm * 2.0f + 1.0f, 1.0f }, line );
	draw::fill ( target, draw::rect { cx, cy - arm, 1.0f, arm * 2.0f + 1.0f }, line );
}

void workbench::viewer_overlays ( draw::rect stage, draw::rect across, draw::rect down, const comp::composition& open ) {
	draw::surface& target = *studio::stage_now.target;
	draw::rect kept = target.clip;

	target.clip = draw::overlap ( kept, stage );

	if ( viewer_now.grid )
		viewer_grid ( open );

	if ( viewer_now.thirds )
		viewer_thirds ( open );

	if ( viewer_now.safe )
		viewer_safe ( open );

	target.clip = kept;

	if ( viewer_now.rulers ) {
		viewer_ruler_across ( across, open );
		viewer_ruler_down ( down, open );
		draw::fill ( target, draw::rect { down.x, across.y, down.w, across.h }, studio::ink ( studio::tone::PANEL ) );
	}

	viewer_guides ( stage, across, down );
}