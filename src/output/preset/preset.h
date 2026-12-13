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
		int32_t width = 0;
		int32_t height = 0;
		double rate = 0.0;
		int32_t fit = 0;
		base::text folder;
	};

	struct resolution_choice {
		const char* key = "";
		const char* title = "";
		int32_t width = 0;
		int32_t height = 0;
	};

	constexpr int32_t resolution_count = 7;

	extern const resolution_choice resolution_choices [ resolution_count ];

	constexpr int32_t rate_count = 8;

	extern const double rate_choices [ rate_count ];

	extern const char* const fit_names [ 3 ];

	int32_t resolution_find ( const char* key );

	int32_t resolution_index ( int32_t width, int32_t height );

	int32_t rate_index ( double rate );

	int32_t fit_find ( const char* name );

	extern preset_state preset_now;

	constexpr int32_t preset_count = 15;

	extern const preset_kind preset_kinds [ preset_count ];

	int32_t preset_find ( const char* key );

	void preset_path ( const char* folder, const char* name, int32_t kind, base::writer& out );

	void preset_reset ( );
}