#include "media/speech/speech_encoder/speech_encoder.h"
#include "media/speech/speech_tensor/speech_tensor.h"

void media::speech_columns ( const float* in, int32_t channels, int32_t length, bool time_major, int32_t stride, int32_t out_length, speech_matrix& out ) {
	speech_shape ( out, out_length, channels * 3 );

	for ( int32_t t = 0; t < out_length; t++ ) {
		float* row = out.data.data ( ) + static_cast < int64_t > ( t ) * channels * 3;

		for ( int32_t c = 0; c < channels; c++ ) {
			for ( int32_t k = 0; k < 3; k++ ) {
				int32_t at = t * stride + k - 1;
				float value = 0.0f;

				if ( at >= 0 && at < length )
					value = time_major ? in [ static_cast < int64_t > ( at ) * channels + c ] : in [ static_cast < int64_t > ( c ) * length + at ];

				row [ c * 3 + k ] = value;
			}
		}
	}
}

void media::speech_attention_block ( const speech_model& model, const speech_attention& with, speech_matrix& x, speech_matrix& work ) {
	int32_t rows = x.rows;
	int32_t width = model.width;
	speech_matrix normed;
	speech_matrix query;
	speech_matrix key;
	speech_matrix value;

	speech_shape ( normed, rows, width );
	speech_shape ( query, rows, width );
	speech_shape ( key, rows, width );
	speech_shape ( value, rows, width );
	speech_shape ( work, rows, width );
	speech_layer_norm ( with.norm, x.data.data ( ), rows, width, normed.data.data ( ) );
	speech_apply ( with.query, normed.data.data ( ), rows, query.data.data ( ) );
	speech_apply ( with.key, normed.data.data ( ), rows, key.data.data ( ) );
	speech_apply ( with.value, normed.data.data ( ), rows, value.data.data ( ) );
	speech_attend ( query.data.data ( ), rows, key.data.data ( ), value.data.data ( ), rows, width, model.heads, false, 0, work.data.data ( ), nullptr );
	speech_apply ( with.out, work.data.data ( ), rows, normed.data.data ( ) );

	for ( int32_t i = 0; i < x.data.count ( ); i++ )
		x.data [ i ] += normed.data [ i ];
}

void media::speech_feed_block ( const speech_model& model, const speech_layer& with, speech_matrix& x ) {
	int32_t rows = x.rows;
	int32_t width = model.width;
	int32_t wide = with.up.transposed.cols;
	speech_matrix normed;
	speech_matrix inner;

	speech_shape ( normed, rows, width );
	speech_shape ( inner, rows, wide );
	speech_layer_norm ( with.feed_norm, x.data.data ( ), rows, width, normed.data.data ( ) );
	speech_apply ( with.up, normed.data.data ( ), rows, inner.data.data ( ) );
	speech_gelu_all ( inner.data.data ( ), inner.data.count ( ) );
	speech_apply ( with.down, inner.data.data ( ), rows, normed.data.data ( ) );

	for ( int32_t i = 0; i < x.data.count ( ); i++ )
		x.data [ i ] += normed.data [ i ];
}

void media::speech_encode ( const speech_model& model, const speech_matrix& mel, speech_matrix& out ) {
	int32_t width = model.width;
	int32_t half = speech_frames / 2;
	speech_matrix columns;
	speech_matrix first;
	speech_matrix work;

	speech_columns ( mel.data.data ( ), model.mels, speech_frames, false, 1, speech_frames, columns );
	speech_shape ( first, speech_frames, width );
	speech_apply ( model.conv1, columns.data.data ( ), speech_frames, first.data.data ( ) );
	speech_gelu_all ( first.data.data ( ), first.data.count ( ) );
	speech_columns ( first.data.data ( ), width, speech_frames, true, 2, half, columns );
	speech_shape ( work, half, width );
	speech_apply ( model.conv2, columns.data.data ( ), half, work.data.data ( ) );
	speech_gelu_all ( work.data.data ( ), work.data.count ( ) );

	for ( int32_t i = 0; i < half * width; i++ )
		work.data [ i ] += model.encoder_positions [ i ];

	for ( const speech_layer& layer : model.encoder ) {
		speech_attention_block ( model, layer.self, work, first );
		speech_feed_block ( model, layer, work );
	}

	speech_shape ( out, half, width );
	speech_layer_norm ( model.encoder_norm, work.data.data ( ), half, width, out.data.data ( ) );
}