#pragma once

#include "base/list/list.h"

namespace base {
	struct unicode_decomposition {
		uint32_t code = 0;
		uint16_t offset = 0;
		uint8_t count = 0;
		uint8_t tag = 0;
	};

	struct unicode_composite {
		uint32_t first = 0;
		uint32_t second = 0;
		uint32_t made = 0;
	};

	struct unicode_numeric {
		uint32_t code = 0;
		double value = 0;
		bool present = true;
	};

	struct unicode_digit {
		uint32_t code = 0;
		int32_t value = 0;
	};

	struct unicode_change {
		uint32_t code = 0;
		int32_t value = 0;
	};

	constexpr int32_t unicode_bidi_class_count = 24;

	constexpr int32_t unicode_bidi_runs = 2300;

	constexpr int32_t unicode_width_class_count = 6;

	constexpr int32_t unicode_width_runs = 600;

	constexpr int32_t unicode_mark_runs = 590;

	constexpr int32_t unicode_mirrored_size = 228;

	constexpr int32_t unicode_decomposition_count = 5913;

	constexpr int32_t unicode_decomposition_pool_size = 8739;

	constexpr int32_t unicode_decomposition_tag_count = 17;

	constexpr int32_t unicode_composite_count = 961;

	constexpr int32_t unicode_numeric_count = 2002;

	constexpr int32_t unicode_digit_count = 128;

	constexpr int32_t unicode_old_gone_size = 1292;

	constexpr int32_t unicode_old_category_count = 185;

	constexpr int32_t unicode_old_bidi_count = 340;

	constexpr int32_t unicode_old_width_count = 24;

	constexpr int32_t unicode_old_mirrored_count = 21;

	constexpr int32_t unicode_old_decimal_count = 29;

	constexpr int32_t unicode_old_numeric_count = 56;

	constexpr int32_t unicode_old_fix_count = 5;

	extern const char* const unicode_bidi_classes [ unicode_bidi_class_count ];

	extern const uint32_t unicode_bidi_starts [ unicode_bidi_runs ];

	extern const uint8_t unicode_bidi_kinds [ unicode_bidi_runs ];

	extern const char* const unicode_width_classes [ unicode_width_class_count ];

	extern const uint32_t unicode_width_starts [ unicode_width_runs ];

	extern const uint8_t unicode_width_kinds [ unicode_width_runs ];

	extern const uint32_t unicode_mark_starts [ unicode_mark_runs ];

	extern const uint8_t unicode_mark_kinds [ unicode_mark_runs ];

	extern const uint32_t unicode_mirrored_ranges [ unicode_mirrored_size ];

	extern const char* const unicode_decomposition_tags [ unicode_decomposition_tag_count ];

	extern const unicode_decomposition unicode_decompositions [ unicode_decomposition_count ];

	extern const uint32_t unicode_decomposition_pool [ unicode_decomposition_pool_size ];

	extern const unicode_composite unicode_composites [ unicode_composite_count ];

	extern const unicode_numeric unicode_numerics [ unicode_numeric_count ];

	extern const unicode_digit unicode_digits [ unicode_digit_count ];

	extern const uint32_t unicode_old_gone [ unicode_old_gone_size ];

	extern const unicode_change unicode_old_categories [ unicode_old_category_count ];

	extern const unicode_change unicode_old_bidis [ unicode_old_bidi_count ];

	extern const unicode_change unicode_old_widths [ unicode_old_width_count ];

	extern const unicode_change unicode_old_mirrors [ unicode_old_mirrored_count ];

	extern const unicode_change unicode_old_decimals [ unicode_old_decimal_count ];

	extern const unicode_numeric unicode_old_numerics [ unicode_old_numeric_count ];

	extern const unicode_change unicode_old_fixes [ unicode_old_fix_count ];
}