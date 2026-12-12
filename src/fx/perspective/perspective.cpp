#include "fx/perspective/perspective.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::pin_canvas ( draw::canvas& picture, const float corners [ 4 ] [ 2 ] ) {
	draw::canvas source;
	float wide = static_cast < float > ( picture.width );
	float tall = static_cast < float > ( picture.height );
	float dx1 = corners [ 1 ] [ 0 ] - corners [ 2 ] [ 0 ];
	float dx2 = corners [ 3 ] [ 0 ] - corners [ 2 ] [ 0 ];
	float dy1 = corners [ 1 ] [ 1 ] - corners [ 2 ] [ 1 ];
	float dy2 = corners [ 3 ] [ 1 ] - corners [ 2 ] [ 1 ];
	float sx = corners [ 0 ] [ 0 ] - corners [ 1 ] [ 0 ] + corners [ 2 ] [ 0 ] - corners [ 3 ] [ 0 ];
	float sy = corners [ 0 ] [ 1 ] - corners [ 1 ] [ 1 ] + corners [ 2 ] [ 1 ] - corners [ 3 ] [ 1 ];
	float under_all = dx1 * dy2 - dy1 * dx2;
	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

	copy_canvas ( picture, source );

	if ( base::absolute ( under_all ) < 0.0001f ) {
		draw::canvas_clear ( picture, clear );

		return;
	}

	float g = ( sx * dy2 - sy * dx2 ) / under_all;
	float h = ( dx1 * sy - dy1 * sx ) / under_all;
	float a = corners [ 1 ] [ 0 ] - corners [ 0 ] [ 0 ] + g * corners [ 1 ] [ 0 ];
	float b = corners [ 3 ] [ 0 ] - corners [ 0 ] [ 0 ] + h * corners [ 3 ] [ 0 ];
	float c = corners [ 0 ] [ 0 ];
	float d = corners [ 1 ] [ 1 ] - corners [ 0 ] [ 1 ] + g * corners [ 1 ] [ 1 ];
	float e = corners [ 3 ] [ 1 ] - corners [ 0 ] [ 1 ] + h * corners [ 3 ] [ 1 ];
	float f = corners [ 0 ] [ 1 ];
	float back [ 9 ] = { e - f * h, c * h - b, b * f - c * e, f * g - d, a - c * g, c * d - a * f, d * h - e * g, b * g - a * h, a * e - b * d };
	float sign = back [ 8 ] < 0.0f ? -1.0f : 1.0f;

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;
			float w = ( back [ 6 ] * px + back [ 7 ] * py + back [ 8 ] ) * sign;
			float* out = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			out [ 0 ] = out [ 1 ] = out [ 2 ] = out [ 3 ] = 0.0f;

			if ( w < 0.000001f )
				continue;

			float u = ( back [ 0 ] * px + back [ 1 ] * py + back [ 2 ] ) * sign / w;
			float v = ( back [ 3 ] * px + back [ 4 ] * py + back [ 5 ] ) * sign / w;

			if ( u < -0.01f || v < -0.01f || u > 1.01f || v > 1.01f )
				continue;

			draw::canvas_sample ( source, u * wide, v * tall, out );
		}
	}
}

void fx::under ( float* top, const float* below ) {
	float room = 1.0f - top [ 3 ];

	for ( int32_t c = 0; c < 4; c++ )
		top [ c ] += below [ c ] * room;
}

void fx::corner_pin ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float corners [ 4 ] [ 2 ];
	const int32_t order [ 4 ] = { 0, 1, 3, 2 };

	for ( int32_t i = 0; i < 4; i++ ) {
		corners [ i ] [ 0 ] = values [ order [ i ] ] [ 0 ] / 100.0f * static_cast < float > ( picture.width );
		corners [ i ] [ 1 ] = values [ order [ i ] ] [ 1 ] / 100.0f * static_cast < float > ( picture.height );
	}

	pin_canvas ( picture, corners );
}

void fx::basic_3d ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float swivel = values [ 0 ] [ 0 ] * base::pi / 180.0f;
	float tilt = values [ 1 ] [ 0 ] * base::pi / 180.0f;
	float half_wide = static_cast < float > ( picture.width ) * 0.5f;
	float half_tall = static_cast < float > ( picture.height ) * 0.5f;
	float eye = base::most ( half_wide, half_tall ) * 2.0f * base::most ( values [ 2 ] [ 0 ], 10.0f ) / 100.0f;
	const float signs [ 4 ] [ 2 ] = { { -1.0f, -1.0f }, { 1.0f, -1.0f }, { 1.0f, 1.0f }, { -1.0f, 1.0f } };
	float corners [ 4 ] [ 2 ];

	for ( int32_t i = 0; i < 4; i++ ) {
		float x = signs [ i ] [ 0 ] * half_wide;
		float y = signs [ i ] [ 1 ] * half_tall;
		float turned_x = x * base::cosine ( swivel );
		float depth = x * base::sine ( swivel );
		float turned_y = y * base::cosine ( tilt ) - depth * base::sine ( tilt );
		float deep = y * base::sine ( tilt ) + depth * base::cosine ( tilt );
		float shrink = eye / base::most ( eye + deep, eye * 0.05f );

		corners [ i ] [ 0 ] = half_wide + turned_x * shrink;
		corners [ i ] [ 1 ] = half_tall + turned_y * shrink;
	}

	pin_canvas ( picture, corners );
}

void fx::radial_shadow ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas shade;
	float light_x = values [ 0 ] [ 0 ] / 100.0f * static_cast < float > ( picture.width );
	float light_y = values [ 0 ] [ 1 ] / 100.0f * static_cast < float > ( picture.height );
	float reach = 1.0f + base::most ( values [ 1 ] [ 0 ], 0.0f ) / 100.0f;
	float strength = values [ 3 ] [ 0 ] / 100.0f;
	float tint [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	color_put ( tint, values [ 2 ] );
	copy_canvas ( picture, shade );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float seen [ 4 ];
			float* out = shade.rgba.data ( ) + ( y * picture.width + x ) * 4;

			draw::canvas_sample ( picture, light_x + ( static_cast < float > ( x ) + 0.5f - light_x ) / reach, light_y + ( static_cast < float > ( y ) + 0.5f - light_y ) / reach, seen );

			for ( int32_t c = 0; c < 4; c++ )
				out [ c ] = tint [ c ] * seen [ 3 ] * strength;
		}
	}

	if ( values [ 4 ] [ 0 ] > 0.25f )
		blur_canvas ( shade, values [ 4 ] [ 0 ], values [ 4 ] [ 0 ] );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ )
		under ( picture.rgba.data ( ) + i * 4, shade.rgba.data ( ) + i * 4 );
}

void fx::sphere ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float wide = static_cast < float > ( picture.width );
	float tall = static_cast < float > ( picture.height );
	float cx = values [ 0 ] [ 0 ] / 100.0f * wide;
	float cy = values [ 0 ] [ 1 ] / 100.0f * tall;
	float radius = base::most ( values [ 1 ] [ 0 ] / 100.0f * tall, 1.0f );
	float turn = values [ 2 ] [ 0 ] / 360.0f;
	float light = values [ 3 ] [ 0 ] / 100.0f;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float dx = ( static_cast < float > ( x ) + 0.5f - cx ) / radius;
			float dy = ( static_cast < float > ( y ) + 0.5f - cy ) / radius;
			float away = base::root ( dx * dx + dy * dy );
			float cover = base::clamp ( ( 1.0f - away ) * radius + 0.5f, 0.0f, 1.0f );
			float* out = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			out [ 0 ] = out [ 1 ] = out [ 2 ] = out [ 3 ] = 0.0f;

			if ( cover <= 0.0f )
				continue;

			float scale = away > 0.999f ? 0.999f / away : 1.0f;
			float nx = dx * scale;
			float ny = dy * scale;
			float nz = base::root ( base::most ( 1.0f - nx * nx - ny * ny, 0.0f ) );
			float across = base::angle_of ( nx, nz ) / ( base::pi * 2.0f ) + 0.5f + turn;
			float down = base::angle_of ( ny, base::root ( base::most ( 1.0f - ny * ny, 0.0f ) ) ) / base::pi + 0.5f;
			float shade = ( 1.0f - light ) + light * ( 0.25f + 0.75f * nz );

			across -= base::floor ( across );
			draw::canvas_sample ( source, across * wide, down * tall, out );

			for ( int32_t c = 0; c < 4; c++ )
				out [ c ] *= c < 3 ? shade * cover : cover;
		}
	}
}

void fx::cylinder ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float wide = static_cast < float > ( picture.width );
	float radius = base::most ( values [ 0 ] [ 0 ] / 100.0f * wide * 0.5f, 1.0f );
	float turn = values [ 1 ] [ 0 ] / 360.0f;
	float light = values [ 2 ] [ 0 ] / 100.0f;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float dx = ( static_cast < float > ( x ) + 0.5f - wide * 0.5f ) / radius;
			float cover = base::clamp ( ( 1.0f - base::absolute ( dx ) ) * radius + 0.5f, 0.0f, 1.0f );
			float* out = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			out [ 0 ] = out [ 1 ] = out [ 2 ] = out [ 3 ] = 0.0f;

			if ( cover <= 0.0f )
				continue;

			float nx = base::clamp ( dx, -0.999f, 0.999f );
			float nz = base::root ( 1.0f - nx * nx );
			float across = base::angle_of ( nx, nz ) / ( base::pi * 2.0f ) + 0.5f + turn;
			float shade = ( 1.0f - light ) + light * ( 0.25f + 0.75f * nz );

			across -= base::floor ( across );
			draw::canvas_sample ( source, across * wide, static_cast < float > ( y ) + 0.5f, out );

			for ( int32_t c = 0; c < 4; c++ )
				out [ c ] *= c < 3 ? shade * cover : cover;
		}
	}
}

void fx::anaglyph ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float shift = values [ 0 ] [ 0 ] * 0.5f;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float left [ 4 ];
			float right [ 4 ];
			float* out = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f + shift, static_cast < float > ( y ) + 0.5f, left );
			draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f - shift, static_cast < float > ( y ) + 0.5f, right );
			out [ 0 ] = left [ 0 ];
			out [ 1 ] = right [ 1 ];
			out [ 2 ] = right [ 2 ];
			out [ 3 ] = base::most ( left [ 3 ], right [ 3 ] );
		}
	}
}

void fx::reflection ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float floor_y = values [ 0 ] [ 0 ] / 100.0f * static_cast < float > ( picture.height );
	float strength = values [ 1 ] [ 0 ] / 100.0f;
	float length = base::most ( values [ 2 ] [ 0 ] / 100.0f * static_cast < float > ( picture.height ), 1.0f );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		float below = static_cast < float > ( y ) + 0.5f - floor_y;
		float fade = strength * base::clamp ( 1.0f - below / length, 0.0f, 1.0f );

		if ( below <= 0.0f || fade <= 0.0f )
			continue;

		for ( int32_t x = 0; x < picture.width; x++ ) {
			float seen [ 4 ];

			draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f, floor_y - below, seen );

			for ( int32_t c = 0; c < 4; c++ )
				seen [ c ] *= fade;

			under ( picture.rgba.data ( ) + ( y * picture.width + x ) * 4, seen );
		}
	}
}

void fx::extrude ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	int32_t depth = base::clamp ( static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), 0, 400 );
	float angle = values [ 1 ] [ 0 ] * base::pi / 180.0f;
	float step_x = base::cosine ( angle );
	float step_y = base::sine ( angle );
	float keep = 1.0f - base::clamp ( values [ 2 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* out = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			for ( int32_t k = 1; k <= depth && out [ 3 ] < 0.999f; k++ ) {
				float seen [ 4 ];

				draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f - step_x * static_cast < float > ( k ), static_cast < float > ( y ) + 0.5f - step_y * static_cast < float > ( k ), seen );

				for ( int32_t c = 0; c < 3; c++ )
					seen [ c ] *= keep;

				under ( out, seen );
			}
		}
	}
}

void fx::perspective_add ( ) {
	with_point ( with_point ( with_point ( with_point ( catalog_add ( "corner_pin", "Corner pin", "Perspective", "Moves the four corners of the picture on their own, to fit it onto a screen or a sign.", corner_pin ), "top_left", 0.0f, 0.0f, "Where the top left corner goes, in percent of width and height" ), "top_right", 100.0f, 0.0f, "Where the top right corner goes" ), "bottom_left", 0.0f, 100.0f, "Where the bottom left corner goes" ), "bottom_right", 100.0f, 100.0f, "Where the bottom right corner goes" );
	with_number ( with_number ( with_number ( catalog_add ( "basic_3d", "Basic 3D", "Perspective", "Swings and tilts the picture in depth, like a card turning.", basic_3d ), "swivel", 30.0f, -89.0f, 89.0f, "Turn around the upright axis, in degrees" ), "tilt", 0.0f, -89.0f, 89.0f, "Turn around the level axis, in degrees" ), "distance", 100.0f, 10.0f, 1000.0f, "How far away the viewer is, in percent; closer is more dramatic" );
	with_number ( with_number ( with_color ( with_number ( with_point ( catalog_add ( "radial_shadow", "Radial shadow", "Perspective", "A shadow thrown away from a light point, growing the farther it falls.", radial_shadow ), "light", 30.0f, 20.0f, "Where the light is, in percent of width and height" ), "distance", 12.0f, 0.0f, 200.0f, "How far the shadow is thrown, in percent" ), "color", 0x000000, "Shadow color" ), "opacity", 60.0f, 0.0f, 100.0f, "Shadow strength in percent" ), "softness", 8.0f, 0.0f, 200.0f, "Blur of the shadow in pixels" );
	with_number ( with_number ( with_number ( with_point ( catalog_add ( "sphere", "Sphere", "Perspective", "Wraps the picture around a ball that can spin.", sphere ), "center", 50.0f, 50.0f, "Center of the ball, in percent of width and height" ), "radius", 40.0f, 1.0f, 400.0f, "Radius in percent of the height" ), "rotation", 0.0f, -36000.0f, 36000.0f, "Spin in degrees" ), "light", 60.0f, 0.0f, 100.0f, "Shading toward the rim, in percent" );
	with_number ( with_number ( with_number ( catalog_add ( "cylinder", "Cylinder", "Perspective", "Wraps the picture around an upright tube that can spin.", cylinder ), "width", 60.0f, 1.0f, 400.0f, "Width of the tube in percent of the frame" ), "rotation", 0.0f, -36000.0f, 36000.0f, "Spin in degrees" ), "light", 60.0f, 0.0f, 100.0f, "Shading toward the sides, in percent" );
	with_number ( catalog_add ( "anaglyph", "3D glasses", "Perspective", "Splits the picture into a red and a cyan view for paper 3D glasses.", anaglyph ), "depth", 12.0f, -400.0f, 400.0f, "Distance between the two views in pixels" );
	with_number ( with_number ( with_number ( catalog_add ( "reflection", "Reflection", "Perspective", "Mirrors the picture below a floor line and fades it out, like a glossy table.", reflection ), "floor", 70.0f, 0.0f, 100.0f, "Height of the floor line, in percent from the top" ), "opacity", 40.0f, 0.0f, 100.0f, "Strength of the mirror image in percent" ), "length", 25.0f, 1.0f, 100.0f, "How far the mirror image reaches, in percent of the height" );
	with_number ( with_number ( with_number ( catalog_add ( "extrude", "Extrude", "Perspective", "Gives flat shapes and text a solid side by stacking darker copies behind them.", extrude ), "depth", 24.0f, 0.0f, 400.0f, "Thickness in pixels" ), "angle", 45.0f, -3600.0f, 3600.0f, "Direction the side falls toward, in degrees" ), "shade", 45.0f, 0.0f, 100.0f, "How much darker the side is, in percent" );
}