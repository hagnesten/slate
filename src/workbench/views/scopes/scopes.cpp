#include "workbench/views/scopes/scopes.h"
#include "workbench/views/viewer/viewer.h"
#include "workbench/views/inspector/inspector.h"
#include "comp/project/project.h"
#include "studio/widgets/pane/pane.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "draw/strokes/strokes.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

workbench::scopes_state workbench::scopes_now;

void workbench::scope_measure ( const draw::canvas& frame, scope_reading& out ) {
	int32_t step = base::most ( static_cast < int32_t > ( base::root ( static_cast < float > ( frame.width ) * static_cast < float > ( frame.height ) / 40000.0f ) ), 1 );
	double sum = 0.0;
	int32_t over = 0;
	int32_t under = 0;

	out = scope_reading { };
	out.darkest = 1.0f;

	for ( int32_t y = 0; y < frame.height; y += step ) {
		for ( int32_t x = 0; x < frame.width; x += step ) {
			uint32_t pixel = draw::canvas_pixel ( frame, x, y );
			int32_t red = static_cast < int32_t > ( ( pixel >> 16 ) & 255 );
			int32_t green = static_cast < int32_t > ( ( pixel >> 8 ) & 255 );
			int32_t blue = static_cast < int32_t > ( pixel & 255 );
			float light = ( static_cast < float > ( red ) * 0.2126f + static_cast < float > ( green ) * 0.7152f + static_cast < float > ( blue ) * 0.0722f ) / 255.0f;
			int32_t column = base::clamp ( x * scope_columns / base::most ( frame.width, 1 ), 0, scope_columns - 1 );
			int32_t level = base::clamp ( static_cast < int32_t > ( light * static_cast < float > ( scope_levels - 1 ) + 0.5f ), 0, scope_levels - 1 );

			out.red [ red * scope_bins / 256 ]++;
			out.green [ green * scope_bins / 256 ]++;
			out.blue [ blue * scope_bins / 256 ]++;
			out.wave [ column * scope_levels + level ]++;
			out.samples++;
			sum += static_cast < double > ( light );
			out.darkest = base::least ( out.darkest, light );
			out.brightest = base::most ( out.brightest, light );
			over += red == 255 || green == 255 || blue == 255 ? 1 : 0;
			under += red == 0 && green == 0 && blue == 0 ? 1 : 0;
		}
	}

	for ( int32_t i = 1; i < scope_bins - 1; i++ )
		out.tallest = base::most ( out.tallest, base::most ( out.red [ i ], base::most ( out.green [ i ], out.blue [ i ] ) ) );

	for ( int32_t i = 0; i < scope_columns * scope_levels; i++ )
		out.densest = base::most ( out.densest, out.wave [ i ] );

	if ( out.samples < 1 ) {
		out.darkest = 0.0f;

		return;
	}

	out.average = static_cast < float > ( sum / static_cast < double > ( out.samples ) );
	out.clipped = static_cast < float > ( over ) / static_cast < float > ( out.samples );
	out.crushed = static_cast < float > ( under ) / static_cast < float > ( out.samples );
}

void workbench::scopes_view ( draw::rect area ) {
	draw::surface& target = *studio::stage_now.target;
	const comp::composition* open = comp::project_comp ( comp::project_now.active );
	draw::rect body = studio::pane ( area, "Scopes", open ? open->name.get ( ) : nullptr, draw::icon::SCOPES );
	float tall = studio::px ( 28.0f );
	float edge = studio::px ( 12.0f );

	if ( !open || viewer_now.frame.width < 1 ) {
		studio::pane_hint ( body, "Scopes", "Opens with a composition" );

		return;
	}

	if ( scopes_now.shown != open->id || scopes_now.stamp != comp::project_stamp || scopes_now.time != open->time ) {
		scope_measure ( viewer_now.frame, scopes_now.reading );
		scopes_now.shown = open->id;
		scopes_now.stamp = comp::project_stamp;
		scopes_now.time = open->time;
	}

	const scope_reading& now = scopes_now.reading;
	float plot_tall = base::floor ( base::clamp ( ( body.h - tall * 6.0f - studio::px ( 24.0f ) ) * 0.5f, studio::px ( 48.0f ), studio::px ( 160.0f ) ) / 4.0f ) * 4.0f;

	if ( body.h < tall * 6.0f + studio::px ( 120.0f ) )
		return;

	inspector_caption ( studio::cut_top ( body, tall ), "Histogram" );

	draw::rect bars = studio::cut_top ( body, plot_tall );

	bars.x += edge;
	bars.w -= edge * 2.0f;
	draw::fill ( target, bars, studio::ink ( studio::tone::SUNKEN ) );

	for ( int32_t channel = 0; channel < 3; channel++ ) {
		const int32_t* counts = channel == 0 ? now.red : channel == 1 ? now.green : now.blue;
		draw::color tint = draw::from_hex ( channel == 0 ? 0xE5484D : channel == 1 ? 0x4CAF7A : 0x3E7BD6 );

		tint.a = 0.55f;

		for ( float x = 0.0f; x < bars.w; x += 1.0f ) {
			int32_t bin = base::clamp ( static_cast < int32_t > ( x / bars.w * static_cast < float > ( scope_bins ) ), 0, scope_bins - 1 );
			float high = base::round ( base::least ( static_cast < float > ( counts [ bin ] ) / static_cast < float > ( now.tallest ), 1.0f ) * bars.h );

			if ( high >= 1.0f )
				draw::fill ( target, draw::rect { bars.x + x, bars.y + bars.h - high, 1.0f, high }, tint );
		}
	}

	studio::cut_top ( body, studio::px ( 8.0f ) );
	studio::divider_across ( body.x, body.y, body.w );
	inspector_caption ( studio::cut_top ( body, tall ), "Waveform" );

	draw::rect wave = studio::cut_top ( body, plot_tall );

	wave.x += edge;
	wave.w -= edge * 2.0f;
	draw::fill ( target, wave, studio::ink ( studio::tone::SUNKEN ) );

	float cell_wide = wave.w / static_cast < float > ( scope_columns );
	float cell_tall = wave.h / static_cast < float > ( scope_levels );

	for ( int32_t column = 0; column < scope_columns; column++ )
		for ( int32_t level = 0; level < scope_levels; level++ ) {
			int32_t count = now.wave [ column * scope_levels + level ];

			if ( count == 0 )
				continue;

			float left = base::round ( wave.x + static_cast < float > ( column ) * cell_wide );
			float right = base::round ( wave.x + static_cast < float > ( column + 1 ) * cell_wide );
			float top = base::round ( wave.y + wave.h - static_cast < float > ( level + 1 ) * cell_tall );
			float bottom = base::round ( wave.y + wave.h - static_cast < float > ( level ) * cell_tall );

			draw::fill ( target, draw::rect { left, top, right - left, bottom - top }, studio::ink ( studio::tone::INK, base::clamp ( 0.25f + 0.75f * static_cast < float > ( count ) * 6.0f / static_cast < float > ( now.densest ), 0.0f, 1.0f ) ) );
		}

	studio::cut_top ( body, studio::px ( 8.0f ) );
	studio::divider_across ( body.x, body.y, body.w );
	inspector_caption ( studio::cut_top ( body, tall ), "Levels" );

	base::writer average;
	base::writer range;
	base::writer limits;

	average.number ( static_cast < int32_t > ( now.average * 100.0f + 0.5f ) ).add ( "%" );
	range.number ( static_cast < int32_t > ( now.darkest * 100.0f + 0.5f ) ).add ( " to " ).number ( static_cast < int32_t > ( now.brightest * 100.0f + 0.5f ) ).add ( "%" );
	limits.number ( static_cast < int32_t > ( now.crushed * 100.0f + 0.5f ) ).add ( "% / " ).number ( static_cast < int32_t > ( now.clipped * 100.0f + 0.5f ) ).add ( "%" );
	inspector_fact ( studio::cut_top ( body, tall ), "Average", average.get ( ) );
	inspector_fact ( studio::cut_top ( body, tall ), "Range", range.get ( ) );
	inspector_fact ( studio::cut_top ( body, tall ), "Black / clipped", limits.get ( ) );
}