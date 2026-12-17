#pragma once

#include "draw/surface/surface.h"

namespace draw {
	enum class icon : int32_t {
		NONE,
		EDIT,
		MOTION,
		COLOR,
		AUDIO,
		TEXT,
		TRACK,
		DELIVER,
		SEARCH,
		IMPORT,
		BIN,
		VIEWER,
		INSPECTOR,
		TIMELINE,
		EFFECTS,
		SCOPES,
		MIXER,
		TEMPLATES,
		CHARACTER,
		QUEUE,
		INFO,
		PLUS,
		EYE,
		EYE_OFF,
		LOCK,
		KEY,
		COMP,
		SOLID,
		EMPTY,
		SHAPE,
		GUIDE,
		TWIRL_OPEN,
		TWIRL_SHUT,
		STOPWATCH,
		SOLO,
		SHY,
		COLLAPSE,
		QUALITY_BEST,
		QUALITY_DRAFT,
		FX,
		FRAME_BLEND,
		MOTION_BLUR,
		ADJUST,
		CUBE,
		WHIP,
		KEY_PREV,
		KEY_NEXT,
		PRESERVE,
		SCRIPT,
		PLAY,
		TOOL_SELECT,
		TOOL_HAND,
		TOOL_ZOOM,
		TOOL_ROTATE,
		TOOL_ANCHOR,
		TOOL_RECTANGLE,
		TOOL_ELLIPSE,
		TOOL_PEN,
		TOOL_BRUSH,
		TOOL_CLONE,
		TOOL_ERASER,
		TOOL_PUPPET,
		COUNT
	};

	struct icon_pen {
		surface* target = nullptr;
		float x = 0.0f;
		float y = 0.0f;
		float unit = 1.0f;
		float width = 1.0f;
		color tint;
	};

	void icon_line ( const icon_pen& pen, float x0, float y0, float x1, float y1 );

	void icon_curve ( const icon_pen& pen, float x0, float y0, float cx, float cy, float x1, float y1 );

	void icon_box ( const icon_pen& pen, float x0, float y0, float x1, float y1 );

	void icon_ring ( const icon_pen& pen, float x, float y, float radius );

	void icon_dot ( const icon_pen& pen, float x, float y, float radius );

	void icon_bar ( const icon_pen& pen, float x, float y, float w, float h );

	void icon_diamond ( const icon_pen& pen, float x, float y, float radius );

	void icon_tools ( const icon_pen& pen, icon which );

	void icon_draw ( surface& target, icon which, float x, float y, float size, color tint );
}