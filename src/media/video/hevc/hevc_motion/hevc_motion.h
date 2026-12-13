#pragma once

#include "media/video/hevc/hevc_state/hevc_state.h"

namespace media {
	struct hevc_place {
		int32_t cu_x = 0;
		int32_t cu_y = 0;
		int32_t cu_size = 0;
		int32_t x = 0;
		int32_t y = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t part = 0;
		int32_t index = 0;
	};

	const hevc_motion& hevc_motion_at ( const hevc_picture& picture, int32_t x, int32_t y );

	bool hevc_block_available ( const hevc_decoder& decoder, const hevc_place& place, int32_t nx, int32_t ny );

	bool hevc_same_motion ( const hevc_motion& a, const hevc_motion& b );

	int32_t hevc_scale_mv ( int32_t mv, int32_t td, int32_t tb );

	bool hevc_temporal ( const hevc_decoder& decoder, const hevc_place& place, int32_t list, int32_t ref, int32_t* mv );

	void hevc_merge ( const hevc_decoder& decoder, const hevc_place& place, int32_t index, hevc_motion& out );

	bool hevc_spatial_pick ( const hevc_decoder& decoder, const hevc_motion& near, int32_t list, int32_t ref, bool scaled, int32_t* mv );

	void hevc_amvp ( const hevc_decoder& decoder, const hevc_place& place, int32_t list, int32_t ref, int32_t flag, int32_t* mv );

	void hevc_store_motion ( hevc_decoder& decoder, int32_t x, int32_t y, int32_t width, int32_t height, const hevc_motion& motion );

	bool hevc_prediction_unit ( hevc_decoder& decoder, hevc_unit& unit, int32_t x, int32_t y, int32_t width, int32_t height, int32_t index, bool& merged );
}