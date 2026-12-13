#pragma once

#include "media/video/avc/avc_state/avc_state.h"

namespace media {
	extern const uint8_t avc_b_parts [ 23 ] [ 2 ];

	extern const uint8_t avc_b_subs [ 13 ] [ 2 ];

	int32_t avc_luma_index ( int32_t x4, int32_t y4 );

	int32_t avc_chroma_index ( int32_t x4, int32_t y4 );

	bool avc_available ( const avc_decoder& decoder, int32_t address, int32_t neighbor );

	int32_t avc_pair_neighbor ( const avc_decoder& decoder, int32_t address, int32_t dx, int32_t dy );

	int32_t avc_mbaff_locate ( const avc_decoder& decoder, int32_t address, int32_t x, int32_t y, int32_t width, int32_t height, int32_t& nx, int32_t& ny );

	int32_t avc_locate ( const avc_decoder& decoder, int32_t address, int32_t x, int32_t y, int32_t width, int32_t height, int32_t& nx, int32_t& ny );

	int64_t avc_sample_at ( const avc_decoder& decoder, int32_t address, int32_t plane, int32_t x, int32_t y );

	int32_t avc_owner ( const avc_decoder& decoder, int32_t plane, int32_t px, int32_t py, int32_t& x, int32_t& y );

	bool avc_infer_field ( const avc_decoder& decoder, int32_t address );

	int32_t avc_chroma_width ( const avc_decoder& decoder );

	int32_t avc_chroma_height ( const avc_decoder& decoder );

	int32_t avc_total_context ( const avc_decoder& decoder, int32_t address, int32_t component, int32_t x4, int32_t y4, bool chroma );

	bool avc_coded_bit ( const avc_block& block, int32_t category, int32_t component, int32_t index );

	int32_t avc_flag_increment ( const avc_decoder& decoder, int32_t address, int32_t category, int32_t component, int32_t x, int32_t y, bool chroma );

	int32_t avc_component_of ( int32_t category );

	void avc_mark_dirty ( avc_decoder& decoder, const int32_t* at, int32_t count );

	void avc_residual_clear ( avc_decoder& decoder );

	bool avc_read_levels ( avc_decoder& decoder, base::bits_in& from, int32_t address, int32_t category, int32_t component, int32_t x, int32_t y, int32_t start, int32_t end, int32_t count, int32_t* levels, int32_t& total );

	bool avc_read_luma ( avc_decoder& decoder, base::bits_in& from, int32_t address, int32_t component );

	bool avc_read_residual ( avc_decoder& decoder, base::bits_in& from, int32_t address );

	int32_t avc_intra_prediction ( avc_decoder& decoder, int32_t address, int32_t x4, int32_t y4 );

	bool avc_read_intra ( avc_decoder& decoder, base::bits_in& from, int32_t address, bool wide );

	int32_t avc_reference_increment ( const avc_decoder& decoder, int32_t address, int32_t list, int32_t x4, int32_t y4 );

	int32_t avc_difference_sum ( const avc_decoder& decoder, int32_t address, int32_t list, int32_t x4, int32_t y4, int32_t component );

	bool avc_read_inter ( avc_decoder& decoder, base::bits_in& from, int32_t address, int32_t type );

	int32_t avc_cbp_increment ( const avc_decoder& decoder, int32_t address, int32_t b8, int32_t luma );

	void avc_cbp_chroma_increments ( const avc_decoder& decoder, int32_t address, int32_t* increments );

	int32_t avc_chroma_mode_increment ( const avc_decoder& decoder, int32_t address );

	int32_t avc_type_increment ( const avc_decoder& decoder, int32_t address );

	int32_t avc_qp_increment ( const avc_decoder& decoder );

	int32_t avc_read_cbp ( avc_decoder& decoder, base::bits_in& from, int32_t address, bool intra );

	void avc_set_qp ( avc_decoder& decoder, avc_block& block );

	bool avc_read_macroblock ( avc_decoder& decoder, base::bits_in& from, int32_t address, bool skipped );
}