#pragma once

#include "anim/expressions/engine/engine.h"
#include "comp/composition/composition.h"

namespace anim {
	double run_noise ( double at, uint32_t seed );

	const comp::property* run_property ( const comp::layer& on, const char* name );

	void expression_path ( const comp::layer& on, const comp::property& which, base::writer& out );

	bool expression_check ( const char* source, base::text& error );

	void expression_forget ( );

	bool expression_numbers ( const script::value& result, const comp::property& which, const float* start, float* out, base::text& error );

	bool expression_run ( const comp::composition& in, const comp::layer& on, const comp::property& which, double time, const float* start, float* out, base::text& error, int32_t depth );

	void property_value ( const comp::composition& in, const comp::layer& on, const comp::property& which, double time, float* out, int32_t depth = 0 );

	bool expression_try ( const comp::composition& in, const comp::layer& on, comp::property& which, const char* source, double time, float* out, base::text& error );

	bool expression_text_at ( const comp::composition& in, const comp::layer& on, const char* source, double time, base::text& out, base::text& error, int32_t depth, text_override* style = nullptr );

	bool expression_text ( const comp::composition& in, const comp::layer& on, const char* source, double time, base::text& out, base::text& error );

	bool expression_words ( const comp::composition& in, const comp::layer& on, double time, base::text& words, text_override& style );
}