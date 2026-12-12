#pragma once

#include "draw/path/path.h"
#include "draw/affine/affine.h"

namespace draw {
	constexpr int32_t svg_side_limit = 8192;

	constexpr int32_t svg_depth_limit = 256;

	struct svg_paint {
		bool on = false;
		float rgba [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	};

	struct svg_state {
		svg_paint fill;
		svg_paint stroke;
		float stroke_width = 1.0f;
		float opacity = 1.0f;
		float fill_opacity = 1.0f;
		float stroke_opacity = 1.0f;
		bool hidden = false;
		affine place;
	};

	struct svg_attribute {
		const char* name = nullptr;
		const char* value = nullptr;
	};

	struct svg_color_name {
		const char* name;
		uint32_t rgb;
	};

	struct svg_reader {
		base::list < char > text;
		int32_t at = 0;
		int32_t skipping = 0;
		base::list < svg_state > states;
		base::list < svg_attribute > attributes;
		affine view;
	};

	extern const svg_color_name svg_color_names [ 20 ];

	bool svg_is ( const uint8_t* data, int64_t size );

	bool svg_blank ( char letter );

	bool svg_number ( const char*& at, float& out );

	bool svg_flag ( const char*& at, bool& out );

	bool svg_color ( const char* value, svg_paint& out );

	void svg_transform ( const char* value, affine& out );

	void svg_arc ( outline& out, float x0, float y0, float rx, float ry, float turn, bool large, bool sweep, float x1, float y1 );

	void svg_path ( const char* value, outline& out );

	void svg_points ( const char* value, bool closed, outline& out );

	void svg_property ( svg_state& state, const char* name, const char* value );

	void svg_style ( svg_state& state, const char* value );

	const char* svg_find ( const svg_reader& from, const char* name );

	float svg_length ( const svg_reader& from, const char* name, float otherwise );

	void svg_paint_shape ( const svg_state& state, const outline& shape, canvas& out );

	void svg_shape ( svg_reader& from, const char* tag, canvas& out );

	bool svg_tag ( svg_reader& from, const char*& name, bool& closing, bool& empty );

	bool svg_read ( const uint8_t* data, int64_t size, canvas& out );
}