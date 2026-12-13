#pragma once

#include "base/list/list.h"

namespace proof {
	void font_put16 ( base::list < uint8_t >& out, uint32_t value );

	void font_put32 ( base::list < uint8_t >& out, uint32_t value );

	void font_put_bytes ( base::list < uint8_t >& out, const uint8_t* bytes, int32_t count );

	void font_put_name ( base::list < uint8_t >& out, const char* text );

	void font_proof_compact ( base::list < uint8_t >& out );

	void font_proof_file ( base::list < uint8_t >& out, uint32_t shift );

	void font_proof_collection ( base::list < uint8_t >& out );

	bool fonts_read_outlines_kerning_and_names ( );
}