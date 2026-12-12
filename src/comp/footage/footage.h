#pragma once

#include "draw/canvas/canvas.h"
#include "media/sound/clip/clip.h"
#include "base/text/text.h"
#include "base/json/json.h"

namespace comp {
	struct footage {
		uint64_t id = 0;
		base::text name;
		base::text path;
		draw::canvas pixels;
		media::sound audio;
		base::list < float > peaks;
		int32_t heard_rate = 0;
		int32_t heard_channels = 0;
		bool missing = false;
	};

	constexpr int32_t footage_rate = 48000;

	constexpr int32_t footage_peak_span = 256;

	float footage_peak ( const footage& from, double begin, double end );

	bool footage_load ( footage& into, const char* path );

	void footage_name ( const char* path, base::text& out );

	void footage_write ( const footage& from, base::json& out );

	void footage_read ( const base::json& from, footage& out );
}