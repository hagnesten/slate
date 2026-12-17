#pragma once

#include "base/list/list.h"
#include "base/writer/writer.h"

namespace base {
	uint32_t unicode_case ( uint32_t code, bool upper );

	bool unicode_split ( uint32_t code, uint32_t& base_code, uint32_t& mark );

	bool unicode_wide_form ( uint32_t code, writer& out );

	int32_t unicode_mark_order ( uint32_t code );

	void unicode_normalize ( const char* text, int32_t size, bool compose, bool compat, writer& out );

	int32_t unicode_collate ( const char* a, int32_t a_size, const char* b, int32_t b_size );

	bool unicode_ranges ( const char* name, list < uint32_t >& out );

	void unicode_add ( list < uint32_t >& out, const uint32_t* pairs, int32_t count );

	bool unicode_in ( const list < uint32_t >& ranges, uint32_t code );
}