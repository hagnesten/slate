#pragma once

#include "draw/surface/surface.h"
#include "base/writer/writer.h"

namespace studio {
	struct capture_plan {
		const char* path = nullptr;
		int32_t width = 1920;
		int32_t height = 1080;
		bool pointing = false;
		float x = 0.0f;
		float y = 0.0f;
		bool click = false;
		bool drag = false;
		bool hold = false;
		float to_x = 0.0f;
		float to_y = 0.0f;
		float wheel = 0.0f;
		bool wheel_ctrl = false;
		int32_t frames = 0;
		double step = 1.0 / 60.0;
	};

	bool save_surface ( const draw::surface& from, const char* path );

	void capture_draw ( draw::surface& frame, int32_t width, int32_t height, double time );

	void capture_point ( draw::surface& frame, const capture_plan& plan, bool down, bool pressed, bool released, double time );

	bool capture_spot ( const char* text, float& x, float& y );

	void capture_time ( int32_t width, int32_t height, base::writer& report );

	bool capture_frame ( const char* path, int32_t width, int32_t height );

	bool capture_run ( const capture_plan& plan );
}