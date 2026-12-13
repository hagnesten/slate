#include "media/sound/aac_filter/aac_filter.h"
#include "base/math/math.h"
#include "base/memory/memory.h"

void media::aac_transform_prepare ( aac_transform& into, int32_t lines ) {
	double pi = 3.141592653589793;
	int32_t half = lines / 2;
	int32_t bits = 0;

	into.lines = lines;
	into.turn_re.resize ( half / 2 );
	into.turn_im.resize ( half / 2 );
	into.pre_re.resize ( half );
	into.pre_im.resize ( half );
	into.post_re.resize ( half );
	into.post_im.resize ( half );
	into.reverse.resize ( half );
	into.work_re.resize ( half );
	into.work_im.resize ( half );
	into.folded.resize ( lines );

	while ( ( 1 << bits ) < half )
		bits++;

	for ( int32_t i = 0; i < half; i++ ) {
		int32_t flipped = 0;

		for ( int32_t b = 0; b < bits; b++ )
			if ( i & ( 1 << b ) )
				flipped |= 1 << ( bits - 1 - b );

		into.reverse [ i ] = flipped;

		double pre = -pi * static_cast < double > ( 4 * i + 1 ) / static_cast < double > ( 4 * lines );
		double post = -pi * static_cast < double > ( i ) / static_cast < double > ( lines );

		into.pre_re [ i ] = static_cast < float > ( base::cosine_wide ( pre ) );
		into.pre_im [ i ] = static_cast < float > ( base::sine_wide ( pre ) );
		into.post_re [ i ] = static_cast < float > ( base::cosine_wide ( post ) );
		into.post_im [ i ] = static_cast < float > ( base::sine_wide ( post ) );
	}

	for ( int32_t k = 0; k < half / 2; k++ ) {
		double angle = -2.0 * pi * static_cast < double > ( k ) / static_cast < double > ( half );

		into.turn_re [ k ] = static_cast < float > ( base::cosine_wide ( angle ) );
		into.turn_im [ k ] = static_cast < float > ( base::sine_wide ( angle ) );
	}
}

void media::aac_fourier ( aac_transform& with ) {
	int32_t count = with.lines / 2;
	float* re = with.work_re.data ( );
	float* im = with.work_im.data ( );

	for ( int32_t i = 0; i < count; i++ ) {
		int32_t j = with.reverse [ i ];

		if ( i < j ) {
			float held = re [ i ];

			re [ i ] = re [ j ];
			re [ j ] = held;
			held = im [ i ];
			im [ i ] = im [ j ];
			im [ j ] = held;
		}
	}

	for ( int32_t span = 2; span <= count; span <<= 1 ) {
		int32_t step = count / span;

		for ( int32_t start = 0; start < count; start += span ) {
			for ( int32_t k = 0; k < span / 2; k++ ) {
				int32_t a = start + k;
				int32_t b = a + span / 2;
				float turn_re = with.turn_re [ k * step ];
				float turn_im = with.turn_im [ k * step ];
				float br = re [ b ] * turn_re - im [ b ] * turn_im;
				float bi = re [ b ] * turn_im + im [ b ] * turn_re;

				re [ b ] = re [ a ] - br;
				im [ b ] = im [ a ] - bi;
				re [ a ] += br;
				im [ a ] += bi;
			}
		}
	}
}

void media::aac_inverse ( aac_transform& with, const float* in, float* out, float scale ) {
	int32_t lines = with.lines;
	int32_t half = lines / 2;
	float* u = with.folded.data ( );

	for ( int32_t p = 0; p < half; p++ ) {
		float a = in [ 2 * p ];
		float b = in [ lines - 1 - 2 * p ];

		with.work_re [ p ] = a * with.pre_re [ p ] - b * with.pre_im [ p ];
		with.work_im [ p ] = a * with.pre_im [ p ] + b * with.pre_re [ p ];
	}

	aac_fourier ( with );

	for ( int32_t q = 0; q < half; q++ ) {
		float re = with.work_re [ q ] * with.post_re [ q ] - with.work_im [ q ] * with.post_im [ q ];
		float im = with.work_re [ q ] * with.post_im [ q ] + with.work_im [ q ] * with.post_re [ q ];

		u [ 2 * q ] = re * scale;
		u [ lines - 1 - 2 * q ] = -im * scale;
	}

	for ( int32_t t = 0; t < 2 * lines; t++ ) {
		if ( t < half )
			out [ t ] = u [ t + half ];
		else if ( t < 3 * half )
			out [ t ] = -u [ 3 * half - 1 - t ];
		else
			out [ t ] = -u [ t - 3 * half ];
	}
}

void media::aac_forward ( aac_transform& with, const float* in, float* out, float scale ) {
	int32_t lines = with.lines;
	int32_t half = lines / 2;
	float* v = with.folded.data ( );

	for ( int32_t n = 0; n < half; n++ ) {
		v [ n ] = -in [ 3 * half - 1 - n ] - in [ 3 * half + n ];
		v [ half + n ] = in [ n ] - in [ lines - 1 - n ];
	}

	for ( int32_t p = 0; p < half; p++ ) {
		float a = v [ 2 * p ];
		float b = v [ lines - 1 - 2 * p ];

		with.work_re [ p ] = a * with.pre_re [ p ] - b * with.pre_im [ p ];
		with.work_im [ p ] = a * with.pre_im [ p ] + b * with.pre_re [ p ];
	}

	aac_fourier ( with );

	for ( int32_t q = 0; q < half; q++ ) {
		float re = with.work_re [ q ] * with.post_re [ q ] - with.work_im [ q ] * with.post_im [ q ];
		float im = with.work_re [ q ] * with.post_im [ q ] + with.work_im [ q ] * with.post_re [ q ];

		out [ 2 * q ] = re * scale;
		out [ lines - 1 - 2 * q ] = -im * scale;
	}
}

void media::aac_kaiser ( float* window, int32_t half, double alpha ) {
	base::list < double > sums;
	double factor = 4.0 * ( alpha * 3.141592653589793 / static_cast < double > ( half ) ) * ( alpha * 3.141592653589793 / static_cast < double > ( half ) );
	double sum = 0.0;

	sums.resize ( half + 1 );

	for ( int32_t i = 0; i <= half; i++ ) {
		double inside = static_cast < double > ( i ) * static_cast < double > ( half - i ) * factor * 0.25;
		double bessel = 1.0;

		for ( int32_t j = 50; j > 0; j-- )
			bessel = bessel * inside / static_cast < double > ( j * j ) + 1.0;

		sum += bessel;
		sums [ i ] = sum;
	}

	for ( int32_t i = 0; i < half; i++ )
		window [ i ] = static_cast < float > ( base::power_wide ( sums [ i ] / sum, 0.5 ) );
}

void media::aac_bank_prepare ( aac_bank& bank ) {
	double pi = 3.141592653589793;

	aac_transform_prepare ( bank.long_transform, aac_frame_lines );
	aac_transform_prepare ( bank.short_transform, aac_short_lines );

	for ( int32_t i = 0; i < aac_frame_lines; i++ )
		bank.sine_long [ i ] = static_cast < float > ( base::sine_wide ( pi / 2048.0 * ( static_cast < double > ( i ) + 0.5 ) ) );

	for ( int32_t i = 0; i < aac_short_lines; i++ )
		bank.sine_short [ i ] = static_cast < float > ( base::sine_wide ( pi / 256.0 * ( static_cast < double > ( i ) + 0.5 ) ) );

	aac_kaiser ( bank.kaiser_long, aac_frame_lines, 4.0 );
	aac_kaiser ( bank.kaiser_short, aac_short_lines, 6.0 );
}

void media::aac_bank_run ( aac_bank& bank, aac_history& history, int32_t sequence, int32_t shape, const float* spectrum, float* out ) {
	const float* long_left = history.shape ? bank.kaiser_long : bank.sine_long;
	const float* long_right = shape ? bank.kaiser_long : bank.sine_long;
	const float* short_left = history.shape ? bank.kaiser_short : bank.sine_short;
	const float* short_right = shape ? bank.kaiser_short : bank.sine_short;
	float* block = bank.block;
	float long_scale = 1.0f / ( 1024.0f * 32768.0f );
	float short_scale = 1.0f / ( 128.0f * 32768.0f );

	if ( sequence == aac_eight_short ) {
		for ( int32_t i = 0; i < 2 * aac_frame_lines; i++ )
			block [ i ] = 0.0f;

		for ( int32_t w = 0; w < 8; w++ ) {
			const float* rise = w == 0 ? short_left : short_right;

			aac_inverse ( bank.short_transform, spectrum + w * aac_short_lines, bank.piece, short_scale );

			for ( int32_t i = 0; i < aac_short_lines; i++ ) {
				block [ 448 + w * 128 + i ] += bank.piece [ i ] * rise [ i ];
				block [ 448 + w * 128 + 128 + i ] += bank.piece [ 128 + i ] * short_right [ 127 - i ];
			}
		}
	} else {
		aac_inverse ( bank.long_transform, spectrum, block, long_scale );

		for ( int32_t i = 0; i < aac_frame_lines; i++ ) {
			float left = 1.0f;

			if ( sequence == aac_long_stop )
				left = i < 448 ? 0.0f : i < 576 ? short_left [ i - 448 ] : 1.0f;
			else
				left = long_left [ i ];

			block [ i ] *= left;
		}

		for ( int32_t i = 0; i < aac_frame_lines; i++ ) {
			float right = 1.0f;

			if ( sequence == aac_long_start )
				right = i < 448 ? 1.0f : i < 576 ? short_right [ 127 - ( i - 448 ) ] : 0.0f;
			else
				right = long_right [ aac_frame_lines - 1 - i ];

			block [ aac_frame_lines + i ] *= right;
		}
	}

	for ( int32_t i = 0; i < aac_frame_lines; i++ ) {
		out [ i ] = block [ i ] + history.overlap [ i ];
		history.overlap [ i ] = block [ aac_frame_lines + i ];
	}

	history.shape = shape;
}