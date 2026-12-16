#pragma once

#include "base/types/types.h"

namespace host {
	enum class stage : int32_t {
		OTHER,
		DECODE,
		DRAW,
		EFFECTS,
		BLEND,
		CONVERT,
		ENCODE,
		WRITE,
		SOUND
	};

	constexpr int32_t stage_count = 9;

	constexpr int32_t stage_depth = 32;

	struct stage_state {
		bool on = false;
		double spent [ stage_count ] = { };
		double since = 0.0;
		int32_t stack [ stage_depth ] = { };
		int32_t deep = 0;
	};

	extern stage_state stages_now;

	extern const char* const stage_names [ stage_count ];

	void stages_start ( );

	void stages_stop ( );

	void stage_charge ( );

	void stage_begin ( stage which );

	void stage_end ( );
}