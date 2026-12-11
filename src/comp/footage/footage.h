#pragma once

#include "draw/canvas/canvas.h"
#include "base/text/text.h"
#include "base/json/json.h"

namespace comp {
	struct footage {
		uint64_t id = 0;
		base::text name;
		base::text path;
		draw::canvas pixels;
		bool missing = false;
	};

	bool footage_load ( footage& into, const char* path );

	void footage_name ( const char* path, base::text& out );

	void footage_write ( const footage& from, base::json& out );

	void footage_read ( const base::json& from, footage& out );
}