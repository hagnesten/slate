#pragma once

#include "comp/composition/composition.h"
#include "draw/surface/surface.h"

namespace workbench {
	constexpr float timeline_switch_width = 22.0f;

	constexpr int32_t timeline_switch_count = 8;

	constexpr float timeline_columns_width = 184.0f;

	constexpr float timeline_parent_width = 104.0f;

	constexpr float timeline_blend_width = 90.0f;

	constexpr float timeline_preserve_width = 22.0f;

	constexpr int32_t timeline_matte_count = 5;

	extern const char* const timeline_matte_names [ timeline_matte_count ];

	extern const char* const timeline_matte_modes [ timeline_matte_count ];

	extern const char* const timeline_switch_hints [ timeline_switch_count ];

	bool timeline_layer_flag ( const comp::layer& each, const char* key, bool value );

	bool timeline_layer_text ( const comp::layer& each, const char* key, const char* value );

	bool timeline_switch_on ( const comp::composition& in, const comp::layer& each, int32_t which );

	bool timeline_switch_allowed ( const comp::layer& each, int32_t which );

	void timeline_switch_flip ( const comp::composition& in, const comp::layer& each, int32_t which );

	void timeline_columns_header ( comp::composition& in, draw::rect area );

	void timeline_switches ( comp::composition& in, comp::layer& each, draw::rect area );

	int32_t timeline_matte_index ( const comp::composition& in, const comp::layer& each );

	void timeline_matte_pick ( comp::composition& in, comp::layer& each, int32_t which );

	void timeline_modes ( comp::composition& in, comp::layer& each, int32_t index, draw::rect area );

	void timeline_parent_pick ( comp::composition& in, comp::layer& each, uint64_t parent );

	void timeline_parent ( comp::composition& in, comp::layer& each, draw::rect area );

	void timeline_whip_finish ( comp::composition& in );
}