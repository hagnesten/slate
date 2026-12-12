#pragma once

#include "media/images/png/png.h"

namespace media {
	struct prores_bits {
		const uint8_t* data = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		bool failed = false;
	};

	struct prores_put {
		base::list < uint8_t >* out = nullptr;
		uint64_t held = 0;
		int32_t count = 0;
	};

	struct prores_code {
		int32_t last = 0;
		int32_t rice = 0;
		int32_t exp = 0;
	};

	struct prores_frame {
		int32_t width = 0;
		int32_t height = 0;
		int32_t chroma = 2;
		int32_t interlace = 0;
		int32_t alpha_type = 0;
		int32_t rate_code = 0;
		int32_t primaries = 1;
		int32_t transfer = 1;
		int32_t matrix = 1;
		base::list < uint16_t > luma;
		base::list < uint16_t > blue;
		base::list < uint16_t > red;
		base::list < uint16_t > alpha;
	};

	struct prores_slice {
		int32_t row = 0;
		int32_t first = 0;
		int32_t count = 0;
		int32_t step = 1;
		int32_t offset = 0;
		int32_t tall = 0;
	};

	extern const prores_code prores_first_code;

	extern const prores_code prores_dc_codes [ 4 ];

	extern const prores_code prores_run_codes [ 16 ];

	extern const prores_code prores_level_codes [ 9 ];

	extern const uint8_t prores_scan [ 64 ];

	extern const uint8_t prores_field_scan [ 64 ];

	extern const double prores_cosines [ 8 ];

	extern const char* const prores_tags [ 6 ];

	extern const char* const prores_names [ 6 ];

	extern const int32_t prores_budgets [ 6 ];

	uint32_t prores_number ( const uint8_t* at, int32_t bytes );

	uint32_t prores_peek ( const prores_bits& from, int32_t count );

	uint32_t prores_take ( prores_bits& from, int32_t count );

	bool prores_ended ( const prores_bits& from );

	uint32_t prores_read_code ( prores_bits& from, const prores_code& code );

	void prores_give ( prores_put& into, uint32_t value, int32_t count );

	void prores_zeros ( prores_put& into, int32_t count );

	void prores_finish ( prores_put& into );

	void prores_write_code ( prores_put& into, const prores_code& code, uint32_t value );

	int32_t prores_signed ( uint32_t symbol );

	uint32_t prores_symbol ( int32_t value );

	double prores_cosine ( int32_t step );

	void prores_basis ( double* into );

	void prores_inverse ( const double* basis, const double* in, double* out );

	void prores_forward ( const double* basis, const double* in, double* out );

	int32_t prores_scale ( int32_t index );

	int32_t prores_profile ( uint32_t tag );

	int32_t prores_slices ( int32_t width_mb, int32_t log2_size, base::list < int32_t >& sizes );

	bool prores_read_coefficients ( const uint8_t* data, int64_t size, int32_t blocks, int32_t* out );

	bool prores_read_alpha ( const uint8_t* data, int64_t size, int32_t type, int32_t count, uint16_t* out );

	void prores_place ( base::list < uint16_t >& plane, int32_t width, int32_t height, int32_t x, int32_t y, const prores_slice& where, const double* values );

	bool prores_read_picture ( const uint8_t* data, int64_t size, const uint8_t* luma_weights, const uint8_t* chroma_weights, int32_t tall, int32_t step, int32_t offset, prores_frame& into );

	bool prores_read ( const uint8_t* data, int64_t size, prores_frame& into );

	void prores_gather ( const base::list < uint16_t >& plane, int32_t width, int32_t height, int32_t x, int32_t y, const double* basis, double* out );

	void prores_quantize ( const double* blocks, int32_t count, const uint8_t* weights, int32_t scale, int32_t* out );

	void prores_pack ( const int32_t* scanned, int32_t blocks, base::list < uint8_t >& out );

	void prores_pack_alpha ( const uint16_t* values, int32_t count, int32_t type, base::list < uint8_t >& out );

	void prores_weights ( int32_t profile, uint8_t* weights );

	bool prores_write ( const prores_frame& from, int32_t profile, base::list < uint8_t >& out );

	void prores_from_picture ( const picture& from, bool full, prores_frame& into );

	void prores_picture ( const prores_frame& from, picture& out );
}