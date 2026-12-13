#pragma once

#include "base/list/list.h"
#include "base/text/text.h"
#include "base/json/json.h"
#include "draw/canvas/canvas.h"
#include "draw/affine/affine.h"

namespace comp {
	constexpr int32_t puppet_most = 64;

	struct puppet_pin {
		base::text name;
		float rest [ 2 ] = { };
	};

	struct puppet_shape {
		float left = 0.0f;
		float top = 0.0f;
		float wide = 0.0f;
		float tall = 0.0f;
		int32_t across = 2;
		int32_t down = 2;
	};

	void puppet_move ( const float* rest, const float* now, int32_t pins, float x, float y, float& out_x, float& out_y );

	void puppet_triangle ( const draw::canvas& source, const float* from, const float* to, base::list < uint8_t >& written, draw::canvas& picture );

	void puppet_warp ( const float* rest, const float* now, int32_t pins, const puppet_shape& shape, const draw::affine& place, draw::canvas& picture );

	void puppet_write ( const base::list < puppet_pin >& from, base::json& out );

	bool puppet_read ( const base::json& from, base::list < puppet_pin >& out );
}