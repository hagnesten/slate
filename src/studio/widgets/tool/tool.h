#pragma once

#include "draw/icons/icons.h"
#include "base/writer/writer.h"

namespace studio {
	bool tool ( uint64_t id, draw::rect area, draw::icon mark, draw::color tint );

	void number_text ( base::writer& out, float value );
}