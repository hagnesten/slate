#pragma once

#include "base/writer/writer.h"

namespace workbench {
	void timecode_write ( base::writer& out, int64_t frame, int32_t rate );

	float ruler_step ( float pixels_per_second, float least_gap );
}