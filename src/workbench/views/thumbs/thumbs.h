#pragma once

#include "draw/canvas/canvas.h"
#include "base/text/text.h"

namespace workbench {
	constexpr float thumb_width = 128.0f;

	struct thumb {
		base::text name;
		draw::canvas picture;
		int32_t mark = 0;
	};

	struct thumbs_state {
		base::list < thumb > made;
		bool eager = false;
	};

	extern thumbs_state thumbs_now;

	thumb* thumb_find ( const char* name );

	void thumb_shrink ( const draw::canvas& from, int32_t width, draw::canvas& out );

	void thumb_make ( const char* name, const char* group, int32_t mark );

	void thumb_forget ( const char* name );

	bool thumb_draw ( const char* name, int32_t mark, draw::rect box );
}