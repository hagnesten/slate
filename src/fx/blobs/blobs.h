#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void blob_map ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, base::list < float >& map );

	void blob_light ( const float values [ param_room ] [ 4 ], float* light );

	void blobbylize ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void blobbylize_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void blobs_add ( );
}