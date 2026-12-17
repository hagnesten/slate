#pragma once

#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"

namespace script {
	enum class token_kind : int32_t {
		END,
		NAME,
		INT,
		REAL,
		TEXT,
		MARK,
		NEWLINE,
		INDENT,
		DEDENT,
		FORMAT,
		REGEX
	};

	struct token {
		token_kind kind = token_kind::END;
		base::text text;
		int64_t whole = 0;
		double real = 0.0;
		int32_t line = 1;
		int32_t column = 1;
	};

	struct lexer {
		const char* source = nullptr;
		int32_t at = 0;
		int32_t line = 1;
		int32_t column = 1;
		bool loose = false;
	};

	constexpr int32_t mark_count = 34;

	extern const char* const marks [ mark_count ];

	char lexer_peek ( const lexer& from, int32_t ahead );

	void lexer_step ( lexer& from );

	bool lexer_blank ( lexer& from, base::writer& error );

	bool lexer_text ( lexer& from, token& out, base::writer& error );

	bool lexer_number ( lexer& from, token& out, base::writer& error );

	bool ssc_tokens ( const char* source, base::list < token >& out, base::writer& error );
}