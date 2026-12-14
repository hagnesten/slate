#pragma once

#include "base/writer/writer.h"
#include "draw/canvas/canvas.h"

namespace proof {
	bool plugin_compiler ( base::writer& out );

	void plugin_folder ( base::writer& out );

	bool plugin_build ( const char* compiler, const char* source, const char* target, base::writer& log );

	bool plugin_frame ( const char* comp, double time, draw::canvas& out );

	float plugin_pixel ( const draw::canvas& from, int32_t x, int32_t y, int32_t channel );

	bool plugins_build_load_and_render ( );

	int32_t plugin_layer_keys ( const char* comp, const char* layer, const char* property );

	bool script_plugins_run_and_reload ( );
}