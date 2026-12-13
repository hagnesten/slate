#include "base/middle/middle.h"

float base::middle_of ( list < float >& values ) {
	int32_t count = values.count ( );
	int32_t want = count / 2;
	int32_t low = 0;
	int32_t high = count - 1;

	while ( low < high ) {
		float pivot = values [ ( low + high ) / 2 ];
		int32_t i = low;
		int32_t j = high;

		while ( i <= j ) {
			while ( values [ i ] < pivot )
				i++;

			while ( values [ j ] > pivot )
				j--;

			if ( i <= j ) {
				float held = values [ i ];

				values [ i ] = values [ j ];
				values [ j ] = held;
				i++;
				j--;
			}
		}

		if ( want <= j )
			high = j;
		else if ( want >= i )
			low = i;
		else
			break;
	}

	return count > 0 ? values [ want ] : 0.0f;
}