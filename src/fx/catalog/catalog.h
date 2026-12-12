#pragma once

#include "draw/canvas/canvas.h"

namespace fx {
	constexpr int32_t param_room = 8;

	struct context {
		double time = 0.0;
		uint32_t seed = 0;
	};

	using apply_type = void ( * ) ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	struct param {
		const char* name = nullptr;
		int32_t size = 1;
		float start [ 4 ] = { };
		float low = 0.0f;
		float high = 0.0f;
		const char* about = nullptr;
	};

	struct kind {
		const char* name = nullptr;
		const char* title = nullptr;
		const char* group = nullptr;
		const char* about = nullptr;
		apply_type apply = nullptr;
		const char* shade = nullptr;
		param params [ param_room ];
		int32_t param_count = 0;
	};

	extern base::list < kind > catalog_now;

	kind& catalog_add ( const char* name, const char* title, const char* group, const char* about, apply_type apply );

	kind& with_number ( kind& on, const char* name, float start, float low, float high, const char* about );

	kind& with_color ( kind& on, const char* name, uint32_t rgb, const char* about );

	kind& with_point ( kind& on, const char* name, float x, float y, const char* about );

	kind& with_shade ( kind& on, const char* source );

	bool shade_named ( const char* name, const char* source );

	void catalog_fill ( );

	const kind* catalog_find ( const char* name );
}