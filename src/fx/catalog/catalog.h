#pragma once

#include "draw/canvas/canvas.h"
#include "draw/path/path.h"

namespace fx {
	constexpr int32_t param_room = 8;

	using fetch_type = bool ( * ) ( const void* from, double time, draw::canvas& out );

	using fetch_layer_type = bool ( * ) ( const void* from, int32_t index, double time, draw::canvas& out );

	using fetch_mask_type = bool ( * ) ( const void* from, int32_t index, double time, draw::outline& out );

	using fetch_sound_type = bool ( * ) ( const void* from, double start, double end, base::list < float >& out );

	using fetch_setting_type = bool ( * ) ( const void* from, int32_t setting, double time, float* out );

	using fetch_words_type = bool ( * ) ( const void* from, int32_t id, double time, char* out, int32_t room );

	struct context {
		double time = 0.0;
		uint32_t seed = 0;
		double rate = 24.0;
		double length = 0.0;
		fetch_type fetch = nullptr;
		fetch_layer_type fetch_layer = nullptr;
		fetch_mask_type fetch_mask = nullptr;
		fetch_sound_type fetch_sound = nullptr;
		const void* from = nullptr;
		fetch_type fetch_source = nullptr;
		fetch_setting_type fetch_setting = nullptr;
		fetch_words_type fetch_words = nullptr;
	};

	using apply_type = void ( * ) ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	constexpr int32_t prepare_room = 24;

	using prepare_type = void ( * ) ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	using round_type = bool ( * ) ( const draw::canvas& picture, const draw::canvas& now, const float values [ param_room ] [ 4 ], const context& when, int32_t round, float* extra, base::list < float >& table );

	struct param {
		const char* name = nullptr;
		int32_t size = 1;
		float start [ 4 ] = { };
		float low = 0.0f;
		float high = 0.0f;
		bool tint = false;
		bool pixels = false;
		const char* about = nullptr;
	};

	struct kind {
		const char* name = nullptr;
		const char* title = nullptr;
		const char* group = nullptr;
		const char* about = nullptr;
		apply_type apply = nullptr;
		const char* shade = nullptr;
		prepare_type prepare = nullptr;
		round_type rounds = nullptr;
		param params [ param_room ];
		int32_t param_count = 0;
		int32_t plugin = -1;
		int32_t plugin_part = -1;
	};

	extern base::list < kind > catalog_now;

	kind& catalog_add ( const char* name, const char* title, const char* group, const char* about, apply_type apply );

	kind& with_number ( kind& on, const char* name, float start, float low, float high, const char* about );

	kind& with_color ( kind& on, const char* name, uint32_t rgb, const char* about );

	kind& with_values ( kind& on, const char* name, const float* start, float low, float high, const char* about );

	kind& with_point ( kind& on, const char* name, float x, float y, const char* about );

	kind& with_shade ( kind& on, const char* source );

	bool shade_named ( const char* name, const char* source );

	bool prepare_named ( const char* name, prepare_type prepare );

	bool rounds_named ( const char* name, round_type rounds );

	void catalog_fill ( );

	const kind* catalog_find ( const char* name );
}