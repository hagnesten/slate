#pragma once

#include "host/entry/entry.h"

namespace studio {
	constexpr const char* version = "0.1";

	const char* argument_after ( const host::arguments& given, const char* name );

	bool argument_has ( const host::arguments& given, const char* name );

	double argument_number ( const host::arguments& given, const char* name, double otherwise );

	void plugin_options_read ( const host::arguments& given );

	int32_t run ( const host::arguments& given );

	int32_t run_main ( const host::arguments& given );
}