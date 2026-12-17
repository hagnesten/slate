#pragma once

#include "script/vm/vm.h"

namespace script {
	struct collect_report {
		int32_t before = 0;
		int32_t after = 0;
		int64_t bytes = 0;
	};

	void collect_mark ( heap& memory, base::list < object* >& work, object* one );

	int64_t collect_size ( const object& one );

	collect_report collect_garbage ( machine& m, const base::list < value >& roots );
}