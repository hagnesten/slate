#pragma once

#include "script/runner/runner.h"
#include "draw/canvas/canvas.h"

namespace proof {
	bool example_build ( script::language which, const char* path, base::writer& saved, draw::canvas& frame, base::writer& printed );

	bool scripting_examples_match ( );
}