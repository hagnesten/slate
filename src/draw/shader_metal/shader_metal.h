#pragma once

#include "base/list/list.h"
#include "base/writer/writer.h"

namespace draw {
	struct metal_builder {
		base::writer text;
		int32_t temps = 0;
		uint32_t group [ 3 ] = { 1, 1, 1 };
		int32_t depth = 1;
		bool failed = false;
	};

	struct metal_target {
		int32_t kind = 0;
		uint32_t index = 0;
		uint32_t mask = 0;
	};

	void metal_mask ( base::writer& out, uint32_t mask );

	void metal_swizzle ( base::writer& out, uint32_t x, uint32_t y, uint32_t z, uint32_t w );

	bool metal_raw ( metal_builder& in, const uint32_t* tokens, int32_t size, int32_t& at, base::writer& out, int32_t& modifier );

	bool metal_read ( metal_builder& in, const uint32_t* tokens, int32_t size, int32_t& at, int32_t mode, base::writer& out );

	metal_target metal_dest ( metal_builder& in, const uint32_t* tokens, int32_t size, int32_t& at );

	void metal_indent ( metal_builder& in );

	void metal_write ( metal_builder& in, const metal_target& to, const char* value, int32_t mode, bool saturate );

	bool metal_instruction ( metal_builder& in, const uint32_t* tokens, int32_t start, int32_t length );

	bool shader_to_metal ( const uint8_t* dxbc, int32_t size, base::writer& out, uint32_t& group );
}