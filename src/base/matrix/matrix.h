#pragma once

#include "base/types/types.h"

namespace base {
	void matrix_identity ( float* out );

	void matrix_multiply ( const float* a, const float* b, float* out );

	bool matrix_invert ( const float* from, float* out );

	void matrix_apply ( const float* m, const float* in, float* out );

	void matrix_scale_columns ( const float* m, const float* by, float* out );
}