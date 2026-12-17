#pragma once

#include "comp/composition/composition.h"
#include "draw/surface/surface.h"

namespace workbench {
	enum class timeline_line_kind {
		LAYER,
		GROUP,
		PROPERTY
	};

	constexpr int32_t timeline_group_transform = 0;

	constexpr int32_t timeline_group_contents = 1;

	constexpr int32_t timeline_group_audio = 2;

	constexpr int32_t timeline_group_masks = 3;

	constexpr int32_t timeline_group_effects = 4;

	constexpr int32_t timeline_group_mask = 5;

	constexpr int32_t timeline_group_effect = 6;

	constexpr float timeline_indent = 14.0f;

	constexpr float timeline_value_width = 58.0f;

	struct timeline_line {
		timeline_line_kind kind = timeline_line_kind::LAYER;
		int32_t layer = 0;
		int32_t group = 0;
		int32_t item = -1;
		int32_t property = -1;
		int32_t depth = 0;
	};

	uint64_t timeline_line_key ( const comp::layer& on, int32_t group, int32_t item );

	bool timeline_twirled ( uint64_t key );

	void timeline_twirl ( uint64_t key, bool open );

	int32_t timeline_property_group ( const comp::layer& on, const comp::property& which );

	const char* timeline_group_title ( const comp::layer& on, int32_t group, int32_t item );

	const comp::property* timeline_line_property ( const comp::layer& on, const timeline_line& line );

	void timeline_lines_build ( const comp::composition& in, base::list < timeline_line >& out );

	void timeline_lines_only ( const comp::layer& on, int32_t index, base::list < timeline_line >& out );

	bool timeline_reveal ( comp::composition& in, const char* what, base::writer& error );

	void timeline_line_args ( const comp::layer& on, const timeline_line& line, base::json& args );

	void timeline_property_title ( const char* name, base::writer& out );

	void timeline_value_text ( const comp::composition& in, const comp::layer& on, const comp::property& which, double time, int32_t part, base::writer& out );

	void timeline_group_row ( comp::composition& in, const timeline_line& line, draw::rect names, draw::rect lane );

	void timeline_property_row ( comp::composition& in, const timeline_line& line, draw::rect names, draw::rect lane, float pixels_per_second );

	void timeline_express_path ( const timeline_line& line, const comp::property& which, base::writer& out );

	void timeline_express_reference ( const comp::layer& on, const timeline_line& line, const comp::property& which, base::writer& out );

	bool timeline_express_link ( comp::composition& in, uint64_t layer, const char* property, const char* reference );

	void timeline_express_finish ( comp::composition& in );

	void timeline_stopwatch ( comp::composition& in, const timeline_line& line, const comp::property& which );

	void timeline_key_step ( comp::composition& in, const comp::property& which, int32_t way );

	void timeline_key_toggle ( comp::composition& in, const timeline_line& line, const comp::property& which );

	void timeline_value_scrub ( comp::composition& in, const timeline_line& line, const comp::property& which, int32_t part, float moved );
}