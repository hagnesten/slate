#pragma once

#include "plugins/plugin_host/plugin_host.h"
#include "fx/catalog/catalog.h"

namespace plugins {
	struct plugin_render {
		const slate_effect* effect = nullptr;
		const slate_frame* frame = nullptr;
		int result = 0;
	};

	void plugin_effect_stub ( draw::canvas& picture, const float values [ fx::param_room ] [ 4 ], const fx::context& when );

	void plugin_render_call ( void* user );

	void plugin_effect_add ( int32_t plugin, int32_t part );

	bool plugin_effect_render ( const fx::kind& which, draw::canvas& picture, const float values [ fx::param_room ] [ 4 ], const fx::context& when, float scale );

	bool plugin_shade_render ( const fx::kind& which, draw::canvas& picture, const float values [ fx::param_room ] [ 4 ], const fx::context& when );

	bool plugin_shade_check ( const char* source, base::writer& error );

	void plugin_fail ( int32_t plugin, const char* what, const char* name, uint32_t signal );
}