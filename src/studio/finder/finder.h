#pragma once

#include "studio/widgets/field/field.h"
#include "actions/registry/registry.h"

namespace studio {
	constexpr int32_t finder_rows = 10;

	struct finder_state {
		bool open = false;
		field_text text;
		int32_t chosen = 0;
		int32_t first = 0;
	};

	extern finder_state finder_now;

	void finder_open ( );

	void finder_close ( );

	void finder_ask ( const actions::action& which );

	void finder_type ( const char* text );

	bool finder_has ( const char* text, const char* part );

	const actions::action* finder_typed ( );

	bool finder_fits ( const actions::action& which, const char* query );

	void finder_accept ( const actions::action* chosen );

	void finder_mark ( draw::rect rows, float tall, int32_t chosen );

	void finder_list ( draw::rect window, float fade, bool live );

	void finder_draw ( draw::rect window );
}