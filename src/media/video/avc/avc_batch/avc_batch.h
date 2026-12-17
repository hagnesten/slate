#pragma once

#include "media/video/avc/avc_state/avc_state.h"

namespace media {
	struct avc_batch_page {
		avc_decoder* decoder = nullptr;
		const avc_residual* zero = nullptr;
		base::list < avc_residual > works;
		base::list < int32_t > addresses;
		base::list < int32_t > slots;
		base::list < int32_t > done;
		int32_t used = 0;
		int32_t first_row = 0;
		int32_t first_column = 0;
	};

	struct avc_batch {
		bool on = false;
		bool running = false;
		int32_t slot = -1;
		int32_t filling = 0;
		avc_batch_page pages [ 2 ];
		avc_residual zero;
	};

	extern avc_batch avc_batch_now;

	void avc_batch_begin ( avc_decoder& decoder, bool allowed );

	void avc_batch_keep ( avc_decoder& decoder, int32_t address );

	void avc_batch_hand ( avc_decoder& decoder, bool wait );

	void avc_batch_flush ( avc_decoder& decoder );

	bool avc_batch_ready ( avc_batch_page& page );

	void avc_batch_clear ( avc_batch_page& page );

	void avc_batch_one ( avc_batch_page& page, int32_t index );

	void avc_batch_rows ( void* context, int32_t first, int32_t last );
}