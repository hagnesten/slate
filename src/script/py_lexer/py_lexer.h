#pragma once

#include "script/ssc_lexer/ssc_lexer.h"

namespace script {
	struct py_lexer {
		lexer at;
		base::list < int32_t > indents;
		base::list < token > opened;
		int32_t brackets = 0;
		bool line_start = true;
	};

	constexpr int32_t py_mark_count = 47;

	extern const char* const py_marks [ py_mark_count ];

	bool py_name_letter ( char one );

	bool py_string_start ( const py_lexer& from, int32_t& prefix, bool& raw, bool& format );

	void py_escape_error ( base::writer& error, const token& at, int32_t first, int32_t last, const char* why );

	void py_push_code ( uint32_t code, base::list < char >& out );

	bool py_read_string ( py_lexer& from, token& out, base::writer& error );

	bool py_read_number ( py_lexer& from, token& out, base::writer& error );

	bool py_indent ( py_lexer& from, base::list < token >& out, base::writer& error );

	bool py_tokens ( const char* source, base::list < token >& out, base::writer& error );
}