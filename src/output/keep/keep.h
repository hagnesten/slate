#pragma once

#include "base/json/json.h"

namespace output {
	void queue_keep_write ( base::json& out );

	void queue_keep_read ( const base::json& from );
}