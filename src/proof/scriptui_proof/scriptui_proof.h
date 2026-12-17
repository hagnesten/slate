#pragma once

#include "base/json/json.h"
#include "draw/surface/surface.h"

namespace proof {
	bool scriptui_call ( const char* name, const char* window, const char* control, const char* value, base::json& result );

	const base::json* scriptui_control ( const base::json& listed, const char* name );

	void scriptui_frame ( draw::surface& page, float x, float y, bool pressed, bool released, double time );

	void scriptui_reset ( );

	bool scriptui_runs_dialogs ( );

	bool scriptui_runs_palettes_and_panels ( );
}