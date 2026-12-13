#pragma once

#include "draw/path/path.h"
#include "draw/affine/affine.h"

namespace draw {
	constexpr int32_t svg_side_limit = 8192;

	constexpr int32_t svg_depth_limit = 256;

	constexpr int32_t svg_dash_room = 16;

	constexpr int32_t svg_name_room = 64;

	struct svg_paint {
		bool on = false;
		float rgba [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		char link [ svg_name_room ] = { };
	};

	struct svg_state {
		svg_paint fill;
		svg_paint stroke;
		float stroke_width = 1.0f;
		float opacity = 1.0f;
		float fill_opacity = 1.0f;
		float stroke_opacity = 1.0f;
		bool hidden = false;
		bool even_fill = false;
		bool even_clip = false;
		float dashes [ svg_dash_room ] = { };
		int32_t dash_count = 0;
		float dash_offset = 0.0f;
		float font_size = 16.0f;
		char font_family [ svg_name_room ] = { };
		bool bold = false;
		int32_t anchor = 0;
		char clip_link [ svg_name_room ] = { };
		int32_t clip = -1;
		affine place;
	};

	struct svg_stop {
		float offset = 0.0f;
		float rgba [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	};

	struct svg_gradient {
		char id [ svg_name_room ] = { };
		char link [ svg_name_room ] = { };
		bool radial = false;
		bool user = false;
		float x1 = 0.0f;
		float y1 = 0.0f;
		float x2 = 1.0f;
		float y2 = 0.0f;
		float cx = 0.5f;
		float cy = 0.5f;
		float r = 0.5f;
		float fx = -1.0e30f;
		float fy = -1.0e30f;
		int32_t spread = 0;
		affine shift;
		base::list < svg_stop > stops;
	};

	struct svg_clip {
		char id [ svg_name_room ] = { };
		bool box = false;
		bool even = false;
		outline shape;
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
		bool last_empty = false;
		base::list < svg_state > states;
		base::list < svg_attribute > attributes;
		affine view;
		base::list < svg_gradient > gradients;
		base::list < svg_clip > clips;
		base::list < base::list < float > > masks;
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

	void svg_link ( const char* value, char* out );

	void svg_copy_name ( const char* value, char* out );

	bool svg_outline ( const svg_reader& from, const char* tag, outline& shape );

	void svg_bounds ( const outline& shape, float* box );

	void svg_stop_read ( const svg_reader& from, svg_gradient& into );

	void svg_gradient_read ( const svg_reader& from, bool radial, svg_gradient& into );

	void svg_collect ( const uint8_t* data, int64_t size, svg_reader& into );

	int32_t svg_gradient_find ( const svg_reader& from, const char* id );

	void svg_gradient_color ( const svg_gradient& gradient, const base::list < svg_stop >& stops, float t, float* rgba );

	void svg_gradient_cover ( const svg_reader& from, const svg_gradient& gradient, const affine& place, const float* box, const cover& covered, float opacity, const base::list < float >* mask, canvas& out );

	void svg_mask_cover ( const base::list < float >* mask, int32_t width, cover& covered );

	void svg_clip_make ( svg_reader& from, svg_state& state, const float* box, int32_t width, int32_t height );

	void svg_fill_paint ( const svg_reader& from, const svg_state& state, const svg_paint& paint, const outline& placed, const float* box, float opacity, bool even, bool joined, canvas& out );

	void svg_paint_shape ( const svg_reader& from, const svg_state& state, const outline& shape, canvas& out );

	void svg_shape ( svg_reader& from, const char* tag, canvas& out );

	int32_t svg_entity ( const char* at, uint32_t& code );

	void svg_text_run ( const svg_state& state, const char* words, int32_t size, float x, float y, outline& out, float& advance );

	void svg_text ( svg_reader& from, svg_state state, canvas& out );

	bool svg_tag ( svg_reader& from, const char*& name, bool& closing, bool& empty );

	bool svg_read ( const uint8_t* data, int64_t size, canvas& out );
}