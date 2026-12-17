#pragma once

#include "draw/canvas/canvas.h"
#include "fx/catalog/catalog.h"

namespace proof {
	bool parity_run ( const char* name, draw::canvas& picture, const char* const* names, const float* numbers, int32_t count, const fx::context& when );

	void parity_fill ( draw::canvas& out, int32_t width, int32_t height, const float* rgba );

	float parity_at ( const draw::canvas& from, int32_t x, int32_t y, int32_t channel );

	bool parity_same ( const draw::canvas& a, const draw::canvas& b, float tolerance );

	void parity_report ( const char* title, const char* const* names, const bool* results, int32_t count );

	extern draw::canvas parity_source_picture;

	bool parity_source ( const void* from, double time, draw::canvas& out );

	bool parity_defaults ( const char* name, float values [ fx::param_room ] [ 4 ] );

	bool parity_apply ( const char* name, draw::canvas& picture, const float values [ fx::param_room ] [ 4 ], const fx::context& when );

	bool conversion_effects_do_their_jobs ( );

	bool color_tool_effects_do_their_jobs ( );

	bool parity_layer ( const void* from, int32_t index, double time, draw::canvas& out );

	void parity_pattern ( draw::canvas& out, int32_t width, int32_t height, float shift );

	bool parity_moving ( const void* from, double time, draw::canvas& out );

	bool blur_tool_effects_do_their_jobs ( );

	bool parity_pulse ( const void* from, int32_t setting, double time, float* out );

	bool parity_mask ( const void* from, int32_t index, double time, draw::outline& out );

	bool parity_changed ( const char* name, const draw::canvas& plain, const char* const* names, const float* numbers, int32_t count, const fx::context& when, float tolerance );

	bool distort_tool_effects_do_their_jobs ( );

	bool parity_words ( const void* from, int32_t id, double time, char* out, int32_t room );

	bool parity_text_is ( const char* got, const char* wanted );

	bool text_effects_do_their_jobs ( );
}