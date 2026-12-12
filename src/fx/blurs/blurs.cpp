#include "fx/blurs/blurs.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::gaussian_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	blur_canvas ( picture, values [ 0 ] [ 0 ], values [ 0 ] [ 0 ] );
}

void fx::box_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	blur_canvas ( picture, values [ 0 ] [ 0 ], values [ 1 ] [ 0 ] );
}

void fx::directional_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float angle = values [ 0 ] [ 0 ] * base::pi / 180.0f;
	float reach = values [ 1 ] [ 0 ];
	int32_t taps = base::clamp ( static_cast < int32_t > ( reach ), 1, 96 );
	float step_x = base::cosine ( angle ) * reach / static_cast < float > ( taps );
	float step_y = base::sine ( angle ) * reach / static_cast < float > ( taps );

	if ( reach < 0.5f )
		return;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float sum [ 4 ] = { };

			for ( int32_t tap = -taps; tap <= taps; tap++ ) {
				float got [ 4 ] = { };

				draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f + step_x * static_cast < float > ( tap ) * 0.5f, static_cast < float > ( y ) + 0.5f + step_y * static_cast < float > ( tap ) * 0.5f, got );

				for ( int32_t c = 0; c < 4; c++ )
					sum [ c ] += got [ c ];
			}

			for ( int32_t c = 0; c < 4; c++ )
				picture.rgba [ ( y * picture.width + x ) * 4 + c ] = sum [ c ] / static_cast < float > ( taps * 2 + 1 );
		}
	}
}

void fx::sharpen ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas soft;
	float amount = values [ 0 ] [ 0 ] / 100.0f;

	copy_canvas ( picture, soft );
	blur_canvas ( soft, values [ 1 ] [ 0 ], values [ 1 ] [ 0 ] );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		const float* blurred = soft.rgba.data ( ) + i * 4;

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = base::clamp ( pixel [ c ] + ( pixel [ c ] - blurred [ c ] ) * amount, 0.0f, pixel [ 3 ] );
	}
}

void fx::blurs_add ( ) {
	with_number ( catalog_add ( "gaussian_blur", "Gaussian blur", "Blur", "Softens the layer evenly in every direction.", gaussian_blur ), "radius", 10.0f, 0.0f, 500.0f, "Blur radius in pixels" );
	with_number ( with_number ( catalog_add ( "box_blur", "Box blur", "Blur", "Blurs with separate horizontal and vertical amounts.", box_blur ), "horizontal", 10.0f, 0.0f, 500.0f, "Horizontal radius in pixels" ), "vertical", 10.0f, 0.0f, 500.0f, "Vertical radius in pixels" );
	with_number ( with_number ( catalog_add ( "directional_blur", "Directional blur", "Blur", "Smears the layer along one direction, like motion.", directional_blur ), "angle", 0.0f, -3600.0f, 3600.0f, "Direction in degrees" ), "length", 20.0f, 0.0f, 500.0f, "Smear length in pixels" );
	with_number ( with_number ( catalog_add ( "sharpen", "Sharpen", "Blur", "Raises the contrast of fine detail.", sharpen ), "amount", 50.0f, 0.0f, 500.0f, "Strength in percent" ), "radius", 3.0f, 0.5f, 100.0f, "Size of the detail to sharpen, in pixels" );
}