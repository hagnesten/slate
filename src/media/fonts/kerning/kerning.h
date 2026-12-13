#pragma once

#include "media/fonts/truetype/truetype.h"

namespace media {
	constexpr int32_t kerning_tables = 32;

	int32_t kerning_coverage ( const font_face& face, uint32_t at, int32_t glyph );

	int32_t kerning_class ( const font_face& face, uint32_t at, int32_t glyph );

	int32_t kerning_value_size ( uint32_t format );

	int32_t kerning_advance ( const font_face& face, uint32_t record, uint32_t format );

	void kerning_add_lookup ( font_face& face, uint32_t lookup );

	void kerning_read ( font_face& face );

	bool kerning_pair ( const font_face& face, uint32_t table, int32_t left, int32_t right, float& out );

	float font_kern ( const font_face& face, int32_t left, int32_t right );
}