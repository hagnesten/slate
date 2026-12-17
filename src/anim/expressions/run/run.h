#pragma once

#include "anim/expressions/parser/parser.h"
#include "comp/composition/composition.h"

namespace anim {
	enum class value_kind : int32_t {
		NOTHING,
		NUMBER,
		VECTOR,
		STRING,
		COMP,
		LAYER,
		TRANSFORM,
		PROPERTY,
		MATH,
		KEY,
		CALLABLE,
		EFFECT,
		FUNCTION,
		OBJECT
	};

	struct value {
		value_kind kind = value_kind::NOTHING;
		double n [ 4 ] = { };
		int32_t size = 1;
		base::text string;
		const comp::composition* comp = nullptr;
		const comp::layer* layer = nullptr;
		const comp::property* prop = nullptr;
		int32_t index = 0;
		base::text held;
		value_kind held_kind = value_kind::NOTHING;
	};

	struct run_object {
		base::list < base::text > keys;
		base::list < value > values;
	};

	constexpr int32_t run_call_depth = 32;

	struct run_state {
		const program* code = nullptr;
		const comp::composition* comp = nullptr;
		const comp::layer* layer = nullptr;
		const comp::property* prop = nullptr;
		double time = 0.0;
		int32_t depth = 0;
		double start [ 4 ] = { };
		int32_t size = 1;
		base::list < base::text > names;
		base::list < value > values;
		base::text error;
		int32_t budget = 200000;
		uint32_t seed = 0;
		uint32_t draws = 0;
		bool timeless = false;
		base::list < run_object > objects;
		bool returning = false;
		value returned;
		int32_t calls = 0;
	};

	struct program_slot {
		base::text source;
		program code;
	};

	extern base::list < program_slot* > program_cache;

	const program* expression_program ( const char* source );

	void expression_forget ( );

	value value_number ( double number );

	value value_vector ( const double* parts, int32_t size );

	void run_fail ( run_state& state, const char* what, const char* detail = nullptr );

	bool run_numbers ( run_state& state, const value& from, double* out, int32_t& size );

	double run_number ( run_state& state, const value& from );

	bool run_truth ( run_state& state, const value& from );

	double run_wrap_sine ( double angle, bool cosine );

	double run_arc ( double y, double x );

	double run_noise ( double at, uint32_t seed );

	const comp::property* run_property ( const comp::layer& on, const char* name );

	value run_property_value ( run_state& state, const comp::composition& in, const comp::layer& on, const comp::property& which, double time );

	value run_binary ( run_state& state, const char* op, const value& left, const value& right );

	value run_name ( run_state& state, const char* name );

	value run_member ( run_state& state, const value& object, const char* name );

	value run_loop ( run_state& state, const char* kind, bool forward );

	value run_call ( run_state& state, const value& callee, const base::list < value >& args );

	void run_format ( double number, base::writer& out );

	value run_function ( run_state& state, const value& callee, const base::list < value >& args );

	value run_space ( run_state& state, const value& callee, const base::list < value >& args );

	bool run_object_set ( run_state& state, const value& object, const char* key, const value& item );

	value run_node ( run_state& state, int32_t index );

	bool expression_run ( const comp::composition& in, const comp::layer& on, const comp::property& which, double time, const float* start, float* out, base::text& error, int32_t depth );

	void property_value ( const comp::composition& in, const comp::layer& on, const comp::property& which, double time, float* out, int32_t depth = 0 );

	bool expression_try ( const comp::composition& in, const comp::layer& on, comp::property& which, const char* source, double time, float* out, base::text& error );

	bool expression_text ( const comp::composition& in, const comp::layer& on, const char* source, double time, base::text& out, base::text& error );
}