#include "workbench/views/scopes/scopes.h"
#include "workbench/views/viewer/viewer.h"
#include "workbench/views/inspector/inspector.h"
#include "comp/project/project.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/tabs/tabs.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "draw/strokes/strokes.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

workbench::scopes_state workbench::scopes_now;

const char* const workbench::scope_mode_names [ 3 ] = { "Waveform", "Parade", "Vectorscope" };

void workbench::scope_measure ( const draw::canvas& frame, scope_reading& out ) {
	int32_t step = base::most ( static_cast < int32_t > ( base::root ( static_cast < float > ( frame.width ) * static_cast < float > ( frame.height ) / 40000.0f ) ), 1 );
	double sum = 0.0;
	double channel_sums [ 3 ] = { };
	double chroma_sum = 0.0;
	double blue_sum = 0.0;
	double red_sum = 0.0;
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

			int32_t values [ 3 ] = { red, green, blue };
			int32_t parade_column = base::clamp ( x * scope_parade_columns / base::most ( frame.width, 1 ), 0, scope_parade_columns - 1 );

			for ( int32_t c = 0; c < 3; c++ ) {
				int32_t channel_level = base::clamp ( values [ c ] * ( scope_levels - 1 ) / 255, 0, scope_levels - 1 );

				out.parade [ c ] [ parade_column * scope_levels + channel_level ]++;
				channel_sums [ c ] += static_cast < double > ( values [ c ] ) / 255.0;
			}

			float cb = ( -0.1146f * static_cast < float > ( red ) - 0.3854f * static_cast < float > ( green ) + 0.5f * static_cast < float > ( blue ) ) / 255.0f;
			float cr = ( 0.5f * static_cast < float > ( red ) - 0.4542f * static_cast < float > ( green ) - 0.0458f * static_cast < float > ( blue ) ) / 255.0f;
			float chroma = base::root ( cb * cb + cr * cr );
			int32_t vx = base::clamp ( static_cast < int32_t > ( ( cb + 0.5f ) * static_cast < float > ( scope_vector ) ), 0, scope_vector - 1 );
			int32_t vy = base::clamp ( static_cast < int32_t > ( ( 0.5f - cr ) * static_cast < float > ( scope_vector ) ), 0, scope_vector - 1 );

			out.vector [ vy * scope_vector + vx ]++;
			out.chroma_peak = base::most ( out.chroma_peak, chroma );
			chroma_sum += static_cast < double > ( chroma );
			blue_sum += static_cast < double > ( cb );
			red_sum += static_cast < double > ( cr );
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

	for ( int32_t c = 0; c < 3; c++ )
		for ( int32_t i = 0; i < scope_parade_columns * scope_levels; i++ )
			out.parade_densest = base::most ( out.parade_densest, out.parade [ c ] [ i ] );

	for ( int32_t i = 0; i < scope_vector * scope_vector; i++ )
		out.vector_densest = base::most ( out.vector_densest, out.vector [ i ] );

	if ( out.samples < 1 ) {
		out.darkest = 0.0f;

		return;
	}

	double count = static_cast < double > ( out.samples );

	for ( int32_t c = 0; c < 3; c++ )
		out.channel_average [ c ] = static_cast < float > ( channel_sums [ c ] / count );

	out.chroma_average = static_cast < float > ( chroma_sum / count );

	float hue = base::angle_of ( static_cast < float > ( red_sum / count ), static_cast < float > ( blue_sum / count ) ) * 57.29578f;

	out.hue = hue < 0.0f ? hue + 360.0f : hue;
	out.average = static_cast < float > ( sum / static_cast < double > ( out.samples ) );
	out.clipped = static_cast < float > ( over ) / static_cast < float > ( out.samples );
	out.crushed = static_cast < float > ( under ) / static_cast < float > ( out.samples );
}

void workbench::scope_plot_wave ( draw::rect area, const int32_t* counts, int32_t columns, int32_t densest, draw::color tint ) {
	draw::surface& target = *studio::stage_now.target;
	float cell_wide = area.w / static_cast < float > ( columns );
	float cell_tall = area.h / static_cast < float > ( scope_levels );

	for ( int32_t column = 0; column < columns; column++ ) {
		for ( int32_t level = 0; level < scope_levels; level++ ) {
			int32_t count = counts [ column * scope_levels + level ];

			if ( count == 0 )
				continue;

			float left = base::round ( area.x + static_cast < float > ( column ) * cell_wide );
			float right = base::round ( area.x + static_cast < float > ( column + 1 ) * cell_wide );
			float top = base::round ( area.y + area.h - static_cast < float > ( level + 1 ) * cell_tall );
			float bottom = base::round ( area.y + area.h - static_cast < float > ( level ) * cell_tall );
			draw::color shade = tint;

			shade.a = base::clamp ( 0.25f + 0.75f * static_cast < float > ( count ) * 6.0f / static_cast < float > ( densest ), 0.0f, 1.0f );
			draw::fill ( target, draw::rect { left, top, right - left, bottom - top }, shade );
		}
	}
}

void workbench::scope_plot_vector ( draw::rect area, const scope_reading& now ) {
	draw::surface& target = *studio::stage_now.target;
	const int32_t primaries [ 6 ] = { 0xBF0000, 0xBFBF00, 0x00BF00, 0x00BFBF, 0x0000BF, 0xBF00BF };
	float side = base::floor ( base::least ( area.w, area.h ) / 4.0f ) * 4.0f;
	draw::rect square { base::round ( area.x + ( area.w - side ) * 0.5f ), area.y, side, side };
	float cell = side / static_cast < float > ( scope_vector );
	draw::color line = studio::ink ( studio::tone::INK_SOFT, 0.35f );

	draw::fill ( target, square, studio::ink ( studio::tone::SUNKEN ) );
	draw::fill ( target, draw::rect { square.x + base::floor ( side * 0.5f ), square.y, 1.0f, side }, line );
	draw::fill ( target, draw::rect { square.x, square.y + base::floor ( side * 0.5f ), side, 1.0f }, line );

	for ( int32_t y = 0; y < scope_vector; y++ ) {
		for ( int32_t x = 0; x < scope_vector; x++ ) {
			int32_t count = now.vector [ y * scope_vector + x ];

			if ( count == 0 )
				continue;

			float left = base::round ( square.x + static_cast < float > ( x ) * cell );
			float top = base::round ( square.y + static_cast < float > ( y ) * cell );
			float right = base::round ( square.x + static_cast < float > ( x + 1 ) * cell );
			float bottom = base::round ( square.y + static_cast < float > ( y + 1 ) * cell );

			draw::fill ( target, draw::rect { left, top, right - left, bottom - top }, studio::ink ( studio::tone::INK, base::clamp ( 0.25f + 0.75f * static_cast < float > ( count ) * 6.0f / static_cast < float > ( now.vector_densest ), 0.0f, 1.0f ) ) );
		}
	}

	for ( int32_t primary : primaries ) {
		float red = static_cast < float > ( ( primary >> 16 ) & 255 );
		float green = static_cast < float > ( ( primary >> 8 ) & 255 );
		float blue = static_cast < float > ( primary & 255 );
		float cb = ( -0.1146f * red - 0.3854f * green + 0.5f * blue ) / 255.0f;
		float cr = ( 0.5f * red - 0.4542f * green - 0.0458f * blue ) / 255.0f;
		float box = studio::px ( 8.0f );
		float cx = base::round ( square.x + ( cb + 0.5f ) * side - box * 0.5f );
		float cy = base::round ( square.y + ( 0.5f - cr ) * side - box * 0.5f );
		draw::color mark = draw::from_hex ( primary );

		draw::fill ( target, draw::rect { cx, cy, box, 1.0f }, mark );
		draw::fill ( target, draw::rect { cx, cy + box - 1.0f, box, 1.0f }, mark );
		draw::fill ( target, draw::rect { cx, cy, 1.0f, box }, mark );
		draw::fill ( target, draw::rect { cx + box - 1.0f, cy, 1.0f, box }, mark );
	}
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

	draw::rect tab_row = studio::cut_top ( body, tall );

	tab_row.x += studio::px ( 4.0f );
	scopes_now.mode = static_cast < scope_mode > ( studio::tabs ( studio::stage_id ( "scope_tabs", 0 ), tab_row, scope_mode_names, 3, static_cast < int32_t > ( scopes_now.mode ) ) );

	draw::rect wave = studio::cut_top ( body, plot_tall );

	wave.x += edge;
	wave.w -= edge * 2.0f;

	if ( scopes_now.mode == scope_mode::WAVEFORM ) {
		draw::fill ( target, wave, studio::ink ( studio::tone::SUNKEN ) );
		scope_plot_wave ( wave, now.wave, scope_columns, now.densest, studio::ink ( studio::tone::INK ) );
	} else if ( scopes_now.mode == scope_mode::PARADE ) {
		float gap = studio::px ( 4.0f );
		float third = base::floor ( ( wave.w - gap * 2.0f ) / 3.0f );

		for ( int32_t c = 0; c < 3; c++ ) {
			draw::rect part { wave.x + static_cast < float > ( c ) * ( third + gap ), wave.y, third, wave.h };

			draw::fill ( target, part, studio::ink ( studio::tone::SUNKEN ) );
			scope_plot_wave ( part, now.parade [ c ], scope_parade_columns, now.parade_densest, draw::from_hex ( c == 0 ? 0xE5484D : c == 1 ? 0x4CAF7A : 0x3E7BD6 ) );
		}
	} else {
		scope_plot_vector ( wave, now );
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
	inspector_fact_flush ( studio::cut_top ( body, tall ), "Average", average.get ( ) );
	inspector_fact_flush ( studio::cut_top ( body, tall ), "Range", range.get ( ) );
	inspector_fact_flush ( studio::cut_top ( body, tall ), "Black / clipped", limits.get ( ) );

	base::writer channels;
	base::writer chroma;

	channels.number ( static_cast < int32_t > ( now.channel_average [ 0 ] * 100.0f + 0.5f ) ).add ( " / " ).number ( static_cast < int32_t > ( now.channel_average [ 1 ] * 100.0f + 0.5f ) ).add ( " / " ).number ( static_cast < int32_t > ( now.channel_average [ 2 ] * 100.0f + 0.5f ) ).add ( "%" );
	chroma.number ( static_cast < int32_t > ( now.chroma_average * 200.0f + 0.5f ) ).add ( "% at " ).number ( static_cast < int32_t > ( now.hue + 0.5f ) ).add ( " degrees" );

	if ( body.h >= tall * 2.0f ) {
		inspector_fact_flush ( studio::cut_top ( body, tall ), "Red / green / blue", channels.get ( ) );
		inspector_fact_flush ( studio::cut_top ( body, tall ), "Saturation", chroma.get ( ) );
	}
}