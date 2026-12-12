#pragma once

#include "draw/surface/surface.h"
#include "comp/composition/composition.h"

namespace workbench {
	struct inspector_state {
		uint64_t drag = 0;
		float start_x = 0.0f;
		float start_value = 0.0f;
		bool marked = false;
		float scroll = 0.0f;
		bool helping = false;
	};

	extern inspector_state inspector_now;

	void inspector_caption ( draw::rect row, const char* text );

	void inspector_value ( draw::rect cell, const char* text );

	void inspector_property ( comp::composition& in, comp::layer& on, comp::property& which, const char* path, draw::rect row );

	void inspector_choice ( uint64_t id, draw::rect row, const char* name, const char* value, const char* command );

	void inspector_fact ( draw::rect row, const char* name, const char* value );

	void inspector_layer ( comp::composition& in, comp::layer& on, draw::rect body );

	void inspector_help ( comp::composition* open, comp::layer* chosen, draw::rect body );

	void inspector_view ( draw::rect area );
}