#pragma once

#include "base/json/json.h"

namespace studio {
	constexpr int32_t viewer_resolution_count = 5;

	extern const char* const viewer_resolution_names [ viewer_resolution_count ];

	void viewer_report ( base::json& result );

	bool viewer_set ( const base::json& args, base::json& result, base::writer& error );

	bool viewer_guide ( const base::json& args, base::json& result, base::writer& error );

	bool viewer_snapshot ( const base::json& args, base::json& result, base::writer& error );

	bool viewer_snapshot_show ( const base::json& args, base::json& result, base::writer& error );

	bool viewer_rulers ( const base::json& args, base::json& result, base::writer& error );

	bool viewer_view3d ( const base::json& args, base::json& result, base::writer& error );

	bool viewer_tool ( const base::json& args, base::json& result, base::writer& error );

	bool viewer_tool_key ( const base::json& args, base::json& result, base::writer& error );

	bool viewer_tool_select ( const base::json& args, base::json& result, base::writer& error );

	bool viewer_tool_pen ( const base::json& args, base::json& result, base::writer& error );

	bool viewer_layout ( const base::json& args, base::json& result, base::writer& error );

	bool viewer_front ( const base::json& args, base::json& result, base::writer& error );

	bool viewer_custom ( const base::json& args, base::json& result, base::writer& error );

	bool viewer_camera ( const base::json& args, base::json& result, base::writer& error );

	void viewer_actions_add ( );
}