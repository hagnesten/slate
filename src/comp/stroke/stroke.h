#pragma once

#include "base/list/list.h"
#include "base/text/text.h"
#include "base/json/json.h"
#include "draw/canvas/canvas.h"
#include "draw/affine/affine.h"

namespace comp {
	enum class stroke_tool : int32_t {
		BRUSH,
		CLONE,
		ERASER,
		COUNT
	};

	struct stroke {
		stroke_tool tool = stroke_tool::BRUSH;
		base::list < float > points;
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float size = 20.0f;
		float hardness = 80.0f;
		float opacity = 100.0f;
		double from = 0.0;
		double to = -1.0;
		double write_on = 0.0;
		float clone_offset [ 2 ] = { };
	};

	extern const char* const stroke_tool_names [ static_cast < int32_t > ( stroke_tool::COUNT ) ];

	bool stroke_tool_from ( const char* name, stroke_tool& out );

	bool stroke_live ( const stroke& which, double time );

	float stroke_length ( const stroke& which );

	float stroke_drawn ( const stroke& which, double time );

	void stroke_cover ( const stroke& which, double time, const draw::affine& place, int32_t width, int32_t height, base::list < float >& cover );

	void stroke_draw ( const stroke& which, double time, const draw::affine& place, float wide, float tall, const draw::canvas& source, draw::canvas& picture );

	void stroke_write ( const stroke& from, base::json& out );

	bool stroke_read ( const base::json& from, stroke& out );
}