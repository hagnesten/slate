#pragma once

#include "base/bits/bits.h"

namespace media {
	bool avc_cavlc_token ( base::bits_in& from, int32_t context, int32_t& total, int32_t& ones );

	int32_t avc_cavlc_zeros ( base::bits_in& from, int32_t total, int32_t count );

	int32_t avc_cavlc_run ( base::bits_in& from, int32_t zeros );

	int32_t avc_cavlc_block ( base::bits_in& from, int32_t context, int32_t start, int32_t end, int32_t count, int32_t* levels );
}