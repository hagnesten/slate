#include "comp/bezier/bezier.h"
#include "base/strings/strings.h"

int32_t comp::bezier_count ( const bezier& from ) {
	return from.values.count ( ) / 6;
}

bool comp::bezier_parse ( const char* text, bezier& out ) {
	out.values.clear ( );

	while ( text && *text ) {
		float parts [ 6 ] = { };
		int32_t count = 0;

		while ( *text == ' ' || *text == ';' || *text == '\t' )
			text++;

		if ( !*text )
			break;

		while ( count < 6 ) {
			char digits [ 48 ];
			int32_t n = 0;
			double number = 0.0;

			while ( *text && *text != ',' && *text != ' ' && *text != ';' && n < 47 )
				digits [ n++ ] = *text++;

			digits [ n ] = 0;

			if ( !base::parse_number ( digits, number ) )
				return false;

			parts [ count++ ] = static_cast < float > ( number );

			if ( *text != ',' )
				break;

			text++;
		}

		if ( count != 2 && count != 6 )
			return false;

		for ( int32_t i = 0; i < 6; i++ )
			out.values.push ( parts [ i ] );
	}

	return bezier_count ( out ) >= 2;
}

void comp::bezier_outline ( const bezier& from, draw::outline& out ) {
	int32_t count = bezier_count ( from );
	const float* v = from.values.data ( );

	if ( count < 2 )
		return;

	draw::outline_point ( out, v [ 0 ], v [ 1 ] );

	for ( int32_t i = 1; i <= count; i++ ) {
		const float* a = v + ( i - 1 ) * 6;
		const float* b = v + ( i % count ) * 6;

		if ( i == count && !from.closed )
			break;

		if ( a [ 4 ] == 0.0f && a [ 5 ] == 0.0f && b [ 2 ] == 0.0f && b [ 3 ] == 0.0f ) {
			if ( i < count )
				draw::outline_point ( out, b [ 0 ], b [ 1 ] );
		} else {
			draw::outline_cubic ( out, a [ 0 ] + a [ 4 ], a [ 1 ] + a [ 5 ], b [ 0 ] + b [ 2 ], b [ 1 ] + b [ 3 ], b [ 0 ], b [ 1 ] );
		}
	}

	draw::outline_end ( out, !from.closed );
}

void comp::bezier_write ( const bezier& from, base::json& out ) {
	base::json_put ( out, "closed", from.closed );

	base::json& values = base::json_set ( out, "values" );

	values.kind = base::json_kind::ARRAY;

	for ( float each : from.values ) {
		base::json& part = base::json_add ( values );

		part.kind = base::json_kind::NUMBER;
		part.number = each;
	}
}

void comp::bezier_read ( const base::json& from, bezier& out ) {
	const base::json* values = base::json_find ( from, "values" );

	out.values.clear ( );
	out.closed = base::json_flag ( from, "closed", true );

	for ( int32_t i = 0; values && i + 5 < values->items.count ( ); i += 6 )
		for ( int32_t k = 0; k < 6; k++ )
			out.values.push ( static_cast < float > ( values->items [ i + k ].number ) );
}