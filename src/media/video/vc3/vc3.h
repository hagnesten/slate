#pragma once

#include "media/images/png/png.h"
#include "base/bits/bits.h"

namespace media {
	struct vc3_kind {
		int32_t id = 0;
		int32_t weights = 0;
		int32_t codes = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t size = 0;
		int32_t quant = 32;
		int32_t qrid = 1;
		bool interlaced = false;
		bool full = false;
	};

	struct vc3_frame {
		int32_t id = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t depth = 8;
		int32_t chroma = 422;
		int32_t volume = 0;
		bool rgb = false;
		bool alpha = false;
		bool interlaced = false;
		base::list < uint16_t > planes [ 4 ];
	};

	struct vc3_unit {
		int32_t header = 0;
		int32_t version = 0;
		int32_t id = 0;
		int32_t width = 0;
		int32_t lines = 0;
		int32_t depth = 8;
		int32_t qrid = 1;
		int32_t chroma = 422;
		int32_t volume = 0;
		int32_t scanlines = 0;
		int32_t field = 0;
		bool alpha = false;
		bool lossless = false;
		bool rgb = false;
		bool interlaced = false;
	};

	struct vc3_lookup {
		base::list < uint16_t > amplitudes;
		base::list < uint16_t > runs;
		base::list < uint16_t > dc;
		base::list < uint16_t > words;
		base::list < uint16_t > run_words;
		base::list < uint16_t > dc_words;
		int32_t end = 0;
	};

	struct vc3_state {
		vc3_lookup sets [ 6 ];
	};

	extern vc3_state vc3_now;

	extern const vc3_kind vc3_kinds [ 21 ];

	extern const uint8_t vc3_order [ 64 ];

	const vc3_kind* vc3_find ( int32_t id );

	int32_t vc3_named ( const char* name );

	void vc3_build ( int32_t set );

	uint32_t vc3_number ( const uint8_t* at, int32_t bytes );

	bool vc3_parse ( const uint8_t* data, int64_t size, vc3_unit& into );

	int32_t vc3_blocks ( int32_t chroma );

	void vc3_block_spot ( int32_t chroma, int32_t k, int32_t& channel, int32_t& x, int32_t& y );

	void vc3_origin ( int32_t chroma, int32_t channel, int32_t mx, int32_t my, int32_t& x, int32_t& y );

	int32_t vc3_plane_width ( int32_t chroma, int32_t channel, int32_t width );

	int32_t vc3_plane_height ( int32_t chroma, int32_t channel, int32_t height );

	bool vc3_read_block ( base::bits_in& from, int32_t set, int32_t qrid, const uint8_t* weights, int32_t scale, int32_t quant, int32_t& predictor, const double* basis, double* out );

	void vc3_alpha_spot ( int32_t index, int32_t& x, int32_t& y );

	bool vc3_read_alpha ( base::bits_in& from, int32_t depth, uint16_t* values );

	void vc3_write_alpha ( base::bits_out& into, int32_t depth, const uint16_t* values );

	void vc3_place ( base::list < uint16_t >& plane, int32_t width, int32_t height, int32_t x, int32_t y, int32_t step, int32_t offset, int32_t depth, const double* values );

	bool vc3_read_unit ( const uint8_t* data, int64_t size, int32_t step, int32_t offset, vc3_frame& into );

	bool vc3_read ( const uint8_t* data, int64_t size, vc3_frame& into );

	int32_t vc3_frame_size ( const vc3_kind& kind, int32_t width, int32_t height, bool alpha );

	int32_t vc3_quantize ( double value, int32_t weight, int32_t scale, int32_t quant, int32_t limit );

	void vc3_write_block ( base::bits_out& into, int32_t set, int32_t qrid, const float* coefficients, const uint8_t* weights, int32_t scale, int32_t quant, int32_t& predictor );

	void vc3_gather ( const base::list < uint16_t >& plane, int32_t width, int32_t height, int32_t x, int32_t y, int32_t depth, const double* basis, float* out );

	int32_t vc3_pack ( const vc3_frame& from, const vc3_kind& kind, int32_t qrid, const base::list < float >& coefficients, int32_t scale, base::list < uint8_t >& payload, base::list < uint32_t >& offsets, int64_t& alpha_bits );

	bool vc3_write ( const vc3_frame& from, base::list < uint8_t >& out );

	void vc3_from_picture ( const picture& from, int32_t id, vc3_frame& into );

	void vc3_picture ( const vc3_frame& from, picture& out );
}