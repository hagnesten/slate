#pragma once

#include "script/py_builtins/py_builtins.h"

namespace script {
	struct py_re_cursor {
		const char* text = nullptr;
		int32_t size = 0;
		int32_t byte = 0;
		int64_t point = 0;
		bool plain = true;
	};

	struct py_re_subject {
		const char* text = nullptr;
		int32_t size = 0;
		bool bytes = false;
		py_re_cursor cursor;
		int32_t start = 0;
		int32_t end = 0;
		int64_t first = 0;
		int64_t last = 0;
	};

	void py_re_cursor_at ( py_re_cursor& at, const char* text, int32_t size, bool bytes );

	int64_t py_re_point_of ( py_re_cursor& at, int32_t byte );

	int32_t py_re_byte_of ( py_re_cursor& at, int64_t point );

	bool py_re_whole ( const value& one, int64_t& out );

	bool py_re_open ( machine& m, const value& one, int64_t pos, int64_t endpos, py_re_subject& out );

	value py_re_failure ( machine& m, int32_t kind, const char* message, int32_t size, int64_t place );

	int32_t py_re_lookup ( machine& m, const value& pattern, int64_t flags, value& failure );

	bool py_re_search ( machine& m, const base::regex& re, py_re_subject& subject, int32_t from, const base::regex_options& how, base::list < int32_t >& slots, int32_t& last, bool& found );

	value py_re_piece ( machine& m, const py_re_subject& subject, int32_t from, int32_t to );

	value py_re_spans ( machine& m, py_re_subject& subject, const base::list < int32_t >& slots, int32_t last );

	bool py_re_template ( machine& m, const base::regex& re, const value& source, value& out );

	void py_re_expand ( const value& parts, const py_re_subject& subject, const base::list < int32_t >& slots, base::writer& out );

	value py_re_finish ( machine& m, const py_re_subject& subject, base::writer& out );

	bool py_re_collect ( machine& m, const base::regex& re, py_re_subject& subject, int64_t limit, base::list < base::list < int32_t > >& found, base::list < int32_t >& lasts );

	bool py_regex_call ( machine& m, py_args& given, value& out );
}