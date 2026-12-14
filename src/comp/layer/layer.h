#pragma once

#include "comp/property/property.h"
#include "comp/mask/mask.h"
#include "comp/effect/effect.h"
#include "comp/stroke/stroke.h"
#include "comp/puppet/puppet.h"
#include "comp/roto/roto.h"
#include "comp/fill/fill.h"
#include "comp/parts/parts.h"

namespace comp {
	constexpr double layer_time_slack = 0.000001;

	enum class layer_kind : int32_t {
		SOLID,
		EMPTY,
		ADJUSTMENT,
		FOOTAGE,
		TEXT,
		SHAPE,
		CAMERA,
		LIGHT,
		AUDIO,
		NESTED,
		COUNT
	};

	struct layer {
		uint64_t id = 0;
		base::text name;
		layer_kind kind = layer_kind::SOLID;
		uint64_t parent = 0;
		uint64_t source = 0;
		double start = 0.0;
		double stretch = 100.0;
		bool reversed = false;
		bool blurred = false;
		bool blended = false;
		bool flowed = false;
		bool oriented = false;
		bool caption = false;
		double in_point = 0.0;
		double out_point = 0.0;
		double picture_until = -1.0;
		bool shown = true;
		bool solo = false;
		bool locked = false;
		bool guide = false;
		bool muted = false;
		bool shy = false;
		bool collapsed = false;
		bool draft = false;
		bool effects_off = false;
		bool preserve = false;
		uint64_t bus = 0;
		bool deep = false;
		bool casts_shadows = false;
		bool accepts_shadows = true;
		bool accepts_lights = true;
		int32_t light_kind = 0;
		bool light_shadows = false;
		bool focus_blur = false;
		int32_t blend = 0;
		int32_t label = 0;
		float width = 0.0f;
		float height = 0.0f;
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		base::text form;
		base::text words;
		base::text words_expression;
		base::text align;
		base::text font;
		base::text font_style;
		base::text voice;
		base::text range_unit;
		float box_width = 0.0f;
		float box_height = 0.0f;
		float paragraph [ 5 ] = { };
		bool bold = false;
		bool underline = false;
		bezier path;
		base::list < path_key > path_keys;
		base::list < shape_part > parts;
		base::list < mask > masks;
		base::list < effect > effects;
		base::list < stroke > strokes;
		base::list < puppet_pin > pins;
		roto cutout;
		base::list < fill > fills;
		uint64_t matte = 0;
		base::text matte_mode;
		base::list < property > properties;
	};

	extern const char* const layer_kind_names [ static_cast < int32_t > ( layer_kind::COUNT ) ];

	extern bool layer_guides_now;

	layer_kind layer_kind_from ( const char* name );

	layer layer_make ( layer_kind kind, const char* name, float width, float height, double duration );

	property* layer_property ( layer& in, const char* name );

	const property* layer_property ( const layer& in, const char* name );

	bool layer_live ( const layer& in, double time );

	bool layer_shows ( const layer& in, const char* property );

	void layer_write ( const layer& from, base::json& out );

	bool layer_read ( const base::json& from, layer& out );
}