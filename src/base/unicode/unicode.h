#pragma once

#include "base/list/list.h"
#include "base/writer/writer.h"
#include "base/unicode_tables/unicode_tables.h"

namespace base {
	enum class unicode_property : int32_t {
		LOWERCASE,
		UPPERCASE,
		CASED,
		IGNORABLE,
		SPACE,
		DIGIT,
		NUMERIC,
		PRINTABLE,
		ID_START,
		ID_CONTINUE
	};

	int32_t unicode_category ( uint32_t code );

	uint32_t unicode_category_mask ( const char* name );

	bool unicode_category_in ( uint32_t code, uint32_t mask );

	void unicode_category_ranges ( uint32_t mask, list < uint32_t >& out );

	bool unicode_set_has ( const uint32_t* ranges, int32_t size, uint32_t code );

	bool unicode_is ( unicode_property which, uint32_t code );

	int32_t unicode_decimal ( uint32_t code );

	uint32_t unicode_case_map ( const unicode_case_run* table, int32_t count, uint32_t code );

	uint32_t unicode_case ( uint32_t code, bool upper );

	uint32_t unicode_title ( uint32_t code );

	int32_t unicode_full_case ( uint32_t code, int32_t how, uint32_t* out );

	bool unicode_split ( uint32_t code, uint32_t& base_code, uint32_t& mark );

	bool unicode_wide_form ( uint32_t code, writer& out );

	int32_t unicode_mark_order ( uint32_t code );

	void unicode_normalize ( const char* text, int32_t size, bool compose, bool compat, writer& out );

	int32_t unicode_collate ( const char* a, int32_t a_size, const char* b, int32_t b_size );

	bool unicode_ranges ( const char* name, list < uint32_t >& out );

	void unicode_add ( list < uint32_t >& out, const uint32_t* pairs, int32_t count );

	bool unicode_in ( const list < uint32_t >& ranges, uint32_t code );
}