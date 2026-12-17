#pragma once

#include "script/value/value.h"

namespace script {
	bool js_wide ( const value& text );

	int32_t js_unit_count ( const value& text );

	int32_t js_units_in ( const char* text, int32_t size );

	int32_t js_unit_byte ( const char* text, int32_t size, int64_t unit );

	int32_t js_byte_unit ( const char* text, int32_t size, int32_t byte );

	int64_t js_unit_value ( const char* text, int32_t size, int64_t unit );

	void js_unit_slice ( const char* text, int32_t size, int64_t from, int64_t to, base::writer& out );

	int32_t js_code_size ( const char* text, int32_t size, int32_t byte );

	void js_put_unit ( uint32_t unit, base::writer& out );

	uint32_t js_case_code ( uint32_t code, bool upper );

	void js_case_text ( const char* text, int32_t size, bool upper, base::writer& out );

	bool js_space_code ( uint32_t code );

	void js_code_points ( heap& memory, const value& text, base::list < value >& out );
}