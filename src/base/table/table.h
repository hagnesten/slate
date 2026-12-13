#pragma once

#include "base/list/list.h"
#include "base/text/text.h"

namespace base {
	struct table_row {
		list < text > cells;
	};

	struct table {
		list < table_row > rows;
	};

	void table_parse ( const char* data, int32_t size, table& out );

	int32_t table_column ( const table& from, const char* name );
}