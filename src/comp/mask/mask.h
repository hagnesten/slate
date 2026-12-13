#pragma once

#include "comp/property/property.h"
#include "comp/bezier/bezier.h"

namespace comp {
	constexpr int32_t mask_mode_count = 7;

	struct mask_shape {
		double time = 0.0;
		bezier path;
	};

	struct mask {
		base::text name;
		base::text form;
		base::text mode;
		bool inverted = false;
		base::list < property > properties;
		bezier path;
		base::list < mask_shape > shapes;
		base::list < float > point_feather;
	};

	extern const char* const mask_modes [ mask_mode_count ];

	bool mask_mode_known ( const char* name );

	mask mask_make ( const char* name, const char* form, float x, float y, float width, float height );

	property* mask_property ( mask& in, const char* name );

	const property* mask_property ( const mask& in, const char* name );

	float mask_value ( const mask& in, const char* name, double time, int32_t part = 0 );

	void mask_path_at ( const mask& from, double time, bezier& out );

	void mask_set_shape ( mask& into, double time, const bezier& path );

	void mask_feather_cover ( const mask& from, double time, const draw::affine& place, int32_t width, int32_t height, base::list < float >& one );

	void mask_outline ( const mask& from, double time, draw::outline& out );

	float mask_combine ( const char* mode, float before, float now );

	void mask_write ( const mask& from, base::json& out );

	bool mask_read ( const base::json& from, mask& out );
}