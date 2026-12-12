#include "media/video/prores/prores.h"
#include "base/math/math.h"

const media::prores_code media::prores_first_code = { 0, 5, 6 };

const media::prores_code media::prores_dc_codes [ 4 ] = { { 0, 0, 1 }, { 0, 1, 2 }, { 1, 2, 3 }, { 0, 3, 4 } };

const media::prores_code media::prores_run_codes [ 16 ] = {
	{ 2, 0, 1 }, { 2, 0, 1 }, { 1, 0, 1 }, { 1, 0, 1 }, { 0, 0, 1 }, { 1, 1, 2 }, { 1, 1, 2 }, { 1, 1, 2 },
	{ 1, 1, 2 }, { 0, 1, 2 }, { 0, 1, 2 }, { 0, 1, 2 }, { 0, 1, 2 }, { 0, 1, 2 }, { 0, 1, 2 }, { 0, 2, 3 }
};

const media::prores_code media::prores_level_codes [ 9 ] = { { 2, 0, 2 }, { 1, 0, 1 }, { 2, 0, 1 }, { 0, 0, 1 }, { 0, 1, 2 }, { 0, 1, 2 }, { 0, 1, 2 }, { 0, 1, 2 }, { 0, 2, 3 } };

const uint8_t media::prores_scan [ 64 ] = {
	0, 1, 4, 5, 16, 17, 21, 22,
	2, 3, 6, 7, 18, 20, 23, 28,
	8, 9, 12, 13, 19, 24, 27, 29,
	10, 11, 14, 15, 25, 26, 30, 31,
	32, 33, 37, 38, 45, 46, 53, 54,
	34, 36, 39, 44, 47, 52, 55, 60,
	35, 40, 43, 48, 51, 56, 59, 61,
	41, 42, 49, 50, 57, 58, 62, 63
};

const uint8_t media::prores_field_scan [ 64 ] = {
	0, 2, 8, 10, 32, 34, 35, 41,
	1, 3, 9, 11, 33, 36, 40, 42,
	4, 6, 12, 14, 37, 39, 43, 49,
	5, 7, 13, 15, 38, 44, 48, 50,
	16, 18, 19, 25, 45, 47, 51, 57,
	17, 20, 24, 26, 46, 52, 56, 58,
	21, 23, 27, 30, 53, 55, 59, 62,
	22, 28, 29, 31, 54, 60, 61, 63
};

const double media::prores_cosines [ 8 ] = { 1.0, 0.98078528040323043, 0.92387953251128674, 0.83146961230254524, 0.70710678118654752, 0.55557023301960218, 0.38268343236508977, 0.19509032201612826 };

const char* const media::prores_tags [ 6 ] = { "apco", "apcs", "apcn", "apch", "ap4h", "ap4x" };

const char* const media::prores_names [ 6 ] = { "Apple ProRes 422 Proxy", "Apple ProRes 422 LT", "Apple ProRes 422", "Apple ProRes 422 HQ", "Apple ProRes 4444", "Apple ProRes 4444 XQ" };

const int32_t media::prores_budgets [ 6 ] = { 180, 410, 600, 900, 1350, 2040 };

uint32_t media::prores_number ( const uint8_t* at, int32_t bytes ) {
	uint32_t value = 0;

	for ( int32_t i = 0; i < bytes; i++ )
		value = value << 8 | at [ i ];

	return value;
}

uint32_t media::prores_peek ( const prores_bits& from, int32_t count ) {
	uint64_t window = 0;
	int64_t byte = from.at >> 3;

	if ( count <= 0 )
		return 0;

	for ( int32_t i = 0; i < 8; i++ )
		window = window << 8 | ( byte + i < from.size ? from.data [ byte + i ] : 0 );

	window <<= from.at & 7;

	return static_cast < uint32_t > ( window >> ( 64 - count ) );
}

uint32_t media::prores_take ( prores_bits& from, int32_t count ) {
	uint32_t value = prores_peek ( from, count );

	from.at += count;

	if ( from.at > from.size * 8 )
		from.failed = true;

	return value;
}

bool media::prores_ended ( const prores_bits& from ) {
	int64_t left = from.size * 8 - from.at;

	return left <= 0 || ( left < 32 && prores_peek ( from, static_cast < int32_t > ( left ) ) == 0 );
}

uint32_t media::prores_read_code ( prores_bits& from, const prores_code& code ) {
	uint32_t window = prores_peek ( from, 32 );
	int32_t zeros = 0;

	while ( zeros < 32 && !( window & ( 0x80000000u >> zeros ) ) )
		zeros++;

	if ( zeros <= code.last ) {
		from.at += zeros + 1;

		return static_cast < uint32_t > ( zeros ) << code.rice | prores_take ( from, code.rice );
	}

	int32_t level = zeros - code.last - 1;

	if ( level + code.exp + 1 > 32 ) {
		from.failed = true;

		return 0;
	}

	from.at += zeros;

	uint32_t word = prores_take ( from, level + code.exp + 1 );

	return word - ( 1u << code.exp ) + ( static_cast < uint32_t > ( code.last + 1 ) << code.rice );
}

void media::prores_give ( prores_put& into, uint32_t value, int32_t count ) {
	if ( count <= 0 )
		return;

	if ( count > 24 ) {
		prores_give ( into, value >> 16, count - 16 );
		prores_give ( into, value & 0xFFFF, 16 );

		return;
	}

	into.held = into.held << count | ( value & ( ( 1u << count ) - 1 ) );
	into.count += count;

	while ( into.count >= 8 ) {
		into.out->push ( static_cast < uint8_t > ( into.held >> ( into.count - 8 ) ) );
		into.count -= 8;
	}

	into.held &= ( 1ull << into.count ) - 1;
}

void media::prores_zeros ( prores_put& into, int32_t count ) {
	while ( count > 0 ) {
		int32_t part = base::least ( count, 24 );

		prores_give ( into, 0, part );
		count -= part;
	}
}

void media::prores_finish ( prores_put& into ) {
	if ( into.count > 0 )
		prores_give ( into, 0, 8 - into.count );
}

void media::prores_write_code ( prores_put& into, const prores_code& code, uint32_t value ) {
	uint32_t edge = static_cast < uint32_t > ( code.last + 1 ) << code.rice;

	if ( value < edge ) {
		prores_give ( into, 1, static_cast < int32_t > ( value >> code.rice ) + 1 );
		prores_give ( into, value & ( ( 1u << code.rice ) - 1 ), code.rice );

		return;
	}

	uint32_t word = value - edge + ( 1u << code.exp );
	int32_t width = 0;

	while ( width < 32 && ( word >> width ) != 0 )
		width++;

	prores_zeros ( into, code.last + 1 + width - 1 - code.exp );
	prores_give ( into, word, width );
}

int32_t media::prores_signed ( uint32_t symbol ) {
	return symbol & 1 ? -static_cast < int32_t > ( ( symbol + 1 ) >> 1 ) : static_cast < int32_t > ( symbol >> 1 );
}

uint32_t media::prores_symbol ( int32_t value ) {
	return value >= 0 ? static_cast < uint32_t > ( value ) * 2 : static_cast < uint32_t > ( -value ) * 2 - 1;
}

double media::prores_cosine ( int32_t step ) {
	step &= 31;

	if ( step > 16 )
		step = 32 - step;

	if ( step > 8 )
		return -prores_cosines [ 16 - step ];

	return step == 8 ? 0.0 : prores_cosines [ step ];
}

void media::prores_basis ( double* into ) {
	for ( int32_t x = 0; x < 8; x++ )
		for ( int32_t u = 0; u < 8; u++ )
			into [ x * 8 + u ] = ( u == 0 ? prores_cosines [ 4 ] : 1.0 ) * prores_cosine ( ( 2 * x + 1 ) * u ) * 0.5;
}

void media::prores_inverse ( const double* basis, const double* in, double* out ) {
	double middle [ 64 ];

	for ( int32_t v = 0; v < 8; v++ ) {
		for ( int32_t x = 0; x < 8; x++ ) {
			double sum = 0.0;

			for ( int32_t u = 0; u < 8; u++ )
				sum += basis [ x * 8 + u ] * in [ v * 8 + u ];

			middle [ v * 8 + x ] = sum;
		}
	}

	for ( int32_t y = 0; y < 8; y++ ) {
		for ( int32_t x = 0; x < 8; x++ ) {
			double sum = 0.0;

			for ( int32_t v = 0; v < 8; v++ )
				sum += basis [ y * 8 + v ] * middle [ v * 8 + x ];

			out [ y * 8 + x ] = sum;
		}
	}
}

void media::prores_forward ( const double* basis, const double* in, double* out ) {
	double middle [ 64 ];

	for ( int32_t y = 0; y < 8; y++ ) {
		for ( int32_t u = 0; u < 8; u++ ) {
			double sum = 0.0;

			for ( int32_t x = 0; x < 8; x++ )
				sum += basis [ x * 8 + u ] * in [ y * 8 + x ];

			middle [ y * 8 + u ] = sum;
		}
	}

	for ( int32_t v = 0; v < 8; v++ ) {
		for ( int32_t u = 0; u < 8; u++ ) {
			double sum = 0.0;

			for ( int32_t y = 0; y < 8; y++ )
				sum += basis [ y * 8 + v ] * middle [ y * 8 + u ];

			out [ v * 8 + u ] = sum;
		}
	}
}

int32_t media::prores_scale ( int32_t index ) {
	index = base::clamp ( index, 1, 224 );

	return index <= 128 ? index : 128 + 4 * ( index - 128 );
}

int32_t media::prores_profile ( uint32_t tag ) {
	for ( int32_t i = 0; i < 6; i++ )
		if ( prores_number ( reinterpret_cast < const uint8_t* > ( prores_tags [ i ] ), 4 ) == tag )
			return i;

	return -1;
}

int32_t media::prores_slices ( int32_t width_mb, int32_t log2_size, base::list < int32_t >& sizes ) {
	int32_t size = 1 << log2_size;
	int32_t left = width_mb;

	sizes.clear ( );

	while ( left > 0 && size > 0 ) {
		while ( left >= size ) {
			sizes.push ( size );
			left -= size;
		}

		size /= 2;
	}

	return sizes.count ( );
}

bool media::prores_read_coefficients ( const uint8_t* data, int64_t size, int32_t blocks, int32_t* out ) {
	prores_bits from;
	int32_t total = blocks * 64;
	int32_t before = 3;
	int32_t run_before = 4;
	int32_t level_before = 1;
	int32_t n = blocks;

	from.data = data;
	from.size = size;

	for ( int32_t i = 0; i < total; i++ )
		out [ i ] = 0;

	int32_t dc = prores_signed ( prores_read_code ( from, prores_first_code ) );

	out [ 0 ] = dc;

	for ( int32_t i = 1; i < blocks; i++ ) {
		int32_t step = prores_signed ( prores_read_code ( from, prores_dc_codes [ base::least ( before < 0 ? -before : before, 3 ) ] ) );
		int32_t change = before >= 0 ? step : -step;

		dc += change;
		out [ i ] = dc;
		before = change;
	}

	while ( !from.failed && !prores_ended ( from ) ) {
		uint32_t run = prores_read_code ( from, prores_run_codes [ base::least ( run_before, 15 ) ] );
		uint32_t level = prores_read_code ( from, prores_level_codes [ base::least ( level_before, 8 ) ] );
		uint32_t sign = prores_take ( from, 1 );

		if ( run >= static_cast < uint32_t > ( total ) || level >= 0x100000 )
			return false;

		run_before = static_cast < int32_t > ( run );
		level_before = static_cast < int32_t > ( level );
		n += static_cast < int32_t > ( run );

		if ( n >= total )
			return false;

		out [ n++ ] = sign ? -static_cast < int32_t > ( level + 1 ) : static_cast < int32_t > ( level + 1 );
	}

	return !from.failed;
}

bool media::prores_read_alpha ( const uint8_t* data, int64_t size, int32_t type, int32_t count, uint16_t* out ) {
	prores_bits from;
	int32_t mask = type == 1 ? 0xFF : 0xFFFF;
	int32_t small = type == 1 ? 3 : 6;
	int32_t wide = type == 1 ? 8 : 16;
	int32_t alpha = -1;
	int32_t n = 0;

	from.data = data;
	from.size = size;

	while ( n < count && !from.failed ) {
		if ( prores_take ( from, 1 ) == 0 ) {
			int32_t amount = static_cast < int32_t > ( prores_take ( from, small ) ) + 1;

			alpha += prores_take ( from, 1 ) ? -amount : amount;
		} else {
			alpha += static_cast < int32_t > ( prores_take ( from, wide ) );
		}

		alpha &= mask;

		int32_t run = 1;

		if ( prores_take ( from, 1 ) == 0 ) {
			run = static_cast < int32_t > ( prores_take ( from, 4 ) );
			run = run != 0 ? run + 1 : static_cast < int32_t > ( prores_take ( from, 11 ) ) + 1;
		}

		for ( int32_t m = 0; m < run && n < count; m++ )
			out [ n++ ] = static_cast < uint16_t > ( alpha );
	}

	return !from.failed && n == count;
}

void media::prores_place ( base::list < uint16_t >& plane, int32_t width, int32_t height, int32_t x, int32_t y, const prores_slice& where, const double* values ) {
	for ( int32_t r = 0; r < 8; r++ ) {
		int32_t row = ( y + r ) * where.step + where.offset;

		if ( y + r >= where.tall || row >= height )
			continue;

		for ( int32_t c = 0; c < 8 && x + c < width; c++ ) {
			double level = values [ r * 8 + c ] * 2.0 + 512.5;
			int32_t sample = level <= 4.0 ? 4 : static_cast < int32_t > ( level );

			plane [ row * width + x + c ] = static_cast < uint16_t > ( base::least ( sample, 1019 ) );
		}
	}
}

bool media::prores_read_picture ( const uint8_t* data, int64_t size, const uint8_t* luma_weights, const uint8_t* chroma_weights, int32_t tall, int32_t step, int32_t offset, prores_frame& into ) {
	base::list < int32_t > sizes;
	base::list < int32_t > coefficients;
	double basis [ 64 ];
	double spread [ 64 ];
	double block [ 64 ];

	if ( size < 8 )
		return false;

	int32_t header = data [ 0 ] >> 3;
	int64_t picture_size = prores_number ( data + 1, 4 );
	int32_t log2_size = data [ 7 ] >> 4 & 3;
	int32_t width_mb = ( into.width + 15 ) / 16;
	int32_t height_mb = ( tall + 15 ) / 16;
	int32_t across = prores_slices ( width_mb, log2_size, sizes );
	int32_t count = across * height_mb;
	int32_t chroma_width = into.chroma == 2 ? ( into.width + 1 ) / 2 : into.width;
	int32_t chroma_blocks = into.chroma == 2 ? 2 : 4;
	const uint8_t* scan = into.interlace ? prores_field_scan : prores_scan;
	int64_t at = header + count * 2;

	if ( header < 8 || picture_size > size || at > picture_size )
		return false;

	prores_basis ( basis );

	for ( int32_t i = 0; i < height_mb; i++ ) {
		int32_t first = 0;

		for ( int32_t j = 0; j < across; j++ ) {
			int64_t slice_size = prores_number ( data + header + ( i * across + j ) * 2, 2 );
			const uint8_t* slice = data + at;
			int32_t mbs = sizes [ j ];
			prores_slice where;

			if ( at + slice_size > picture_size || slice_size < 6 )
				return false;

			int32_t slice_header = slice [ 0 ] >> 3;
			int32_t scale = prores_scale ( slice [ 1 ] );
			int64_t parts [ 4 ] = { prores_number ( slice + 2, 2 ), prores_number ( slice + 4, 2 ), 0, 0 };

			if ( slice_header < ( into.alpha_type ? 8 : 6 ) || slice_header > slice_size )
				return false;

			parts [ 2 ] = into.alpha_type ? prores_number ( slice + 6, 2 ) : slice_size - slice_header - parts [ 0 ] - parts [ 1 ];
			parts [ 3 ] = slice_size - slice_header - parts [ 0 ] - parts [ 1 ] - parts [ 2 ];

			if ( parts [ 2 ] < 0 || parts [ 3 ] < 0 )
				return false;

			where.row = i;
			where.first = first;
			where.count = mbs;
			where.step = step;
			where.offset = offset;
			where.tall = tall;

			const uint8_t* part = slice + slice_header;

			for ( int32_t c = 0; c < 3; c++ ) {
				int32_t per = c == 0 ? 4 : chroma_blocks;
				int32_t blocks = per * mbs;
				const uint8_t* weights = c == 0 ? luma_weights : chroma_weights;
				base::list < uint16_t >& plane = c == 0 ? into.luma : c == 1 ? into.blue : into.red;
				int32_t plane_width = c == 0 ? into.width : chroma_width;

				coefficients.resize ( blocks * 64 );

				if ( !prores_read_coefficients ( part, parts [ c ], blocks, coefficients.data ( ) ) )
					return false;

				for ( int32_t b = 0; b < blocks; b++ ) {
					int32_t m = b / per;
					int32_t inside = b % per;
					int32_t x = 0;
					int32_t y = i * 16;

					for ( int32_t k = 0; k < 64; k++ )
						spread [ k ] = static_cast < double > ( coefficients [ blocks * scan [ k ] + b ] ) * static_cast < double > ( weights [ k ] ) * static_cast < double > ( scale ) / 8.0;

					prores_inverse ( basis, spread, block );

					if ( c == 0 ) {
						x = ( first + m ) * 16 + ( inside & 1 ) * 8;
						y += ( inside >> 1 ) * 8;
					} else if ( per == 2 ) {
						x = ( first + m ) * 8;
						y += inside * 8;
					} else {
						x = ( first + m ) * 16 + ( inside >> 1 ) * 8;
						y += ( inside & 1 ) * 8;
					}

					prores_place ( plane, plane_width, into.height, x, y, where, block );
				}

				part += parts [ c ];
			}

			if ( into.alpha_type ) {
				int32_t rows = i < height_mb - 1 ? 16 : tall - 16 * ( height_mb - 1 );
				int32_t wide = 16 * mbs;
				base::list < uint16_t > values;

				values.resize ( wide * rows );

				if ( !prores_read_alpha ( part, parts [ 3 ], into.alpha_type, wide * rows, values.data ( ) ) )
					return false;

				for ( int32_t r = 0; r < rows; r++ ) {
					int32_t row = ( i * 16 + r ) * step + offset;

					for ( int32_t n = 0; n < wide && row < into.height && first * 16 + n < into.width; n++ )
						into.alpha [ row * into.width + first * 16 + n ] = values [ r * wide + n ];
				}
			}

			at += slice_size;
			first += mbs;
		}
	}

	return true;
}

bool media::prores_read ( const uint8_t* data, int64_t size, prores_frame& into ) {
	uint8_t luma_weights [ 64 ];
	uint8_t chroma_weights [ 64 ];

	if ( size < 28 || prores_number ( data + 4, 4 ) != 0x69637066 )
		return false;

	int32_t header = static_cast < int32_t > ( prores_number ( data + 8, 2 ) );
	int32_t version = data [ 11 ];
	int64_t at = 28;

	into.width = static_cast < int32_t > ( prores_number ( data + 16, 2 ) );
	into.height = static_cast < int32_t > ( prores_number ( data + 18, 2 ) );
	into.chroma = data [ 20 ] >> 6;
	into.interlace = data [ 20 ] >> 2 & 3;
	into.rate_code = data [ 21 ] & 15;
	into.primaries = data [ 22 ];
	into.transfer = data [ 23 ];
	into.matrix = data [ 24 ];
	into.alpha_type = data [ 25 ] & 15;

	if ( header < 20 || 8 + header > size || version > 1 || ( into.chroma != 2 && into.chroma != 3 ) || into.interlace == 3 || into.alpha_type > 2 || into.width < 1 || into.height < 1 || into.width > 16384 || into.height > 16384 )
		return false;

	for ( int32_t k = 0; k < 64; k++ )
		luma_weights [ k ] = 4;

	if ( data [ 27 ] & 2 ) {
		if ( at + 64 > 8 + header )
			return false;

		for ( int32_t k = 0; k < 64; k++ )
			luma_weights [ k ] = data [ at + k ];

		at += 64;
	}

	for ( int32_t k = 0; k < 64; k++ )
		chroma_weights [ k ] = luma_weights [ k ];

	if ( data [ 27 ] & 1 ) {
		if ( at + 64 > 8 + header )
			return false;

		for ( int32_t k = 0; k < 64; k++ )
			chroma_weights [ k ] = data [ at + k ];
	}

	int32_t chroma_width = into.chroma == 2 ? ( into.width + 1 ) / 2 : into.width;

	into.luma.resize ( into.width * into.height );
	into.blue.resize ( chroma_width * into.height );
	into.red.resize ( chroma_width * into.height );
	into.alpha.resize ( into.alpha_type ? into.width * into.height : 0 );
	at = 8 + header;

	for ( int32_t p = 0; p < ( into.interlace ? 2 : 1 ); p++ ) {
		bool top = into.interlace == 0 || ( into.interlace == 1 && p == 0 ) || ( into.interlace == 2 && p == 1 );
		int32_t tall = into.interlace == 0 ? into.height : top ? ( into.height + 1 ) / 2 : into.height / 2;

		if ( at + 8 > size || !prores_read_picture ( data + at, size - at, luma_weights, chroma_weights, tall, into.interlace ? 2 : 1, top ? 0 : 1, into ) )
			return false;

		at += prores_number ( data + at + 1, 4 );
	}

	return true;
}

void media::prores_gather ( const base::list < uint16_t >& plane, int32_t width, int32_t height, int32_t x, int32_t y, const double* basis, double* out ) {
	double block [ 64 ];

	for ( int32_t r = 0; r < 8; r++ ) {
		int32_t row = base::least ( y + r, height - 1 );

		for ( int32_t c = 0; c < 8; c++ )
			block [ r * 8 + c ] = static_cast < double > ( plane [ row * width + base::least ( x + c, width - 1 ) ] ) * 0.5 - 256.0;
	}

	prores_forward ( basis, block, out );
}

void media::prores_quantize ( const double* blocks, int32_t count, const uint8_t* weights, int32_t scale, int32_t* out ) {
	for ( int32_t b = 0; b < count; b++ ) {
		for ( int32_t k = 0; k < 64; k++ ) {
			double level = blocks [ b * 64 + k ] * 8.0 / ( static_cast < double > ( weights [ k ] ) * static_cast < double > ( scale ) );
			int32_t whole = level >= 0.0 ? static_cast < int32_t > ( level + 0.5 ) : -static_cast < int32_t > ( 0.5 - level );

			out [ count * prores_scan [ k ] + b ] = whole;
		}
	}
}

void media::prores_pack ( const int32_t* scanned, int32_t blocks, base::list < uint8_t >& out ) {
	prores_put into;
	int32_t before = 3;
	int32_t run = 0;
	int32_t run_before = 4;
	int32_t level_before = 1;

	into.out = &out;
	prores_write_code ( into, prores_first_code, prores_symbol ( scanned [ 0 ] ) );

	for ( int32_t i = 1; i < blocks; i++ ) {
		int32_t change = scanned [ i ] - scanned [ i - 1 ];

		prores_write_code ( into, prores_dc_codes [ base::least ( before < 0 ? -before : before, 3 ) ], prores_symbol ( before >= 0 ? change : -change ) );
		before = change;
	}

	for ( int32_t n = blocks; n < blocks * 64; n++ ) {
		int32_t value = scanned [ n ];

		if ( value == 0 ) {
			run++;

			continue;
		}

		int32_t level = ( value < 0 ? -value : value ) - 1;

		prores_write_code ( into, prores_run_codes [ base::least ( run_before, 15 ) ], static_cast < uint32_t > ( run ) );
		prores_write_code ( into, prores_level_codes [ base::least ( level_before, 8 ) ], static_cast < uint32_t > ( level ) );
		prores_give ( into, value < 0 ? 1 : 0, 1 );
		run_before = run;
		level_before = level;
		run = 0;
	}

	prores_finish ( into );
}

void media::prores_pack_alpha ( const uint16_t* values, int32_t count, int32_t type, base::list < uint8_t >& out ) {
	prores_put into;
	int32_t mask = type == 1 ? 0xFF : 0xFFFF;
	int32_t small = type == 1 ? 3 : 6;
	int32_t wide = type == 1 ? 8 : 16;
	int32_t limit = type == 1 ? 8 : 64;
	int32_t before = -1;

	into.out = &out;

	for ( int32_t n = 0; n < count; ) {
		int32_t value = values [ n ];
		int32_t run = 1;

		while ( n + run < count && run < 2048 && values [ n + run ] == value )
			run++;

		int32_t change = value - before;
		int32_t amount = change < 0 ? -change : change;

		if ( amount >= 1 && amount <= limit ) {
			prores_give ( into, 0, 1 );
			prores_give ( into, static_cast < uint32_t > ( amount - 1 ), small );
			prores_give ( into, change < 0 ? 1 : 0, 1 );
		} else {
			prores_give ( into, 1, 1 );
			prores_give ( into, static_cast < uint32_t > ( change & mask ), wide );
		}

		if ( run == 1 ) {
			prores_give ( into, 1, 1 );
		} else if ( run <= 16 ) {
			prores_give ( into, static_cast < uint32_t > ( run - 1 ), 5 );
		} else {
			prores_give ( into, 0, 5 );
			prores_give ( into, static_cast < uint32_t > ( run - 1 ), 11 );
		}

		before = value;
		n += run;
	}

	prores_finish ( into );
}

void media::prores_weights ( int32_t profile, uint8_t* weights ) {
	int32_t slope = profile == 0 ? 3 : profile == 1 ? 2 : profile == 2 ? 1 : 0;

	for ( int32_t v = 0; v < 8; v++ )
		for ( int32_t u = 0; u < 8; u++ )
			weights [ v * 8 + u ] = static_cast < uint8_t > ( profile == 5 ? 2 : 4 + ( u + v ) * slope );
}

bool media::prores_write ( const prores_frame& from, int32_t profile, base::list < uint8_t >& out ) {
	base::list < int32_t > sizes;
	base::list < double > planes [ 3 ];
	base::list < int32_t > scanned;
	base::list < uint8_t > parts [ 3 ];
	base::list < uint8_t > alpha;
	base::list < uint16_t > values;
	uint8_t weights [ 64 ];
	double basis [ 64 ];
	int32_t chroma_width = from.chroma == 2 ? ( from.width + 1 ) / 2 : from.width;
	int32_t chroma_blocks = from.chroma == 2 ? 2 : 4;
	bool loaded = false;

	if ( from.width < 1 || from.height < 1 || from.width > 16384 || from.height > 16384 || profile < 0 || profile > 5 || from.luma.count ( ) < from.width * from.height )
		return false;

	prores_weights ( profile, weights );
	prores_basis ( basis );

	for ( uint8_t each : weights )
		loaded = loaded || each != 4;

	int32_t start = out.count ( );
	int32_t width_mb = ( from.width + 15 ) / 16;
	int32_t height_mb = ( from.height + 15 ) / 16;
	int32_t across = prores_slices ( width_mb, 3, sizes );
	int32_t count = across * height_mb;
	int32_t version = from.chroma == 2 && from.alpha_type == 0 ? 0 : 1;
	uint32_t header = loaded ? 84 : 20;
	const uint8_t front [ 28 ] = {
		0, 0, 0, 0, 'i', 'c', 'p', 'f',
		static_cast < uint8_t > ( header >> 8 ), static_cast < uint8_t > ( header ), 0, static_cast < uint8_t > ( version ), 's', 'l', 'a', 't',
		static_cast < uint8_t > ( from.width >> 8 ), static_cast < uint8_t > ( from.width ), static_cast < uint8_t > ( from.height >> 8 ), static_cast < uint8_t > ( from.height ),
		static_cast < uint8_t > ( from.chroma << 6 ), static_cast < uint8_t > ( from.rate_code & 15 ), static_cast < uint8_t > ( from.primaries ), static_cast < uint8_t > ( from.transfer ),
		static_cast < uint8_t > ( from.matrix ), static_cast < uint8_t > ( from.alpha_type ), 0, static_cast < uint8_t > ( loaded ? 2 : 0 )
	};

	for ( uint8_t each : front )
		out.push ( each );

	for ( int32_t k = 0; loaded && k < 64; k++ )
		out.push ( weights [ k ] );

	int32_t picture_at = out.count ( );
	const uint8_t opening [ 8 ] = { 0x40, 0, 0, 0, 0, static_cast < uint8_t > ( count <= 65535 ? count >> 8 : 0 ), static_cast < uint8_t > ( count <= 65535 ? count : 0 ), 0x30 };

	for ( uint8_t each : opening )
		out.push ( each );

	int32_t table_at = out.count ( );

	for ( int32_t i = 0; i < count * 2; i++ )
		out.push ( 0 );

	for ( int32_t i = 0; i < height_mb; i++ ) {
		int32_t first = 0;

		for ( int32_t j = 0; j < across; j++ ) {
			int32_t mbs = sizes [ j ];
			int32_t budget = prores_budgets [ profile ] * mbs / 8;

			for ( int32_t c = 0; c < 3; c++ ) {
				int32_t per = c == 0 ? 4 : chroma_blocks;
				const base::list < uint16_t >& plane = c == 0 ? from.luma : c == 1 ? from.blue : from.red;
				int32_t plane_width = c == 0 ? from.width : chroma_width;

				planes [ c ].resize ( per * mbs * 64 );

				for ( int32_t b = 0; b < per * mbs; b++ ) {
					int32_t m = b / per;
					int32_t inside = b % per;
					int32_t x = c == 0 ? ( first + m ) * 16 + ( inside & 1 ) * 8 : per == 2 ? ( first + m ) * 8 : ( first + m ) * 16 + ( inside >> 1 ) * 8;
					int32_t y = i * 16 + ( c == 0 ? ( inside >> 1 ) * 8 : per == 2 ? inside * 8 : ( inside & 1 ) * 8 );

					prores_gather ( plane, plane_width, from.height, x, y, basis, planes [ c ].data ( ) + b * 64 );
				}
			}

			int32_t low = 1;
			int32_t high = 224;
			int32_t chosen = 224;

			while ( low <= high ) {
				int32_t middle = ( low + high ) / 2;
				int32_t total = 0;

				for ( int32_t c = 0; c < 3; c++ ) {
					int32_t blocks = ( c == 0 ? 4 : chroma_blocks ) * mbs;

					scanned.resize ( blocks * 64 );
					prores_quantize ( planes [ c ].data ( ), blocks, weights, prores_scale ( middle ), scanned.data ( ) );
					parts [ c ].clear ( );
					prores_pack ( scanned.data ( ), blocks, parts [ c ] );
					total += parts [ c ].count ( );
				}

				if ( total <= budget ) {
					chosen = middle;
					high = middle - 1;
				} else {
					low = middle + 1;
				}
			}

			for ( int32_t c = 0; c < 3; c++ ) {
				int32_t blocks = ( c == 0 ? 4 : chroma_blocks ) * mbs;

				scanned.resize ( blocks * 64 );
				prores_quantize ( planes [ c ].data ( ), blocks, weights, prores_scale ( chosen ), scanned.data ( ) );
				parts [ c ].clear ( );
				prores_pack ( scanned.data ( ), blocks, parts [ c ] );
			}

			alpha.clear ( );

			if ( from.alpha_type ) {
				int32_t rows = i < height_mb - 1 ? 16 : from.height - 16 * ( height_mb - 1 );
				int32_t wide = 16 * mbs;

				values.resize ( wide * rows );

				for ( int32_t r = 0; r < rows; r++ )
					for ( int32_t n = 0; n < wide; n++ )
						values [ r * wide + n ] = from.alpha [ ( i * 16 + r ) * from.width + base::least ( first * 16 + n, from.width - 1 ) ];

				prores_pack_alpha ( values.data ( ), wide * rows, from.alpha_type, alpha );
			}

			int32_t slice_header = from.alpha_type ? 8 : 6;
			int32_t slice_size = slice_header + parts [ 0 ].count ( ) + parts [ 1 ].count ( ) + parts [ 2 ].count ( ) + alpha.count ( );
			int32_t entry = table_at + ( i * across + j ) * 2;

			if ( slice_size > 65535 || parts [ 0 ].count ( ) > 65535 || parts [ 1 ].count ( ) > 65535 || parts [ 2 ].count ( ) > 65535 )
				return false;

			out [ entry ] = static_cast < uint8_t > ( slice_size >> 8 );
			out [ entry + 1 ] = static_cast < uint8_t > ( slice_size );
			out.push ( static_cast < uint8_t > ( slice_header << 3 ) );
			out.push ( static_cast < uint8_t > ( chosen ) );

			for ( int32_t c = 0; c < ( from.alpha_type ? 3 : 2 ); c++ ) {
				out.push ( static_cast < uint8_t > ( parts [ c ].count ( ) >> 8 ) );
				out.push ( static_cast < uint8_t > ( parts [ c ].count ( ) ) );
			}

			for ( int32_t c = 0; c < 3; c++ )
				for ( uint8_t each : parts [ c ] )
					out.push ( each );

			for ( uint8_t each : alpha )
				out.push ( each );

			first += mbs;
		}
	}

	uint32_t picture_size = static_cast < uint32_t > ( out.count ( ) - picture_at );
	uint32_t frame_size = static_cast < uint32_t > ( out.count ( ) - start );

	for ( int32_t i = 0; i < 4; i++ ) {
		out [ picture_at + 1 + i ] = static_cast < uint8_t > ( picture_size >> ( ( 3 - i ) * 8 ) );
		out [ start + i ] = static_cast < uint8_t > ( frame_size >> ( ( 3 - i ) * 8 ) );
	}

	return true;
}

void media::prores_from_picture ( const picture& from, bool full, prores_frame& into ) {
	base::list < float > blue;
	base::list < float > red;
	int32_t width = from.width;
	int32_t chroma_width = full ? width : ( width + 1 ) / 2;

	into.width = width;
	into.height = from.height;
	into.chroma = full ? 3 : 2;
	into.alpha_type = full ? 2 : 0;
	into.interlace = 0;
	into.primaries = 1;
	into.transfer = 1;
	into.matrix = 1;
	into.luma.resize ( width * from.height );
	into.blue.resize ( chroma_width * from.height );
	into.red.resize ( chroma_width * from.height );
	into.alpha.resize ( full ? width * from.height : 0 );
	blue.resize ( width * from.height );
	red.resize ( width * from.height );

	for ( int32_t i = 0; i < width * from.height; i++ ) {
		const uint8_t* pixel = from.rgba.data ( ) + i * 4;
		float r = static_cast < float > ( pixel [ 0 ] ) / 255.0f;
		float g = static_cast < float > ( pixel [ 1 ] ) / 255.0f;
		float b = static_cast < float > ( pixel [ 2 ] ) / 255.0f;
		float y = 0.2126f * r + 0.7152f * g + 0.0722f * b;

		into.luma [ i ] = static_cast < uint16_t > ( 64.0f + 876.0f * y + 0.5f );
		blue [ i ] = ( b - y ) / 1.8556f;
		red [ i ] = ( r - y ) / 1.5748f;

		if ( full )
			into.alpha [ i ] = static_cast < uint16_t > ( pixel [ 3 ] * 257 );
	}

	for ( int32_t y = 0; y < from.height; y++ ) {
		for ( int32_t x = 0; x < chroma_width; x++ ) {
			float cb = 0.0f;
			float cr = 0.0f;

			if ( full ) {
				cb = blue [ y * width + x ];
				cr = red [ y * width + x ];
			} else {
				int32_t middle = y * width + x * 2;
				int32_t left = y * width + base::most ( x * 2 - 1, 0 );
				int32_t right = y * width + base::least ( x * 2 + 1, width - 1 );

				cb = ( blue [ left ] + 2.0f * blue [ middle ] + blue [ right ] ) * 0.25f;
				cr = ( red [ left ] + 2.0f * red [ middle ] + red [ right ] ) * 0.25f;
			}

			into.blue [ y * chroma_width + x ] = static_cast < uint16_t > ( base::clamp ( 512.0f + 896.0f * cb + 0.5f, 0.0f, 1023.0f ) );
			into.red [ y * chroma_width + x ] = static_cast < uint16_t > ( base::clamp ( 512.0f + 896.0f * cr + 0.5f, 0.0f, 1023.0f ) );
		}
	}
}

void media::prores_picture ( const prores_frame& from, picture& out ) {
	float kr = from.matrix == 6 ? 0.299f : from.matrix == 9 ? 0.2627f : 0.2126f;
	float kb = from.matrix == 6 ? 0.114f : from.matrix == 9 ? 0.0593f : 0.0722f;
	float kg = 1.0f - kr - kb;
	int32_t chroma_width = from.chroma == 2 ? ( from.width + 1 ) / 2 : from.width;

	out.width = from.width;
	out.height = from.height;
	out.rgba.resize ( from.width * from.height * 4 );

	for ( int32_t y = 0; y < from.height; y++ ) {
		for ( int32_t x = 0; x < from.width; x++ ) {
			int32_t i = y * from.width + x;
			float cb = 0.0f;
			float cr = 0.0f;

			if ( from.chroma == 3 ) {
				cb = from.blue [ i ];
				cr = from.red [ i ];
			} else {
				int32_t left = y * chroma_width + ( x >> 1 );
				int32_t right = y * chroma_width + base::least ( ( x >> 1 ) + 1, chroma_width - 1 );

				cb = x & 1 ? ( from.blue [ left ] + from.blue [ right ] ) * 0.5f : from.blue [ left ];
				cr = x & 1 ? ( from.red [ left ] + from.red [ right ] ) * 0.5f : from.red [ left ];
			}

			float luma = ( static_cast < float > ( from.luma [ i ] ) - 64.0f ) / 876.0f;
			float pb = ( cb - 512.0f ) / 896.0f;
			float pr = ( cr - 512.0f ) / 896.0f;
			float r = luma + 2.0f * ( 1.0f - kr ) * pr;
			float b = luma + 2.0f * ( 1.0f - kb ) * pb;
			float g = ( luma - kr * r - kb * b ) / kg;
			uint8_t* pixel = out.rgba.data ( ) + i * 4;

			pixel [ 0 ] = static_cast < uint8_t > ( base::clamp ( r * 255.0f + 0.5f, 0.0f, 255.0f ) );
			pixel [ 1 ] = static_cast < uint8_t > ( base::clamp ( g * 255.0f + 0.5f, 0.0f, 255.0f ) );
			pixel [ 2 ] = static_cast < uint8_t > ( base::clamp ( b * 255.0f + 0.5f, 0.0f, 255.0f ) );
			pixel [ 3 ] = from.alpha_type == 0 ? 255 : from.alpha_type == 1 ? static_cast < uint8_t > ( from.alpha [ i ] ) : static_cast < uint8_t > ( ( static_cast < uint32_t > ( from.alpha [ i ] ) * 255 + 32767 ) / 65535 );
		}
	}
}