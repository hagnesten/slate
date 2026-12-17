#pragma once

#include "base/types/types.h"

namespace base {
	int32_t length ( const char* text );

	bool equal ( const char* a, const char* b );

	char lower ( char letter );

	char upper ( char letter );

	bool equal_loose ( const char* a, const char* b );

	bool equal_words ( const char* a, const char* b );

	bool starts ( const char* text, const char* head );

	bool ends ( const char* text, const char* tail );

	bool ends_loose ( const char* text, const char* tail );

	int32_t find ( const char* text, const char* part );

	int32_t find_loose ( const char* text, const char* part );

	bool parse_number ( const char* text, double& out );

	bool parse_whole ( const char* text, int64_t& out );

	bool parse_whole_checked ( const char* text, int64_t& out );

	const char* skip_blank ( const char* text );

	int32_t next_code ( const char* text, uint32_t& code );

	int32_t put_code ( uint32_t code, char* out );

	int32_t widen ( const char* text, wchar_t* out, int32_t room );

	int32_t narrow ( const wchar_t* text, char* out, int32_t room );

	int32_t suggestion_cost ( char a, char b );

	int32_t suggestion_distance ( const char* a, const char* b, int32_t limit );

	int32_t suggestion_limit ( const char* a, const char* b );
}