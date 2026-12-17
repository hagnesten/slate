#pragma once

#include "script/py_builtins/py_builtins.h"

namespace script {
	struct py_struct_item {
		char code = 0;
		int64_t count = 1;
		int32_t size = 1;
		int32_t align = 1;
	};

	struct py_struct_layout {
		bool little = true;
		bool native = true;
		base::list < py_struct_item > items;
		int64_t size = 0;
		int64_t wanted = 0;
	};

	bool py_struct_parse ( const char* text, int32_t length, py_struct_layout& out, const char*& problem );

	bool py_struct_fail ( machine& m, const char* message, value& out );

	void py_struct_put ( base::list < char >& out, int64_t at, uint64_t bits, int32_t size, bool little );

	uint64_t py_struct_get ( const char* data, int64_t at, int32_t size, bool little );

	uint16_t py_half_from ( double value, bool& overflow );

	double py_half_to ( uint16_t bits );

	bool py_struct_pack ( machine& m, const py_struct_layout& layout, const value& args, base::list < char >& out, value& failure );

	bool py_struct_unpack ( machine& m, const py_struct_layout& layout, const char* data, value& out );

	bool py_struct_call ( machine& m, py_args& given, value& out );
}