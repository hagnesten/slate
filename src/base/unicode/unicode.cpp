#include "base/unicode/unicode.h"
#include "base/strings/strings.h"

int32_t base::unicode_category ( uint32_t code ) {
	int32_t low = 0;
	int32_t high = unicode_category_runs - 1;

	if ( code > 0x10FFFF )
		return 0;

	while ( low < high ) {
		int32_t middle = ( low + high + 1 ) / 2;

		if ( unicode_category_starts [ middle ] <= code )
			low = middle;
		else
			high = middle - 1;
	}

	return unicode_category_kinds [ low ];
}

uint32_t base::unicode_category_mask ( const char* name ) {
	const char* longs [ 38 ] [ 2 ] = { { "Letter", "L" }, { "Cased_Letter", "LC" }, { "Uppercase_Letter", "Lu" }, { "Lowercase_Letter", "Ll" }, { "Titlecase_Letter", "Lt" }, { "Modifier_Letter", "Lm" }, { "Other_Letter", "Lo" }, { "Mark", "M" }, { "Combining_Mark", "M" }, { "Nonspacing_Mark", "Mn" }, { "Spacing_Mark", "Mc" }, { "Enclosing_Mark", "Me" }, { "Number", "N" }, { "Decimal_Number", "Nd" }, { "digit", "Nd" }, { "Letter_Number", "Nl" }, { "Other_Number", "No" }, { "Punctuation", "P" }, { "punct", "P" }, { "Connector_Punctuation", "Pc" }, { "Dash_Punctuation", "Pd" }, { "Open_Punctuation", "Ps" }, { "Close_Punctuation", "Pe" }, { "Initial_Punctuation", "Pi" }, { "Final_Punctuation", "Pf" }, { "Other_Punctuation", "Po" }, { "Symbol", "S" }, { "Math_Symbol", "Sm" }, { "Currency_Symbol", "Sc" }, { "Modifier_Symbol", "Sk" }, { "Other_Symbol", "So" }, { "Separator", "Z" }, { "Space_Separator", "Zs" }, { "Line_Separator", "Zl" }, { "Paragraph_Separator", "Zp" }, { "Other", "C" }, { "Control", "Cc" }, { "cntrl", "Cc" } };
	const char* more [ 4 ] [ 2 ] = { { "Format", "Cf" }, { "Surrogate", "Cs" }, { "Private_Use", "Co" }, { "Unassigned", "Cn" } };
	const char* short_name = name ? name : "";

	for ( const auto& each : longs )
		if ( equal ( short_name, each [ 0 ] ) )
			short_name = each [ 1 ];

	for ( const auto& each : more )
		if ( equal ( short_name, each [ 0 ] ) )
			short_name = each [ 1 ];

	if ( equal ( short_name, "LC" ) )
		return ( 1u << 1 ) | ( 1u << 2 ) | ( 1u << 3 );

	uint32_t mask = 0;

	for ( int32_t i = 0; i < 30; i++ ) {
		const char* each = unicode_category_names [ i ];

		if ( equal ( short_name, each ) || ( short_name [ 0 ] == each [ 0 ] && short_name [ 1 ] == 0 ) )
			mask |= 1u << i;
	}

	return mask;
}

bool base::unicode_category_in ( uint32_t code, uint32_t mask ) {
	return ( mask >> unicode_category ( code ) ) & 1u;
}

void base::unicode_category_ranges ( uint32_t mask, list < uint32_t >& out ) {
	for ( int32_t i = 0; i < unicode_category_runs; i++ ) {
		if ( !( ( mask >> unicode_category_kinds [ i ] ) & 1u ) )
			continue;

		uint32_t first = unicode_category_starts [ i ];
		uint32_t last = i + 1 < unicode_category_runs ? unicode_category_starts [ i + 1 ] - 1 : 0x10FFFF;

		if ( !out.empty ( ) && out [ out.count ( ) - 1 ] + 1 == first ) {
			out [ out.count ( ) - 1 ] = last;
			continue;
		}

		out.push ( first );
		out.push ( last );
	}
}

bool base::unicode_set_has ( const uint32_t* ranges, int32_t size, uint32_t code ) {
	int32_t low = 0;
	int32_t high = size / 2 - 1;

	while ( low <= high ) {
		int32_t middle = ( low + high ) / 2;

		if ( code < ranges [ middle * 2 ] )
			high = middle - 1;
		else if ( code > ranges [ middle * 2 + 1 ] )
			low = middle + 1;
		else
			return true;
	}

	return false;
}

bool base::unicode_is ( unicode_property which, uint32_t code ) {
	switch ( which ) {
		case unicode_property::LOWERCASE:
			return unicode_set_has ( unicode_lowercase_ranges, unicode_lowercase_size, code );
		case unicode_property::UPPERCASE:
			return unicode_set_has ( unicode_uppercase_ranges, unicode_uppercase_size, code );
		case unicode_property::CASED:
			return unicode_set_has ( unicode_cased_ranges, unicode_cased_size, code );
		case unicode_property::IGNORABLE:
			return unicode_set_has ( unicode_ignorable_ranges, unicode_ignorable_size, code );
		case unicode_property::SPACE:
			return unicode_set_has ( unicode_space_ranges, unicode_space_size, code );
		case unicode_property::DIGIT:
			return unicode_set_has ( unicode_digit_ranges, unicode_digit_size, code );
		case unicode_property::NUMERIC:
			return unicode_set_has ( unicode_numeric_ranges, unicode_numeric_size, code );
		case unicode_property::PRINTABLE:
			return unicode_set_has ( unicode_printable_ranges, unicode_printable_size, code );
		case unicode_property::ID_START:
			return unicode_set_has ( unicode_id_start_ranges, unicode_id_start_size, code );
		case unicode_property::ID_CONTINUE:
			return unicode_set_has ( unicode_id_continue_ranges, unicode_id_continue_size, code );
	}

	return false;
}

int32_t base::unicode_decimal ( uint32_t code ) {
	if ( code >= '0' && code <= '9' )
		return static_cast < int32_t > ( code - '0' );

	if ( code < 0x80 || unicode_category ( code ) != 9 )
		return -1;

	int32_t low = 0;
	int32_t high = unicode_zero_count - 1;

	while ( low < high ) {
		int32_t middle = ( low + high + 1 ) / 2;

		if ( unicode_zeros [ middle ] <= code )
			low = middle;
		else
			high = middle - 1;
	}

	uint32_t zero = unicode_zeros [ low ];

	return zero <= code && code - zero < 10 ? static_cast < int32_t > ( code - zero ) : -1;
}

uint32_t base::unicode_case_map ( const unicode_case_run* table, int32_t count, uint32_t code ) {
	int32_t low = 0;
	int32_t high = count - 1;

	while ( low <= high ) {
		int32_t middle = ( low + high ) / 2;
		const unicode_case_run& run = table [ middle ];

		if ( code < run.first )
			high = middle - 1;
		else if ( code > run.last )
			low = middle + 1;
		else
			return ( code - run.first ) % run.stride == 0 ? static_cast < uint32_t > ( static_cast < int32_t > ( code ) + run.delta ) : code;
	}

	return code;
}

uint32_t base::unicode_case ( uint32_t code, bool upper ) {
	if ( code < 0x80 ) {
		if ( upper && code >= 'a' && code <= 'z' )
			return code - 32;

		if ( !upper && code >= 'A' && code <= 'Z' )
			return code + 32;

		return code;
	}

	return upper ? unicode_case_map ( unicode_upper_table, unicode_upper_runs, code ) : unicode_case_map ( unicode_lower_table, unicode_lower_runs, code );
}

uint32_t base::unicode_title ( uint32_t code ) {
	return code < 0x80 ? unicode_case ( code, true ) : unicode_case_map ( unicode_title_table, unicode_title_runs, code );
}

int32_t base::unicode_full_case ( uint32_t code, int32_t how, uint32_t* out ) {
	if ( code >= 0x80 ) {
		int32_t low = 0;
		int32_t high = unicode_special_count - 1;

		while ( low < high ) {
			int32_t middle = ( low + high ) / 2;

			if ( unicode_specials [ middle ].code < code )
				low = middle + 1;
			else
				high = middle;
		}

		for ( int32_t i = low; i < unicode_special_count && unicode_specials [ i ].code == code; i++ ) {
			if ( unicode_specials [ i ].how != how )
				continue;

			for ( int32_t k = 0; k < unicode_specials [ i ].count; k++ )
				out [ k ] = unicode_specials [ i ].made [ k ];

			return unicode_specials [ i ].count;
		}
	}

	if ( how == 3 )
		return unicode_full_case ( code, 0, out );

	out [ 0 ] = how == 0 ? unicode_case ( code, false ) : how == 1 ? unicode_case ( code, true ) : unicode_title ( code );

	return 1;
}

bool base::unicode_split ( uint32_t code, uint32_t& base_code, uint32_t& mark ) {
	const uint32_t latin [ 26 ] [ 3 ] = { { 0xc0, 'A', 0x300 }, { 0xc1, 'A', 0x301 }, { 0xc2, 'A', 0x302 }, { 0xc3, 'A', 0x303 }, { 0xc4, 'A', 0x308 }, { 0xc5, 'A', 0x30a }, { 0xc7, 'C', 0x327 }, { 0xc8, 'E', 0x300 }, { 0xc9, 'E', 0x301 }, { 0xca, 'E', 0x302 }, { 0xcb, 'E', 0x308 }, { 0xcc, 'I', 0x300 }, { 0xcd, 'I', 0x301 }, { 0xce, 'I', 0x302 }, { 0xcf, 'I', 0x308 }, { 0xd1, 'N', 0x303 }, { 0xd2, 'O', 0x300 }, { 0xd3, 'O', 0x301 }, { 0xd4, 'O', 0x302 }, { 0xd5, 'O', 0x303 }, { 0xd6, 'O', 0x308 }, { 0xd9, 'U', 0x300 }, { 0xda, 'U', 0x301 }, { 0xdb, 'U', 0x302 }, { 0xdc, 'U', 0x308 }, { 0xdd, 'Y', 0x301 } };
	const uint32_t extended [ 53 ] [ 3 ] = { { 0x100, 'A', 0x304 }, { 0x102, 'A', 0x306 }, { 0x104, 'A', 0x328 }, { 0x106, 'C', 0x301 }, { 0x108, 'C', 0x302 }, { 0x10a, 'C', 0x307 }, { 0x10c, 'C', 0x30c }, { 0x10e, 'D', 0x30c }, { 0x112, 'E', 0x304 }, { 0x114, 'E', 0x306 }, { 0x116, 'E', 0x307 }, { 0x118, 'E', 0x328 }, { 0x11a, 'E', 0x30c }, { 0x11c, 'G', 0x302 }, { 0x11e, 'G', 0x306 }, { 0x120, 'G', 0x307 }, { 0x122, 'G', 0x327 }, { 0x124, 'H', 0x302 }, { 0x128, 'I', 0x303 }, { 0x12a, 'I', 0x304 }, { 0x12c, 'I', 0x306 }, { 0x12e, 'I', 0x328 }, { 0x134, 'J', 0x302 }, { 0x136, 'K', 0x327 }, { 0x139, 'L', 0x301 }, { 0x13b, 'L', 0x327 }, { 0x13d, 'L', 0x30c }, { 0x143, 'N', 0x301 }, { 0x145, 'N', 0x327 }, { 0x147, 'N', 0x30c }, { 0x14c, 'O', 0x304 }, { 0x14e, 'O', 0x306 }, { 0x150, 'O', 0x30b }, { 0x154, 'R', 0x301 }, { 0x156, 'R', 0x327 }, { 0x158, 'R', 0x30c }, { 0x15a, 'S', 0x301 }, { 0x15c, 'S', 0x302 }, { 0x15e, 'S', 0x327 }, { 0x160, 'S', 0x30c }, { 0x162, 'T', 0x327 }, { 0x164, 'T', 0x30c }, { 0x168, 'U', 0x303 }, { 0x16a, 'U', 0x304 }, { 0x16c, 'U', 0x306 }, { 0x16e, 'U', 0x30a }, { 0x170, 'U', 0x30b }, { 0x172, 'U', 0x328 }, { 0x174, 'W', 0x302 }, { 0x176, 'Y', 0x302 }, { 0x179, 'Z', 0x301 }, { 0x17b, 'Z', 0x307 }, { 0x17d, 'Z', 0x30c } };
	const uint32_t single [ 29 ] [ 3 ] = { { 0xff, 'y', 0x308 }, { 0x130, 'I', 0x307 }, { 0x178, 'Y', 0x308 }, { 0x386, 0x391, 0x301 }, { 0x388, 0x395, 0x301 }, { 0x389, 0x397, 0x301 }, { 0x38a, 0x399, 0x301 }, { 0x38c, 0x39f, 0x301 }, { 0x38e, 0x3a5, 0x301 }, { 0x38f, 0x3a9, 0x301 }, { 0x3aa, 0x399, 0x308 }, { 0x3ab, 0x3a5, 0x308 }, { 0x3ac, 0x3b1, 0x301 }, { 0x3ad, 0x3b5, 0x301 }, { 0x3ae, 0x3b7, 0x301 }, { 0x3af, 0x3b9, 0x301 }, { 0x3ca, 0x3b9, 0x308 }, { 0x3cb, 0x3c5, 0x308 }, { 0x3cc, 0x3bf, 0x301 }, { 0x3cd, 0x3c5, 0x301 }, { 0x3ce, 0x3c9, 0x301 }, { 0x401, 0x415, 0x308 }, { 0x407, 0x406, 0x308 }, { 0x40e, 0x423, 0x306 }, { 0x419, 0x418, 0x306 }, { 0x439, 0x438, 0x306 }, { 0x451, 0x435, 0x308 }, { 0x457, 0x456, 0x308 }, { 0x45e, 0x443, 0x306 } };

	for ( const uint32_t* each : latin ) {
		if ( code == each [ 0 ] || code == each [ 0 ] + 0x20 ) {
			base_code = each [ 1 ] + ( code == each [ 0 ] ? 0 : 0x20 );
			mark = each [ 2 ];

			return true;
		}
	}

	for ( const uint32_t* each : extended ) {
		if ( code == each [ 0 ] || code == each [ 0 ] + 1 ) {
			base_code = each [ 1 ] + ( code == each [ 0 ] ? 0 : 0x20 );
			mark = each [ 2 ];

			return true;
		}
	}

	for ( const uint32_t* each : single ) {
		if ( code == each [ 0 ] ) {
			base_code = each [ 1 ];
			mark = each [ 2 ];

			return true;
		}
	}

	return false;
}

bool base::unicode_wide_form ( uint32_t code, writer& out ) {
	char bytes [ 4 ];

	if ( code >= 0xff01 && code <= 0xff5e ) {
		out.letter ( static_cast < char > ( code - 0xfee0 ) );

		return true;
	}

	if ( code == 0xa0 || code == 0x3000 || ( code >= 0x2000 && code <= 0x200a ) ) {
		out.letter ( ' ' );

		return true;
	}

	const uint32_t digits [ 23 ] [ 2 ] = { { 0xb2, '2' }, { 0xb3, '3' }, { 0xb9, '1' }, { 0x2070, '0' }, { 0x2074, '4' }, { 0x2075, '5' }, { 0x2076, '6' }, { 0x2077, '7' }, { 0x2078, '8' }, { 0x2079, '9' }, { 0x2080, '0' }, { 0x2081, '1' }, { 0x2082, '2' }, { 0x2083, '3' }, { 0x2084, '4' }, { 0x2085, '5' }, { 0x2086, '6' }, { 0x2087, '7' }, { 0x2088, '8' }, { 0x2089, '9' }, { 0x17f, 's' }, { 0x2071, 'i' }, { 0x207f, 'n' } };

	for ( const uint32_t* each : digits ) {
		if ( code == each [ 0 ] ) {
			out.letter ( static_cast < char > ( each [ 1 ] ) );

			return true;
		}
	}

	const char* words [ 9 ] = { "ff", "fi", "fl", "ffi", "ffl", "st", "st", "TM", "..." };
	const uint32_t worded [ 9 ] = { 0xfb00, 0xfb01, 0xfb02, 0xfb03, 0xfb04, 0xfb05, 0xfb06, 0x2122, 0x2026 };

	for ( int32_t i = 0; i < 9; i++ ) {
		if ( code == worded [ i ] ) {
			out.add ( words [ i ] );

			return true;
		}
	}

	if ( code == 0xb5 ) {
		out.add ( bytes, put_code ( 0x3bc, bytes ) );

		return true;
	}

	if ( code == 0xbc || code == 0xbd || code == 0xbe ) {
		out.letter ( code == 0xbe ? '3' : '1' );
		out.add ( bytes, put_code ( 0x2044, bytes ) );
		out.letter ( code == 0xbd ? '2' : '4' );

		return true;
	}

	return false;
}

int32_t base::unicode_mark_order ( uint32_t code ) {
	if ( code < 0x300 || ( code > 0x36f && !( code >= 0x1dc0 && code <= 0x1dff ) && !( code >= 0x20d0 && code <= 0x20f0 ) ) )
		return 0;

	if ( code == 0x321 || code == 0x322 || code == 0x327 || code == 0x328 )
		return 202;

	if ( code == 0x31b )
		return 216;

	const uint32_t below [ 10 ] [ 2 ] = { { 0x316, 0x319 }, { 0x31c, 0x320 }, { 0x323, 0x326 }, { 0x329, 0x333 }, { 0x339, 0x33c }, { 0x347, 0x349 }, { 0x34d, 0x34e }, { 0x353, 0x356 }, { 0x359, 0x35a }, { 0x1dc2, 0x1dc2 } };

	for ( const uint32_t* each : below )
		if ( code >= each [ 0 ] && code <= each [ 1 ] )
			return 220;

	return 230;
}

void base::unicode_normalize ( const char* text, int32_t size, bool compose, bool compat, writer& out ) {
	list < uint32_t > pending;
	list < uint32_t > made;

	for ( int32_t i = size; i > 0; ) {
		int32_t back = i - 1;

		while ( back > 0 && ( static_cast < uint8_t > ( text [ back ] ) & 0xc0 ) == 0x80 )
			back--;

		uint32_t code = 0;

		next_code ( text + back, code );
		pending.push ( code );
		i = back;
	}

	while ( !pending.empty ( ) ) {
		uint32_t code = pending.back ( );
		uint32_t base_code = 0;
		uint32_t mark = 0;
		writer wide;

		pending.pop ( );

		if ( code >= 0xac00 && code <= 0xd7a3 ) {
			uint32_t index = code - 0xac00;

			made.push ( 0x1100 + index / 588 );
			made.push ( 0x1161 + ( index % 588 ) / 28 );

			if ( index % 28 != 0 )
				made.push ( 0x11a7 + index % 28 );
		} else if ( compat && unicode_wide_form ( code, wide ) ) {
			const char* swapped = wide.get ( );
			list < uint32_t > reversed;

			for ( int32_t k = 0; k < wide.size ( ); ) {
				uint32_t one = 0;

				k += next_code ( swapped + k, one );
				reversed.push ( one );
			}

			while ( !reversed.empty ( ) ) {
				pending.push ( reversed.back ( ) );
				reversed.pop ( );
			}
		} else if ( unicode_split ( code, base_code, mark ) ) {
			pending.push ( mark );
			pending.push ( base_code );
		} else {
			made.push ( code );
		}
	}

	for ( int32_t i = 1; i < made.count ( ); i++ ) {
		for ( int32_t k = i; k > 0; k-- ) {
			int32_t now = unicode_mark_order ( made [ k ] );
			int32_t before = unicode_mark_order ( made [ k - 1 ] );

			if ( now == 0 || before <= now )
				break;

			uint32_t held = made [ k ];

			made [ k ] = made [ k - 1 ];
			made [ k - 1 ] = held;
		}
	}

	if ( compose && made.count ( ) > 1 ) {
		int32_t starter = 0;
		int32_t last = unicode_mark_order ( made [ 0 ] ) == 0 ? 0 : 256;
		int32_t kept = 1;

		for ( int32_t i = 1; i < made.count ( ); i++ ) {
			uint32_t code = made [ i ];
			int32_t order = unicode_mark_order ( code );
			uint32_t joined = 0;
			uint32_t first = made [ starter ];

			if ( first >= 0x1100 && first <= 0x1112 && code >= 0x1161 && code <= 0x1175 && last == 0 && kept == i )
				joined = 0xac00 + ( ( first - 0x1100 ) * 21 + ( code - 0x1161 ) ) * 28;
			else if ( first >= 0xac00 && first <= 0xd7a3 && ( first - 0xac00 ) % 28 == 0 && code > 0x11a7 && code <= 0x11c2 && last == 0 && kept == i )
				joined = first + ( code - 0x11a7 );

			if ( joined == 0 && order != 0 && ( last < order || last == 0 ) ) {
				for ( uint32_t candidate = 0xc0; candidate < 0x460 && joined == 0; candidate++ ) {
					uint32_t probe_base = 0;
					uint32_t probe_mark = 0;

					if ( unicode_split ( candidate, probe_base, probe_mark ) && probe_base == first && probe_mark == code )
						joined = candidate;
				}
			}

			if ( joined != 0 ) {
				made [ starter ] = joined;

				continue;
			}

			if ( order == 0 )
				starter = kept;

			last = order;
			made [ kept++ ] = code;
		}

		while ( made.count ( ) > kept )
			made.pop ( );
	}

	for ( uint32_t code : made ) {
		char bytes [ 4 ];

		out.add ( bytes, put_code ( code, bytes ) );
	}
}

int32_t base::unicode_collate ( const char* a, int32_t a_size, const char* b, int32_t b_size ) {
	writer split_a;
	writer split_b;
	list < uint32_t > codes [ 2 ];

	unicode_normalize ( a, a_size, false, false, split_a );
	unicode_normalize ( b, b_size, false, false, split_b );

	const char* texts [ 2 ] = { split_a.size ( ) ? split_a.get ( ) : "", split_b.size ( ) ? split_b.get ( ) : "" };
	int32_t sizes [ 2 ] = { split_a.size ( ), split_b.size ( ) };

	for ( int32_t side = 0; side < 2; side++ ) {
		for ( int32_t i = 0; i < sizes [ side ]; ) {
			uint32_t code = 0;

			i += next_code ( texts [ side ] + i, code );
			codes [ side ].push ( code );
		}
	}

	for ( int32_t level = 0; level < 3; level++ ) {
		int32_t i = 0;
		int32_t k = 0;

		while ( true ) {
			while ( level == 0 && i < codes [ 0 ].count ( ) && unicode_mark_order ( codes [ 0 ] [ i ] ) != 0 )
				i++;

			while ( level == 0 && k < codes [ 1 ].count ( ) && unicode_mark_order ( codes [ 1 ] [ k ] ) != 0 )
				k++;

			bool end_a = i >= codes [ 0 ].count ( );
			bool end_b = k >= codes [ 1 ].count ( );

			if ( end_a || end_b ) {
				if ( end_a != end_b )
					return end_a ? -1 : 1;

				break;
			}

			uint32_t one = codes [ 0 ] [ i++ ];
			uint32_t two = codes [ 1 ] [ k++ ];

			if ( level < 2 ) {
				one = unicode_case ( one, false );
				two = unicode_case ( two, false );
			}

			int64_t weight_one = one;
			int64_t weight_two = two;

			if ( level == 0 ) {
				bool letter_one = unicode_case ( one, true ) != one || ( one >= 0xaa && unicode_mark_order ( one ) == 0 && one > 0x7f );
				bool letter_two = unicode_case ( two, true ) != two || ( two >= 0xaa && unicode_mark_order ( two ) == 0 && two > 0x7f );

				weight_one += letter_one ? 3000000 : one >= '0' && one <= '9' ? 2000000 : 1000000;
				weight_two += letter_two ? 3000000 : two >= '0' && two <= '9' ? 2000000 : 1000000;
			}

			if ( level == 2 && one != two ) {
				bool lower_one = unicode_case ( one, false ) == one;
				bool lower_two = unicode_case ( two, false ) == two;

				if ( lower_one != lower_two )
					return lower_one ? -1 : 1;
			}

			if ( weight_one != weight_two )
				return weight_one < weight_two ? -1 : 1;
		}
	}

	return 0;
}

void base::unicode_add ( list < uint32_t >& out, const uint32_t* pairs, int32_t count ) {
	for ( int32_t i = 0; i < count; i++ )
		out.push ( pairs [ i ] );
}

bool base::unicode_in ( const list < uint32_t >& ranges, uint32_t code ) {
	for ( int32_t i = 0; i + 1 < ranges.count ( ); i += 2 )
		if ( code >= ranges [ i ] && code <= ranges [ i + 1 ] )
			return true;

	return false;
}

bool base::unicode_ranges ( const char* name, list < uint32_t >& out ) {
	const char* value = name;
	bool script = false;

	for ( int32_t i = 0; name [ i ]; i++ ) {
		if ( name [ i ] == '=' ) {
			script = starts ( name, "Script" ) || starts ( name, "sc=" ) || starts ( name, "scx=" );
			value = name + i + 1;
			break;
		}
	}

	const uint32_t white [ ] = { 0x09, 0x0d, 0x20, 0x20, 0x85, 0x85, 0xa0, 0xa0, 0x1680, 0x1680, 0x2000, 0x200a, 0x2028, 0x2029, 0x202f, 0x202f, 0x205f, 0x205f, 0x3000, 0x3000 };
	const uint32_t emoji [ ] = { 0x23, 0x23, 0x2a, 0x2a, 0x30, 0x39, 0xa9, 0xa9, 0xae, 0xae, 0x203c, 0x203c, 0x2049, 0x2049, 0x2122, 0x2122, 0x2139, 0x2139, 0x2194, 0x2199, 0x21a9, 0x21aa, 0x231a, 0x231b, 0x2328, 0x2328, 0x23cf, 0x23cf, 0x23e9, 0x23f3, 0x23f8, 0x23fa, 0x24c2, 0x24c2, 0x25aa, 0x25ab, 0x25b6, 0x25b6, 0x25c0, 0x25c0, 0x25fb, 0x25fe, 0x2600, 0x2604, 0x260e, 0x260e, 0x2611, 0x2611, 0x2614, 0x2615, 0x2618, 0x2618, 0x261d, 0x261d, 0x2620, 0x2620, 0x2622, 0x2623, 0x2626, 0x2626, 0x262a, 0x262a, 0x262e, 0x262f, 0x2638, 0x263a, 0x2640, 0x2640, 0x2642, 0x2642, 0x2648, 0x2653, 0x265f, 0x2660, 0x2663, 0x2663, 0x2665, 0x2666, 0x2668, 0x2668, 0x267b, 0x267b, 0x267e, 0x267f, 0x2692, 0x2697, 0x2699, 0x2699, 0x269b, 0x269c, 0x26a0, 0x26a1, 0x26a7, 0x26a7, 0x26aa, 0x26ab, 0x26b0, 0x26b1, 0x26bd, 0x26be, 0x26c4, 0x26c5, 0x26c8, 0x26c8, 0x26ce, 0x26cf, 0x26d1, 0x26d1, 0x26d3, 0x26d4, 0x26e9, 0x26ea, 0x26f0, 0x26f5, 0x26f7, 0x26fa, 0x26fd, 0x26fd, 0x2702, 0x2702, 0x2705, 0x2705, 0x2708, 0x270d, 0x270f, 0x270f, 0x2712, 0x2712, 0x2714, 0x2714, 0x2716, 0x2716, 0x271d, 0x271d, 0x2721, 0x2721, 0x2728, 0x2728, 0x2733, 0x2734, 0x2744, 0x2744, 0x2747, 0x2747, 0x274c, 0x274c, 0x274e, 0x274e, 0x2753, 0x2755, 0x2757, 0x2757, 0x2763, 0x2764, 0x2795, 0x2797, 0x27a1, 0x27a1, 0x27b0, 0x27b0, 0x27bf, 0x27bf, 0x2934, 0x2935, 0x2b05, 0x2b07, 0x2b1b, 0x2b1c, 0x2b50, 0x2b50, 0x2b55, 0x2b55, 0x3030, 0x3030, 0x303d, 0x303d, 0x3297, 0x3297, 0x3299, 0x3299, 0x1f004, 0x1f004, 0x1f0cf, 0x1f0cf, 0x1f170, 0x1f171, 0x1f17e, 0x1f17f, 0x1f18e, 0x1f18e, 0x1f191, 0x1f19a, 0x1f1e6, 0x1f1ff, 0x1f201, 0x1f202, 0x1f21a, 0x1f21a, 0x1f22f, 0x1f22f, 0x1f232, 0x1f23a, 0x1f250, 0x1f251, 0x1f300, 0x1f321, 0x1f324, 0x1f393, 0x1f396, 0x1f397, 0x1f399, 0x1f39b, 0x1f39e, 0x1f3f0, 0x1f3f3, 0x1f3f5, 0x1f3f7, 0x1f4fd, 0x1f4ff, 0x1f53d, 0x1f549, 0x1f54e, 0x1f550, 0x1f567, 0x1f56f, 0x1f570, 0x1f573, 0x1f57a, 0x1f587, 0x1f587, 0x1f58a, 0x1f58d, 0x1f590, 0x1f590, 0x1f595, 0x1f596, 0x1f5a4, 0x1f5a5, 0x1f5a8, 0x1f5a8, 0x1f5b1, 0x1f5b2, 0x1f5bc, 0x1f5bc, 0x1f5c2, 0x1f5c4, 0x1f5d1, 0x1f5d3, 0x1f5dc, 0x1f5de, 0x1f5e1, 0x1f5e1, 0x1f5e3, 0x1f5e3, 0x1f5e8, 0x1f5e8, 0x1f5ef, 0x1f5ef, 0x1f5f3, 0x1f5f3, 0x1f5fa, 0x1f64f, 0x1f680, 0x1f6c5, 0x1f6cb, 0x1f6d2, 0x1f6d5, 0x1f6d7, 0x1f6dc, 0x1f6e5, 0x1f6e9, 0x1f6e9, 0x1f6eb, 0x1f6ec, 0x1f6f0, 0x1f6f0, 0x1f6f3, 0x1f6fc, 0x1f7e0, 0x1f7eb, 0x1f7f0, 0x1f7f0, 0x1f90c, 0x1f93a, 0x1f93c, 0x1f945, 0x1f947, 0x1f9ff, 0x1fa70, 0x1fa7c, 0x1fa80, 0x1fa88, 0x1fa90, 0x1fabd, 0x1fabf, 0x1fac5, 0x1face, 0x1fadb, 0x1fae0, 0x1fae8, 0x1faf0, 0x1faf8 };
	const uint32_t pictographs [ ] = { 0xa9, 0xa9, 0xae, 0xae, 0x203c, 0x203c, 0x2049, 0x2049, 0x2122, 0x2122, 0x2139, 0x2139, 0x2194, 0x2199, 0x21a9, 0x21aa, 0x231a, 0x231b, 0x2328, 0x2328, 0x2388, 0x2388, 0x23cf, 0x23cf, 0x23e9, 0x23f3, 0x23f8, 0x23fa, 0x24c2, 0x24c2, 0x25aa, 0x25ab, 0x25b6, 0x25b6, 0x25c0, 0x25c0, 0x25fb, 0x25fe, 0x2600, 0x2605, 0x2607, 0x2612, 0x2614, 0x2685, 0x2690, 0x2705, 0x2708, 0x2712, 0x2714, 0x2714, 0x2716, 0x2716, 0x271d, 0x271d, 0x2721, 0x2721, 0x2728, 0x2728, 0x2733, 0x2734, 0x2744, 0x2744, 0x2747, 0x2747, 0x274c, 0x274c, 0x274e, 0x274e, 0x2753, 0x2755, 0x2757, 0x2757, 0x2763, 0x2767, 0x2795, 0x2797, 0x27a1, 0x27a1, 0x27b0, 0x27b0, 0x27bf, 0x27bf, 0x2934, 0x2935, 0x2b05, 0x2b07, 0x2b1b, 0x2b1c, 0x2b50, 0x2b50, 0x2b55, 0x2b55, 0x3030, 0x3030, 0x303d, 0x303d, 0x3297, 0x3297, 0x3299, 0x3299, 0x1f000, 0x1f0ff, 0x1f10d, 0x1f10f, 0x1f12f, 0x1f12f, 0x1f16c, 0x1f171, 0x1f17e, 0x1f17f, 0x1f18e, 0x1f18e, 0x1f191, 0x1f19a, 0x1f1ad, 0x1f1e5, 0x1f201, 0x1f20f, 0x1f21a, 0x1f21a, 0x1f22f, 0x1f22f, 0x1f232, 0x1f23a, 0x1f23c, 0x1f23f, 0x1f249, 0x1f3fa, 0x1f400, 0x1f53d, 0x1f546, 0x1f64f, 0x1f680, 0x1f6ff, 0x1f774, 0x1f77f, 0x1f7d5, 0x1f7ff, 0x1f80c, 0x1f80f, 0x1f848, 0x1f84f, 0x1f85a, 0x1f85f, 0x1f888, 0x1f88f, 0x1f8ae, 0x1f8ff, 0x1f90c, 0x1f93a, 0x1f93c, 0x1f945, 0x1f947, 0x1faff, 0x1fc00, 0x1fffd };
	const char* scripts [ 15 ] = { "Latin", "Greek", "Cyrillic", "Armenian", "Hebrew", "Arabic", "Devanagari", "Thai", "Georgian", "Hangul", "Hiragana", "Katakana", "Han", "Latn", "Grek" };
	const uint32_t latin_script [ ] = { 0x41, 0x5a, 0x61, 0x7a, 0xaa, 0xaa, 0xba, 0xba, 0xc0, 0xd6, 0xd8, 0xf6, 0xf8, 0x2b8, 0x2e0, 0x2e4, 0x1d00, 0x1d25, 0x1d2c, 0x1d5c, 0x1d62, 0x1d65, 0x1d6b, 0x1d77, 0x1d79, 0x1dbe, 0x1e00, 0x1eff, 0x2071, 0x2071, 0x207f, 0x207f, 0x2090, 0x209c, 0x212a, 0x212b, 0x2132, 0x2132, 0x214e, 0x214e, 0x2160, 0x2188, 0x2c60, 0x2c7f, 0xa722, 0xa787, 0xa78b, 0xa7ca, 0xa7f2, 0xa7ff, 0xab30, 0xab5a, 0xab5c, 0xab64, 0xfb00, 0xfb06, 0xff21, 0xff3a, 0xff41, 0xff5a };
	const uint32_t greek_script [ ] = { 0x370, 0x373, 0x375, 0x377, 0x37a, 0x37d, 0x37f, 0x37f, 0x384, 0x384, 0x386, 0x386, 0x388, 0x38a, 0x38c, 0x38c, 0x38e, 0x3a1, 0x3a3, 0x3e1, 0x3f0, 0x3ff, 0x1d26, 0x1d2a, 0x1f00, 0x1ffe, 0x2126, 0x2126, 0xab65, 0xab65, 0x10140, 0x1018e };
	const uint32_t cyrillic_script [ ] = { 0x400, 0x484, 0x487, 0x52f, 0x1c80, 0x1c88, 0x1d2b, 0x1d2b, 0x1d78, 0x1d78, 0x2de0, 0x2dff, 0xa640, 0xa69f, 0xfe2e, 0xfe2f };
	const uint32_t armenian_script [ ] = { 0x531, 0x556, 0x559, 0x58a, 0x58d, 0x58f, 0xfb13, 0xfb17 };
	const uint32_t hebrew_script [ ] = { 0x591, 0x5c7, 0x5d0, 0x5ea, 0x5ef, 0x5f4, 0xfb1d, 0xfb4f };
	const uint32_t arabic_script [ ] = { 0x600, 0x604, 0x606, 0x60b, 0x60d, 0x61a, 0x61c, 0x61e, 0x620, 0x63f, 0x641, 0x64a, 0x656, 0x66f, 0x671, 0x6dc, 0x6de, 0x6ff, 0x750, 0x77f, 0x8a0, 0x8ff, 0xfb50, 0xfdff, 0xfe70, 0xfefc };
	const uint32_t devanagari_script [ ] = { 0x900, 0x950, 0x955, 0x963, 0x966, 0x97f, 0xa8e0, 0xa8ff };
	const uint32_t thai_script [ ] = { 0xe01, 0xe3a, 0xe40, 0xe5b };
	const uint32_t georgian_script [ ] = { 0x10a0, 0x10c5, 0x10c7, 0x10c7, 0x10cd, 0x10cd, 0x10d0, 0x10fa, 0x10fc, 0x10ff, 0x1c90, 0x1cba, 0x1cbd, 0x1cbf, 0x2d00, 0x2d25 };
	const uint32_t hangul_script [ ] = { 0x1100, 0x11ff, 0x302e, 0x302f, 0x3131, 0x318e, 0x3200, 0x321e, 0x3260, 0x327e, 0xa960, 0xa97c, 0xac00, 0xd7a3, 0xd7b0, 0xd7c6, 0xd7cb, 0xd7fb, 0xffa0, 0xffbe, 0xffc2, 0xffdc };
	const uint32_t hiragana_script [ ] = { 0x3041, 0x3096, 0x309d, 0x309f, 0x1b001, 0x1b11f, 0x1f200, 0x1f200 };
	const uint32_t katakana_script [ ] = { 0x30a1, 0x30fa, 0x30fd, 0x30ff, 0x31f0, 0x31ff, 0x32d0, 0x32fe, 0x3300, 0x3357, 0xff66, 0xff6f, 0xff71, 0xff9d, 0x1b000, 0x1b000 };
	const uint32_t han_script [ ] = { 0x2e80, 0x2e99, 0x2e9b, 0x2ef3, 0x2f00, 0x2fd5, 0x3005, 0x3005, 0x3007, 0x3007, 0x3021, 0x3029, 0x3038, 0x303b, 0x3400, 0x4dbf, 0x4e00, 0x9fff, 0xf900, 0xfa6d, 0xfa70, 0xfad9, 0x20000, 0x2a6df, 0x2a700, 0x2ebe0, 0x2f800, 0x2fa1d, 0x30000, 0x3134a };

	if ( script || equal ( value, "Latin" ) || equal ( value, "Greek" ) || equal ( value, "Cyrillic" ) || equal ( value, "Han" ) ) {
		const uint32_t* tables [ 15 ] = { latin_script, greek_script, cyrillic_script, armenian_script, hebrew_script, arabic_script, devanagari_script, thai_script, georgian_script, hangul_script, hiragana_script, katakana_script, han_script, latin_script, greek_script };
		const int32_t sizes [ 15 ] = { sizeof ( latin_script ) / 4, sizeof ( greek_script ) / 4, sizeof ( cyrillic_script ) / 4, sizeof ( armenian_script ) / 4, sizeof ( hebrew_script ) / 4, sizeof ( arabic_script ) / 4, sizeof ( devanagari_script ) / 4, sizeof ( thai_script ) / 4, sizeof ( georgian_script ) / 4, sizeof ( hangul_script ) / 4, sizeof ( hiragana_script ) / 4, sizeof ( katakana_script ) / 4, sizeof ( han_script ) / 4, sizeof ( latin_script ) / 4, sizeof ( greek_script ) / 4 };
		const char* short_names [ 15 ] = { "Latn", "Grek", "Cyrl", "Armn", "Hebr", "Arab", "Deva", "Thai", "Geor", "Hang", "Hira", "Kana", "Hani", "Latn", "Grek" };

		for ( int32_t i = 0; i < 15; i++ ) {
			if ( equal ( value, scripts [ i ] ) || equal ( value, short_names [ i ] ) ) {
				unicode_add ( out, tables [ i ], sizes [ i ] );

				return true;
			}
		}

		return false;
	}

	uint32_t mask = unicode_category_mask ( value );

	if ( mask ) {
		unicode_category_ranges ( mask, out );

		return true;
	}

	if ( equal ( value, "Alphabetic" ) || equal ( value, "Alpha" ) ) {
		unicode_category_ranges ( unicode_category_mask ( "L" ) | unicode_category_mask ( "Nl" ), out );

		return true;
	}

	if ( equal ( value, "Uppercase" ) || equal ( value, "Upper" ) ) {
		unicode_add ( out, unicode_uppercase_ranges, unicode_uppercase_size );

		return true;
	}

	if ( equal ( value, "Lowercase" ) || equal ( value, "Lower" ) ) {
		unicode_add ( out, unicode_lowercase_ranges, unicode_lowercase_size );

		return true;
	}

	if ( equal ( value, "White_Space" ) || equal ( value, "space" ) ) {
		unicode_add ( out, white, sizeof ( white ) / 4 );

		return true;
	}

	if ( equal ( value, "Emoji" ) || equal ( value, "Emoji_Presentation" ) || equal ( value, "EPres" ) ) {
		bool shown = !equal ( value, "Emoji" );

		for ( int32_t i = 0; i + 1 < static_cast < int32_t > ( sizeof ( emoji ) / 4 ); i += 2 ) {
			if ( shown && emoji [ i ] < 0x231a )
				continue;

			out.push ( emoji [ i ] );
			out.push ( emoji [ i + 1 ] );
		}

		return true;
	}

	if ( equal ( value, "Extended_Pictographic" ) || equal ( value, "ExtPict" ) ) {
		unicode_add ( out, pictographs, sizeof ( pictographs ) / 4 );

		return true;
	}

	if ( equal ( value, "ASCII" ) || equal ( value, "Any" ) ) {
		out.push ( 0 );
		out.push ( equal ( value, "ASCII" ) ? 0x7f : 0x10ffff );

		return true;
	}

	if ( equal ( value, "ASCII_Hex_Digit" ) || equal ( value, "AHex" ) || equal ( value, "Hex_Digit" ) ) {
		const uint32_t hex [ 6 ] = { 0x30, 0x39, 0x41, 0x46, 0x61, 0x66 };

		unicode_add ( out, hex, 6 );

		return true;
	}

	return false;
}