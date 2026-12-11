#pragma once

#include "platform/entry/entry.h"

namespace shell {
	constexpr const char* version = "0.1";

	const char* argument_after ( const platform::arguments& given, const char* name );

	bool argument_has ( const platform::arguments& given, const char* name );

	int32_t run ( const platform::arguments& given );
}