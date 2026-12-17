#pragma once

#include "script/js_builtins/js_builtins.h"
#include "base/regex/regex.h"

namespace script {
	constexpr int32_t js_role_regexp = 12;

	bool js_is_regexp ( const value& one );

	const char* js_regexp_source ( const value& re );

	const char* js_regexp_flags ( const value& re );

	bool js_regexp_make ( machine& m, const value& pattern, const value& flags, value& out );

	bool js_regexp_compile ( machine& m, const value& re, base::regex& out );

	void js_regexp_write ( const value& re, base::writer& out );

	bool js_regexp_property ( machine& m, const value& re, const char* name, value& out );

	int64_t js_regexp_last ( machine& m, const value& re, const char* text, int32_t size );

	void js_regexp_set_last ( machine& m, const value& re, int64_t place, const char* text, int32_t size );

	int32_t js_regexp_next ( const char* text, int32_t size, int32_t at );

	bool js_regexp_search ( machine& m, const base::regex& re, const char* text, int32_t size, int32_t start, base::list < int32_t >& slots, bool& found );

	value js_match_array ( machine& m, const base::regex& re, const value& input, const base::list < int32_t >& slots );

	bool js_regexp_exec ( machine& m, const value& re, const value& subject, value& out );

	void js_replacement ( machine& m, const char* swap, int32_t swap_size, const base::regex& re, const char* text, int32_t size, const base::list < int32_t >& slots, base::writer& out );

	bool js_replace_one ( machine& m, const base::regex& re, const value& subject, const base::list < int32_t >& slots, const value& swap, base::writer& out );

	bool js_regexp_replace ( machine& m, const value& re, const value& subject, const value& swap, bool all, value& out );

	bool js_regexp_split ( machine& m, const value& re, const value& subject, const value& limit, value& out );

	bool js_regexp_call ( machine& m, js which, value* args, int32_t count, value& out );
}