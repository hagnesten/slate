#pragma once

#include "draw/icons/icons.h"
#include "base/list/list.h"

namespace studio {
	struct field_text {
		base::list < char > chars;
		int32_t caret = 0;
	};

	const char* field_get ( field_text& from );

	void field_set ( field_text& into, const char* text );

	int32_t field_step ( const field_text& from, int32_t at, int32_t direction );

	bool field_type ( field_text& into );

	bool field ( uint64_t id, draw::rect area, field_text& text, const char* hint, draw::icon mark = draw::icon::NONE );
}