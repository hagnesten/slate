#pragma once

#include "media/video/vp9/vp9.h"

namespace media {
	void vp9_scan_for ( int32_t tx, int32_t type, const int16_t*& scan, const int16_t*& neighbors );

	int32_t vp9_read_coefficients ( vp9_decoder& into, vp9_lane& lane, int32_t plane, int32_t tx, int32_t type, bool inter, int32_t segment, int32_t context, int32_t* out );

	int32_t vp9_read_tokens ( vp9_decoder& into, vp9_lane& lane, int32_t plane, int32_t x, int32_t y, int32_t tx, int32_t type, bool inter, int32_t segment, int32_t wide, int32_t high );
}