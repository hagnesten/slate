#pragma once

#include "base/list/list.h"
#include "base/writer/writer.h"
#include "base/unicode_data_tables/unicode_data_tables.h"

namespace base {
	int32_t unicode_run_index ( const uint32_t* starts, int32_t count, uint32_t code );

	int32_t unicode_change_find ( const unicode_change* table, int32_t count, uint32_t code );

	bool unicode_old_missing ( uint32_t code );

	const char* unicode_bidirectional ( uint32_t code, bool old );

	const char* unicode_east_asian_width ( uint32_t code, bool old );

	int32_t unicode_combining ( uint32_t code );

	bool unicode_mirrored ( uint32_t code, bool old );

	int32_t unicode_decomposition_find ( uint32_t code );

	void unicode_decomposition_text ( uint32_t code, writer& out );

	void unicode_decompose ( uint32_t code, bool compat, bool old, list < uint32_t >& out );

	uint32_t unicode_compose ( uint32_t first, uint32_t second );

	void unicode_normalize_codes ( const list < uint32_t >& codes, bool compose, bool compat, bool old, list < uint32_t >& out );

	bool unicode_numeric_value ( uint32_t code, bool old, double& out );

	int32_t unicode_decimal_value ( uint32_t code, bool old );

	int32_t unicode_digit_value ( uint32_t code );
}