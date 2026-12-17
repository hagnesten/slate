#pragma once

#include "anim/expressions/engine/engine.h"
#include "script/ast/ast.h"

namespace anim {
	struct rewrite_names {
		base::list < base::text > declared;
		base::list < base::text > assigned;
	};

	bool rewrite_has ( const base::list < base::text >& names, const char* name );

	void rewrite_add ( base::list < base::text >& names, const char* name );

	void rewrite_targets ( const script::tree& source, int32_t at, base::list < base::text >& out );

	void rewrite_collect ( const script::tree& source, int32_t at, rewrite_names& out );

	int32_t rewrite_name ( script::tree& source, const char* name, int32_t near );

	int32_t rewrite_copy ( script::tree& source, int32_t at );

	bool rewrite_simple ( const script::tree& source, int32_t at );

	bool rewrite_number ( const script::tree& source, int32_t at );

	bool rewrite_step ( const script::tree& source, int32_t at );

	const char* rewrite_math_name ( script::op how );

	void rewrite_call ( script::tree& source, int32_t at, const char* callee, int32_t first, int32_t second );

	void rewrite_walk ( script::tree& source, int32_t at, const rewrite_names& names, bool binding );

	void rewrite_expression ( script::tree& source );
}