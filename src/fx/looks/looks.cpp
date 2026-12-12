#include "fx/looks/looks.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

fx::look_find fx::looks_source = nullptr;

void fx::lut ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	const media::lut* table = looks_source ? looks_source ( static_cast < uint64_t > ( values [ 0 ] [ 0 ] + 0.5f ) ) : nullptr;
	float amount = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	if ( !table )
		return;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float graded [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		media::lut_sample ( *table, rgb, graded );

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::clamp ( base::mix ( rgb [ c ], graded [ c ], amount ), 0.0f, 1.0f );

		color_put ( pixel, rgb );
	}
}

float fx::curve_at ( const float points [ 5 ], float value ) {
	float place = base::clamp ( value, 0.0f, 1.0f ) * 4.0f;
	int32_t at = base::least ( static_cast < int32_t > ( place ), 3 );
	float t = place - static_cast < float > ( at );
	float before = points [ at > 0 ? at - 1 : 0 ];
	float after = points [ at < 3 ? at + 2 : 4 ];
	float from = points [ at ];
	float to = points [ at + 1 ];
	float lean_from = ( to - before ) * 0.5f;
	float lean_to = ( after - from ) * 0.5f;
	float t2 = t * t;
	float t3 = t2 * t;

	return base::clamp ( ( 2.0f * t3 - 3.0f * t2 + 1.0f ) * from + ( t3 - 2.0f * t2 + t ) * lean_from + ( -2.0f * t3 + 3.0f * t2 ) * to + ( t3 - t2 ) * lean_to, 0.0f, 1.0f );
}

void fx::curves ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float points [ 5 ];
	float table [ 257 ];
	int32_t channel = static_cast < int32_t > ( values [ 5 ] [ 0 ] + 0.5f );

	for ( int32_t i = 0; i < 5; i++ )
		points [ i ] = values [ i ] [ 0 ] / 100.0f;

	for ( int32_t i = 0; i <= 256; i++ )
		table [ i ] = curve_at ( points, static_cast < float > ( i ) / 256.0f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ ) {
			if ( channel != 0 && channel != c + 1 )
				continue;

			float place = base::clamp ( rgb [ c ], 0.0f, 1.0f ) * 256.0f;
			int32_t low = base::least ( static_cast < int32_t > ( place ), 255 );

			rgb [ c ] = base::mix ( table [ low ], table [ low + 1 ], place - static_cast < float > ( low ) );
		}

		color_put ( pixel, rgb );
	}
}

void fx::looks_add ( ) {
	with_number ( with_number ( catalog_add ( "lut", "Apply LUT", "Color", "Grades the layer through an imported .cube lookup table. Use lut_apply to pick the table by name.", lut ), "source", 0.0f, 0.0f, 1.0e9f, "Number of the imported lookup table, from footage_list" ), "amount", 100.0f, 0.0f, 100.0f, "Strength in percent" );

	kind& curve = catalog_add ( "curves", "Curves", "Color", "Reshapes tones with a smooth curve through five points, on all channels or one.", curves );

	with_number ( curve, "blacks", 0.0f, 0.0f, 100.0f, "Output for the darkest tones, in percent" );
	with_number ( curve, "shadows", 25.0f, 0.0f, 100.0f, "Output for tones a quarter of the way up" );
	with_number ( curve, "midtones", 50.0f, 0.0f, 100.0f, "Output for the middle tones" );
	with_number ( curve, "highlights", 75.0f, 0.0f, 100.0f, "Output for tones three quarters of the way up" );
	with_number ( curve, "whites", 100.0f, 0.0f, 100.0f, "Output for the brightest tones" );
	with_number ( curve, "channel", 0.0f, 0.0f, 3.0f, "0 for all channels, 1 red, 2 green, 3 blue" );
}