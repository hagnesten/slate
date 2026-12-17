#include "base/unicode_data/unicode_data.h"
#include "base/unicode/unicode.h"
#include "base/unicode_names/unicode_names.h"

int32_t base::unicode_run_index ( const uint32_t* starts, int32_t count, uint32_t code ) {
	int32_t low = 0;
	int32_t high = count - 1;

	while ( low < high ) {
		int32_t middle = ( low + high + 1 ) / 2;

		if ( starts [ middle ] <= code )
			low = middle;
		else
			high = middle - 1;
	}

	return low;
}

int32_t base::unicode_change_find ( const unicode_change* table, int32_t count, uint32_t code ) {
	int32_t low = 0;
	int32_t high = count - 1;

	while ( low <= high ) {
		int32_t middle = ( low + high ) / 2;

		if ( table [ middle ].code == code )
			return middle;

		if ( table [ middle ].code < code )
			low = middle + 1;
		else
			high = middle - 1;
	}

	return -1;
}

bool base::unicode_old_missing ( uint32_t code ) {
	return unicode_set_has ( unicode_old_gone, unicode_old_gone_size, code );
}

const char* base::unicode_bidirectional ( uint32_t code, bool old ) {
	if ( code > 0x10ffff )
		return "";

	if ( old ) {
		if ( unicode_old_missing ( code ) )
			return "";

		int32_t changed = unicode_change_find ( unicode_old_bidis, unicode_old_bidi_count, code );

		if ( changed >= 0 )
			return unicode_bidi_classes [ unicode_old_bidis [ changed ].value ];
	}

	return unicode_bidi_classes [ unicode_bidi_kinds [ unicode_run_index ( unicode_bidi_starts, unicode_bidi_runs, code ) ] ];
}

const char* base::unicode_east_asian_width ( uint32_t code, bool old ) {
	if ( code > 0x10ffff )
		return "N";

	if ( old ) {
		if ( unicode_old_missing ( code ) )
			return "N";

		int32_t changed = unicode_change_find ( unicode_old_widths, unicode_old_width_count, code );

		if ( changed >= 0 )
			return unicode_width_classes [ unicode_old_widths [ changed ].value ];
	}

	return unicode_width_classes [ unicode_width_kinds [ unicode_run_index ( unicode_width_starts, unicode_width_runs, code ) ] ];
}

int32_t base::unicode_combining ( uint32_t code ) {
	if ( code > 0x10ffff )
		return 0;

	return unicode_mark_kinds [ unicode_run_index ( unicode_mark_starts, unicode_mark_runs, code ) ];
}

bool base::unicode_mirrored ( uint32_t code, bool old ) {
	if ( old ) {
		int32_t changed = unicode_change_find ( unicode_old_mirrors, unicode_old_mirrored_count, code );

		if ( changed >= 0 )
			return unicode_old_mirrors [ changed ].value != 0;
	}

	return unicode_set_has ( unicode_mirrored_ranges, unicode_mirrored_size, code );
}

int32_t base::unicode_decomposition_find ( uint32_t code ) {
	int32_t low = 0;
	int32_t high = unicode_decomposition_count - 1;

	while ( low <= high ) {
		int32_t middle = ( low + high ) / 2;

		if ( unicode_decompositions [ middle ].code == code )
			return middle;

		if ( unicode_decompositions [ middle ].code < code )
			low = middle + 1;
		else
			high = middle - 1;
	}

	return -1;
}

void base::unicode_decomposition_text ( uint32_t code, writer& out ) {
	if ( code >= 0xac00 && code <= 0xd7a3 ) {
		uint32_t index = code - 0xac00;

		unicode_name_hex ( 0x1100 + index / 588, 4, out );
		out.letter ( ' ' );
		unicode_name_hex ( 0x1161 + ( index % 588 ) / 28, 4, out );

		if ( index % 28 != 0 ) {
			out.letter ( ' ' );
			unicode_name_hex ( 0x11a7 + index % 28, 4, out );
		}

		return;
	}

	int32_t found = unicode_decomposition_find ( code );

	if ( found < 0 )
		return;

	const unicode_decomposition& entry = unicode_decompositions [ found ];

	if ( entry.tag != 0 )
		out.add ( unicode_decomposition_tags [ entry.tag ] ).letter ( ' ' );

	for ( int32_t i = 0; i < entry.count; i++ ) {
		uint32_t part = unicode_decomposition_pool [ entry.offset + i ];

		if ( i > 0 )
			out.letter ( ' ' );

		unicode_name_hex ( part, 4, out );
	}
}

void base::unicode_decompose ( uint32_t code, bool compat, bool old, list < uint32_t >& out ) {
	if ( code >= 0xac00 && code <= 0xd7a3 ) {
		uint32_t index = code - 0xac00;

		out.push ( 0x1100 + index / 588 );
		out.push ( 0x1161 + ( index % 588 ) / 28 );

		if ( index % 28 != 0 )
			out.push ( 0x11a7 + index % 28 );

		return;
	}

	if ( old ) {
		int32_t fixed = unicode_change_find ( unicode_old_fixes, unicode_old_fix_count, code );

		if ( fixed >= 0 ) {
			out.push ( static_cast < uint32_t > ( unicode_old_fixes [ fixed ].value ) );

			return;
		}

		if ( unicode_old_missing ( code ) ) {
			out.push ( code );

			return;
		}
	}

	int32_t found = unicode_decomposition_find ( code );

	if ( found < 0 || ( unicode_decompositions [ found ].tag != 0 && !compat ) ) {
		out.push ( code );

		return;
	}

	const unicode_decomposition& entry = unicode_decompositions [ found ];

	for ( int32_t i = 0; i < entry.count; i++ )
		unicode_decompose ( unicode_decomposition_pool [ entry.offset + i ], compat, old, out );
}

uint32_t base::unicode_compose ( uint32_t first, uint32_t second ) {
	if ( first >= 0x1100 && first < 0x1113 && second >= 0x1161 && second < 0x1176 )
		return 0xac00 + ( ( first - 0x1100 ) * 21 + ( second - 0x1161 ) ) * 28;

	if ( first >= 0xac00 && first <= 0xd7a3 && ( first - 0xac00 ) % 28 == 0 && second > 0x11a7 && second < 0x11c3 )
		return first + ( second - 0x11a7 );

	int32_t low = 0;
	int32_t high = unicode_composite_count - 1;

	while ( low <= high ) {
		int32_t middle = ( low + high ) / 2;
		const unicode_composite& entry = unicode_composites [ middle ];

		if ( entry.first == first && entry.second == second )
			return entry.made;

		if ( entry.first < first || ( entry.first == first && entry.second < second ) )
			low = middle + 1;
		else
			high = middle - 1;
	}

	return 0;
}

void base::unicode_normalize_codes ( const list < uint32_t >& codes, bool compose, bool compat, bool old, list < uint32_t >& out ) {
	for ( uint32_t code : codes )
		unicode_decompose ( code, compat, old, out );

	for ( int32_t i = 1; i < out.count ( ); i++ ) {
		for ( int32_t k = i; k > 0; k-- ) {
			int32_t now = unicode_combining ( out [ k ] );
			int32_t before = unicode_combining ( out [ k - 1 ] );

			if ( now == 0 || before <= now )
				break;

			uint32_t held = out [ k ];

			out [ k ] = out [ k - 1 ];
			out [ k - 1 ] = held;
		}
	}

	if ( !compose || out.count ( ) < 2 )
		return;

	int32_t starter = 0;
	uint32_t starter_code = out [ 0 ];
	int32_t last = unicode_combining ( starter_code );
	int32_t kept = 1;

	if ( last != 0 )
		last = 256;

	for ( int32_t i = 1; i < out.count ( ); i++ ) {
		uint32_t code = out [ i ];
		int32_t order = unicode_combining ( code );
		uint32_t joined = unicode_compose ( starter_code, code );

		if ( joined != 0 && ( last < order || last == 0 ) ) {
			out [ starter ] = joined;
			starter_code = joined;

			continue;
		}

		if ( order == 0 ) {
			starter = kept;
			starter_code = code;
		}

		last = order;
		out [ kept++ ] = code;
	}

	while ( out.count ( ) > kept )
		out.pop ( );
}

bool base::unicode_numeric_value ( uint32_t code, bool old, double& out ) {
	const unicode_numeric* table = unicode_numerics;
	int32_t count = unicode_numeric_count;

	if ( old ) {
		if ( unicode_old_missing ( code ) )
			return false;

		for ( const unicode_numeric& changed : unicode_old_numerics ) {
			if ( changed.code == code ) {
				out = changed.value;

				return changed.present;
			}
		}
	}

	int32_t low = 0;
	int32_t high = count - 1;

	while ( low <= high ) {
		int32_t middle = ( low + high ) / 2;

		if ( table [ middle ].code == code ) {
			out = table [ middle ].value;

			return true;
		}

		if ( table [ middle ].code < code )
			low = middle + 1;
		else
			high = middle - 1;
	}

	return false;
}

int32_t base::unicode_decimal_value ( uint32_t code, bool old ) {
	if ( old ) {
		if ( unicode_old_missing ( code ) )
			return -1;

		int32_t changed = unicode_change_find ( unicode_old_decimals, unicode_old_decimal_count, code );

		if ( changed >= 0 )
			return unicode_old_decimals [ changed ].value;
	}

	return unicode_decimal ( code );
}

int32_t base::unicode_digit_value ( uint32_t code ) {
	int32_t made = unicode_decimal ( code );

	if ( made >= 0 )
		return made;

	int32_t low = 0;
	int32_t high = unicode_digit_count - 1;

	while ( low <= high ) {
		int32_t middle = ( low + high ) / 2;

		if ( unicode_digits [ middle ].code == code )
			return unicode_digits [ middle ].value;

		if ( unicode_digits [ middle ].code < code )
			low = middle + 1;
		else
			high = middle - 1;
	}

	return -1;
}