#pragma once

#include "draw/surface/surface.h"
#include "comp/composition/composition.h"
#include "comp/footage/footage.h"

namespace workbench {
	void bin_row ( const comp::composition& each, draw::rect row );

	void bin_media_row ( const comp::footage& each, draw::rect row );

	void bin_view ( draw::rect area );
}