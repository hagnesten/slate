#pragma once

#include "draw/surface/surface.h"
#include "studio/widgets/field/field.h"
#include "base/text/text.h"

namespace workbench {
	struct shortcut_view_state {
		studio::field_text search;
		base::text chosen;
		bool capturing = false;
		bool changed_only = false;
		float scroll = 0.0f;
		base::text message;
		bool failed = false;
		base::text pending;
	};

	extern shortcut_view_state shortcut_view_now;

	bool shortcut_view_capture ( );

	void shortcut_view_apply ( const char* action, const char* keys, bool replace );

	void shortcut_view ( draw::rect area );
}