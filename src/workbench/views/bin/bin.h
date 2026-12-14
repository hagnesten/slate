#pragma once

#include "draw/surface/surface.h"
#include "comp/composition/composition.h"
#include "comp/footage/footage.h"
#include "studio/widgets/field/field.h"

namespace workbench {
	struct bin_state {
		studio::field_text search;
		float scroll = 0.0f;
	};

	extern bin_state bin_now;

	bool bin_shows ( const char* name );

	int32_t bin_matches ( );

	void bin_import ( );

	void bin_row ( const comp::composition& each, draw::rect row );

	void bin_media_row ( const comp::footage& each, draw::rect row );

	void bin_view ( draw::rect area );
}