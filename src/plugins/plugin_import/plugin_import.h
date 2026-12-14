#pragma once

#include "plugins/plugin_host/plugin_host.h"
#include "draw/canvas/canvas.h"

namespace plugins {
	struct plugin_reading {
		const slate_importer* importer = nullptr;
		const unsigned char* data = nullptr;
		long long size = 0;
		int step = 0;
		int width = 0;
		int height = 0;
		slate_image target;
		int answer = 0;
	};

	void plugin_reading_call ( void* user );

	bool plugin_import_still ( const uint8_t* data, int64_t size, draw::canvas& out );

	bool plugin_import_try ( int32_t plugin, int32_t part, const uint8_t* data, int64_t size, draw::canvas& out, bool& claimed );
}