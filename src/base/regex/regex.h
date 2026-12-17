#pragma once

#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"

namespace base {
	enum class regex_node_kind : int32_t {
		EMPTY,
		CHAR,
		ANY,
		CLASS,
		BEGIN,
		END,
		WORD_EDGE,
		NOT_WORD_EDGE,
		GROUP,
		CONCAT,
		ALTERNATE,
		REPEAT,
		BACKREF,
		NAMED_BACKREF,
		LOOK
	};

	enum class regex_op_kind : int32_t {
		CHAR,
		ANY,
		CLASS,
		BEGIN,
		END,
		WORD_EDGE,
		NOT_WORD_EDGE,
		SAVE,
		SPLIT,
		JUMP,
		PROGRESS,
		CHECK,
		BACKREF,
		LOOK,
		LOOK_END,
		MATCH
	};

	struct regex_node {
		regex_node_kind kind = regex_node_kind::EMPTY;
		uint32_t code = 0;
		int32_t index = -1;
		int32_t least = 0;
		int32_t most = -1;
		bool greedy = true;
		bool behind = false;
		bool negate = false;
		text name;
		list < int32_t > kids;
	};

	struct regex_class {
		list < uint32_t > ranges;
		bool negated = false;
	};

	struct regex_op {
		regex_op_kind kind = regex_op_kind::MATCH;
		int32_t a = 0;
		int32_t b = 0;
		bool behind = false;
		bool negate = false;
	};

	struct regex {
		list < regex_op > code;
		list < regex_class > classes;
		list < text > names;
		int32_t groups = 0;
		int32_t registers = 0;
		bool global = false;
		bool ignore_case = false;
		bool multiline = false;
		bool dot_all = false;
		bool sticky = false;
		bool unicode = false;
		bool indices = false;
	};

	struct regex_parser {
		const char* source = nullptr;
		int32_t at = 0;
		int32_t size = 0;
		list < regex_node > nodes;
		list < regex_class > classes;
		list < text > names;
		int32_t groups = 0;
		int32_t depth = 0;
		writer* error = nullptr;
		bool failed = false;
		bool unicode = false;
	};

	struct regex_frame {
		int32_t pc = 0;
		int32_t sp = 0;
		int32_t slot = -1;
		int32_t old = 0;
	};

	struct regex_run {
		const regex* re = nullptr;
		const char* text = nullptr;
		int32_t size = 0;
		int64_t budget = 0;
		bool exhausted = false;
	};

	constexpr int64_t regex_step_limit = 50000000;

	constexpr int32_t regex_repeat_limit = 1000;

	uint32_t regex_fold ( uint32_t code );

	uint32_t regex_unfold ( uint32_t code );

	bool regex_is_word ( uint32_t code );

	void regex_class_add ( regex_class& into, uint32_t low, uint32_t high );

	void regex_class_named ( regex_class& into, char letter );

	bool regex_class_has ( const regex_class& in, uint32_t code, bool ignore_case );

	bool regex_class_property ( regex_parser& p, regex_class& into );

	bool regex_fail ( regex_parser& p, const char* message );

	int32_t regex_node_add ( regex_parser& p, regex_node_kind kind );

	uint32_t regex_peek ( const regex_parser& p, int32_t& size );

	bool regex_hex ( regex_parser& p, int32_t digits, uint32_t& out );

	bool regex_escape_code ( regex_parser& p, uint32_t& out, bool in_class );

	int32_t regex_parse_class ( regex_parser& p );

	int32_t regex_parse_atom ( regex_parser& p );

	bool regex_parse_count ( regex_parser& p, int32_t& least, int32_t& most );

	int32_t regex_parse_repeat ( regex_parser& p );

	int32_t regex_parse_concat ( regex_parser& p );

	int32_t regex_parse_alternate ( regex_parser& p );

	bool regex_emit ( regex& out, const regex_parser& p, int32_t node, writer& error );

	bool regex_compile ( const char* pattern, const char* flags, regex& out, writer& error );

	uint32_t regex_code_at ( const regex_run& r, int32_t sp, int32_t& size );

	uint32_t regex_code_before ( const regex_run& r, int32_t sp );

	bool regex_backref ( const regex_run& r, int32_t from, int32_t to, int32_t& sp );

	bool regex_match_at ( regex_run& r, int32_t pc, int32_t sp, list < int32_t >& slots, int32_t target );

	bool regex_exec ( const regex& re, const char* text, int32_t size, int32_t start, list < int32_t >& slots, bool& exhausted );
}