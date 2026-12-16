#pragma once

#include "draw/canvas/canvas.h"
#include "media/sound/clip/clip.h"
#include "media/video/mov/mov.h"
#include "media/video/mkv/mkv.h"
#include "media/color/cube/cube.h"
#include "media/models/gltf/gltf.h"
#include "base/text/text.h"
#include "base/json/json.h"
#include "base/writer/writer.h"

namespace comp {
	struct footage_scratch {
		media::picture image;
		base::list < uint8_t > file;
		bool quick = false;
		bool rough = false;
	};

	extern footage_scratch footage_scratch_now;

	struct footage_fill_job {
		const media::picture* from = nullptr;
		draw::canvas* out = nullptr;
		float decode [ 256 ] = { };
		float matrix [ 9 ] = { };
		bool moved = false;
	};

	struct footage {
		uint64_t id = 0;
		base::text name;
		base::text path;
		draw::canvas pixels;
		media::film film;
		media::lut look;
		media::sound audio;
		base::list < float > peaks;
		int32_t heard_rate = 0;
		int32_t heard_channels = 0;
		int32_t space = -1;
		int32_t working = 1;
		bool missing = false;
		media::film proxy;
		base::text proxy_path;
		int32_t proxy_size = 0;
		media::mesh_model model;
		int64_t stamp = 0;
		base::list < double > cuts;
		double cuts_sensitivity = -1.0;
		int64_t cuts_stamp = 0;
	};

	struct footage_shown {
		uint64_t id = 0;
		int32_t frame = -1;
		bool proxy = false;
		bool half = false;
		draw::canvas pixels;
	};

	constexpr int32_t footage_rate = 48000;

	constexpr int32_t footage_kept = 6;

	extern base::list < footage_shown > footage_cache_now;

	extern int32_t footage_cache_next;

	void footage_fill ( const media::picture& from, draw::canvas& out, int32_t space = -1 );

	void footage_fill_rows ( void* context, int32_t first, int32_t last );

	void footage_fill_half ( const media::picture& from, draw::canvas& out, int32_t space );

	void footage_half_rows ( void* context, int32_t first, int32_t last );

	bool footage_picture ( const footage& from, int32_t frame, media::picture& image, bool& rough );

	const draw::canvas* footage_half_frame ( const footage& from, double seconds );

	void footage_floats ( draw::canvas& pixels, int32_t space );

	int32_t footage_space_of ( const base::json& from );

	void footage_hear ( footage& into, const media::sound& read );

	double footage_length ( const footage& from );

	const draw::canvas& footage_frame ( const footage& from, double seconds );

	constexpr int32_t footage_peak_span = 256;

	float footage_peak ( const footage& from, double begin, double end );

	constexpr double footage_still_rate = 24.0;

	constexpr int32_t footage_still_most = 1000000;

	bool footage_still ( const uint8_t* data, int64_t size, draw::canvas& out, int32_t space = -1 );

	void footage_numbered ( const char* pattern, int32_t number, base::writer& out );

	bool footage_load_stills ( footage& into, const char* pattern );

	bool footage_load_layer ( footage& into, const char* path, int32_t split );

	bool footage_load ( footage& into, const char* path );

	bool footage_linked ( );

	int32_t footage_refresh ( );

	void footage_name ( const char* path, base::text& out );

	void footage_write ( const footage& from, base::json& out );

	void footage_read ( const base::json& from, footage& out );
}