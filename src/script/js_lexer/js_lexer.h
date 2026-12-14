#pragma once

#include "script/ssc_lexer/ssc_lexer.h"

namespace script {
	constexpr int32_t js_mark_count = 59;

	extern const char* const js_marks [ js_mark_count ];

	bool js_name_letter ( char one );

	bool js_read_template ( lexer& from, token& out, base::writer& error );

	bool js_read_number ( lexer& from, token& out, base::writer& error );

	bool js_regex_allowed ( const base::list < token >& out );

	bool js_read_regex ( lexer& from, token& out, base::writer& error );

	bool js_tokens ( const char* source, base::list < token >& out, base::writer& error );
}