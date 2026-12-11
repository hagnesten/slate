#pragma once

#include "base/types/types.h"

namespace draw {
	struct affine {
		float a = 1.0f;
		float b = 0.0f;
		float c = 0.0f;
		float d = 1.0f;
		float x = 0.0f;
		float y = 0.0f;
	};

	affine affine_move ( float x, float y );

	affine affine_scale ( float x, float y );

	affine affine_turn ( float degrees );

	affine affine_join ( const affine& outer, const affine& inner );

	bool affine_invert ( const affine& from, affine& out );

	void affine_apply ( const affine& by, float px, float py, float& out_x, float& out_y );
}