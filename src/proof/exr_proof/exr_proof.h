#pragma once

#include "base/list/list.h"

namespace proof {
	void exr_tiled_file ( base::list < uint8_t >& out );

	bool exr_reads_pxr24_b44_and_tiles ( );
}