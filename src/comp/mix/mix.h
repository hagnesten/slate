#pragma once

#include "comp/composition/composition.h"
#include "media/sound/clip/clip.h"

namespace comp {
	constexpr int32_t mix_depth = 8;

	constexpr int32_t mix_block = 64;

	bool mix_heard ( const composition& in, int32_t depth = 0 );

	void mix_gains ( const composition& in, const layer& which, double time, float& left, float& right );

	void mix_voice ( const composition& in, const layer& each, double from, double to, media::sound& out, int32_t depth );

	void mix_range ( const composition& in, double from, double to, media::sound& out, int32_t depth = 0 );
}