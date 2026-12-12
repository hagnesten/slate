#pragma once

#include "draw/surface/surface.h"
#include "draw/canvas/canvas.h"

namespace workbench {
	constexpr int32_t scope_bins = 128;

	constexpr int32_t scope_columns = 96;

	constexpr int32_t scope_levels = 48;

	constexpr int32_t scope_parade_columns = 32;

	constexpr int32_t scope_vector = 64;

	struct scope_reading {
		int32_t red [ scope_bins ] = { };
		int32_t green [ scope_bins ] = { };
		int32_t blue [ scope_bins ] = { };
		int32_t wave [ scope_columns * scope_levels ] = { };
		int32_t parade [ 3 ] [ scope_parade_columns * scope_levels ] = { };
		int32_t vector [ scope_vector * scope_vector ] = { };
		int32_t tallest = 1;
		int32_t densest = 1;
		int32_t parade_densest = 1;
		int32_t vector_densest = 1;
		int32_t samples = 0;
		float channel_average [ 3 ] = { };
		float chroma_average = 0.0f;
		float chroma_peak = 0.0f;
		float hue = 0.0f;
		float average = 0.0f;
		float darkest = 0.0f;
		float brightest = 0.0f;
		float clipped = 0.0f;
		float crushed = 0.0f;
	};

	enum class scope_mode : int32_t {
		WAVEFORM,
		PARADE,
		VECTOR
	};

	extern const char* const scope_mode_names [ 3 ];

	struct scopes_state {
		scope_reading reading;
		scope_mode mode = scope_mode::WAVEFORM;
		uint64_t shown = 0;
		uint64_t stamp = 0;
		double time = -1.0;
	};

	extern scopes_state scopes_now;

	void scope_measure ( const draw::canvas& frame, scope_reading& out );

	void scope_plot_wave ( draw::rect area, const int32_t* counts, int32_t columns, int32_t densest, draw::color tint );

	void scope_plot_vector ( draw::rect area, const scope_reading& now );

	void scopes_view ( draw::rect area );
}