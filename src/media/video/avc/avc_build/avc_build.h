#pragma once

#include "media/video/avc/avc_state/avc_state.h"

namespace media {
	struct avc_edges {
		int32_t top [ 32 ] = { };
		int32_t left [ 16 ] = { };
		int32_t corner = 0;
		bool has_top = false;
		bool has_left = false;
		bool has_corner = false;
		bool has_right = false;
		bool left_open [ 16 ] = { };
	};

	struct avc_lane {
		const avc_residual* work = nullptr;
		int32_t scan = 0;
	};

	int32_t avc_edge ( const avc_edges& edges, int32_t x, int32_t y );

	int32_t avc_clip ( int32_t value, int32_t depth );

	bool avc_intra_neighbor ( const avc_decoder& decoder, int32_t address, int32_t x, int32_t y, int32_t width, int32_t height );

	void avc_gather ( const avc_decoder& decoder, int32_t address, int32_t plane, int32_t bx, int32_t by, int32_t size_w, int32_t size_h, bool right_open, avc_edges& into );

	void avc_filter_edges ( avc_edges& edges );

	void avc_predict_square ( const avc_edges& edges, int32_t size, int32_t mode, int32_t depth, int32_t* out );

	void avc_predict_large ( const avc_edges& edges, int32_t mode, int32_t depth, int32_t* out );

	void avc_predict_chroma ( const avc_edges& edges, int32_t width, int32_t height, int32_t mode, int32_t depth, int32_t format, int32_t* out );

	bool avc_bypass ( const avc_decoder& decoder, const avc_block& block );

	void avc_accumulate ( int32_t* residual, int32_t width, int32_t height, bool across );

	void avc_transform4 ( int32_t* block );

	void avc_transform8 ( int32_t* block );

	void avc_scale4 ( const avc_decoder& decoder, int32_t scan, const int32_t* levels, int32_t list, int32_t qp, bool skip_dc, int32_t* out );

	void avc_scale8 ( const avc_decoder& decoder, int32_t scan, const int32_t* levels, int32_t list, int32_t qp, int32_t* out );

	void avc_luma_dc ( const avc_decoder& decoder, int32_t scan, const int32_t* levels, int32_t list, int32_t qp, int32_t* out );

	void avc_chroma_dc ( const avc_decoder& decoder, const int32_t* levels, int32_t list, int32_t qp, int32_t format, int32_t* out );

	void avc_store_block ( avc_decoder& decoder, int32_t address, int32_t plane, int32_t x, int32_t y, int32_t width, int32_t height, const int32_t* prediction, const int32_t* residual, int32_t depth );

	int32_t avc_edge_sample ( const avc_decoder& decoder, int32_t address, int32_t plane, int32_t x, int32_t y, int32_t width, int32_t height );

	int32_t avc_full ( const avc_frame& frame, int32_t plane, int32_t width, int32_t height, int32_t parity, int32_t x, int32_t y );

	int32_t avc_tap ( int32_t a, int32_t b, int32_t c, int32_t d, int32_t e, int32_t f );

	int32_t avc_luma_sample ( const avc_frame& frame, int32_t plane, int32_t width, int32_t height, int32_t parity, int32_t x, int32_t y, int32_t fx, int32_t fy, int32_t depth );

	int32_t avc_window_at ( const int32_t* window, int32_t x, int32_t y );

	int32_t avc_window_row ( const int32_t* window, int32_t x, int32_t y );

	int32_t avc_window_column ( const int32_t* window, int32_t x, int32_t y );

	int32_t avc_window_sample ( const int32_t* window, int32_t x, int32_t y, int32_t fx, int32_t fy, int32_t depth );

	void avc_luma_block ( const avc_frame& frame, int32_t plane, int32_t width, int32_t height, int32_t parity, int32_t x, int32_t y, int32_t fx, int32_t fy, int32_t depth, int32_t* out );

	void avc_luma_area ( const avc_frame& frame, int32_t x, int32_t y, int32_t wide, int32_t tall, int32_t fx, int32_t fy, int32_t depth, int32_t* out );

	int32_t avc_chroma_sample ( const avc_frame& frame, int32_t plane, int32_t width, int32_t height, int32_t parity, int32_t x, int32_t y, int32_t fx, int32_t fy );

	void avc_field_weights ( const avc_decoder& decoder, int32_t address, int32_t ref0, int32_t ref1, int32_t& w0, int32_t& w1 );

	void avc_implicit_weights ( avc_decoder& decoder );

	void avc_inter_block ( avc_decoder& decoder, int32_t address, int32_t x4, int32_t y4, int32_t* luma, int32_t* blue, int32_t* red );

	void avc_build_intra_plane ( avc_decoder& decoder, int32_t address, int32_t plane, const avc_lane& lane );

	void avc_build_chroma ( avc_decoder& decoder, int32_t address, const int32_t* blue_prediction, const int32_t* red_prediction, const avc_lane& lane );

	void avc_residual_plane ( avc_decoder& decoder, int32_t address, int32_t plane, int32_t* residual, const avc_lane& lane );

	void avc_build_macroblock ( avc_decoder& decoder, int32_t address );

	void avc_build_lane ( avc_decoder& decoder, int32_t address, const avc_lane& lane );

	void avc_keep_motion ( avc_decoder& decoder, int32_t address );
}