#include "script/py_unicodedata/py_unicodedata.h"
#include "base/strings/strings.h"
#include "base/unicode/unicode.h"
#include "base/unicode_data/unicode_data.h"
#include "base/unicode_names/unicode_names.h"

script::value script::py_unicodedata_text ( machine& m, const base::list < uint32_t >& codes ) {
	base::writer made;

	for ( uint32_t code : codes ) {
		char bytes [ 4 ];

		made.add ( bytes, base::put_code ( code, bytes ) );
	}

	return make_text ( *m.memory, made.get ( ), made.size ( ) );
}

bool script::py_unicodedata_call ( machine& m, py_args& given, value& out ) {
	if ( given.count < 3 || given.items [ 0 ].type != kind::INT || given.items [ 2 ].type != kind::TEXT )
		return vm_raise ( m, "TypeError", "unicodedata needs an operation and text" );

	int64_t operation = given.items [ 0 ].whole;
	bool old = truthy ( given.items [ 1 ] );
	const char* text = given.items [ 2 ].ref->text.get ( );
	int32_t size = given.items [ 2 ].ref->text.size;
	uint32_t code = 0;

	if ( size > 0 )
		base::next_code ( text, code );

	bool gone = old && base::unicode_old_missing ( code );

	switch ( operation ) {
		case 0: {
			base::writer name;

			if ( gone || !base::unicode_name ( code, name ) )
				out = make_none ( );
			else
				out = make_text ( *m.memory, name.get ( ), name.size ( ) );

			return true;
		}
		case 1: {
			uint32_t codes [ base::unicode_name_sequence_longest ];
			int32_t count = base::unicode_lookup ( text, size, !old, !old, codes );
			base::list < uint32_t > found;

			for ( int32_t i = 0; i < count; i++ )
				found.push ( codes [ i ] );

			if ( count == 0 )
				out = make_none ( );
			else
				out = py_unicodedata_text ( m, found );

			return true;
		}
		case 2: {
			int32_t category = base::unicode_category ( code );

			if ( gone ) {
				category = 0;
			} else if ( old ) {
				int32_t changed = base::unicode_change_find ( base::unicode_old_categories, base::unicode_old_category_count, code );

				if ( changed >= 0 )
					category = base::unicode_old_categories [ changed ].value;
			}

			out = make_text ( *m.memory, base::unicode_category_names [ category ] );

			return true;
		}
		case 3:
			out = make_text ( *m.memory, base::unicode_bidirectional ( code, old ) );
			return true;
		case 4:
			out = make_int ( gone ? 0 : base::unicode_combining ( code ) );
			return true;
		case 5:
			out = make_text ( *m.memory, base::unicode_east_asian_width ( code, old ) );
			return true;
		case 6:
			out = make_int ( !gone && base::unicode_mirrored ( code, old ) ? 1 : 0 );
			return true;
		case 7: {
			base::writer parts;

			if ( !gone )
				base::unicode_decomposition_text ( code, parts );

			out = make_text ( *m.memory, parts.get ( ), parts.size ( ) );

			return true;
		}
		case 8: {
			int32_t digit = base::unicode_decimal_value ( code, old );

			out = digit < 0 ? make_none ( ) : make_int ( digit );

			return true;
		}
		case 9: {
			int32_t digit = base::unicode_digit_value ( code );

			out = digit < 0 ? make_none ( ) : make_int ( digit );

			return true;
		}
		case 10: {
			double number = 0;

			out = base::unicode_numeric_value ( code, old, number ) ? make_real ( number ) : make_none ( );

			return true;
		}
		case 11: {
			if ( given.count < 4 || given.items [ 3 ].type != kind::INT )
				return vm_raise ( m, "TypeError", "normalize needs a form" );

			int64_t form = given.items [ 3 ].whole;
			base::list < uint32_t > codes;
			base::list < uint32_t > made;

			for ( int32_t at = 0; at < size; ) {
				uint32_t one = 0;
				int32_t used = base::next_code ( text + at, one );

				at += used > 0 ? used : 1;
				codes.push ( one );
			}

			base::unicode_normalize_codes ( codes, form == 0 || form == 2, form >= 2, old, made );
			out = py_unicodedata_text ( m, made );

			return true;
		}
	}

	return vm_raise ( m, "ValueError", "unknown unicodedata operation" );
}