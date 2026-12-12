#include "media/video/vc3/vc3.h"
#include "media/video/vc3_tables/vc3_tables.h"
#include "media/video/dct/dct.h"
#include "base/math/math.h"
#include "base/strings/strings.h"

media::vc3_state media::vc3_now;

const media::vc3_kind media::vc3_kinds [ 21 ] = {
	{ 1235, 0, 0, 1920, 1080, 917504, 8, 2, false, false },
	{ 1237, 1, 1, 1920, 1080, 606208, 32, 1, false, false },
	{ 1238, 2, 2, 1920, 1080, 917504, 32, 1, false, false },
	{ 1241, 3, 0, 1920, 1080, 917504, 8, 2, true, false },
	{ 1242, 4, 1, 1920, 1080, 606208, 32, 1, true, false },
	{ 1243, 5, 2, 1920, 1080, 917504, 32, 1, true, false },
	{ 1244, 6, 1, 1440, 1080, 606208, 32, 1, true, false },
	{ 1250, 7, 3, 1280, 720, 458752, 8, 2, false, false },
	{ 1251, 8, 4, 1280, 720, 458752, 32, 1, false, false },
	{ 1252, 9, 5, 1280, 720, 303104, 32, 1, false, false },
	{ 1253, 1, 1, 1920, 1080, 188416, 32, 1, false, false },
	{ 1256, 10, 0, 1920, 1080, 1835008, 32, 2, false, true },
	{ 1258, 9, 5, 960, 720, 212992, 32, 1, false, false },
	{ 1259, 1, 1, 1440, 1080, 417792, 32, 1, false, false },
	{ 1270, 10, 0, 0, 0, 1835008, 32, 2, false, true },
	{ 1271, 0, 0, 0, 0, 917504, 32, 2, false, false },
	{ 1272, 2, 2, 0, 0, 917504, 32, 1, false, false },
	{ 1273, 1, 1, 0, 0, 606208, 32, 1, false, false },
	{ 1274, 1, 1, 0, 0, 188416, 32, 1, false, false },
	{ 1300, 10, 2, 0, 0, 917504, 32, 1, false, true },
	{ 1301, 10, 1, 0, 0, 606208, 32, 1, false, true }
};

const uint8_t media::vc3_order [ 64 ] = {
	0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5,
	12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
	35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
	58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63
};

const media::vc3_kind* media::vc3_find ( int32_t id ) {
	for ( const vc3_kind& each : vc3_kinds )
		if ( each.id == id )
			return &each;

	return nullptr;
}

int32_t media::vc3_named ( const char* name ) {
	const char* const names [ 5 ] = { "dnxhr_444", "dnxhr_hqx", "dnxhr_hq", "dnxhr_sq", "dnxhr_lb" };

	if ( base::equal ( name, "dnxhr" ) )
		return 1272;

	for ( int32_t i = 0; i < 5; i++ )
		if ( base::equal ( name, names [ i ] ) )
			return 1270 + i;

	return 0;
}

void media::vc3_build ( int32_t set ) {
	vc3_lookup& look = vc3_now.sets [ set ];

	if ( look.amplitudes.count ( ) == 65536 )
		return;

	look.amplitudes.resize ( 65536 );
	look.runs.resize ( 65536 );
	look.dc.resize ( 65536 );
	look.words.resize ( 256 );
	look.run_words.resize ( 63 );
	look.dc_words.resize ( 14 );

	for ( int32_t i = 0; i < 257; i++ ) {
		const vc3_amplitude& word = vc3_amplitudes [ set ] [ i ];
		int32_t start = word.code << ( 16 - word.size );

		for ( int32_t j = 0; j < 1 << ( 16 - word.size ); j++ )
			look.amplitudes [ start + j ] = static_cast < uint16_t > ( i );

		if ( word.amp == 0 )
			look.end = i;
		else
			look.words [ ( word.amp - 1 ) * 4 + word.run * 2 + word.index ] = static_cast < uint16_t > ( i );
	}

	for ( int32_t i = 0; i < 62; i++ ) {
		const vc3_run& word = vc3_runs [ set ] [ i ];
		int32_t start = word.code << ( 16 - word.size );

		for ( int32_t j = 0; j < 1 << ( 16 - word.size ); j++ )
			look.runs [ start + j ] = static_cast < uint16_t > ( i );

		look.run_words [ word.value ] = static_cast < uint16_t > ( i );
	}

	for ( int32_t i = 0; i < 14; i++ ) {
		const vc3_run& word = vc3_dc [ set ] [ i ];

		if ( word.size == 0 )
			continue;

		int32_t start = word.code << ( 16 - word.size );

		for ( int32_t j = 0; j < 1 << ( 16 - word.size ); j++ )
			look.dc [ start + j ] = static_cast < uint16_t > ( i );

		look.dc_words [ word.value ] = static_cast < uint16_t > ( i );
	}
}

uint32_t media::vc3_number ( const uint8_t* at, int32_t bytes ) {
	uint32_t value = 0;

	for ( int32_t i = 0; i < bytes; i++ )
		value = value << 8 | at [ i ];

	return value;
}

bool media::vc3_parse ( const uint8_t* data, int64_t size, vc3_unit& into ) {
	if ( size < 0x280 )
		return false;

	into.header = static_cast < int32_t > ( vc3_number ( data, 4 ) );
	into.version = data [ 4 ];
	into.id = static_cast < int32_t > ( vc3_number ( data + 0x28, 4 ) );
	into.lines = static_cast < int32_t > ( vc3_number ( data + 0x18, 2 ) );
	into.width = static_cast < int32_t > ( vc3_number ( data + 0x1A, 2 ) );
	into.qrid = data [ 0x21 ] >> 5;
	into.depth = into.qrid == 1 ? 8 : into.qrid == 2 ? 10 : 12;
	into.interlaced = ( data [ 0x22 ] >> 2 & 1 ) != 0;
	into.field = data [ 5 ] & 3;
	into.alpha = ( data [ 7 ] & 1 ) != 0;
	into.lossless = ( data [ 7 ] >> 1 & 1 ) != 0;

	int32_t sampling = data [ 0x2C ] >> 5 & 3;

	into.chroma = sampling == 1 ? 420 : sampling == 2 ? 444 : 422;
	into.rgb = ( data [ 0x2C ] & 1 ) != 0;
	into.volume = data [ 0x2C ] >> 1 & 3;
	into.scanlines = static_cast < int32_t > ( vc3_number ( data + 0x16C, 2 ) );

	const vc3_kind* kind = vc3_find ( into.id );

	if ( !kind || into.header < 0x280 || into.header > size || ( into.header & 3 ) != 0 || into.version < 1 || into.version > 5 || into.qrid < 1 || into.qrid > 3 || sampling == 3 )
		return false;

	if ( ( data [ 6 ] >> 5 & 1 ) != 0 || into.field == 0 || into.width < 1 || into.width > 16384 || into.lines < 1 || into.lines > 16384 )
		return false;

	return into.scanlines == ( into.lines + 15 ) / 16 && 0x170 + into.scanlines * 4 <= into.header && ( kind->full || into.chroma != 444 );
}

int32_t media::vc3_blocks ( int32_t chroma ) {
	return chroma == 444 ? 12 : chroma == 420 ? 6 : 8;
}

void media::vc3_block_spot ( int32_t chroma, int32_t k, int32_t& channel, int32_t& x, int32_t& y ) {
	if ( chroma == 444 ) {
		channel = ( k % 6 ) / 2;
		x = ( k & 1 ) * 8;
		y = k >= 6 ? 8 : 0;

		return;
	}

	const int32_t channels [ 8 ] = { 0, 0, 1, 2, 0, 0, 1, 2 };
	const int32_t across [ 8 ] = { 0, 8, 0, 0, 0, 8, 0, 0 };
	const int32_t down [ 8 ] = { 0, 0, 0, 0, 8, 8, 8, 8 };

	channel = channels [ k ];
	x = across [ k ];
	y = down [ k ];
}

void media::vc3_origin ( int32_t chroma, int32_t channel, int32_t mx, int32_t my, int32_t& x, int32_t& y ) {
	bool narrow = channel == 1 || channel == 2;

	x = mx * ( narrow && chroma != 444 ? 8 : 16 );
	y = my * ( narrow && chroma == 420 ? 8 : 16 );
}

int32_t media::vc3_plane_width ( int32_t chroma, int32_t channel, int32_t width ) {
	return ( channel == 1 || channel == 2 ) && chroma != 444 ? ( width + 1 ) / 2 : width;
}

int32_t media::vc3_plane_height ( int32_t chroma, int32_t channel, int32_t height ) {
	return ( channel == 1 || channel == 2 ) && chroma == 420 ? ( height + 1 ) / 2 : height;
}

bool media::vc3_read_block ( base::bits_in& from, int32_t set, int32_t qrid, const uint8_t* weights, int32_t scale, int32_t quant, int32_t& predictor, const double* basis, double* out ) {
	const vc3_lookup& look = vc3_now.sets [ set ];
	double spread [ 64 ] = { };
	int32_t limit = qrid == 1 ? 1024 : 4096;
	int32_t index_bits = qrid == 1 ? 4 : 6;
	const vc3_run& dc = vc3_dc [ set ] [ look.dc [ base::bits_peek ( from, 16 ) ] ];

	base::bits_skip ( from, dc.size );

	if ( dc.value > 0 ) {
		int32_t rho = static_cast < int32_t > ( base::bits_take ( from, dc.value ) );

		predictor += rho >= 1 << ( dc.value - 1 ) ? rho : rho + 1 - ( 1 << dc.value );
	}

	spread [ 0 ] = static_cast < double > ( base::clamp ( predictor, -limit, limit - 1 ) );

	for ( int32_t r = 1;; r++ ) {
		const vc3_amplitude& word = vc3_amplitudes [ set ] [ look.amplitudes [ base::bits_peek ( from, 16 ) ] ];

		base::bits_skip ( from, word.size );

		if ( word.amp == 0 )
			break;

		if ( r >= 64 || from.failed )
			return false;

		bool negative = base::bits_take ( from, 1 ) != 0;
		int64_t amount = word.amp;

		if ( word.index )
			amount += static_cast < int64_t > ( base::bits_take ( from, index_bits ) ) * 64;

		if ( word.run ) {
			const vc3_run& run = vc3_runs [ set ] [ look.runs [ base::bits_peek ( from, 16 ) ] ];

			base::bits_skip ( from, run.size );
			r += run.value;

			if ( r >= 64 )
				return false;
		}

		int32_t natural = vc3_order [ r ];
		int64_t step = static_cast < int64_t > ( weights [ natural ] ) * scale;		int64_t level = ( amount * step + step / 2 + ( step != quant ? quant / 2 : 0 ) ) / quant;

		spread [ natural ] = negative ? -static_cast < double > ( base::least ( level, static_cast < int64_t > ( limit ) ) ) : static_cast < double > ( base::least ( level, static_cast < int64_t > ( limit - 1 ) ) );
	}

	if ( from.failed )
		return false;

	dct_inverse ( basis, spread, out );

	return true;
}

void media::vc3_alpha_spot ( int32_t index, int32_t& x, int32_t& y ) {
	y = index >> 4;
	x = y & 1 ? 15 - ( index & 15 ) : index & 15;
}

bool media::vc3_read_alpha ( base::bits_in& from, int32_t depth, uint16_t* values ) {
	int32_t mask = ( 1 << depth ) - 1;
	int32_t rice = depth / 2 - 2;

	if ( ( base::bits_take ( from, 4 ) & 1 ) == 0 ) {
		for ( int32_t i = 0; i < 256; i++ )
			values [ i ] = static_cast < uint16_t > ( base::bits_take ( from, depth ) );

		return !from.failed;
	}

	int32_t before = mask >> 1;
	int32_t earlier = mask >> 1;

	for ( int32_t count = 0; count < 256 && !from.failed; ) {
		bool slope = base::bits_take ( from, 1 ) != 0;
		int32_t zeros = 0;

		while ( zeros < 9 && base::bits_take ( from, 1 ) == 0 )
			zeros++;

		int32_t run = ( 1 << zeros ) + static_cast < int32_t > ( base::bits_take ( from, zeros ) );
		uint32_t word = 0;

		if ( base::bits_take ( from, 1 ) != 0 ) {
			uint32_t ones = 0;

			while ( ones < 4096 && base::bits_take ( from, 1 ) != 0 )
				ones++;

			word = ones << rice | base::bits_take ( from, rice );
		} else {
			word = base::bits_take ( from, depth );
		}

		int32_t step = word & 1 ? mask - static_cast < int32_t > ( word >> 1 ) : static_cast < int32_t > ( word >> 1 );

		if ( zeros >= 9 || count + run > 256 )
			return false;

		for ( int32_t k = 0; k < run; k++, count++ ) {
			int32_t value = ( slope ? 2 * before - earlier + step : before + step ) & mask;

			values [ count ] = static_cast < uint16_t > ( value );
			earlier = before;
			before = value;
		}
	}

	return !from.failed;
}

void media::vc3_write_alpha ( base::bits_out& into, int32_t depth, const uint16_t* values ) {
	base::list < uint8_t > packed;
	base::bits_out trial;
	int32_t mask = ( 1 << depth ) - 1;
	int32_t rice = depth / 2 - 2;
	int32_t before = mask >> 1;
	int32_t earlier = mask >> 1;

	trial.out = &packed;

	for ( int32_t count = 0; count < 256; ) {
		int32_t flat = ( values [ count ] - before ) & mask;
		int32_t tilted = ( values [ count ] - ( 2 * before - earlier ) ) & mask;
		int32_t flat_size = flat > mask / 2 ? mask + 1 - flat : flat;
		int32_t tilted_size = tilted > mask / 2 ? mask + 1 - tilted : tilted;
		bool slope = tilted_size < flat_size;
		int32_t step = slope ? tilted : flat;
		int32_t run = 0;
		int32_t a = before;
		int32_t b = earlier;

		while ( count + run < 256 ) {
			int32_t value = ( slope ? 2 * a - b + step : a + step ) & mask;

			if ( value != values [ count + run ] )
				break;

			b = a;
			a = value;
			run++;
		}

		int32_t zeros = 0;

		while ( ( 2 << zeros ) <= run )
			zeros++;

		int32_t signed_step = step > mask / 2 ? step - mask - 1 : step;
		uint32_t word = signed_step >= 0 ? static_cast < uint32_t > ( signed_step ) * 2 : static_cast < uint32_t > ( -signed_step ) * 2 - 1;
		int32_t rice_size = static_cast < int32_t > ( word >> rice ) + 1 + rice;

		base::bits_put ( trial, slope ? 1 : 0, 1 );
		base::bits_zeros ( trial, zeros );
		base::bits_put ( trial, 1, 1 );
		base::bits_put ( trial, static_cast < uint32_t > ( run - ( 1 << zeros ) ), zeros );

		if ( rice_size < depth ) {
			base::bits_put ( trial, 1, 1 );

			for ( uint32_t q = 0; q < word >> rice; q++ )
				base::bits_put ( trial, 1, 1 );

			base::bits_put ( trial, 0, 1 );
			base::bits_put ( trial, word & ( ( 1u << rice ) - 1 ), rice );
		} else {
			base::bits_put ( trial, 0, 1 );
			base::bits_put ( trial, word, depth );
		}

		before = a;
		earlier = b;
		count += run;
	}

	int64_t total = base::bits_written ( trial );

	base::bits_align ( trial );

	if ( total > depth * 256 ) {
		base::bits_put ( into, 0, 4 );

		for ( int32_t i = 0; i < 256; i++ )
			base::bits_put ( into, values [ i ], depth );

		return;
	}

	base::bits_put ( into, 1, 4 );

	for ( int64_t i = 0; i < total; i++ )
		base::bits_put ( into, packed [ static_cast < int32_t > ( i >> 3 ) ] >> ( 7 - ( i & 7 ) ) & 1, 1 );
}

void media::vc3_place ( base::list < uint16_t >& plane, int32_t width, int32_t height, int32_t x, int32_t y, int32_t step, int32_t offset, int32_t depth, const double* values ) {
	int32_t rows = plane.count ( ) / base::most ( width, 1 );
	int32_t top = ( 1 << depth ) - 1;
	double bias = depth == 8 ? 128.0 : 512.0;
	double gain = depth == 12 ? 4.0 : 1.0;

	for ( int32_t r = 0; r < 8; r++ ) {
		int32_t row = ( y + r ) * step + offset;

		if ( y + r >= height || row >= rows )
			continue;

		for ( int32_t c = 0; c < 8 && x + c < width; c++ ) {
			double level = ( values [ r * 8 + c ] + bias ) * gain + 0.5;
			int32_t sample = level <= 0.0 ? 0 : static_cast < int32_t > ( level );

			plane [ row * width + x + c ] = static_cast < uint16_t > ( base::least ( sample, top ) );
		}
	}
}

bool media::vc3_read_unit ( const uint8_t* data, int64_t size, int32_t step, int32_t offset, vc3_frame& into ) {
	vc3_unit head;
	double basis [ 64 ];
	double blocks [ 12 ] [ 64 ];

	if ( !vc3_parse ( data, size, head ) || ( head.alpha && head.lossless && head.qrid == 1 ) || head.width != into.width || head.chroma != into.chroma || head.depth != into.depth )
		return false;

	const vc3_kind& kind = *vc3_find ( head.id );
	const uint8_t* luma = vc3_weights [ kind.weights ] [ 0 ];
	const uint8_t* chroma = vc3_weights [ kind.weights ] [ 1 ];
	int32_t count = vc3_blocks ( head.chroma );
	int32_t across = ( head.width + 15 ) / 16;

	vc3_build ( kind.codes );
	dct_basis ( basis );

	for ( int32_t s = 0; s < head.scanlines; s++ ) {
		int64_t at = head.header + static_cast < int64_t > ( vc3_number ( data + 0x170 + s * 4, 4 ) );
		base::bits_in from;
		int32_t predictors [ 4 ] = { };

		if ( at >= size )
			return false;

		from.data = data + at;
		from.size = size - at;

		for ( int32_t mx = 0; mx < across; mx++ ) {
			uint32_t top = base::bits_take ( from, 12 );
			int32_t scale = base::most ( static_cast < int32_t > ( top >> 1 ), 1 );

			for ( int32_t k = 0; k < count; k++ ) {
				int32_t channel = 0;
				int32_t x = 0;
				int32_t y = 0;

				vc3_block_spot ( head.chroma, k, channel, x, y );

				if ( !vc3_read_block ( from, kind.codes, head.qrid, channel == 0 || kind.full ? luma : chroma, scale, kind.quant, predictors [ channel ], basis, blocks [ k ] ) )
					return false;
			}

			if ( kind.full && head.rgb && ( top & 1 ) != 0 ) {
				const int32_t firsts [ 4 ] = { 0, 1, 6, 7 };

				for ( int32_t first : firsts ) {
					for ( int32_t j = 0; j < 64; j++ ) {
						double luma_value = blocks [ first ] [ j ];
						double blue = blocks [ first + 2 ] [ j ];
						double red = blocks [ first + 4 ] [ j ];

						blocks [ first ] [ j ] = luma_value + 1.5748 * red;
						blocks [ first + 2 ] [ j ] = luma_value - 0.187324 * blue - 0.468124 * red;
						blocks [ first + 4 ] [ j ] = luma_value + 1.8556 * blue;
					}
				}
			}

			for ( int32_t k = 0; k < count; k++ ) {
				int32_t channel = 0;
				int32_t x = 0;
				int32_t y = 0;
				int32_t left = 0;
				int32_t upper = 0;

				vc3_block_spot ( head.chroma, k, channel, x, y );
				vc3_origin ( head.chroma, channel, mx, s, left, upper );
				vc3_place ( into.planes [ channel ], vc3_plane_width ( head.chroma, channel, head.width ), vc3_plane_height ( head.chroma, channel, head.lines ), left + x, upper + y, step, offset, head.depth, blocks [ k ] );
			}
		}

		for ( int32_t mx = 0; head.alpha && head.lossless && mx < across; mx++ ) {
			uint16_t values [ 256 ];

			if ( !vc3_read_alpha ( from, head.depth, values ) )
				return false;

			for ( int32_t i = 0; i < 256; i++ ) {
				int32_t x = 0;
				int32_t y = 0;

				vc3_alpha_spot ( i, x, y );
				x += mx * 16;
				y += s * 16;

				if ( x < head.width && y < head.lines && y * step + offset < into.height )
					into.planes [ 3 ] [ ( y * step + offset ) * head.width + x ] = values [ i ];
			}
		}

		for ( int32_t mx = 0; head.alpha && !head.lossless && mx < across; mx++ ) {
			int32_t scale = base::most ( static_cast < int32_t > ( base::bits_take ( from, 12 ) >> 1 ), 1 );

			for ( int32_t k = 0; k < 4; k++ ) {
				if ( !vc3_read_block ( from, kind.codes, head.qrid, luma, scale, kind.quant, predictors [ 3 ], basis, blocks [ k ] ) )
					return false;

				vc3_place ( into.planes [ 3 ], head.width, head.lines, mx * 16 + ( k & 1 ) * 8, s * 16 + ( k >> 1 ) * 8, step, offset, head.depth, blocks [ k ] );
			}
		}

		if ( from.failed )
			return false;
	}

	return true;
}

bool media::vc3_read ( const uint8_t* data, int64_t size, vc3_frame& into ) {
	vc3_unit head;

	if ( !vc3_parse ( data, size, head ) )
		return false;

	const vc3_kind& kind = *vc3_find ( head.id );
	bool fields = head.field == 2;

	into.id = head.id;
	into.width = head.width;
	into.height = fields ? head.lines * 2 : head.lines;
	into.depth = head.depth;
	into.chroma = head.chroma;
	into.volume = head.volume;
	into.rgb = head.rgb;
	into.alpha = head.alpha;
	into.interlaced = fields;

	for ( int32_t c = 0; c < 4; c++ )
		into.planes [ c ].resize ( c == 3 && !head.alpha ? 0 : vc3_plane_width ( head.chroma, c, into.width ) * vc3_plane_height ( head.chroma, c, into.height ) );

	if ( !fields )
		return vc3_read_unit ( data, size, 1, 0, into );

	int64_t first = kind.width > 0 ? kind.size / 2 : static_cast < int64_t > ( vc3_number ( data + 8, 4 ) );

	return first > 0 && first < size && vc3_read_unit ( data, first, 2, 0, into ) && vc3_read_unit ( data + first, size - first, 2, 1, into );
}

int32_t media::vc3_frame_size ( const vc3_kind& kind, int32_t width, int32_t height, bool alpha ) {
	if ( kind.width > 0 )
		return alpha ? kind.size / 2 * 3 : kind.size;

	int64_t blocks = static_cast < int64_t > ( ( width + 15 ) / 16 ) * ( ( height + 15 ) / 16 );
	int64_t size = ( alpha ? static_cast < int64_t > ( kind.size ) * 3 / 2 : kind.size ) * blocks / 8160;
	int64_t rest = size % 4096;

	size = rest >= 2048 ? size + 4096 - rest : size - rest;

	return static_cast < int32_t > ( base::most ( size, static_cast < int64_t > ( 8192 ) ) );
}

int32_t media::vc3_quantize ( double value, int32_t weight, int32_t scale, int32_t quant, int32_t limit ) {
	double amount = ( value < 0.0 ? -value : value ) * quant / ( static_cast < double > ( weight ) * scale );
	int32_t whole = amount >= limit ? limit : static_cast < int32_t > ( amount );

	return value < 0.0 ? -whole : whole;
}

void media::vc3_write_block ( base::bits_out& into, int32_t set, int32_t qrid, const float* coefficients, const uint8_t* weights, int32_t scale, int32_t quant, int32_t& predictor ) {
	const vc3_lookup& look = vc3_now.sets [ set ];
	int32_t limit = qrid == 1 ? 1024 : 4096;
	int32_t index_bits = qrid == 1 ? 4 : 6;
	double first = coefficients [ 0 ];
	int32_t dc = base::clamp ( static_cast < int32_t > ( first < 0.0 ? first - 0.5 : first + 0.5 ), -limit, limit - 1 );
	int32_t change = dc - predictor;
	int32_t magnitude = change < 0 ? -change : change;
	int32_t eta = 0;
	int32_t run = 0;

	while ( ( 1 << eta ) <= magnitude )
		eta++;

	const vc3_run& code = vc3_dc [ set ] [ look.dc_words [ eta ] ];

	base::bits_put ( into, code.code, code.size );

	if ( eta > 0 )
		base::bits_put ( into, static_cast < uint32_t > ( change >= 0 ? change : change - 1 + ( 1 << eta ) ), eta );

	predictor = dc;

	for ( int32_t r = 1; r < 64; r++ ) {
		int32_t natural = vc3_order [ r ];
		int32_t level = vc3_quantize ( coefficients [ natural ], weights [ natural ], scale, quant, limit );

		if ( level == 0 ) {
			run++;

			continue;
		}

		int32_t amount = level < 0 ? -level : level;
		int32_t index = amount > 64 ? ( amount - 1 ) >> 6 : 0;
		int32_t rest = amount - index * 64;
		const vc3_amplitude& word = vc3_amplitudes [ set ] [ look.words [ ( rest - 1 ) * 4 + ( run > 0 ? 2 : 0 ) + ( index > 0 ? 1 : 0 ) ] ];

		base::bits_put ( into, word.code, word.size );
		base::bits_put ( into, level < 0 ? 1 : 0, 1 );

		if ( index > 0 )
			base::bits_put ( into, static_cast < uint32_t > ( index ), index_bits );

		if ( run > 0 ) {
			const vc3_run& gap = vc3_runs [ set ] [ look.run_words [ run ] ];

			base::bits_put ( into, gap.code, gap.size );
		}

		run = 0;
	}

	const vc3_amplitude& end = vc3_amplitudes [ set ] [ look.end ];

	base::bits_put ( into, end.code, end.size );
}

void media::vc3_gather ( const base::list < uint16_t >& plane, int32_t width, int32_t height, int32_t x, int32_t y, int32_t depth, const double* basis, float* out ) {
	double block [ 64 ];
	double result [ 64 ];
	double bias = depth == 8 ? 128.0 : 512.0;
	double gain = depth == 12 ? 0.25 : 1.0;

	for ( int32_t r = 0; r < 8; r++ ) {
		int32_t row = base::least ( y + r, height - 1 );

		for ( int32_t c = 0; c < 8; c++ )
			block [ r * 8 + c ] = static_cast < double > ( plane [ row * width + base::least ( x + c, width - 1 ) ] ) * gain - bias;
	}

	dct_forward ( basis, block, result );

	for ( int32_t k = 0; k < 64; k++ )
		out [ k ] = static_cast < float > ( result [ k ] );
}

int32_t media::vc3_pack ( const vc3_frame& from, const vc3_kind& kind, int32_t qrid, const base::list < float >& coefficients, int32_t scale, base::list < uint8_t >& payload, base::list < uint32_t >& offsets, int64_t& alpha_bits ) {
	int32_t across = ( from.width + 15 ) / 16;
	int32_t down = ( from.height + 15 ) / 16;
	int32_t count = vc3_blocks ( from.chroma );
	bool lossless = from.alpha && kind.id == 1270;
	int32_t per = count + ( from.alpha && !lossless ? 4 : 0 );
	const uint8_t* luma = vc3_weights [ kind.weights ] [ 0 ];
	const uint8_t* chroma = vc3_weights [ kind.weights ] [ 1 ];

	payload.clear ( );
	offsets.clear ( );
	alpha_bits = 0;

	for ( int32_t my = 0; my < down; my++ ) {
		base::bits_out into;
		int32_t predictors [ 4 ] = { };

		into.out = &payload;
		offsets.push ( static_cast < uint32_t > ( payload.count ( ) ) );

		for ( int32_t mx = 0; mx < across; mx++ ) {
			const float* block = coefficients.data ( ) + static_cast < int64_t > ( my * across + mx ) * per * 64;

			base::bits_put ( into, static_cast < uint32_t > ( scale << 1 ), 12 );

			for ( int32_t k = 0; k < count; k++ ) {
				int32_t channel = 0;
				int32_t x = 0;
				int32_t y = 0;

				vc3_block_spot ( from.chroma, k, channel, x, y );
				vc3_write_block ( into, kind.codes, qrid, block + k * 64, channel == 0 || kind.full ? luma : chroma, scale, kind.quant, predictors [ channel ] );
			}
		}

		for ( int32_t mx = 0; lossless && mx < across; mx++ ) {
			uint16_t values [ 256 ];
			int64_t start = base::bits_written ( into );

			for ( int32_t i = 0; i < 256; i++ ) {
				int32_t x = 0;
				int32_t y = 0;

				vc3_alpha_spot ( i, x, y );
				x = base::least ( mx * 16 + x, from.width - 1 );
				y = base::least ( my * 16 + y, from.height - 1 );
				values [ i ] = from.planes [ 3 ] [ y * from.width + x ];
			}

			vc3_write_alpha ( into, from.depth, values );
			alpha_bits += base::bits_written ( into ) - start;
		}

		for ( int32_t mx = 0; from.alpha && !lossless && mx < across; mx++ ) {
			const float* block = coefficients.data ( ) + ( static_cast < int64_t > ( my * across + mx ) * per + count ) * 64;

			base::bits_put ( into, static_cast < uint32_t > ( scale << 1 ), 12 );

			for ( int32_t k = 0; k < 4; k++ )
				vc3_write_block ( into, kind.codes, qrid, block + k * 64, luma, scale, kind.quant, predictors [ 3 ] );
		}

		base::bits_align ( into );

		while ( payload.count ( ) % 4 != 0 )
			payload.push ( 0 );
	}

	return payload.count ( );
}

bool media::vc3_write ( const vc3_frame& from, base::list < uint8_t >& out ) {
	const vc3_kind* kind = vc3_find ( from.id );
	base::list < float > coefficients;
	base::list < uint8_t > payload;
	base::list < uint32_t > offsets;
	double basis [ 64 ];

	if ( !kind || from.width < 1 || from.height < 1 || from.width > 16384 || from.height > 16384 || kind->interlaced )
		return false;

	bool hd = kind->width > 0;
	int32_t qrid = from.depth == 8 ? 1 : from.depth == 10 ? 2 : from.depth == 12 ? 3 : 0;

	if ( qrid == 0 || ( hd && ( qrid != kind->qrid || from.width != kind->width || from.height != kind->height || from.chroma == 420 ) ) || ( kind->qrid == 1 && qrid != 1 ) || ( kind->qrid == 2 && qrid == 1 ) || kind->full != ( from.chroma == 444 ) )
		return false;

	int32_t across = ( from.width + 15 ) / 16;
	int32_t down = ( from.height + 15 ) / 16;
	int32_t header = 640 + 4 * base::most ( 0, down - 68 );
	bool lossless = from.alpha && kind->id == 1270;
	int32_t total = vc3_frame_size ( *kind, from.width, from.height, from.alpha && !lossless );
	int32_t budget = total - header - 4;
	int32_t count = vc3_blocks ( from.chroma );
	int32_t per = count + ( from.alpha && !lossless ? 4 : 0 );
	int64_t alpha_bits = 0;

	dct_basis ( basis );
	vc3_build ( kind->codes );
	coefficients.resize ( across * down * per * 64 );

	for ( int32_t my = 0; my < down; my++ ) {
		for ( int32_t mx = 0; mx < across; mx++ ) {
			float* block = coefficients.data ( ) + static_cast < int64_t > ( my * across + mx ) * per * 64;

			for ( int32_t k = 0; k < count; k++ ) {
				int32_t channel = 0;
				int32_t x = 0;
				int32_t y = 0;
				int32_t left = 0;
				int32_t upper = 0;

				vc3_block_spot ( from.chroma, k, channel, x, y );
				vc3_origin ( from.chroma, channel, mx, my, left, upper );
				vc3_gather ( from.planes [ channel ], vc3_plane_width ( from.chroma, channel, from.width ), vc3_plane_height ( from.chroma, channel, from.height ), left + x, upper + y, from.depth, basis, block + k * 64 );
			}

			for ( int32_t k = 0; from.alpha && !lossless && k < 4; k++ )
				vc3_gather ( from.planes [ 3 ], from.width, from.height, mx * 16 + ( k & 1 ) * 8, my * 16 + ( k >> 1 ) * 8, from.depth, basis, block + ( count + k ) * 64 );
		}
	}

	int32_t low = 1;
	int32_t high = 2047;
	int32_t chosen = 2047;

	while ( low <= high ) {
		int32_t middle = ( low + high ) / 2;

		if ( vc3_pack ( from, *kind, qrid, coefficients, middle, payload, offsets, alpha_bits ) - alpha_bits / 8 <= budget ) {
			chosen = middle;
			high = middle - 1;
		} else {
			low = middle + 1;
		}
	}

	if ( vc3_pack ( from, *kind, qrid, coefficients, chosen, payload, offsets, alpha_bits ) - alpha_bits / 8 > budget )
		return false;

	if ( lossless )
		total = header + payload.count ( ) + 4;

	int32_t start = out.count ( );
	int32_t sampling = from.chroma == 444 ? 2 : from.chroma == 420 ? 1 : 0;
	int32_t version = !hd ? 3 : from.alpha ? 4 : kind->id == 1256 ? 2 : 1;
	int32_t room = base::most ( 0x110, header - 0x170 ) + 4;

	out.resize ( start + total );

	uint8_t* h = out.data ( ) + start;

	for ( int32_t i = 0; i < total; i++ )
		h [ i ] = 0;

	for ( int32_t i = 0; i < 4; i++ ) {
		h [ i ] = static_cast < uint8_t > ( header >> ( ( 3 - i ) * 8 ) );
		h [ 0x28 + i ] = static_cast < uint8_t > ( kind->id >> ( ( 3 - i ) * 8 ) );
	}

	h [ 4 ] = static_cast < uint8_t > ( version );
	h [ 5 ] = static_cast < uint8_t > ( lossless ? 0x11 : 0x01 );
	h [ 6 ] = 0x80;
	h [ 7 ] = static_cast < uint8_t > ( 0xA0 | ( lossless ? 2 : 0 ) | ( from.alpha ? 1 : 0 ) );
	h [ 0x18 ] = static_cast < uint8_t > ( from.height >> 8 );
	h [ 0x19 ] = static_cast < uint8_t > ( from.height );
	h [ 0x1A ] = static_cast < uint8_t > ( from.width >> 8 );
	h [ 0x1B ] = static_cast < uint8_t > ( from.width );
	h [ 0x1D ] = static_cast < uint8_t > ( from.height >> 8 );
	h [ 0x1E ] = static_cast < uint8_t > ( from.height );
	h [ 0x21 ] = static_cast < uint8_t > ( qrid << 5 | 0x18 );
	h [ 0x22 ] = 0x88;
	h [ 0x2C ] = static_cast < uint8_t > ( 0x80 | sampling << 5 | ( from.volume & 3 ) << 1 | ( from.rgb ? 1 : 0 ) );
	h [ 0x5F ] = 0x01;
	h [ 0x167 ] = 0x02;
	h [ 0x16A ] = static_cast < uint8_t > ( room >> 8 );
	h [ 0x16B ] = static_cast < uint8_t > ( room );
	h [ 0x16C ] = static_cast < uint8_t > ( down >> 8 );
	h [ 0x16D ] = static_cast < uint8_t > ( down );
	h [ 0x16F ] = 0x10;

	for ( int32_t s = 0; s < down; s++ )
		for ( int32_t i = 0; i < 4; i++ )
			h [ 0x170 + s * 4 + i ] = static_cast < uint8_t > ( offsets [ s ] >> ( ( 3 - i ) * 8 ) );

	for ( int32_t i = 0; i < payload.count ( ); i++ )
		h [ header + i ] = payload [ i ];

	h [ total - 4 ] = 0x60;
	h [ total - 3 ] = 0x0D;
	h [ total - 2 ] = 0xC0;
	h [ total - 1 ] = 0xDE;

	return true;
}

void media::vc3_from_picture ( const picture& from, int32_t id, vc3_frame& into ) {
	const vc3_kind* kind = vc3_find ( id );
	bool full = kind && kind->full;
	int32_t width = from.width;
	int32_t chroma_width = full ? width : ( width + 1 ) / 2;
	base::list < float > blue;
	base::list < float > red;

	into.id = id;
	into.width = width;
	into.height = from.height;
	into.depth = kind && kind->qrid == 2 ? 10 : 8;
	into.chroma = full ? 444 : 422;
	into.rgb = full;
	into.alpha = false;
	into.interlaced = false;
	into.volume = 0;

	float scale = into.depth == 10 ? 4.0f : 1.0f;
	float top = static_cast < float > ( ( 1 << into.depth ) - 1 );

	for ( int32_t c = 0; c < 3; c++ )
		into.planes [ c ].resize ( ( c == 0 ? width : chroma_width ) * from.height );

	into.planes [ 3 ].clear ( );

	for ( int32_t i = 0; full && i < width * from.height && !into.alpha; i++ )
		into.alpha = from.rgba [ i * 4 + 3 ] != 255;

	if ( into.alpha ) {
		into.planes [ 3 ].resize ( width * from.height );

		for ( int32_t i = 0; i < width * from.height; i++ )
			into.planes [ 3 ] [ i ] = static_cast < uint16_t > ( static_cast < float > ( from.rgba [ i * 4 + 3 ] ) * top / 255.0f + 0.5f );
	}
	blue.resize ( width * from.height );
	red.resize ( width * from.height );

	for ( int32_t i = 0; i < width * from.height; i++ ) {
		const uint8_t* pixel = from.rgba.data ( ) + i * 4;
		float r = static_cast < float > ( pixel [ 0 ] ) / 255.0f;
		float g = static_cast < float > ( pixel [ 1 ] ) / 255.0f;
		float b = static_cast < float > ( pixel [ 2 ] ) / 255.0f;

		if ( full ) {
			into.planes [ 0 ] [ i ] = static_cast < uint16_t > ( r * top + 0.5f );
			into.planes [ 1 ] [ i ] = static_cast < uint16_t > ( g * top + 0.5f );
			into.planes [ 2 ] [ i ] = static_cast < uint16_t > ( b * top + 0.5f );

			continue;
		}

		float y = 0.2126f * r + 0.7152f * g + 0.0722f * b;

		into.planes [ 0 ] [ i ] = static_cast < uint16_t > ( ( 16.0f + 219.0f * y ) * scale + 0.5f );
		blue [ i ] = ( b - y ) / 1.8556f;
		red [ i ] = ( r - y ) / 1.5748f;
	}

	for ( int32_t y = 0; !full && y < from.height; y++ ) {
		for ( int32_t x = 0; x < chroma_width; x++ ) {
			int32_t middle = y * width + x * 2;
			int32_t left = y * width + base::most ( x * 2 - 1, 0 );
			int32_t right = y * width + base::least ( x * 2 + 1, width - 1 );
			float cb = ( blue [ left ] + 2.0f * blue [ middle ] + blue [ right ] ) * 0.25f;
			float cr = ( red [ left ] + 2.0f * red [ middle ] + red [ right ] ) * 0.25f;

			into.planes [ 1 ] [ y * chroma_width + x ] = static_cast < uint16_t > ( base::clamp ( ( 128.0f + 224.0f * cb ) * scale + 0.5f, 0.0f, top ) );
			into.planes [ 2 ] [ y * chroma_width + x ] = static_cast < uint16_t > ( base::clamp ( ( 128.0f + 224.0f * cr ) * scale + 0.5f, 0.0f, top ) );
		}
	}
}

void media::vc3_picture ( const vc3_frame& from, picture& out ) {
	float unit = static_cast < float > ( 1 << ( from.depth - 8 ) );
	float top = static_cast < float > ( ( 1 << from.depth ) - 1 );
	bool wide = from.volume == 1 || from.volume == 2;
	float kr = wide ? 0.2627f : 0.2126f;
	float kb = wide ? 0.0593f : 0.0722f;
	float kg = 1.0f - kr - kb;
	int32_t chroma_width = vc3_plane_width ( from.chroma, 1, from.width );
	int32_t chroma_height = vc3_plane_height ( from.chroma, 1, from.height );

	out.width = from.width;
	out.height = from.height;
	out.rgba.resize ( from.width * from.height * 4 );

	for ( int32_t y = 0; y < from.height; y++ ) {
		for ( int32_t x = 0; x < from.width; x++ ) {
			int32_t i = y * from.width + x;
			uint8_t* pixel = out.rgba.data ( ) + i * 4;
			float r = 0.0f;
			float g = 0.0f;
			float b = 0.0f;

			if ( from.rgb ) {
				r = static_cast < float > ( from.planes [ 0 ] [ i ] ) / top;
				g = static_cast < float > ( from.planes [ 1 ] [ i ] ) / top;
				b = static_cast < float > ( from.planes [ 2 ] [ i ] ) / top;
			} else {
				int32_t row = base::least ( from.chroma == 420 ? y / 2 : y, chroma_height - 1 ) * chroma_width;
				int32_t left = from.chroma == 444 ? x : x >> 1;
				int32_t right = from.chroma == 444 ? x : base::least ( ( x >> 1 ) + 1, chroma_width - 1 );
				bool between = from.chroma != 444 && ( x & 1 ) != 0;
				float cb = between ? ( from.planes [ 1 ] [ row + left ] + from.planes [ 1 ] [ row + right ] ) * 0.5f : from.planes [ 1 ] [ row + left ];
				float cr = between ? ( from.planes [ 2 ] [ row + left ] + from.planes [ 2 ] [ row + right ] ) * 0.5f : from.planes [ 2 ] [ row + left ];
				float luma = ( static_cast < float > ( from.planes [ 0 ] [ i ] ) / unit - 16.0f ) / 219.0f;
				float pb = ( cb / unit - 128.0f ) / 224.0f;
				float pr = ( cr / unit - 128.0f ) / 224.0f;

				r = luma + 2.0f * ( 1.0f - kr ) * pr;
				b = luma + 2.0f * ( 1.0f - kb ) * pb;
				g = ( luma - kr * r - kb * b ) / kg;
			}

			pixel [ 0 ] = static_cast < uint8_t > ( base::clamp ( r * 255.0f + 0.5f, 0.0f, 255.0f ) );
			pixel [ 1 ] = static_cast < uint8_t > ( base::clamp ( g * 255.0f + 0.5f, 0.0f, 255.0f ) );
			pixel [ 2 ] = static_cast < uint8_t > ( base::clamp ( b * 255.0f + 0.5f, 0.0f, 255.0f ) );
			pixel [ 3 ] = from.alpha ? static_cast < uint8_t > ( static_cast < float > ( from.planes [ 3 ] [ i ] ) * 255.0f / top + 0.5f ) : 255;
		}
	}
}