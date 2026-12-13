#pragma once

#include "base/text/text.h"
#include "base/writer/writer.h"

namespace output {
	struct preset_kind {
		const char* key = "";
		const char* title = "";
		const char* format = "";
		const char* codec = "";
		const char* ending = "";
		const char* grade = "";
	};

	struct preset_state {
		int32_t kind = 0;
		int32_t quality = 90;
		int32_t scale = 100;
		int32_t space = 0;
		base::text folder;
	};

	extern preset_state preset_now;

	constexpr int32_t preset_count = 14;

	extern const preset_kind preset_kinds [ preset_count ];

	int32_t preset_find ( const char* key );

	void preset_path ( const char* folder, const char* name, int32_t kind, base::writer& out );

	void preset_reset ( );
}