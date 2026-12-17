#pragma once

#include "anim/expressions/engine/engine.h"

namespace anim {
	enum class native : int32_t {
		ADD,
		SUBTRACT,
		MULTIPLY,
		DIVIDE,
		REMAINDER,
		NEGATE,
		VALUE,
		RAW,
		KEYS,
		HAS,
		LAYER,
		LAYER_INFO,
		COMP,
		COMP_INFO,
		SPACE,
		NOISE,
		RANDOM,
		SEED,
		WIGGLE,
		POSTERIZE,
		EFFECT,
		EFFECT_INFO,
		MASK,
		MASK_INFO,
		MARKERS,
		SAMPLE,
		RECT,
		TEXT,
		FOOTAGE,
		NOW,
		PATH,
		COUNT
	};

	extern const char* const native_names [ static_cast < int32_t > ( native::COUNT ) ];

	bool native_call ( script::machine& m, int32_t code, script::value* args, int32_t count, script::value& out );

	bool native_value_of ( script::machine& m, const script::value& one, script::value& out );

	bool native_scalar ( const script::value& one );

	bool native_vector ( script::machine& m, const script::value& one, base::list < script::value >& out, bool& vector );

	bool native_math ( script::machine& m, native which, script::value* args, int32_t count, script::value& out );

	const comp::composition* native_comp ( script::machine& m, const script::value& id );

	const comp::layer* native_layer ( script::machine& m, const comp::composition& in, const script::value& id );

	const comp::property* native_property ( script::machine& m, const comp::layer& on, const script::value& path );

	bool native_value ( script::machine& m, script::value* args, int32_t count, bool raw, script::value& out );

	void native_put ( script::machine& m, script::value& map, const char* key, const script::value& item );

	script::value native_text ( script::machine& m, const char* text );

	bool native_find_layer ( script::machine& m, script::value* args, int32_t count, script::value& out );

	bool native_layer_info ( script::machine& m, script::value* args, int32_t count, script::value& out );

	bool native_comp_info ( script::machine& m, script::value* args, int32_t count, script::value& out );

	bool native_space ( script::machine& m, script::value* args, int32_t count, script::value& out );

	double native_noise ( double x, double y, double z );

	bool native_random ( script::machine& m, script::value* args, int32_t count, script::value& out );

	bool native_wiggle ( script::machine& m, script::value* args, int32_t count, script::value& out );

	bool native_effect ( script::machine& m, script::value* args, int32_t count, bool info, script::value& out );

	bool native_mask ( script::machine& m, script::value* args, int32_t count, bool info, script::value& out );

	bool native_markers ( script::machine& m, script::value* args, int32_t count, script::value& out );

	bool native_sample ( script::machine& m, script::value* args, int32_t count, script::value& out );

	bool native_rect ( script::machine& m, script::value* args, int32_t count, script::value& out );

	bool native_text_style ( script::machine& m, script::value* args, int32_t count, script::value& out );

	bool native_footage ( script::machine& m, script::value* args, int32_t count, script::value& out );

	bool native_path ( script::machine& m, script::value* args, int32_t count, script::value& out );
}