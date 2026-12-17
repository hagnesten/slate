#pragma once

#include "script/value/value.h"

namespace script {
	bool py_text_plain ( const char* text, int32_t size );

	int32_t py_points ( const char* text, int32_t size );

	int32_t py_point_byte ( const char* text, int32_t size, int64_t index );

	int32_t py_byte_point ( const char* text, int32_t size, int32_t byte );

	int32_t py_point_length ( const char* text, int32_t size, int32_t byte );

	int32_t py_point_back ( const char* text, int32_t byte );

	bool py_text_holds ( const char* set, int32_t set_size, const char* piece, int32_t used );

	uint32_t py_point_at ( const char* text, int32_t size, int32_t byte );

	void py_point_put ( uint32_t code, base::writer& out );

	void py_points_of ( heap& memory, const char* text, int32_t size, base::list < value >& out );

	bool py_space ( uint32_t code );

	bool py_printable ( uint32_t code );

	void py_text_repr ( const char* text, int32_t size, base::writer& out );

	bool py_line_break ( uint32_t code );

	bool py_category ( uint32_t code, const char* name );

	void py_ascii_number ( const char* text, int32_t size, base::writer& out );

	uint32_t py_sigma ( const char* text, int32_t size, int32_t at );

	void py_case ( const char* text, int32_t size, int32_t how, base::writer& out );
}