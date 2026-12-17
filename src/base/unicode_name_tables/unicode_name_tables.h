#pragma once

#include "base/list/list.h"

namespace base {
	struct unicode_name_run {
		uint32_t first = 0;
		int32_t count = 0;
		int32_t offset = 0;
	};

	struct unicode_name_span {
		uint32_t first = 0;
		uint32_t last = 0;
		int32_t prefix = 0;
	};

	struct unicode_name_alias {
		uint32_t code = 0;
		const char* name = nullptr;
	};

	struct unicode_name_sequence {
		const char* name = nullptr;
		int32_t count = 0;
		uint32_t codes [ 4 ] = { };
	};

	constexpr int32_t unicode_name_word_count = 13532;

	constexpr int32_t unicode_name_lexicon_size = 84774;

	constexpr int32_t unicode_name_stream_size = 229659;

	constexpr int32_t unicode_name_run_count = 716;

	constexpr int32_t unicode_name_span_count = 19;

	constexpr int32_t unicode_name_prefix_count = 6;

	constexpr int32_t unicode_name_alias_count = 477;

	constexpr int32_t unicode_name_sequence_count = 461;

	constexpr int32_t unicode_name_sequence_longest = 4;

	extern const uint8_t unicode_name_lexicon [ unicode_name_lexicon_size ];

	extern const uint32_t unicode_name_word_offsets [ unicode_name_word_count + 1 ];

	extern const uint16_t unicode_name_sorted_words [ unicode_name_word_count ];

	extern const uint8_t unicode_name_stream [ unicode_name_stream_size ];

	extern const unicode_name_run unicode_name_runs [ unicode_name_run_count ];

	extern const unicode_name_span unicode_name_spans [ unicode_name_span_count ];

	extern const char* const unicode_name_prefixes [ unicode_name_prefix_count ];

	extern const bool unicode_name_prefix_named [ unicode_name_prefix_count ];

	extern const char* const unicode_name_jamo_lead [ 19 ];

	extern const char* const unicode_name_jamo_vowel [ 21 ];

	extern const char* const unicode_name_jamo_tail [ 28 ];

	extern const unicode_name_alias unicode_name_aliases [ unicode_name_alias_count ];

	extern const unicode_name_sequence unicode_name_sequences [ unicode_name_sequence_count ];
}