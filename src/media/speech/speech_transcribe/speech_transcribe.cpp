#include "media/speech/speech_transcribe/speech_transcribe.h"
#include "media/speech/speech_decoder/speech_decoder.h"
#include "media/speech/speech_encoder/speech_encoder.h"
#include "media/speech/speech_mel/speech_mel.h"
#include "media/speech/speech_model/speech_model.h"
#include "media/speech/speech_tensor/speech_tensor.h"
#include "media/speech/speech_words/speech_words.h"
#include "base/math/math.h"

void media::speech_rules ( const speech_model& model, float* logits, const base::list < int32_t >& sampled ) {
	float never = -3.0e38f;
	int32_t vocabulary = model.vocabulary;
	int32_t begin = model.special.timestamp_begin;
	int32_t count = sampled.count ( );

	if ( count == 0 ) {
		logits [ model.special.space ] = never;
		logits [ model.special.end ] = never;
	}

	for ( int32_t i = 0; i < model.suppress.count ( ); i++ )
		if ( model.suppress [ i ] >= 0 && model.suppress [ i ] < vocabulary )
			logits [ model.suppress [ i ] ] = never;

	for ( int32_t t = model.special.end + 1; t < begin && t < vocabulary; t++ )
		logits [ t ] = never;

	bool last_stamp = count >= 1 && sampled [ count - 1 ] >= begin;
	bool earlier_stamp = count < 2 || sampled [ count - 2 ] >= begin;

	if ( last_stamp ) {
		if ( earlier_stamp )
			for ( int32_t t = begin; t < vocabulary; t++ )
				logits [ t ] = never;
		else
			for ( int32_t t = 0; t < model.special.end; t++ )
				logits [ t ] = never;
	}

	int32_t latest = -1;

	for ( int32_t i = 0; i < count; i++ )
		if ( sampled [ i ] >= begin )
			latest = sampled [ i ];

	if ( latest >= 0 ) {
		int32_t floor = last_stamp && !earlier_stamp ? latest : latest + 1;

		for ( int32_t t = begin; t < floor && t < vocabulary; t++ )
			logits [ t ] = never;
	}

	if ( count == 0 ) {
		for ( int32_t t = 0; t < begin; t++ )
			logits [ t ] = never;

		for ( int32_t t = begin + 51; t < vocabulary; t++ )
			logits [ t ] = never;
	}

	float top = never;

	for ( int32_t t = 0; t < vocabulary; t++ )
		top = base::most ( top, logits [ t ] );

	double total = 0.0;
	double stamps = 0.0;
	float best_text = never;

	for ( int32_t t = 0; t < vocabulary; t++ ) {
		if ( logits [ t ] <= never )
			continue;

		double weight = base::exponent_wide ( static_cast < double > ( logits [ t ] - top ) );

		total += weight;

		if ( t >= begin )
			stamps += weight;
		else
			best_text = base::most ( best_text, logits [ t ] );
	}

	if ( stamps <= 0.0 || total <= 0.0 )
		return;

	double stamp_chance = base::logarithm_wide ( stamps / total );
	double text_chance = best_text <= never ? -1.0e300 : static_cast < double > ( best_text - top ) - base::logarithm_wide ( total );

	if ( stamp_chance > text_chance )
		for ( int32_t t = 0; t < begin; t++ )
			logits [ t ] = never;
}

int32_t media::speech_pick ( const float* logits, int32_t count, float& probability, double& chance ) {
	int32_t best = 0;
	double total = 0.0;

	for ( int32_t t = 1; t < count; t++ )
		if ( logits [ t ] > logits [ best ] )
			best = t;

	for ( int32_t t = 0; t < count; t++ )
		total += base::exponent_wide ( static_cast < double > ( logits [ t ] - logits [ best ] ) );

	chance = -base::logarithm_wide ( total );
	probability = static_cast < float > ( 1.0 / total );

	return best;
}

bool media::speech_decode_window ( const speech_model& model, speech_cache& cache, base::list < int32_t >& tokens, base::list < float >& probabilities, double& average, double& silence ) {
	base::list < float > logits;
	int32_t start = model.special.start;
	double sum = 0.0;

	tokens.clear ( );
	probabilities.clear ( );
	logits.resize ( model.vocabulary );
	speech_decoder_reset ( cache );
	silence = 0.0;

	if ( !speech_decoder_step ( model, cache, &start, 1, logits.data ( ), nullptr, false ) )
		return false;

	if ( model.special.no_speech >= 0 && model.special.no_speech < model.vocabulary ) {
		float top = logits [ 0 ];
		double total = 0.0;

		for ( int32_t t = 1; t < model.vocabulary; t++ )
			top = base::most ( top, logits [ t ] );

		for ( int32_t t = 0; t < model.vocabulary; t++ )
			total += base::exponent_wide ( static_cast < double > ( logits [ t ] - top ) );

		silence = base::exponent_wide ( static_cast < double > ( logits [ model.special.no_speech ] - top ) ) / total;
	}

	if ( model.multilingual ) {
		int32_t lead [ 2 ] = { model.special.english, model.special.transcribe };

		if ( !speech_decoder_step ( model, cache, lead, 2, logits.data ( ), nullptr, false ) )
			return false;
	}

	int32_t limit = base::least ( model.context / 2, model.context - cache.length );

	for ( int32_t n = 0; n < limit; n++ ) {
		float probability = 0.0f;
		double chance = 0.0;

		speech_rules ( model, logits.data ( ), tokens );

		int32_t token = speech_pick ( logits.data ( ), model.vocabulary, probability, chance );

		sum += chance;

		if ( token == model.special.end )
			break;

		tokens.push ( token );
		probabilities.push ( probability );

		if ( n + 1 < limit && !speech_decoder_step ( model, cache, &token, 1, logits.data ( ), nullptr, false ) )
			break;
	}

	average = sum / ( tokens.count ( ) + 1 );

	return true;
}

void media::speech_add_segment ( const speech_model& model, const base::list < int32_t >& tokens, const base::list < float >& probabilities, int32_t from, int32_t to, double start, double end, speech_result& result ) {
	speech_segment& segment = result.segments.emplace ( );
	base::writer text;

	segment.from = start;
	segment.to = end;

	for ( int32_t i = from; i < to; i++ ) {
		segment.tokens.push ( tokens [ i ] );
		segment.probabilities.push ( probabilities [ i ] );
		speech_token_text ( model, tokens [ i ], text );
	}

	segment.text = base::text ( text.size ( ) > 0 ? text.get ( ) : "", text.size ( ) );
}

bool media::speech_transcribe ( const speech_model& model, const base::list < float >& samples, bool words, speech_result& result ) {
	speech_matrix mel;
	speech_matrix window;
	speech_matrix encoded;
	speech_cache cache;
	base::list < int32_t > tokens;
	base::list < float > probabilities;
	int32_t begin = model.special.timestamp_begin;
	int32_t seek = 0;
	double speech = 0.0;

	result.segments.clear ( );
	result.seconds = static_cast < double > ( samples.count ( ) ) / speech_rate;

	if ( !model.loaded )
		return false;

	speech_log_mel ( model, samples, mel );

	int32_t content = mel.cols - speech_frames;

	while ( seek < content ) {
		int32_t size = base::least ( speech_frames, content - seek );
		double offset = seek * 0.01;
		double duration = size * 0.01;
		double average = 0.0;
		double silence = 0.0;
		int32_t first = result.segments.count ( );

		speech_mel_window ( mel, seek, size, window );
		speech_encode ( model, window, encoded );
		speech_decoder_start ( model, encoded, cache );

		if ( !speech_decode_window ( model, cache, tokens, probabilities, average, silence ) )
			return false;

		if ( silence > 0.6 && average <= -1.0 ) {
			seek += size;

			continue;
		}

		int32_t count = tokens.count ( );
		bool single_end = count >= 2 && tokens [ count - 2 ] < begin && tokens [ count - 1 ] >= begin;
		base::list < int32_t > slices;

		for ( int32_t i = 1; i < count; i++ )
			if ( tokens [ i - 1 ] >= begin && tokens [ i ] >= begin )
				slices.push ( i );

		if ( !slices.empty ( ) ) {
			int32_t last = 0;

			if ( single_end )
				slices.push ( count );

			for ( int32_t s = 0; s < slices.count ( ); s++ ) {
				int32_t current = slices [ s ];

				if ( current > last ) {
					double start = offset + ( tokens [ last ] - begin ) * 0.02;
					double end = offset + ( tokens [ current - 1 ] - begin ) * 0.02;

					speech_add_segment ( model, tokens, probabilities, last, current, start, end, result );
				}

				last = current;
			}

			if ( single_end )
				seek += size;
			else
				seek += base::most ( 1, ( tokens [ last - 1 ] - begin ) * 2 );
		}
		else {
			double length = duration;

			for ( int32_t i = count - 1; i >= 0; i-- ) {
				if ( tokens [ i ] >= begin ) {
					if ( tokens [ i ] != begin )
						length = ( tokens [ i ] - begin ) * 0.02;

					break;
				}
			}

			if ( count > 0 )
				speech_add_segment ( model, tokens, probabilities, 0, count, offset, offset + length, result );

			seek += size;
		}

		for ( int32_t s = result.segments.count ( ) - 1; s >= first; s-- ) {
			bool spoken = false;

			for ( int32_t i = 0; i < result.segments [ s ].tokens.count ( ); i++ )
				spoken = spoken || result.segments [ s ].tokens [ i ] < model.special.end;

			if ( !spoken || result.segments [ s ].to <= result.segments [ s ].from )
				result.segments.remove_at ( s );
		}

		if ( !words || first == result.segments.count ( ) )
			continue;

		base::list < int32_t > text;
		base::list < speech_piece > pieces;

		for ( int32_t s = first; s < result.segments.count ( ); s++ ) {
			const speech_segment& segment = result.segments [ s ];

			for ( int32_t i = 0; i < segment.tokens.count ( ); i++ )
				if ( segment.tokens [ i ] < model.special.end )
					text.push ( segment.tokens [ i ] );
		}

		double median = 0.0;

		if ( !speech_align ( model, cache, text, size, offset, pieces, median ) )
			continue;

		double longest = median * 2.0;
		double spoken = speech;
		int32_t at = 0;

		for ( int32_t s = first; s < result.segments.count ( ); s++ ) {
			speech_segment& segment = result.segments [ s ];
			int32_t wanted = 0;
			int32_t taken = 0;

			for ( int32_t i = 0; i < segment.tokens.count ( ); i++ )
				wanted += segment.tokens [ i ] < model.special.end ? 1 : 0;

			while ( at < pieces.count ( ) && taken < wanted ) {
				const speech_piece& piece = pieces [ at ];
				speech_word& word = segment.words.emplace ( );

				word.text = piece.text;
				word.from = piece.from;
				word.to = piece.to;
				word.probability = piece.probability;
				taken += piece.tokens.count ( );
				at++;
			}

			base::list < speech_word >& said = segment.words;

			if ( said.empty ( ) )
				continue;

			bool stretched = said [ 0 ].to - said [ 0 ].from > longest || ( said.count ( ) > 1 && said [ 1 ].to - said [ 0 ].from > longest * 2.0 );

			if ( said [ 0 ].to - spoken > median * 4.0 && stretched ) {
				if ( said.count ( ) > 1 && said [ 1 ].to - said [ 1 ].from > longest ) {
					double boundary = base::most ( said [ 1 ].to / 2.0, said [ 1 ].to - longest );

					said [ 0 ].to = boundary;
					said [ 1 ].from = boundary;
				}

				said [ 0 ].from = base::most ( 0.0, said [ 0 ].to - longest );
			}

			if ( segment.from < said [ 0 ].to && segment.from - 0.5 > said [ 0 ].from )
				said [ 0 ].from = base::most ( 0.0, base::least ( said [ 0 ].to - median, segment.from ) );
			else
				segment.from = said [ 0 ].from;

			if ( segment.to > said.back ( ).from && segment.to + 0.5 < said.back ( ).to )
				said.back ( ).to = base::most ( said.back ( ).from + median, segment.to );
			else
				segment.to = said.back ( ).to;

			spoken = segment.to;
		}

		for ( int32_t s = result.segments.count ( ) - 1; s >= first; s-- ) {
			if ( result.segments [ s ].words.empty ( ) )
				continue;

			double end = result.segments [ s ].words.back ( ).to;

			if ( !single_end && end > offset )
				seek = static_cast < int32_t > ( base::floor_wide ( end * 100.0 + 0.5 ) );

			speech = end;

			break;
		}
	}

	return true;
}