#pragma once

#include "plugins/plugin_host/plugin_host.h"
#include "media/video/avi/avi.h"

namespace plugins {
	struct movie_reading {
		const slate_movie_importer* importer = nullptr;
		const unsigned char* data = nullptr;
		long long size = 0;
		int step = 0;
		int width = 0;
		int height = 0;
		double rate = 0.0;
		int frames = 0;
		int index = 0;
		slate_image target;
		int answer = 0;
	};

	constexpr int32_t movie_frames_most = 1000000;

	void movie_reading_call ( void* user );

	bool movie_call ( int32_t plugin, int32_t part, movie_reading& job );

	bool movie_decode ( int32_t plugin, int32_t part, const uint8_t* data, int64_t size, int32_t index, int32_t width, int32_t height, media::picture& out );

	bool movie_try ( int32_t plugin, int32_t part, base::list < uint8_t >& file, media::film& into, bool& claimed );

	bool plugin_import_movie ( base::list < uint8_t >& file, media::film& into );

	bool plugin_movie_picture ( const media::film& from, int32_t index, media::picture& out );
}