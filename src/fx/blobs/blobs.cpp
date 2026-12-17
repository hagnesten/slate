#include "fx/blobs/blobs.h"
#include "fx/directed_blurs/directed_blurs.h"
#include "fx/channel_math/channel_math.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::blob_map ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, base::list < float >& map ) {
	draw::canvas source;
	const draw::canvas& from = other_layer ( picture, values [ 0 ] [ 0 ], when, source ) ? source : picture;
	bool by_alpha = values [ 1 ] [ 0 ] < 0.5f;
	int32_t reach = blur_reach ( values [ 2 ] [ 0 ] );

	map.resize ( picture.width * picture.height * 4 );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		const float* pixel = from.rgba.data ( ) + i * 4;
		float safe = base::most ( pixel [ 3 ], 0.00000001f );
		float rgb [ 3 ] = { draw::to_encoded ( pixel [ 0 ] / safe ), draw::to_encoded ( pixel [ 1 ] / safe ), draw::to_encoded ( pixel [ 2 ] / safe ) };

		map [ i * 4 ] = by_alpha ? pixel [ 3 ] : luma_of ( rgb ) * pixel [ 3 ];
		map [ i * 4 + 1 ] = 0.0f;
		map [ i * 4 + 2 ] = 0.0f;
		map [ i * 4 + 3 ] = 0.0f;
	}

	blur_plane ( map.data ( ), picture.width, picture.height, 4, reach, reach, true );
}

void fx::blob_light ( const float values [ param_room ] [ 4 ], float* light ) {
	float turn = values [ 4 ] [ 0 ] * base::pi / 180.0f;

	turn -= 2.0f * base::pi * base::floor ( turn / ( 2.0f * base::pi ) );

	float flat = 0.70710678f;
	float lx = base::cosine ( turn ) * flat;
	float ly = base::sine ( turn ) * flat;
	float lz = flat;
	float hz = lz + 1.0f;
	float size = base::root ( lx * lx + ly * ly + hz * hz );

	light [ 0 ] = lx;
	light [ 1 ] = ly;
	light [ 2 ] = lz;
	light [ 3 ] = base::clamp ( values [ 5 ] [ 0 ] / 100.0f, 0.0f, 4.0f );
	light [ 4 ] = lx / size;
	light [ 5 ] = ly / size;
	light [ 6 ] = hz / size;
	light [ 7 ] = base::clamp ( values [ 6 ] [ 0 ] / 100.0f, 0.0f, 4.0f );
}

void fx::blobbylize ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > map;
	draw::canvas source;
	float light [ 8 ];
	int32_t width = picture.width;
	int32_t height = picture.height;
	float cut = values [ 3 ] [ 0 ] / 100.0f;
	float bend = values [ 7 ] [ 0 ] * 20.0f;

	blob_map ( picture, values, when, map );
	blob_light ( values, light );
	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < height; y++ ) {
		for ( int32_t x = 0; x < width; x++ ) {
			float level = map [ ( y * width + x ) * 4 ];
			float gx = ( map [ ( y * width + base::least ( x + 1, width - 1 ) ) * 4 ] - map [ ( y * width + base::most ( x - 1, 0 ) ) * 4 ] ) * 0.5f;
			float gy = ( map [ ( base::least ( y + 1, height - 1 ) * width + x ) * 4 ] - map [ ( base::most ( y - 1, 0 ) * width + x ) * 4 ] ) * 0.5f;
			float nx = -gx * 24.0f;
			float ny = -gy * 24.0f;
			float inverse = 1.0f / base::root ( nx * nx + ny * ny + 1.0f );
			float lit = base::most ( ( nx * light [ 0 ] + ny * light [ 1 ] + light [ 2 ] ) * inverse, 0.0f );
			float shine = base::power ( base::most ( ( nx * light [ 4 ] + ny * light [ 5 ] + light [ 6 ] ) * inverse, 0.0f ), 30.0f );
			float part = base::clamp ( ( level - cut ) / 0.1f, 0.0f, 1.0f );
			float keep = part * part * ( 3.0f - 2.0f * part );
			float seen [ 4 ];
			float* out = picture.rgba.data ( ) + ( y * width + x ) * 4;

			draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f - gx * bend, static_cast < float > ( y ) + 0.5f - gy * bend, seen );

			float alpha = seen [ 3 ] * keep;

			for ( int32_t c = 0; c < 3; c++ )
				out [ c ] = base::clamp ( ( seen [ c ] * ( 0.35f + 0.65f * lit * light [ 3 ] ) + shine * light [ 7 ] * seen [ 3 ] ) * keep, 0.0f, alpha );

			out [ 3 ] = alpha;
		}
	}
}

void fx::blobbylize_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	blob_map ( picture, values, when, table );
	blob_light ( values, extra );
}

void fx::blobs_add ( ) {
	kind& blob = catalog_add ( "blobbylize", "Blobbylize", "Distort", "Turns the layer into lit, glossy blobs shaped by a softened map, cutting away its thin parts and bending the picture through the bulges.", blobbylize );

	with_number ( blob, "blob_layer", 0.0f, 0.0f, 100000.0f, "Id of the layer that shapes the blobs; 0 uses this layer" );
	with_number ( blob, "property", 0.0f, 0.0f, 1.0f, "Value that makes the blobs: 0 alpha, 1 luminance" );
	with_number ( blob, "softness", 12.0f, 0.0f, 400.0f, "How rounded the blobs are, in pixels" );
	with_number ( blob, "cut_away", 30.0f, 0.0f, 100.0f, "How much of the thin edge is cut away, in percent" );
	with_number ( blob, "light_direction", -45.0f, -3600.0f, 3600.0f, "Direction the light comes from, in degrees" );
	with_number ( blob, "light_intensity", 100.0f, 0.0f, 400.0f, "Strength of the light, in percent" );
	with_number ( blob, "shine", 60.0f, 0.0f, 400.0f, "Strength of the glossy highlight, in percent" );
	with_number ( blob, "refraction", 8.0f, -1000.0f, 1000.0f, "How far the bulges bend the picture, in pixels for a steep slope" );
	with_shade ( blob,
		"w = size.x; h = size.y; row = pos.y * w;"
		"level = item(row + pos.x).x;"
		"gx = (item(row + min(pos.x + 1, w - 1)).x - item(row + max(pos.x - 1, 0)).x) * 0.5;"
		"gy = (item(min(pos.y + 1, h - 1) * w + pos.x).x - item(max(pos.y - 1, 0) * w + pos.x).x) * 0.5;"
		"nx = -gx * 24; ny = -gy * 24; inv = 1 / sqrt(nx * nx + ny * ny + 1);"
		"lit = max((nx * p8.x + ny * p8.y + p8.z) * inv, 0);"
		"shine = pow(max((nx * p9.x + ny * p9.y + p9.z) * inv, 0), 30);"
		"part = clamp((level - p3.x / 100) / 0.1, 0, 1); keep = part * part * (3 - 2 * part);"
		"bend = p7.x * 20;"
		"seen = sample1(vec(pos.x + 0.5 - gx * bend, pos.y + 0.5 - gy * bend, 0, 0));"
		"alpha = seen.w * keep;"
		"rgb = clamp((seen * (0.35 + 0.65 * lit * p8.w) + shine * p9.w * seen.w) * keep, 0, alpha);"
		"out = vec(rgb.x, rgb.y, rgb.z, alpha);" );
	prepare_named ( "blobbylize", blobbylize_prepare );
}