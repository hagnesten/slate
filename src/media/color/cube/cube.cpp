#include "media/color/cube/cube.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool media::cube_is ( const uint8_t* data, int64_t size ) {
	const char* word = "LUT_3D_SIZE";

	for ( int64_t i = 0; i + 11 <= size && i < 65536; i++ ) {
		bool same = true;

		for ( int32_t k = 0; k < 11 && same; k++ )
			same = data [ i + k ] == static_cast < uint8_t > ( word [ k ] );

		if ( same )
			return true;
	}

	return false;
}

bool media::cube_number ( const char* text, int32_t& at, int32_t size, float& out ) {
	double whole = 0.0;
	double scale = 1.0;
	bool negative = false;
	bool any = false;
	int32_t power = 0;

	while ( at < size && ( text [ at ] == ' ' || text [ at ] == '\t' ) )
		at++;

	if ( at < size && ( text [ at ] == '-' || text [ at ] == '+' ) )
		negative = text [ at++ ] == '-';

	for ( ; at < size && text [ at ] >= '0' && text [ at ] <= '9'; at++ ) {
		whole = whole * 10.0 + static_cast < double > ( text [ at ] - '0' );
		any = true;
	}

	if ( at < size && text [ at ] == '.' )
		for ( at++; at < size && text [ at ] >= '0' && text [ at ] <= '9'; at++ ) {
			scale *= 0.1;
			whole += static_cast < double > ( text [ at ] - '0' ) * scale;
			any = true;
		}

	if ( any && at < size && ( text [ at ] == 'e' || text [ at ] == 'E' ) ) {
		bool down = false;

		at++;

		if ( at < size && ( text [ at ] == '-' || text [ at ] == '+' ) )
			down = text [ at++ ] == '-';

		for ( ; at < size && text [ at ] >= '0' && text [ at ] <= '9'; at++ )
			power = power * 10 + ( text [ at ] - '0' );

		for ( int32_t i = 0; i < power && i < 40; i++ )
			whole = down ? whole * 0.1 : whole * 10.0;
	}

	out = static_cast < float > ( negative ? -whole : whole );

	return any;
}

bool media::cube_read ( const uint8_t* data, int64_t size, lut& out ) {
	const char* text = reinterpret_cast < const char* > ( data );
	int32_t length = static_cast < int32_t > ( base::least < int64_t > ( size, 0x7FFFFFF0 ) );
	int32_t filled = 0;

	out = lut ( );
	out.rgb.clear ( );

	for ( int32_t at = 0; at < length; ) {
		int32_t end = at;

		while ( end < length && text [ end ] != '\n' && text [ end ] != '\r' )
			end++;

		while ( at < end && ( text [ at ] == ' ' || text [ at ] == '\t' ) )
			at++;

		if ( at < end && text [ at ] != '#' ) {
			float first = 0.0f;
			float values [ 3 ] = { };
			int32_t from = at;

			if ( end - at > 11 && base::starts ( text + at, "LUT_3D_SIZE" ) ) {
				from = at + 11;

				if ( !cube_number ( text, from, end, first ) || first < 2.0f || first > 256.0f )
					return false;

				out.size = static_cast < int32_t > ( first );
				out.rgb.resize ( out.size * out.size * out.size * 3 );
			} else if ( end - at > 10 && ( base::starts ( text + at, "DOMAIN_MIN" ) || base::starts ( text + at, "DOMAIN_MAX" ) ) ) {
				bool top = text [ at + 8 ] == 'A';

				from = at + 10;

				for ( int32_t c = 0; c < 3; c++ )
					if ( cube_number ( text, from, end, first ) )
						( top ? out.high : out.low ) [ c ] = first;
			} else if ( base::starts ( text + at, "LUT_1D_SIZE" ) ) {
				return false;
			} else if ( ( text [ at ] >= '0' && text [ at ] <= '9' ) || text [ at ] == '-' || text [ at ] == '.' || text [ at ] == '+' ) {
				if ( out.size < 2 || !cube_number ( text, from, end, values [ 0 ] ) || !cube_number ( text, from, end, values [ 1 ] ) || !cube_number ( text, from, end, values [ 2 ] ) || filled + 3 > out.rgb.count ( ) )
					return false;

				for ( int32_t c = 0; c < 3; c++ )
					out.rgb [ filled++ ] = values [ c ];
			}
		}

		at = end + 1;
	}

	return out.size >= 2 && filled == out.rgb.count ( );
}

void media::cube_write ( const lut& from, const char* title, base::writer& out ) {
	out.add ( "TITLE \"" ).add ( title ).add ( "\"\nLUT_3D_SIZE " ).number ( from.size ).add ( "\n" );

	for ( int32_t i = 0; i + 2 < from.rgb.count ( ); i += 3 )
		out.fixed ( from.rgb [ i ], 6 ).add ( " " ).fixed ( from.rgb [ i + 1 ], 6 ).add ( " " ).fixed ( from.rgb [ i + 2 ], 6 ).add ( "\n" );
}

void media::lut_identity ( lut& out, int32_t size ) {
	out = lut ( );
	out.size = size;
	out.rgb.clear ( );
	out.rgb.resize ( size * size * size * 3 );

	for ( int32_t b = 0; b < size; b++ )
		for ( int32_t g = 0; g < size; g++ )
			for ( int32_t r = 0; r < size; r++ ) {
				float* cell = out.rgb.data ( ) + ( ( b * size + g ) * size + r ) * 3;

				cell [ 0 ] = static_cast < float > ( r ) / static_cast < float > ( size - 1 );
				cell [ 1 ] = static_cast < float > ( g ) / static_cast < float > ( size - 1 );
				cell [ 2 ] = static_cast < float > ( b ) / static_cast < float > ( size - 1 );
			}
}

void media::lut_sample ( const lut& from, const float* rgb, float* out ) {
	int32_t low [ 3 ];
	float part [ 3 ];

	if ( from.size < 2 || from.rgb.count ( ) < from.size * from.size * from.size * 3 ) {
		out [ 0 ] = rgb [ 0 ];
		out [ 1 ] = rgb [ 1 ];
		out [ 2 ] = rgb [ 2 ];

		return;
	}

	for ( int32_t c = 0; c < 3; c++ ) {
		float span = from.high [ c ] - from.low [ c ];
		float place = base::clamp ( span != 0.0f ? ( rgb [ c ] - from.low [ c ] ) / span : 0.0f, 0.0f, 1.0f ) * static_cast < float > ( from.size - 1 );

		low [ c ] = base::least ( static_cast < int32_t > ( place ), from.size - 2 );
		part [ c ] = place - static_cast < float > ( low [ c ] );
	}

	for ( int32_t c = 0; c < 3; c++ ) {
		float corner [ 8 ];

		for ( int32_t k = 0; k < 8; k++ )
			corner [ k ] = from.rgb [ ( ( ( low [ 2 ] + ( k >> 2 ) ) * from.size + low [ 1 ] + ( ( k >> 1 ) & 1 ) ) * from.size + low [ 0 ] + ( k & 1 ) ) * 3 + c ];

		float near_low = base::mix ( base::mix ( corner [ 0 ], corner [ 1 ], part [ 0 ] ), base::mix ( corner [ 2 ], corner [ 3 ], part [ 0 ] ), part [ 1 ] );
		float far_low = base::mix ( base::mix ( corner [ 4 ], corner [ 5 ], part [ 0 ] ), base::mix ( corner [ 6 ], corner [ 7 ], part [ 0 ] ), part [ 1 ] );

		out [ c ] = base::mix ( near_low, far_low, part [ 2 ] );
	}
}