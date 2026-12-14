#pragma once

#include "draw/surface/surface.h"
#include "comp/composition/composition.h"

namespace workbench {
	struct tracker_state {
		bool point_set = false;
		float x = 0.0f;
		float y = 0.0f;
		float size = 24.0f;
		float search = 32.0f;
		bool picking = false;
		uint64_t track = 0;
		uint64_t target = 0;
		float scroll = 0.0f;
		float used = 0.0f;
	};

	extern tracker_state tracker_now;

	bool tracker_is_track ( const comp::layer& which );

	bool tracker_pick ( draw::rect canvas, const comp::composition& open );

	void tracker_overlay ( const comp::composition& open );

	void tracker_buttons ( draw::rect& area, const char* const* labels, int32_t count, const bool* usable, uint64_t id, int32_t& pressed );

	void tracker_stepper ( draw::rect& area, const char* name, float& value, float least, float most, float step, uint64_t id );

	void tracker_track ( bool backward );

	void tracker_apply ( const char* action );

	void tracker_choice ( uint64_t id, draw::rect row, const char* name, const char* value, const char* command );

	void tracker_body ( comp::composition& open, draw::rect& body );

	void tracker_view ( draw::rect area );
}