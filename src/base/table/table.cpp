#include "base/table/table.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"

void base::table_parse ( const char* data, int32_t size, table& out ) {
	writer cell;
	table_row row;
	bool quoted = false;
	bool any = false;

	out.rows.clear ( );

	for ( int32_t i = 0; i <= size; i++ ) {
		char c = i < size ? data [ i ] : '\n';

		if ( quoted ) {
			if ( c == '"' && i + 1 < size && data [ i + 1 ] == '"' ) {
				cell.letter ( '"' );
				i++;
			}
			else if ( c == '"' )
				quoted = false;
			else
				cell.letter ( c );

			continue;
		}

		if ( c == '"' ) {
			quoted = true;
			any = true;
		}
		else if ( c == ',' || c == ';' || c == '\t' || c == '\n' ) {
			row.cells.push ( text ( cell.size ( ) ? cell.get ( ) : "", cell.size ( ) ) );
			cell.clear ( );

			if ( c == '\n' ) {
				bool empty = !any && row.cells.count ( ) == 1 && row.cells [ 0 ].size == 0;

				if ( !empty )
					out.rows.push ( row );

				row.cells.clear ( );
				any = false;
			}
		}
		else if ( c != '\r' ) {
			cell.letter ( c );

			if ( c != ' ' )
				any = true;
		}
	}
}

int32_t base::table_column ( const table& from, const char* name ) {
	double number = 0.0;

	if ( from.rows.empty ( ) || !name || !name [ 0 ] )
		return -1;

	for ( int32_t i = 0; i < from.rows [ 0 ].cells.count ( ); i++ )
		if ( equal_loose ( skip_blank ( from.rows [ 0 ].cells [ i ].get ( ) ), name ) )
			return i;

	if ( parse_number ( name, number ) && number >= 1.0 && number <= static_cast < double > ( from.rows [ 0 ].cells.count ( ) ) )
		return static_cast < int32_t > ( number ) - 1;

	return -1;
}