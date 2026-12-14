#pragma once

#include "base/list/list.h"
#include "base/text/text.h"
#include "base/json/json.h"

namespace comp {
	enum class key_mode : int32_t {
		LINEAR,
		BEZIER,
		HOLD
	};

	struct keyframe {
		double time = 0.0;
		float value [ 4 ] = { };
		key_mode mode_in = key_mode::LINEAR;
		key_mode mode_out = key_mode::LINEAR;
		float influence_in = 33.333f;
		float influence_out = 33.333f;
		float speed_in = 0.0f;
		float speed_out = 0.0f;
		bool roving = false;
		float path_in [ 3 ] = { };
		float path_out [ 3 ] = { };
	};

	constexpr int32_t key_path_steps = 24;

	struct property {
		base::text name;
		int32_t size = 1;
		float value [ 4 ] = { };
		base::list < keyframe > keys;
		base::text expression;
	};

	const char* key_mode_name ( key_mode mode );

	key_mode key_mode_from ( const char* name );

	property property_make ( const char* name, int32_t size, float a, float b = 0.0f, float c = 0.0f, float d = 0.0f );

	bool key_curved ( const keyframe& from, const keyframe& to, int32_t size );

	void key_path_point ( const keyframe& from, const keyframe& to, int32_t size, float u, float* out );

	float key_path_place ( const keyframe& from, const keyframe& to, int32_t size, float share );

	float key_distance ( const keyframe& from, const keyframe& to, int32_t size );

	float key_progress ( const keyframe& from, const keyframe& to, int32_t size, float t );

	void property_at ( const property& from, double time, float* out );

	int32_t property_key_at ( const property& from, double time );

	keyframe& property_set_key ( property& into, double time, const float* value );

	bool property_remove_key ( property& into, double time );

	void property_set ( property& into, const float* value );

	int32_t property_rove ( property& into );

	void property_write ( const property& from, base::json& out );

	bool property_read ( const base::json& from, property& out );
}