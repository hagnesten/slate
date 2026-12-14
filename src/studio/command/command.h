#pragma once

#include "base/json/json.h"
#include "actions/registry/registry.h"
#include "host/window/window.h"

namespace studio {
	struct command_state {
		base::text message;
		bool failed = false;
		int64_t count = 0;
	};

	struct shortcut {
		host::key code = host::key::NONE;
		bool ctrl = false;
		bool shift = false;
		bool known = false;
	};

	extern command_state command_now;

	void command_say ( const char* text, bool failed );

	bool command_needs_input ( const actions::action& which );

	bool command_run ( const char* name, const base::json& args );

	bool command_line ( const char* text );

	shortcut shortcut_parse ( const char* keys );

	extern bool shortcuts_paused;

	void shortcuts_run ( );
}