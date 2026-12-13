#pragma once

#include "media/fonts/truetype/truetype.h"
#include "base/text/text.h"

namespace media {
	constexpr int32_t library_slots = 12;

	constexpr int32_t library_depth = 4;

	constexpr int32_t library_most = 4000;

	struct font_entry {
		base::text family;
		base::text style;
		base::text path;
		int32_t index = 0;
		int32_t weight = 400;
		bool italic = false;
	};

	struct font_slot {
		font_face face;
		base::text path;
		int32_t index = -1;
		int64_t used = 0;
	};

	struct library_state {
		base::list < font_entry > entries;
		font_slot slots [ library_slots ];
		int64_t clock = 0;
		bool scanned = false;
	};

	extern library_state library_now;

	bool library_describe ( const char* path, int32_t index, int32_t& faces, font_entry& out );

	void library_add_file ( const char* path );

	void library_scan_folder ( const char* path, int32_t depth );

	void library_scan ( );

	const font_entry* library_find ( const char* family, const char* style );

	const font_face* library_face ( const char* family, const char* style );
}