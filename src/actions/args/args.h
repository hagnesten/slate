#pragma once

#include "comp/project/project.h"

namespace actions {
	comp::composition* args_comp ( const base::json& args, base::writer& error );

	comp::layer* args_layer ( comp::composition& in, const base::json& args, base::writer& error );

	bool args_values ( const char* text, float* out, int32_t& count );

	void args_put_values ( base::json& into, const char* key, const float* values, int32_t count );

	base::text args_lines ( const char* text );

	void describe_comp ( const comp::composition& from, base::json& out );

	void describe_layer ( const comp::layer& from, int32_t index, base::json& out );
}