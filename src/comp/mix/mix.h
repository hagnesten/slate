#pragma once

#include "comp/composition/composition.h"
#include "media/sound/clip/clip.h"
#include "fx/catalog/catalog.h"

namespace comp {
	constexpr int32_t mix_depth = 8;

	constexpr int32_t mix_block = 64;

	bool mix_toned ( const layer& each );

	bool mix_heard ( const composition& in, int32_t depth = 0 );

	void mix_pan ( float volume, float pan, float& left, float& right );

	void mix_gains ( const composition& in, const layer& which, double time, float& left, float& right );

	bool mix_skips ( const layer& each, bool solo, int32_t depth );

	void mix_values ( const effect& made, const fx::kind& known, double moment, float values [ fx::param_room ] [ 4 ] );

	void mix_effects ( const layer& each, int32_t first, int32_t last, media::sound& voice, double start );

	void mix_reverse ( media::sound& voice, bool swap );

	void mix_layer ( const composition& in, const layer& each, double from, double to, media::sound& out, int32_t depth );

	void mix_bus ( const composition& in, const bus& group, double from, double to, bool solo, media::sound& out, int32_t depth );

	void mix_voice ( const composition& in, const layer& each, double from, double to, media::sound& out, int32_t depth );

	void mix_range ( const composition& in, double from, double to, media::sound& out, int32_t depth = 0 );
}