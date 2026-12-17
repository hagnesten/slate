#pragma once

#include "base/list/list.h"

namespace base {
	struct unicode_case_run {
		uint32_t first = 0;
		uint32_t last = 0;
		int32_t delta = 0;
		uint32_t stride = 1;
	};

	struct unicode_special {
		uint32_t code = 0;
		int32_t how = 0;
		int32_t count = 0;
		uint32_t made [ 3 ] = { 0, 0, 0 };
	};

	constexpr int32_t unicode_category_runs = 4099;

	constexpr int32_t unicode_lower_runs = 187;

	constexpr int32_t unicode_upper_runs = 205;

	constexpr int32_t unicode_title_runs = 201;

	constexpr int32_t unicode_special_count = 448;

	constexpr int32_t unicode_zero_count = 76;

	constexpr int32_t unicode_lowercase_size = 1350;

	constexpr int32_t unicode_uppercase_size = 1312;

	constexpr int32_t unicode_cased_size = 318;

	constexpr int32_t unicode_ignorable_size = 904;

	constexpr int32_t unicode_space_size = 20;

	constexpr int32_t unicode_digit_size = 180;

	constexpr int32_t unicode_numeric_size = 452;

	constexpr int32_t unicode_printable_size = 1472;

	constexpr int32_t unicode_id_start_size = 1370;

	constexpr int32_t unicode_id_continue_size = 1600;

	extern const char* const unicode_category_names [ 30 ];

	extern const uint32_t unicode_category_starts [ unicode_category_runs ];

	extern const uint8_t unicode_category_kinds [ unicode_category_runs ];

	extern const unicode_case_run unicode_lower_table [ unicode_lower_runs ];

	extern const unicode_case_run unicode_upper_table [ unicode_upper_runs ];

	extern const unicode_case_run unicode_title_table [ unicode_title_runs ];

	extern const unicode_special unicode_specials [ unicode_special_count ];

	extern const uint32_t unicode_zeros [ unicode_zero_count ];

	extern const uint32_t unicode_lowercase_ranges [ unicode_lowercase_size ];

	extern const uint32_t unicode_uppercase_ranges [ unicode_uppercase_size ];

	extern const uint32_t unicode_cased_ranges [ unicode_cased_size ];

	extern const uint32_t unicode_ignorable_ranges [ unicode_ignorable_size ];

	extern const uint32_t unicode_space_ranges [ unicode_space_size ];

	extern const uint32_t unicode_digit_ranges [ unicode_digit_size ];

	extern const uint32_t unicode_numeric_ranges [ unicode_numeric_size ];

	extern const uint32_t unicode_printable_ranges [ unicode_printable_size ];

	extern const uint32_t unicode_id_start_ranges [ unicode_id_start_size ];

	extern const uint32_t unicode_id_continue_ranges [ unicode_id_continue_size ];
}