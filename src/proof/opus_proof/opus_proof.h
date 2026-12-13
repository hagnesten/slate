#pragma once

#include "base/types/types.h"

namespace proof {
	int32_t opus_stream_channels ( const uint8_t* data, int64_t size );

	int32_t opus_compare_folder ( const char* folder );

	bool opus_framing_splits ( );

	bool opus_decodes_like_libopus ( );
}