#pragma once

#include "draw/surface/surface.h"
#include "comp/composition/composition.h"

namespace workbench {
	struct effect_controls_state {
		base::list < uint64_t > folded;
		float scroll = 0.0f;
	};

	extern effect_controls_state effect_controls_now;

	uint64_t effect_controls_key ( const comp::layer& on, int32_t index );

	bool effect_controls_is_folded ( uint64_t key );

	void effect_controls_fold ( uint64_t key );

	void effect_controls_run ( const char* action, int32_t index, const char* key, double value );

	bool effect_controls_header ( draw::rect row, comp::layer& on, int32_t index, const char* title, bool folded );

	float effect_controls_height ( const comp::layer& on, float tall );

	void effect_controls_view ( draw::rect area );
}