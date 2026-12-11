#pragma once

#include "base/types/types.h"

namespace host {
	extern const char* const* environment_list;

	bool environment_read ( const char* name, char* out, int32_t room );
}