#pragma once

#include "base/types/types.h"

namespace draw {
	constexpr int32_t working_default = 1;

	struct working_state {
		int32_t space = working_default;
		bool plain = true;
		float in [ 9 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };
		float out [ 9 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };
	};

	extern working_state working_now;

	bool working_set ( int32_t space );

	void working_color ( const float* encoded, float* out );

	void working_param ( float* rgb );

	void working_display ( const float* linear, float* out );

	void working_import_matrix ( int32_t space, float* out );

	void working_import ( int32_t space, const float* encoded, float* out );

	void working_export ( int32_t space, const float* linear, float* out );
}