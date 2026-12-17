#pragma once

#include "base/regex/regex.h"
#include "base/writer/writer.h"

namespace script {
	constexpr int32_t py_re_ignorecase = 2;

	constexpr int32_t py_re_locale = 4;

	constexpr int32_t py_re_multiline = 8;

	constexpr int32_t py_re_dotall = 16;

	constexpr int32_t py_re_unicode = 32;

	constexpr int32_t py_re_verbose = 64;

	constexpr int32_t py_re_debug = 128;

	constexpr int32_t py_re_ascii = 256;

	constexpr int32_t py_re_type_flags = py_re_ascii | py_re_locale | py_re_unicode;

	constexpr int64_t py_re_widest = 1ll << 62;

	constexpr int64_t py_re_most_repeat = 4294967295ll;

	constexpr int64_t py_re_most_groups = 2147483647ll;

	constexpr int32_t py_re_count_cap = 2147483646;

	enum class py_re_problem : int32_t {
		NONE,
		PATTERN,
		INDEX,
		OVERFLOW,
		VALUE
	};

	struct py_re_source {
		const char* text = nullptr;
		int32_t size = 0;
		int32_t at = 0;
		bool bytes = false;
		int32_t flags = 0;
		base::regex_parser tree;
		base::list < int64_t > low;
		base::list < int64_t > high;
		base::list < int32_t > refs;
		base::list < int32_t > ref_places;
		base::list < int32_t > behinds;
		int32_t behind_groups = -1;
		base::writer message;
		int64_t place = -1;
		py_re_problem problem = py_re_problem::NONE;
	};

	int64_t py_re_place ( const py_re_source& s, int32_t byte );

	bool py_re_fail ( py_re_source& s, int32_t byte, const char* message );

	bool py_re_fail_with ( py_re_source& s, int64_t place, base::writer& message );

	bool py_re_problem_at ( py_re_source& s, py_re_problem kind, const char* message );

	uint32_t py_re_code ( const py_re_source& s, int32_t at, int32_t& size );

	int32_t py_re_token ( const py_re_source& s, int32_t at );

	bool py_re_bad_end ( py_re_source& s );

	int32_t py_re_flag_value ( uint32_t letter );

	void py_re_quote_name ( const py_re_source& s, int32_t from, int32_t to, base::writer& out );

	bool py_re_take ( py_re_source& s, char letter );

	bool py_re_next_is ( const py_re_source& s, char letter );

	bool py_re_digit ( const py_re_source& s, int32_t at, int32_t base_of );

	int32_t py_re_mode ( const py_re_source& s, int32_t add, int32_t del );

	bool py_re_letter ( uint32_t code );

	void py_re_category ( char letter, bool ascii, base::regex_class& into );

	void py_re_word_ranges ( base::regex_class& into );

	int32_t py_re_char ( py_re_source& s, uint32_t code, int32_t mode );

	int32_t py_re_category_node ( py_re_source& s, char letter, int32_t mode );

	bool py_re_until ( py_re_source& s, char terminator, const char* what, int32_t& from, int32_t& to );

	bool py_re_check_name ( py_re_source& s, int32_t from, int32_t to );

	int32_t py_re_find_name ( const py_re_source& s, const char* name, int32_t size );

	bool py_re_closed ( const py_re_source& s, int32_t group );

	bool py_re_behind_check ( py_re_source& s, int32_t group );

	bool py_re_hex ( py_re_source& s, int32_t start, int32_t digits, uint32_t& out );

	bool py_re_named_code ( py_re_source& s, int32_t start, uint32_t& out );

	int32_t py_re_escape ( py_re_source& s, int32_t add, int32_t del );

	bool py_re_set_escape ( py_re_source& s, uint32_t& code, char& category );

	int32_t py_re_set ( py_re_source& s, int32_t add, int32_t del );

	bool py_re_repeat ( py_re_source& s, int32_t concat, int32_t mode );

	bool py_re_flags ( py_re_source& s, int32_t letter_at, int32_t& add, int32_t& del, bool& global );

	int32_t py_re_group ( py_re_source& s, int32_t add, int32_t del, bool& verbose, int32_t nested, bool first, int32_t concat );

	int32_t py_re_items ( py_re_source& s, int32_t add, int32_t del, bool verbose, int32_t nested, bool first );

	int32_t py_re_branches ( py_re_source& s, int32_t add, int32_t del, bool verbose, int32_t nested );

	void py_re_width ( const py_re_source& s, int32_t node, int64_t& low, int64_t& high );

	bool py_re_compile ( const char* pattern, int32_t size, bool bytes, int32_t flags, py_re_source& s, base::regex& out, int32_t& final_flags );
}