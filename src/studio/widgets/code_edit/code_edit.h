#pragma once

#include "draw/surface/surface.h"
#include "base/list/list.h"
#include "base/writer/writer.h"

namespace studio {
	enum class code_paint : int32_t {
		PLAIN,
		WORD,
		TEXT,
		NUMBER,
		NOTE
	};

	struct code_step {
		base::list < char > chars;
		int32_t caret = 0;
	};

	struct code_text {
		base::list < char > chars;
		int32_t caret = 0;
		int32_t anchor = 0;
		int32_t goal = -1;
		float scroll = 0.0f;
		float across = 0.0f;
		int32_t marked = 0;
		int32_t language = 0;
		bool follow = false;
		bool breakable = false;
		int32_t paused = 0;
		int32_t toggled = 0;
		base::list < int32_t > breaks;
		base::list < code_step > undo;
		base::list < code_step > redo;
	};

	constexpr int32_t code_undo_most = 200;

	constexpr int32_t code_tab_width = 4;

	constexpr float code_row = 18.0f;

	const char* code_get ( code_text& from );

	void code_set ( code_text& into, const char* text );

	int32_t code_size ( const code_text& from );

	int32_t code_step_at ( const code_text& from, int32_t at, int32_t direction );

	int32_t code_line_start ( const code_text& from, int32_t at );

	int32_t code_line_end ( const code_text& from, int32_t at );

	int32_t code_line_of ( const code_text& from, int32_t at );

	int32_t code_line_count ( const code_text& from );

	int32_t code_line_place ( const code_text& from, int32_t line );

	int32_t code_column ( const code_text& from, int32_t at );

	int32_t code_at_column ( const code_text& from, int32_t start, int32_t column );

	void code_range ( const code_text& from, int32_t& low, int32_t& high );

	void code_remember ( code_text& into );

	void code_restore ( code_text& into, base::list < code_step >& from, base::list < code_step >& to );

	void code_replace ( code_text& into, const char* text, int32_t size );

	const char* code_indent_unit ( int32_t language );

	void code_indent_lines ( code_text& into, bool outward );

	bool code_word_letter ( char one );

	int32_t code_word_step ( const code_text& from, int32_t at, int32_t direction );

	bool code_keyword ( const char* word, int32_t size, int32_t language );

	void code_paint_line ( const char* line, int32_t size, int32_t language, bool& open_note, base::list < code_paint >& out );

	draw::color code_ink ( code_paint which );

	bool code_type ( code_text& into, int32_t page );

	bool code_breaks_at ( const code_text& text, int32_t line );

	void code_break_toggle ( code_text& text, int32_t line );

	bool code_edit ( uint64_t id, draw::rect area, code_text& text );
}