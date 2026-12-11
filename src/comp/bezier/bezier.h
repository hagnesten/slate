#pragma once

#include "draw/path/path.h"
#include "base/json/json.h"

namespace comp {
	struct bezier {
		base::list < float > values;
		bool closed = true;
	};

	int32_t bezier_count ( const bezier& from );

	bool bezier_parse ( const char* text, bezier& out );

	void bezier_outline ( const bezier& from, draw::outline& out );

	void bezier_write ( const bezier& from, base::json& out );

	void bezier_read ( const base::json& from, bezier& out );
}