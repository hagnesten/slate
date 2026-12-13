#pragma once

#include "base/list/list.h"

namespace proof {
	void psd_layer_bytes ( base::list < uint8_t >& out, int32_t top, int32_t left, int32_t width, int32_t height, const char* blend, int32_t opacity, bool hidden, const char* name, bool packed, const uint8_t* rgba, base::list < uint8_t >& channels );

	void psd_layered_file ( base::list < uint8_t >& out );

	bool psd_layers_become_a_composition ( );
}