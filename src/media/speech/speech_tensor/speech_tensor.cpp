#include "media/speech/speech_tensor/speech_tensor.h"
#include "base/math/math.h"

void media::speech_shape ( speech_matrix& into, int32_t rows, int32_t cols ) {
	into.rows = rows;
	into.cols = cols;
	into.data.resize ( rows * cols );
}

void media::speech_transpose ( const float* from, int32_t rows, int32_t cols, speech_matrix& into ) {
	speech_shape ( into, cols, rows );

	for ( int32_t r = 0; r < rows; r++ )
		for ( int32_t c = 0; c < cols; c++ )
			into.data [ c * rows + r ] = from [ r * cols + c ];
}

void media::speech_apply ( const speech_linear& with, const float* in, int32_t rows, float* out ) {
	int32_t inner = with.transposed.rows;
	int32_t width = with.transposed.cols;
	const float* weights = with.transposed.data.data ( );

	for ( int32_t r = 0; r < rows; r += 4 ) {
		int32_t count = base::least ( 4, rows - r );
		float* targets [ 4 ] = { out + r * width, out + ( r + ( count > 1 ? 1 : 0 ) ) * width, out + ( r + ( count > 2 ? 2 : 0 ) ) * width, out + ( r + ( count > 3 ? 3 : 0 ) ) * width };
		const float* sources [ 4 ] = { in + r * inner, in + ( r + ( count > 1 ? 1 : 0 ) ) * inner, in + ( r + ( count > 2 ? 2 : 0 ) ) * inner, in + ( r + ( count > 3 ? 3 : 0 ) ) * inner };

		for ( int32_t k = 0; k < count; k++ )
			for ( int32_t c = 0; c < width; c++ )
				targets [ k ] [ c ] = with.bias ? with.bias [ c ] : 0.0f;

		if ( count == 4 ) {
			float* y0 = targets [ 0 ];
			float* y1 = targets [ 1 ];
			float* y2 = targets [ 2 ];
			float* y3 = targets [ 3 ];

			for ( int32_t i = 0; i < inner; i++ ) {
				const float* w = weights + i * width;
				float a0 = sources [ 0 ] [ i ];
				float a1 = sources [ 1 ] [ i ];
				float a2 = sources [ 2 ] [ i ];
				float a3 = sources [ 3 ] [ i ];

				for ( int32_t c = 0; c < width; c++ ) {
					float wc = w [ c ];

					y0 [ c ] += a0 * wc;
					y1 [ c ] += a1 * wc;
					y2 [ c ] += a2 * wc;
					y3 [ c ] += a3 * wc;
				}
			}
		} else {
			for ( int32_t k = 0; k < count; k++ ) {
				float* y = targets [ k ];

				for ( int32_t i = 0; i < inner; i++ ) {
					const float* w = weights + i * width;
					float a = sources [ k ] [ i ];

					for ( int32_t c = 0; c < width; c++ )
						y [ c ] += a * w [ c ];
				}
			}
		}
	}
}

void media::speech_layer_norm ( const speech_norm& with, const float* in, int32_t rows, int32_t width, float* out ) {
	for ( int32_t r = 0; r < rows; r++ ) {
		const float* x = in + r * width;
		float* y = out + r * width;
		double mean = 0.0;
		double spread = 0.0;

		for ( int32_t c = 0; c < width; c++ )
			mean += x [ c ];

		mean /= width;

		for ( int32_t c = 0; c < width; c++ )
			spread += ( x [ c ] - mean ) * ( x [ c ] - mean );

		spread /= width;

		double scale = 1.0 / base::root_wide ( spread + 1e-5 );

		for ( int32_t c = 0; c < width; c++ )
			y [ c ] = static_cast < float > ( ( x [ c ] - mean ) * scale ) * with.weight [ c ] + with.bias [ c ];
	}
}

float media::speech_gelu ( float value ) {
	double x = value;

	return static_cast < float > ( 0.5 * x * ( 1.0 + base::error_function ( x * 0.70710678118654752 ) ) );
}

void media::speech_gelu_all ( float* values, int64_t count ) {
	for ( int64_t i = 0; i < count; i++ )
		values [ i ] = speech_gelu ( values [ i ] );
}

void media::speech_softmax ( float* row, int32_t count ) {
	float highest = row [ 0 ];

	for ( int32_t i = 1; i < count; i++ )
		highest = base::most ( highest, row [ i ] );

	double total = 0.0;

	for ( int32_t i = 0; i < count; i++ ) {
		row [ i ] = base::exponent ( row [ i ] - highest );
		total += row [ i ];
	}

	float scale = static_cast < float > ( 1.0 / total );

	for ( int32_t i = 0; i < count; i++ )
		row [ i ] *= scale;
}

void media::speech_attend ( const float* query, int32_t rows, const float* keys, const float* values, int32_t keys_count, int32_t width, int32_t heads, bool causal, int32_t past, float* out, float* scores ) {
	int32_t size = width / heads;
	float scale = 1.0f / base::root ( static_cast < float > ( size ) );
	base::list < float > row;

	row.resize ( keys_count );

	for ( int32_t h = 0; h < heads; h++ ) {
		int32_t offset = h * size;

		for ( int32_t r = 0; r < rows; r++ ) {
			const float* q = query + r * width + offset;
			int32_t visible = causal ? base::least ( keys_count, past + r + 1 ) : keys_count;

			for ( int32_t k = 0; k < visible; k++ ) {
				const float* key = keys + k * width + offset;
				float sum = 0.0f;

				for ( int32_t d = 0; d < size; d++ )
					sum += q [ d ] * key [ d ];

				row [ k ] = sum * scale;
			}

			if ( scores )
				for ( int32_t k = 0; k < keys_count; k++ )
					scores [ ( static_cast < int64_t > ( h ) * rows + r ) * keys_count + k ] = k < visible ? row [ k ] : -1e30f;

			speech_softmax ( row.data ( ), visible );

			float* y = out + r * width + offset;

			for ( int32_t d = 0; d < size; d++ )
				y [ d ] = 0.0f;

			for ( int32_t k = 0; k < visible; k++ ) {
				const float* v = values + k * width + offset;
				float p = row [ k ];

				for ( int32_t d = 0; d < size; d++ )
					y [ d ] += p * v [ d ];
			}
		}
	}
}