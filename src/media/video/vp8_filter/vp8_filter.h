#pragma once

#include "media/video/vp8/vp8.h"

namespace media {
	struct vp8_strength {
		int32_t limit = 0;
		int32_t inner = 0;
		int32_t hev = 0;
	};

	int32_t vp8_sclip1 ( int32_t value );

	int32_t vp8_sclip2 ( int32_t value );

	void vp8_filter2 ( uint8_t* p, int32_t step );

	void vp8_filter4 ( uint8_t* p, int32_t step );

	void vp8_filter6 ( uint8_t* p, int32_t step );

	bool vp8_hev ( const uint8_t* p, int32_t step, int32_t threshold );

	bool vp8_needs ( const uint8_t* p, int32_t step, int32_t threshold );

	bool vp8_needs2 ( const uint8_t* p, int32_t step, int32_t threshold, int32_t inner );

	void vp8_simple_edge ( uint8_t* p, int32_t step, int32_t along, int32_t count, int32_t threshold );

	void vp8_edge ( uint8_t* p, int32_t step, int32_t along, int32_t count, const vp8_strength& strength, bool macro );

	vp8_strength vp8_strength_of ( const vp8_decoder& from, const vp8_block& block );

	void vp8_filter_frame ( vp8_decoder& into );
}