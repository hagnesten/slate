#include "media/speech/speech_words/speech_words.h"
#include "media/speech/speech_decoder/speech_decoder.h"
#include "media/speech/speech_model/speech_model.h"
#include "media/speech/speech_tensor/speech_tensor.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool media::speech_whole_text ( const char* bytes, int32_t size ) {
	int32_t at = size - 1;
	int32_t back = 0;

	while ( at >= 0 && back < 4 && ( static_cast < uint8_t > ( bytes [ at ] ) & 0xc0 ) == 0x80 ) {
		at--;
		back++;
	}

	if ( at < 0 )
		return back == 0;

	uint8_t lead = static_cast < uint8_t > ( bytes [ at ] );
	int32_t needed = lead < 0x80 ? 0 : ( lead & 0xe0 ) == 0xc0 ? 1 : ( lead & 0xf0 ) == 0xe0 ? 2 : ( lead & 0xf8 ) == 0xf0 ? 3 : back;

	return needed == back;
}

bool media::speech_punctuation ( const char* bytes, int32_t size ) {
	int32_t from = 0;
	int32_t to = size;

	while ( from < to && ( bytes [ from ] == ' ' || bytes [ from ] == '\n' || bytes [ from ] == '\t' ) )
		from++;

	while ( to > from && ( bytes [ to - 1 ] == ' ' || bytes [ to - 1 ] == '\n' || bytes [ to - 1 ] == '\t' ) )
		to--;

	if ( to - from != 1 )
		return false;

	char c = bytes [ from ];

	return ( c >= '!' && c <= '/' ) || ( c >= ':' && c <= '@' ) || ( c >= '[' && c <= '`' ) || ( c >= '{' && c <= '~' );
}

void media::speech_split_words ( const speech_model& model, const base::list < int32_t >& tokens, const base::list < float >& probabilities, base::list < speech_piece >& out ) {
	base::writer pending;
	base::list < int32_t > held;
	float held_probability = 0.0f;

	out.clear ( );

	for ( int32_t i = 0; i < tokens.count ( ); i++ ) {
		int32_t token = tokens [ i ];
		bool special = token >= model.special.end;

		held.push ( token );
		held_probability += i < probabilities.count ( ) ? probabilities [ i ] : 0.0f;

		if ( !special )
			speech_token_text ( model, token, pending );

		if ( !special && !speech_whole_text ( pending.chars.data ( ), pending.size ( ) ) && i + 1 < tokens.count ( ) )
			continue;

		const char* text = pending.size ( ) > 0 ? pending.chars.data ( ) : "";
		int32_t size = pending.size ( );
		bool spaced = size > 0 && text [ 0 ] == ' ';

		if ( special || spaced || speech_punctuation ( text, size ) || out.empty ( ) ) {
			speech_piece& word = out.emplace ( );

			word.text = base::text ( text, size );
			word.tokens = held;
			word.probability = held_probability;
		}
		else {
			speech_piece& word = out.back ( );
			base::writer joined;

			joined.add ( word.text.get ( ), word.text.size );
			joined.add ( text, size );
			word.text = base::text ( joined.get ( ), joined.size ( ) );

			for ( int32_t t = 0; t < held.count ( ); t++ )
				word.tokens.push ( held [ t ] );

			word.probability += held_probability;
		}

		pending.clear ( );
		held.clear ( );
		held_probability = 0.0f;
	}
}

void media::speech_merge_punctuation ( base::list < speech_piece >& words ) {
	const char* prepended = "\"'\xe2\x80\x9c\xc2\xbf([{-";
	const char* appended = "\"'.\xe3\x80\x82,\xef\xbc\x8c!\xef\xbc\x81?\xef\xbc\x9f:\xef\xbc\x9a\xe2\x80\x9d)]}\xe3\x80\x81";
	int32_t i = words.count ( ) - 2;
	int32_t j = words.count ( ) - 1;

	while ( i >= 0 ) {
		speech_piece& previous = words [ i ];
		speech_piece& following = words [ j ];
		const char* text = previous.text.get ( );
		int32_t from = 0;
		int32_t to = previous.text.size;

		while ( from < to && text [ from ] == ' ' )
			from++;

		while ( to > from && text [ to - 1 ] == ' ' )
			to--;

		base::text stripped ( text + from, to - from );

		if ( previous.text.size > 0 && text [ 0 ] == ' ' && stripped.size > 0 && base::find ( prepended, stripped.get ( ) ) >= 0 ) {
			base::writer joined;
			base::list < int32_t > tokens = previous.tokens;

			joined.add ( previous.text.get ( ), previous.text.size );
			joined.add ( following.text.get ( ), following.text.size );
			following.text = base::text ( joined.get ( ), joined.size ( ) );

			for ( int32_t t = 0; t < following.tokens.count ( ); t++ )
				tokens.push ( following.tokens [ t ] );

			following.tokens = tokens;
			following.probability += previous.probability;
			previous.text = base::text ( "" );
			previous.tokens.clear ( );
		}
		else
			j = i;

		i--;
	}

	i = 0;
	j = 1;

	while ( j < words.count ( ) ) {
		speech_piece& previous = words [ i ];
		speech_piece& following = words [ j ];
		bool spaced = previous.text.size > 0 && previous.text.get ( ) [ previous.text.size - 1 ] == ' ';

		if ( !spaced && following.text.size > 0 && base::find ( appended, following.text.get ( ) ) >= 0 ) {
			base::writer joined;

			joined.add ( previous.text.get ( ), previous.text.size );
			joined.add ( following.text.get ( ), following.text.size );
			previous.text = base::text ( joined.get ( ), joined.size ( ) );

			for ( int32_t t = 0; t < following.tokens.count ( ); t++ )
				previous.tokens.push ( following.tokens [ t ] );

			previous.probability += following.probability;
			following.text = base::text ( "" );
			following.tokens.clear ( );
		}
		else
			i = j;

		j++;
	}

	for ( int32_t k = words.count ( ) - 1; k >= 0; k-- )
		if ( words [ k ].text.size == 0 )
			words.remove_at ( k );
}

void media::speech_median_filter ( float* row, int32_t count, int32_t width ) {
	int32_t half = width / 2;
	base::list < float > padded;
	float window [ 64 ] = { };

	if ( count <= half || width > 64 )
		return;

	padded.resize ( count + half * 2 );

	for ( int32_t i = 0; i < count + half * 2; i++ ) {
		int32_t at = i - half;

		if ( at < 0 )
			at = -at;

		if ( at >= count )
			at = 2 * ( count - 1 ) - at;

		padded [ i ] = row [ at ];
	}

	for ( int32_t i = 0; i < count; i++ ) {
		for ( int32_t k = 0; k < width; k++ ) {
			float value = padded [ i + k ];
			int32_t at = k;

			while ( at > 0 && window [ at - 1 ] > value ) {
				window [ at ] = window [ at - 1 ];
				at--;
			}

			window [ at ] = value;
		}

		row [ i ] = window [ half ];
	}
}

void media::speech_dtw ( const float* cost, int32_t rows, int32_t cols, base::list < int32_t >& text_at, base::list < int32_t >& time_at ) {
	int64_t stride = cols + 1;
	base::list < float > total;
	base::list < uint8_t > trace;
	float far = 3.0e38f;

	total.resize ( static_cast < int32_t > ( ( rows + 1 ) * stride ) );
	trace.resize ( static_cast < int32_t > ( ( rows + 1 ) * stride ) );

	for ( int32_t i = 0; i < total.count ( ); i++ ) {
		total [ i ] = far;
		trace [ i ] = 2;
	}

	total [ 0 ] = 0.0f;

	for ( int32_t j = 1; j <= cols; j++ ) {
		for ( int32_t i = 1; i <= rows; i++ ) {
			float c0 = total [ static_cast < int32_t > ( ( i - 1 ) * stride + j - 1 ) ];
			float c1 = total [ static_cast < int32_t > ( ( i - 1 ) * stride + j ) ];
			float c2 = total [ static_cast < int32_t > ( i * stride + j - 1 ) ];
			float best = c2;
			uint8_t step = 2;

			if ( c0 < c1 && c0 < c2 ) {
				best = c0;
				step = 0;
			}
			else if ( c1 < c0 && c1 < c2 ) {
				best = c1;
				step = 1;
			}

			total [ static_cast < int32_t > ( i * stride + j ) ] = cost [ static_cast < int64_t > ( i - 1 ) * cols + j - 1 ] + best;
			trace [ static_cast < int32_t > ( i * stride + j ) ] = step;
		}
	}

	for ( int32_t j = 0; j <= cols; j++ )
		trace [ j ] = 2;

	for ( int32_t i = 0; i <= rows; i++ )
		trace [ static_cast < int32_t > ( i * stride ) ] = 1;

	int32_t i = rows;
	int32_t j = cols;
	base::list < int32_t > back_text;
	base::list < int32_t > back_time;

	while ( i > 0 || j > 0 ) {
		back_text.push ( i - 1 );
		back_time.push ( j - 1 );

		uint8_t step = trace [ static_cast < int32_t > ( i * stride + j ) ];

		if ( step == 0 ) {
			i--;
			j--;
		}
		else if ( step == 1 )
			i--;
		else
			j--;
	}

	text_at.clear ( );
	time_at.clear ( );

	for ( int32_t k = back_text.count ( ) - 1; k >= 0; k-- ) {
		text_at.push ( back_text [ k ] );
		time_at.push ( back_time [ k ] );
	}
}

bool media::speech_align ( const speech_model& model, speech_cache& cache, const base::list < int32_t >& tokens, int32_t frames, double offset, base::list < speech_piece >& words, double& median ) {
	base::list < int32_t > sequence;
	int32_t lead = 1;
	speech_matrix scores;
	int32_t pairs = model.alignment.count ( ) / 2;
	int32_t used = frames / 2;

	words.clear ( );

	if ( tokens.empty ( ) || pairs <= 0 || used < 4 )
		return false;

	sequence.push ( model.special.start );

	if ( model.multilingual ) {
		sequence.push ( model.special.english );
		sequence.push ( model.special.transcribe );
		lead = 3;
	}

	sequence.push ( model.special.no_timestamps );

	for ( int32_t i = 0; i < tokens.count ( ); i++ )
		sequence.push ( tokens [ i ] );

	sequence.push ( model.special.end );

	if ( sequence.count ( ) > model.context )
		return false;

	int32_t count = sequence.count ( );
	base::list < float > logits;
	base::list < float > chances;

	logits.resize ( count * model.vocabulary );
	speech_decoder_reset ( cache );

	if ( !speech_decoder_step ( model, cache, sequence.data ( ), count, logits.data ( ), &scores, true ) )
		return false;

	for ( int32_t i = 0; i < tokens.count ( ); i++ ) {
		const float* row = logits.data ( ) + static_cast < int64_t > ( lead + i ) * model.vocabulary;
		float top = row [ 0 ];
		double total = 0.0;

		for ( int32_t t = 1; t < model.special.end; t++ )
			top = base::most ( top, row [ t ] );

		for ( int32_t t = 0; t < model.special.end; t++ )
			total += base::exponent_wide ( static_cast < double > ( row [ t ] - top ) );

		chances.push ( static_cast < float > ( base::exponent_wide ( static_cast < double > ( row [ tokens [ i ] ] - top ) ) / total ) );
	}

	int32_t total = scores.cols;
	int32_t rows = count - lead - 1;
	base::list < float > matrix;
	base::list < float > column;

	matrix.resize ( rows * used );

	for ( int32_t i = 0; i < matrix.count ( ); i++ )
		matrix [ i ] = 0.0f;

	column.resize ( count );

	for ( int32_t p = 0; p < pairs; p++ ) {
		float* head = scores.data.data ( ) + static_cast < int64_t > ( p ) * count * total;

		for ( int32_t r = 0; r < count; r++ )
			speech_softmax ( head + static_cast < int64_t > ( r ) * total, used );

		for ( int32_t f = 0; f < used; f++ ) {
			double mean = 0.0;
			double spread = 0.0;

			for ( int32_t r = 0; r < count; r++ )
				mean += head [ static_cast < int64_t > ( r ) * total + f ];

			mean /= count;

			for ( int32_t r = 0; r < count; r++ ) {
				double d = head [ static_cast < int64_t > ( r ) * total + f ] - mean;

				spread += d * d;
			}

			spread = base::root_wide ( spread / count );

			for ( int32_t r = 0; r < count; r++ ) {
				float& value = head [ static_cast < int64_t > ( r ) * total + f ];

				value = spread > 0.0 ? static_cast < float > ( ( value - mean ) / spread ) : 0.0f;
			}
		}

		for ( int32_t r = 0; r < count; r++ )
			speech_median_filter ( head + static_cast < int64_t > ( r ) * total, used, 7 );

		for ( int32_t r = 0; r < rows; r++ )
			for ( int32_t f = 0; f < used; f++ )
				matrix [ r * used + f ] -= head [ static_cast < int64_t > ( r + lead ) * total + f ] / pairs;
	}

	base::list < int32_t > text_at;
	base::list < int32_t > time_at;
	base::list < double > jumps;
	base::list < int32_t > with_end = tokens;

	speech_dtw ( matrix.data ( ), rows, used, text_at, time_at );

	for ( int32_t k = 0; k < text_at.count ( ); k++ )
		if ( k == 0 || text_at [ k ] != text_at [ k - 1 ] )
			jumps.push ( time_at [ k ] / 50.0 );

	with_end.push ( model.special.end );
	chances.push ( 0.0f );
	speech_split_words ( model, with_end, chances, words );

	if ( words.count ( ) <= 1 ) {
		words.clear ( );

		return false;
	}

	words.pop ( );

	int32_t boundary = 0;

	for ( int32_t w = 0; w < words.count ( ); w++ ) {
		speech_piece& word = words [ w ];
		int32_t next = boundary + word.tokens.count ( );

		word.from = boundary < jumps.count ( ) ? jumps [ boundary ] : 0.0;
		word.to = next < jumps.count ( ) ? jumps [ next ] : jumps.back ( );
		boundary = next;
	}

	base::list < double > lengths;

	for ( int32_t w = 0; w < words.count ( ); w++ ) {
		double length = words [ w ].to - words [ w ].from;

		if ( length != 0.0 ) {
			int32_t at = lengths.count ( );

			lengths.push ( length );

			while ( at > 0 && lengths [ at - 1 ] > length ) {
				lengths [ at ] = lengths [ at - 1 ];
				at--;
			}

			lengths [ at ] = length;
		}
	}

	median = 0.0;

	if ( !lengths.empty ( ) ) {
		int32_t half = lengths.count ( ) / 2;

		median = lengths.count ( ) % 2 ? lengths [ half ] : ( lengths [ half - 1 ] + lengths [ half ] ) / 2.0;
		median = base::least ( 0.7, median );

		const char* marks = ".\xe3\x80\x82!\xef\xbc\x81?\xef\xbc\x9f";
		double longest = median * 2.0;

		for ( int32_t w = 1; w < words.count ( ); w++ ) {
			speech_piece& word = words [ w ];
			const speech_piece& before = words [ w - 1 ];

			if ( word.to - word.from <= longest )
				continue;

			if ( word.text.size > 0 && base::find ( marks, word.text.get ( ) ) >= 0 )
				word.to = word.from + longest;
			else if ( before.text.size > 0 && base::find ( marks, before.text.get ( ) ) >= 0 )
				word.from = word.to - longest;
		}
	}

	speech_merge_punctuation ( words );

	for ( int32_t w = 0; w < words.count ( ); w++ ) {
		speech_piece& word = words [ w ];

		if ( word.tokens.count ( ) > 0 )
			word.probability /= word.tokens.count ( );

		word.from = base::floor_wide ( ( offset + word.from ) * 100.0 + 0.5 ) / 100.0;
		word.to = base::floor_wide ( ( offset + word.to ) * 100.0 + 0.5 ) / 100.0;
	}

	return !words.empty ( );
}