#pragma once

#include "media/sound/clip/clip.h"

namespace media {
	uint32_t wav_number ( const uint8_t* at, int32_t bytes );

	void wav_put ( base::list < uint8_t >& out, uint32_t value, int32_t bytes );

	bool wav_is ( const uint8_t* data, int64_t size );

	bool wav_read ( const uint8_t* data, int64_t size, sound& out );

	bool wav_write ( const sound& from, int32_t bits, base::list < uint8_t >& out );
}