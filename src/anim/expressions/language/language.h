#pragma once

#include "base/types/types.h"

namespace anim {
	struct language_item {
		const char* group = nullptr;
		const char* insert = nullptr;
		const char* example = nullptr;
	};

	constexpr int32_t language_group_count = 25;

	constexpr int32_t language_item_count = 230;

	extern const char* const language_groups [ language_group_count ];

	extern const language_item language_items [ language_item_count ];

	int32_t language_group_find ( const char* name );

	int32_t language_item_find ( const char* group, const char* insert );
}