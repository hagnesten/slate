#pragma once

#include "draw/path/path.h"
#include "media/fonts/truetype/truetype.h"
#include "base/writer/writer.h"

namespace comp {
	struct letters_style {
		float size = 72.0f;
		float tracking = 0.0f;
		float leading = 120.0f;
		int32_t align = 1;
		bool bold = false;
		bool underline = false;
		const char* font = nullptr;
		const char* font_style = nullptr;
		bool lively = false;
		float range_start = 0.0f;
		float range_end = 100.0f;
		float range_soft = 0.0f;
		float shift_x = 0.0f;
		float shift_y = 0.0f;
		float grow = 100.0f;
		float turn = 0.0f;
		int32_t unit = 0;
		float box_width = 0.0f;
		float box_height = 0.0f;
		float indent_left = 0.0f;
		float indent_right = 0.0f;
		float indent_first = 0.0f;
		float space_before = 0.0f;
		float space_after = 0.0f;
	};

	constexpr int32_t letters_align_count = 7;

	extern const char* const letters_align_names [ letters_align_count ];

	int32_t letters_align_find ( const char* name );

	float letters_line_room ( const letters_style& style, bool first );

	int32_t letters_count ( const char* words );

	float letters_weight ( const letters_style& style, int32_t index, int32_t count );

	const media::font_face* letters_face ( const letters_style& style );

	bool letters_system_family ( base::writer& out );

	float letters_line_width ( const media::font_face& face, const char* words, int32_t size, const letters_style& style );

	int32_t letters_units ( const char* words, int32_t unit );

	void letters_wrap ( const media::font_face& face, const char* words, const letters_style& style, base::writer& out, base::list < bool >& ends );

	void letters_outline ( const char* words, const letters_style& style, draw::outline& out, base::list < int32_t >* ends = nullptr, base::list < float >* weights = nullptr );

	float letters_width ( const char* words, const letters_style& style );
}