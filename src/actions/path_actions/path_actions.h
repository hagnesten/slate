#pragma once

#include "base/json/json.h"
#include "comp/property/property.h"

namespace actions {
	void path_smooth ( comp::property& on, int32_t index );

	void describe_path_key ( const comp::keyframe& key, int32_t size, base::json& out );

	bool key_path ( const base::json& args, base::json& result, base::writer& error );

	void path_actions_add ( );
}