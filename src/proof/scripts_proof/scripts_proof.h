#pragma once

#include "studio/widgets/code_edit/code_edit.h"

namespace proof {
	bool code_is ( studio::code_text& text, const char* expected, const char* step );

	bool code_editor_edits_text ( );

	bool scripts_panel_runs_scripts ( );
}