#pragma once

#include "plugins/plugin_host/plugin_host.h"
#include "base/json/json.h"

namespace plugins {
	bool reload_table_parts ( const slate_plugin* table );

	bool reload_parts ( int32_t plugin );

	void reload_release ( int32_t plugin );

	void reload_sleep ( int32_t plugin );

	void reload_detach ( int32_t plugin );

	bool reload_begin ( int32_t plugin, plugin_opened& opened, base::writer& problem );

	bool reload_wake ( int32_t plugin, base::writer& problem );

	bool reload_changed ( int32_t plugin );

	bool reload_one ( int32_t plugin, base::writer& problem );

	int32_t reload_all ( bool every, base::json& reloaded, base::json& problems );

	void reload_close_all ( );
}