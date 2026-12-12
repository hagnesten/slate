#pragma once

#include "base/list/list.h"
#include "base/text/text.h"

namespace anim {
	enum class token_kind : int32_t {
		END,
		NUMBER,
		STRING,
		NAME,
		MARK
	};

	struct token {
		token_kind kind = token_kind::END;
		double number = 0.0;
		base::text text;
		int32_t at = 0;
		bool starts_line = false;
	};

	bool lex_letter ( char c );

	bool lex ( const char* source, base::list < token >& out, base::text& error );
}