#pragma once

#include "script/vm/vm.h"
#include "comp/composition/composition.h"
#include "draw/canvas/canvas.h"

namespace anim {
	struct expression_chunk {
		base::text source;
		base::text error;
		script::value function;
	};

	struct expression_scope {
		const comp::composition* comp = nullptr;
		const comp::layer* layer = nullptr;
		const comp::property* prop = nullptr;
		base::text path;
		double time = 0.0;
		float start [ 4 ] = { };
		int32_t size = 1;
		bool words = false;
		uint32_t seed = 0;
		uint32_t draws = 0;
		bool timeless = false;
		int32_t depth = 0;
	};

	struct text_override {
		bool active = false;
		bool sized = false;
		float size = 0.0f;
		bool filled = false;
		float fill [ 3 ] = { };
		bool stroked = false;
		float stroke [ 3 ] = { };
		bool widened = false;
		float stroke_width = 0.0f;
		bool tracked = false;
		float tracking = 0.0f;
		bool spaced = false;
		float leading = 0.0f;
		base::text font;
		bool bolded = false;
		bool bold = false;
		bool caps = false;
		bool lined = false;
		bool underline = false;
		base::text justify;
		bool fill_off = false;
		bool stroke_off = false;
	};

	constexpr int32_t engine_key_count = 9;

	constexpr int32_t engine_class_count = 5;

	constexpr int32_t engine_chunk_most = 4000;

	constexpr int32_t engine_depth_most = 12;

	constexpr int64_t engine_steps = 5000000;

	constexpr int64_t engine_collect_least = 8ll * 1024ll * 1024ll;

	constexpr int32_t engine_collect_objects = 100000;

	struct expression_engine {
		bool started = false;
		base::text broken;
		script::program code;
		script::heap memory;
		script::machine m;
		base::writer output;
		base::list < expression_chunk* > chunks;
		base::list < expression_scope > scopes;
		base::list < base::text > layer_words;
		base::list < base::text > property_words;
		script::value keys [ engine_key_count ];
		script::value classes [ engine_class_count ];
		int64_t collect_at = engine_collect_least;
		int32_t collect_objects = engine_collect_objects;
		int64_t collections = 0;
		int64_t runs = 0;
		text_override style;
		base::list < base::text* > fonts;
		draw::canvas sampled;
		uint64_t sampled_layer = 0;
		uint64_t sampled_comp = 0;
		double sampled_time = 0.0;
		bool sampled_after = false;
		uint64_t sampled_stamp = 0;
	};

	extern expression_engine engine_now;

	extern const char* const engine_key_names [ engine_key_count ];

	extern const char* const engine_class_names [ engine_class_count ];

	bool engine_start ( );

	void engine_stop ( );

	expression_scope& engine_scope ( );

	bool engine_known_global ( const char* name );

	bool engine_word ( const base::list < base::text >& words, const char* name );

	const char* engine_font ( const char* name );

	void engine_error_text ( const char* raw, base::text& out );

	expression_chunk* engine_chunk ( const char* source );

	script::value engine_handle ( int32_t kind, const expression_scope& scope );

	script::value engine_number ( float value );

	script::value engine_numbers ( const float* values, int32_t size );

	void engine_recover ( int32_t stack, int32_t frames, int32_t handlers, int32_t opened );

	double engine_style_number ( const script::object& data, const char* key, double otherwise, bool& found );

	void engine_style_color ( const script::object& data, const char* key, float* out, bool& found );

	void engine_style_read ( const script::value& style, text_override& out, script::value& words );

	bool engine_run ( const expression_scope& scope, const char* source, script::value& result, base::text& error );

	void engine_finish ( );
}