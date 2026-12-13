#include "media/speech/speech_decoder/speech_decoder.h"
#include "media/speech/speech_encoder/speech_encoder.h"
#include "media/speech/speech_tensor/speech_tensor.h"

void media::speech_decoder_start ( const speech_model& model, const speech_matrix& encoded, speech_cache& cache ) {
	int32_t layers = model.decoder_layers;
	int32_t width = model.width;

	cache.keys.resize ( layers );
	cache.values.resize ( layers );
	cache.cross_keys.resize ( layers );
	cache.cross_values.resize ( layers );

	for ( int32_t l = 0; l < layers; l++ ) {
		const speech_layer& layer = model.decoder [ l ];

		speech_shape ( cache.keys [ l ], model.context, width );
		speech_shape ( cache.values [ l ], model.context, width );
		speech_shape ( cache.cross_keys [ l ], encoded.rows, width );
		speech_shape ( cache.cross_values [ l ], encoded.rows, width );
		speech_apply ( layer.cross.key, encoded.data.data ( ), encoded.rows, cache.cross_keys [ l ].data.data ( ) );
		speech_apply ( layer.cross.value, encoded.data.data ( ), encoded.rows, cache.cross_values [ l ].data.data ( ) );
	}

	cache.length = 0;
}

void media::speech_decoder_reset ( speech_cache& cache ) {
	cache.length = 0;
}

bool media::speech_decoder_step ( const speech_model& model, speech_cache& cache, const int32_t* tokens, int32_t count, float* logits, speech_matrix* alignment, bool every ) {
	int32_t width = model.width;
	int32_t past = cache.length;
	int32_t frames = cache.cross_keys.empty ( ) ? 0 : cache.cross_keys [ 0 ].rows;
	speech_matrix x;
	speech_matrix normed;
	speech_matrix query;
	speech_matrix mixed;
	speech_matrix scores;
	int32_t pairs = model.alignment.count ( ) / 2;

	if ( count <= 0 || past + count > model.context )
		return false;

	speech_shape ( x, count, width );
	speech_shape ( normed, count, width );
	speech_shape ( query, count, width );
	speech_shape ( mixed, count, width );

	if ( alignment )
		speech_shape ( *alignment, pairs * count, frames );

	for ( int32_t r = 0; r < count; r++ ) {
		int32_t token = tokens [ r ];

		if ( token < 0 || token >= model.vocabulary )
			return false;

		const float* embed = model.embedding + static_cast < int64_t > ( token ) * width;
		const float* position = model.decoder_positions + static_cast < int64_t > ( past + r ) * width;

		for ( int32_t c = 0; c < width; c++ )
			x.data [ r * width + c ] = embed [ c ] + position [ c ];
	}

	for ( int32_t l = 0; l < model.decoder_layers; l++ ) {
		const speech_layer& layer = model.decoder [ l ];
		speech_matrix& keys = cache.keys [ l ];
		speech_matrix& values = cache.values [ l ];

		speech_layer_norm ( layer.self.norm, x.data.data ( ), count, width, normed.data.data ( ) );
		speech_apply ( layer.self.query, normed.data.data ( ), count, query.data.data ( ) );
		speech_apply ( layer.self.key, normed.data.data ( ), count, keys.data.data ( ) + static_cast < int64_t > ( past ) * width );
		speech_apply ( layer.self.value, normed.data.data ( ), count, values.data.data ( ) + static_cast < int64_t > ( past ) * width );
		speech_attend ( query.data.data ( ), count, keys.data.data ( ), values.data.data ( ), past + count, width, model.heads, true, past, mixed.data.data ( ), nullptr );
		speech_apply ( layer.self.out, mixed.data.data ( ), count, normed.data.data ( ) );

		for ( int32_t i = 0; i < count * width; i++ )
			x.data [ i ] += normed.data [ i ];

		bool wanted = false;

		for ( int32_t p = 0; alignment && p < pairs; p++ )
			wanted = wanted || model.alignment [ p * 2 ] == l;

		if ( wanted )
			speech_shape ( scores, model.heads * count, frames );

		speech_layer_norm ( layer.cross.norm, x.data.data ( ), count, width, normed.data.data ( ) );
		speech_apply ( layer.cross.query, normed.data.data ( ), count, query.data.data ( ) );
		speech_attend ( query.data.data ( ), count, cache.cross_keys [ l ].data.data ( ), cache.cross_values [ l ].data.data ( ), frames, width, model.heads, false, 0, mixed.data.data ( ), wanted ? scores.data.data ( ) : nullptr );
		speech_apply ( layer.cross.out, mixed.data.data ( ), count, normed.data.data ( ) );

		for ( int32_t i = 0; i < count * width; i++ )
			x.data [ i ] += normed.data [ i ];

		for ( int32_t p = 0; wanted && p < pairs; p++ ) {
			if ( model.alignment [ p * 2 ] != l )
				continue;

			int32_t head = model.alignment [ p * 2 + 1 ];

			for ( int32_t r = 0; r < count; r++ )
				for ( int32_t f = 0; f < frames; f++ )
					alignment->data [ ( static_cast < int64_t > ( p ) * count + r ) * frames + f ] = scores.data [ ( static_cast < int64_t > ( head ) * count + r ) * frames + f ];
		}

		speech_feed_block ( model, layer, x );
	}

	cache.length = past + count;

	if ( !logits )
		return true;

	int32_t first = every ? 0 : count - 1;

	speech_layer_norm ( model.decoder_norm, x.data.data ( ) + static_cast < int64_t > ( first ) * width, count - first, width, normed.data.data ( ) );

	for ( int32_t r = 0; r < count - first; r++ ) {
		const float* row = normed.data.data ( ) + static_cast < int64_t > ( r ) * width;
		float* out = logits + static_cast < int64_t > ( r ) * model.vocabulary;

		for ( int32_t v = 0; v < model.vocabulary; v++ ) {
			const float* embed = model.embedding + static_cast < int64_t > ( v ) * width;
			float sum = 0.0f;

			for ( int32_t c = 0; c < width; c++ )
				sum += row [ c ] * embed [ c ];

			out [ v ] = sum;
		}
	}

	return true;
}