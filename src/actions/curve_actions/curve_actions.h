#pragma once

#include "comp/project/project.h"

namespace actions {
	extern const char* const curve_channels [ 4 ];

	int32_t curve_channel ( const char* name );

	comp::effect* curve_effect ( comp::layer& on, bool make );

	void curve_read ( const comp::effect& from, int32_t channel, double time, float* pairs );

	void curve_write ( comp::effect& into, int32_t channel, double time, const float* pairs );

	bool curves_set ( const base::json& args, base::json& result, base::writer& error );

	bool curves_reset ( const base::json& args, base::json& result, base::writer& error );

	void curve_actions_add ( );
}