#pragma once

#include "base/json/json.h"
#include "comp/composition/composition.h"

namespace studio {
	void preview_report ( base::json& result );

	void preview_size ( const comp::composition& open, int32_t& width, int32_t& height );

	bool preview_render ( const base::json& args, base::json& result, base::writer& error );

	bool preview_drop ( const base::json& args, base::json& result, base::writer& error );

	bool preview_cache ( const base::json& args, base::json& result, base::writer& error );

	bool viewer_region ( const base::json& args, base::json& result, base::writer& error );

	bool preview_proxies ( const base::json& args, base::json& result, base::writer& error );

	bool preview_drafts ( const base::json& args, base::json& result, base::writer& error );

	bool video_hardware ( const base::json& args, base::json& result, base::writer& error );

	bool footage_proxy ( const base::json& args, base::json& result, base::writer& error );

	void preview_actions_add ( );
}