#pragma once

#include "script/vm/vm.h"

namespace script {
	using jit_entry = void ( * ) ( machine* m, frame* now, void* const* table, int64_t pc );

	extern jit_settings jit_now;

	void jit_fast ( machine& m );

	void jit_release ( machine& m );
}