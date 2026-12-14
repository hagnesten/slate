#pragma once

#include "script/jit/jit_emit/jit_emit.h"
#include "script/vm/vm.h"

namespace script {
	struct jit_layout {
		int32_t steps = 0;
		int32_t step_limit = 0;
		int32_t memory = 0;
		int32_t bytes = 0;
		int32_t items = 0;
		int32_t used = 0;
		int32_t room = 0;
		int32_t last = 0;
		int32_t base = 0;
		int32_t pc = 0;
		int32_t type = 0;
		int32_t flag = 0;
		int32_t whole = 0;
		int32_t real = 0;
		int32_t ref = 0;
	};

	int32_t jit_offset ( const void* whole, const void* part );

	void jit_measure ( machine& m, jit_layout& out );

	bool jit_walk ( const proto& code, base::list < int32_t >& starts );

	void jit_type_check ( jit_buffer& out, const jit_layout& at, jit_reg where, kind wanted, jit_when leave_when, int32_t target );

	void jit_type_store ( jit_buffer& out, const jit_layout& at, jit_reg where, kind made );

	void jit_step_check ( jit_buffer& out, const jit_layout& at, int32_t pc );

	void jit_top ( jit_buffer& out, const jit_layout& at, jit_reg into, int32_t below );

	void jit_room_check ( jit_buffer& out, const jit_layout& at, int32_t pc );

	void jit_push_from ( jit_buffer& out, const jit_layout& at, jit_reg from );

	bool jit_binary ( jit_buffer& out, const jit_layout& at, style dialect, op how, int32_t pc );

	bool jit_instruction ( jit_buffer& out, const jit_layout& at, const proto& code, style dialect, int32_t pc );

	bool jit_compile ( machine& m, int32_t proto_index, jit_code& out );
}