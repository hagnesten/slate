#pragma once

#include "base/writer/writer.h"
#include "base/unicode_name_tables/unicode_name_tables.h"

namespace base {
	void unicode_name_hex ( uint32_t code, int32_t minimum, writer& out );

	void unicode_name_hangul ( uint32_t code, writer& out );

	bool unicode_name ( uint32_t code, writer& out );

	bool unicode_name_same ( const char* a, const char* b, int32_t size );

	bool unicode_name_hangul_find ( const char* rest, int32_t size, uint32_t& code );

	int32_t unicode_name_find_word ( const char* word, int32_t size );

	int32_t unicode_lookup ( const char* name, int32_t size, bool aliases, bool sequences, uint32_t* out );
}