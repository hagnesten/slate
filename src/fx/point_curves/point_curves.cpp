#include "fx/point_curves/point_curves.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

int32_t fx::curve_knots ( const float* pairs, curve_knot* out ) {
	int32_t count = 0;
	bool low = false;
	bool high = false;

	for ( int32_t i = 0; i < curve_points; i++ ) {
		float x = pairs [ i * 2 ];

		if ( x < 0.0f )
			continue;

		out [ count ].x = base::clamp ( x / 100.0f, 0.0f, 1.0f );
		out [ count ].y = base::clamp ( pairs [ i * 2 + 1 ] / 100.0f, 0.0f, 1.0f );
		low = low || out [ count ].x <= 0.0f;
		high = high || out [ count ].x >= 1.0f;
		count++;
	}

	if ( !low )
		out [ count++ ] = curve_knot { 0.0f, 0.0f };

	if ( !high )
		out [ count++ ] = curve_knot { 1.0f, 1.0f };

	for ( int32_t i = 1; i < count; i++ )
		for ( int32_t k = i; k > 0 && out [ k ].x < out [ k - 1 ].x; k-- ) {
			curve_knot swap = out [ k ];

			out [ k ] = out [ k - 1 ];
			out [ k - 1 ] = swap;
		}

	int32_t kept = 0;

	for ( int32_t i = 0; i < count; i++ ) {
		if ( kept > 0 && out [ i ].x - out [ kept - 1 ].x < 0.001f ) {
			out [ kept - 1 ] = out [ i ];

			continue;
		}

		out [ kept++ ] = out [ i ];
	}

	return kept;
}

void fx::curve_table ( const float* pairs, float* table ) {
	curve_knot knots [ curve_points + 2 ];
	float slopes [ curve_points + 2 ] = { };
	float tangents [ curve_points + 2 ] = { };
	int32_t count = curve_knots ( pairs, knots );

	for ( int32_t i = 0; i + 1 < count; i++ )
		slopes [ i ] = ( knots [ i + 1 ].y - knots [ i ].y ) / ( knots [ i + 1 ].x - knots [ i ].x );

	for ( int32_t i = 0; i < count; i++ ) {
		if ( i == 0 )
			tangents [ i ] = count > 1 ? slopes [ 0 ] : 0.0f;
		else if ( i == count - 1 )
			tangents [ i ] = slopes [ i - 1 ];
		else
			tangents [ i ] = slopes [ i - 1 ] * slopes [ i ] <= 0.0f ? 0.0f : ( slopes [ i - 1 ] + slopes [ i ] ) * 0.5f;
	}

	for ( int32_t i = 0; i + 1 < count; i++ ) {
		if ( slopes [ i ] == 0.0f ) {
			tangents [ i ] = 0.0f;
			tangents [ i + 1 ] = 0.0f;

			continue;
		}

		float a = tangents [ i ] / slopes [ i ];
		float b = tangents [ i + 1 ] / slopes [ i ];
		float length = a * a + b * b;

		if ( length > 9.0f ) {
			float scale = 3.0f / base::root ( length );

			tangents [ i ] = scale * a * slopes [ i ];
			tangents [ i + 1 ] = scale * b * slopes [ i ];
		}
	}

	for ( int32_t step = 0; step <= curve_steps; step++ ) {
		float x = static_cast < float > ( step ) / static_cast < float > ( curve_steps );
		int32_t at = 0;

		while ( at + 2 < count && x > knots [ at + 1 ].x )
			at++;

		if ( count < 2 || x <= knots [ 0 ].x ) {
			table [ step ] = knots [ 0 ].y;

			continue;
		}

		if ( x >= knots [ count - 1 ].x ) {
			table [ step ] = knots [ count - 1 ].y;

			continue;
		}

		float span = knots [ at + 1 ].x - knots [ at ].x;
		float t = ( x - knots [ at ].x ) / span;
		float t2 = t * t;
		float t3 = t2 * t;
		float value = ( 2.0f * t3 - 3.0f * t2 + 1.0f ) * knots [ at ].y + ( t3 - 2.0f * t2 + t ) * span * tangents [ at ] + ( -2.0f * t3 + 3.0f * t2 ) * knots [ at + 1 ].y + ( t3 - t2 ) * span * tangents [ at + 1 ];

		table [ step ] = base::clamp ( value, 0.0f, 1.0f );
	}
}

float fx::curve_lookup ( const float* table, float value ) {
	float place = base::clamp ( value, 0.0f, 1.0f ) * static_cast < float > ( curve_steps );
	int32_t low = base::least ( static_cast < int32_t > ( place ), curve_steps - 1 );

	return base::mix ( table [ low ], table [ low + 1 ], place - static_cast < float > ( low ) );
}

void fx::point_curves ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float tables [ 4 ] [ curve_steps + 1 ];

	for ( int32_t channel = 0; channel < 4; channel++ ) {
		float pairs [ curve_points * 2 ];

		for ( int32_t k = 0; k < 4; k++ ) {
			pairs [ k ] = values [ channel * 2 ] [ k ];
			pairs [ 4 + k ] = values [ channel * 2 + 1 ] [ k ];
		}

		curve_table ( pairs, tables [ channel ] );
	}

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = curve_lookup ( tables [ c + 1 ], curve_lookup ( tables [ 0 ], rgb [ c ] ) );

		color_put ( pixel, rgb );
	}
}

void fx::point_curves_add ( ) {
	const char* const names [ 8 ] = { "master_a", "master_b", "red_a", "red_b", "green_a", "green_b", "blue_a", "blue_b" };
	const char* const abouts [ 8 ] = { "First two points of the curve for all channels, as input and output percent pairs; an input below 0 leaves a point unused", "Third and fourth points of the curve for all channels", "First two points of the red curve", "Third and fourth points of the red curve", "First two points of the green curve", "Third and fourth points of the green curve", "First two points of the blue curve", "Third and fourth points of the blue curve" };
	const float unused [ 4 ] = { -1.0f, 0.0f, -1.0f, 0.0f };
	kind& made = catalog_add ( "point_curves", "Point curves", "Color", "Reshapes tones with free curves: up to four points each on all channels, red, green and blue, joined smoothly without overshoot. Edit them by dragging in the Curves panel.", point_curves );

	for ( int32_t i = 0; i < 8; i++ )
		with_values ( made, names [ i ], unused, -1.0f, 100.0f, abouts [ i ] );
}