#pragma once

#include "draw/shader_words/shader_words.h"

namespace draw {
	constexpr int32_t kernel_group = 64;

	void kernel_declare ( shader_words& into, int32_t reads, int32_t temps, int32_t constants );

	void kernel_guard ( shader_words& into );

	void kernel_load ( shader_words& into, int32_t temp, int32_t place, int32_t slot );

	void kernel_over ( base::list < uint8_t >& out );
}