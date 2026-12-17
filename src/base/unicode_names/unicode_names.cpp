#include "base/unicode_names/unicode_names.h"
#include "base/strings/strings.h"

void base::unicode_name_hex ( uint32_t code, int32_t minimum, writer& out ) {
	const char* letters = "0123456789ABCDEF";
	char digits [ 8 ];
	int32_t count = 0;

	for ( uint32_t left = code; left != 0 || count < minimum; left >>= 4 )
		digits [ count++ ] = letters [ left & 15 ];

	while ( count > 0 )
		out.letter ( digits [ --count ] );
}

void base::unicode_name_hangul ( uint32_t code, writer& out ) {
	uint32_t index = code - 0xac00;

	out.add ( "HANGUL SYLLABLE " ).add ( unicode_name_jamo_lead [ index / 588 ] ).add ( unicode_name_jamo_vowel [ ( index % 588 ) / 28 ] ).add ( unicode_name_jamo_tail [ index % 28 ] );
}

bool base::unicode_name ( uint32_t code, writer& out ) {
	if ( code >= 0xac00 && code <= 0xd7a3 ) {
		unicode_name_hangul ( code, out );

		return true;
	}

	for ( const unicode_name_span& span : unicode_name_spans ) {
		if ( code >= span.first && code <= span.last ) {
			if ( !unicode_name_prefix_named [ span.prefix ] )
				return false;

			out.add ( unicode_name_prefixes [ span.prefix ] );
			unicode_name_hex ( code, 1, out );

			return true;
		}
	}

	int32_t low = 0;
	int32_t high = unicode_name_run_count - 1;

	while ( low <= high ) {
		int32_t middle = ( low + high ) / 2;
		const unicode_name_run& run = unicode_name_runs [ middle ];

		if ( code < run.first ) {
			high = middle - 1;
		} else if ( code >= run.first + static_cast < uint32_t > ( run.count ) ) {
			low = middle + 1;
		} else {
			int32_t at = run.offset;

			for ( uint32_t skip = code - run.first; skip > 0; at++ ) {
				if ( unicode_name_stream [ at ] == 0 )
					skip--;
			}

			bool first = true;

			while ( unicode_name_stream [ at ] != 0 ) {
				int32_t word = unicode_name_stream [ at++ ];

				if ( word < 0x80 )
					word -= 1;
				else
					word = 127 + ( word - 0x80 ) * 255 + ( unicode_name_stream [ at++ ] - 1 );

				if ( !first )
					out.letter ( ' ' );

				first = false;
				out.add ( reinterpret_cast < const char* > ( unicode_name_lexicon + unicode_name_word_offsets [ word ] ), static_cast < int32_t > ( unicode_name_word_offsets [ word + 1 ] - unicode_name_word_offsets [ word ] ) );
			}

			return true;
		}
	}

	return false;
}

bool base::unicode_name_same ( const char* a, const char* b, int32_t size ) {
	for ( int32_t i = 0; i < size; i++ )
		if ( a [ i ] != b [ i ] )
			return false;

	return true;
}

bool base::unicode_name_hangul_find ( const char* rest, int32_t size, uint32_t& code ) {
	for ( int32_t l = 0; l < 19; l++ ) {
		int32_t lead_size = length ( unicode_name_jamo_lead [ l ] );

		if ( lead_size > size || !unicode_name_same ( rest, unicode_name_jamo_lead [ l ], lead_size ) )
			continue;

		for ( int32_t v = 0; v < 21; v++ ) {
			int32_t vowel_size = length ( unicode_name_jamo_vowel [ v ] );

			if ( lead_size + vowel_size > size || !unicode_name_same ( rest + lead_size, unicode_name_jamo_vowel [ v ], vowel_size ) )
				continue;

			for ( int32_t t = 0; t < 28; t++ ) {
				int32_t tail_size = length ( unicode_name_jamo_tail [ t ] );

				if ( lead_size + vowel_size + tail_size == size && unicode_name_same ( rest + lead_size + vowel_size, unicode_name_jamo_tail [ t ], tail_size ) ) {
					code = 0xac00 + static_cast < uint32_t > ( ( l * 21 + v ) * 28 + t );

					return true;
				}
			}
		}
	}

	return false;
}

int32_t base::unicode_name_find_word ( const char* word, int32_t size ) {
	int32_t low = 0;
	int32_t high = unicode_name_word_count - 1;

	while ( low <= high ) {
		int32_t middle = ( low + high ) / 2;
		int32_t index = unicode_name_sorted_words [ middle ];
		const uint8_t* text = unicode_name_lexicon + unicode_name_word_offsets [ index ];
		int32_t text_size = static_cast < int32_t > ( unicode_name_word_offsets [ index + 1 ] - unicode_name_word_offsets [ index ] );
		int32_t order = 0;

		for ( int32_t i = 0; i < size && i < text_size && order == 0; i++ )
			order = static_cast < int32_t > ( static_cast < uint8_t > ( word [ i ] ) ) - static_cast < int32_t > ( text [ i ] );

		if ( order == 0 )
			order = size - text_size;

		if ( order == 0 )
			return index;

		if ( order < 0 )
			high = middle - 1;
		else
			low = middle + 1;
	}

	return -1;
}

int32_t base::unicode_lookup ( const char* name, int32_t size, bool aliases, bool sequences, uint32_t* out ) {
	char wanted [ 128 ];

	if ( size <= 0 || size >= 128 )
		return 0;

	for ( int32_t i = 0; i < size; i++ )
		wanted [ i ] = static_cast < uint8_t > ( name [ i ] ) < 0x80 ? upper ( name [ i ] ) : name [ i ];

	wanted [ size ] = 0;

	if ( size > 16 && unicode_name_same ( wanted, "HANGUL SYLLABLE ", 16 ) )
		return unicode_name_hangul_find ( wanted + 16, size - 16, out [ 0 ] ) ? 1 : 0;

	for ( int32_t k = 0; k < unicode_name_prefix_count; k++ ) {
		int32_t head = length ( unicode_name_prefixes [ k ] );

		if ( size <= head || size - head > 6 || !unicode_name_same ( wanted, unicode_name_prefixes [ k ], head ) || wanted [ head ] == '0' )
			continue;

		uint32_t code = 0;
		bool clean = true;

		for ( int32_t i = head; i < size && clean; i++ ) {
			char letter = wanted [ i ];

			if ( letter >= '0' && letter <= '9' )
				code = code * 16 + static_cast < uint32_t > ( letter - '0' );
			else if ( letter >= 'A' && letter <= 'F' )
				code = code * 16 + static_cast < uint32_t > ( letter - 'A' + 10 );
			else
				clean = false;
		}

		for ( int32_t s = 0; s < unicode_name_span_count && clean; s++ ) {
			const unicode_name_span& span = unicode_name_spans [ s ];

			if ( span.prefix == k && code >= span.first && code <= span.last ) {
				out [ 0 ] = code;

				return 1;
			}
		}
	}

	for ( const unicode_name_alias& alias : unicode_name_aliases ) {
		if ( aliases && equal ( wanted, alias.name ) ) {
			out [ 0 ] = alias.code;

			return 1;
		}
	}

	if ( sequences ) {
		for ( const unicode_name_sequence& sequence : unicode_name_sequences ) {
			if ( equal ( wanted, sequence.name ) ) {
				for ( int32_t i = 0; i < sequence.count; i++ )
					out [ i ] = sequence.codes [ i ];

				return sequence.count;
			}
		}
	}

	uint8_t encoded [ 260 ];
	int32_t encoded_size = 0;
	int32_t start = 0;

	for ( int32_t i = 0; i <= size; i++ ) {
		if ( i < size && wanted [ i ] != ' ' )
			continue;

		int32_t word = unicode_name_find_word ( wanted + start, i - start );

		if ( word < 0 )
			return 0;

		if ( word < 127 ) {
			encoded [ encoded_size++ ] = static_cast < uint8_t > ( word + 1 );
		} else {
			encoded [ encoded_size++ ] = static_cast < uint8_t > ( 0x80 + ( word - 127 ) / 255 );
			encoded [ encoded_size++ ] = static_cast < uint8_t > ( 1 + ( word - 127 ) % 255 );
		}

		start = i + 1;
	}

	encoded [ encoded_size++ ] = 0;

	for ( const unicode_name_run& run : unicode_name_runs ) {
		int32_t at = run.offset;

		for ( int32_t k = 0; k < run.count; k++ ) {
			bool same = true;

			for ( int32_t j = 0; j < encoded_size && same; j++ )
				same = unicode_name_stream [ at + j ] == encoded [ j ];

			if ( same ) {
				out [ 0 ] = run.first + static_cast < uint32_t > ( k );

				return 1;
			}

			while ( unicode_name_stream [ at ] != 0 )
				at++;

			at++;
		}
	}

	return 0;
}