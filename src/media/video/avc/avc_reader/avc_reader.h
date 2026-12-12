#pragma once

#include "base/bits/bits.h"

namespace media {
	uint32_t avc_ue ( base::bits_in& from );

	int32_t avc_se ( base::bits_in& from );

	int32_t avc_te ( base::bits_in& from, int32_t top );

	bool avc_more ( const base::bits_in& from );

	void avc_unescape ( const uint8_t* unit, int32_t size, base::list < uint8_t >& out );
}