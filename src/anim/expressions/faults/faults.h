#pragma once

#include "base/text/text.h"
#include "base/list/list.h"
#include "base/types/types.h"

namespace anim {
	struct expression_fault {
		uint64_t layer = 0;
		base::text property;
		base::text message;
		double time = 0.0;
	};

	struct fault_state {
		base::list < expression_fault > faults;
		int64_t changed = 0;
	};

	extern fault_state faults_now;

	void fault_note ( uint64_t layer, const char* property, const char* message, double time );

	void fault_clear ( uint64_t layer, const char* property );

	const expression_fault* fault_find ( uint64_t layer, const char* property );

	void fault_reset ( );
}