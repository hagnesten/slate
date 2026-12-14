#pragma once

#include "comp/project/project.h"

namespace comp {
	bool source_cuts_known ( const footage& from );

	bool source_cuts_find ( footage& from, double sensitivity );

	void source_cuts_in_layer ( const composition& in, const layer& which, base::list < double >& out );

	double source_cuts_clean ( const footage& from, double time, double& previous, double& next );
}