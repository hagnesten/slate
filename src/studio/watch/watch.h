#pragma once

#include "draw/surface/surface.h"
#include "base/json/json.h"

namespace studio {
	struct watch_call {
		base::text line;
		base::text name;
		base::json args;
	};

	struct watch_state {
		bool on = false;
		bool paused = false;
		bool stopped = false;
		int32_t pace = 1;
		base::list < watch_call > waiting;
		int32_t phase = 0;
		double phase_began = 0.0;
		float from_x = 0.0f;
		float from_y = 0.0f;
		float x = 0.0f;
		float y = 0.0f;
		bool cursor_seen = false;
		uint64_t spot = 0;
		double lit = -10.0;
		base::list < base::text > lines;
		base::list < base::text > replies;
		base::text who;
		int64_t handled = 0;
		int64_t said = 0;
	};

	extern watch_state watch_now;

	extern const char* const watch_paces [ 3 ];

	float watch_seconds ( );

	void watch_words ( const char* name, const base::json& args, base::writer& out );

	uint64_t watch_spot ( const char* name, const base::json& args );

	void watch_run ( const watch_call& which );

	void watch_receive ( const char* line, int32_t size );

	bool watch_step ( double now );

	void watch_strip ( draw::rect bar );

	void watch_overlay ( double now );

	void watch_reset ( );
}