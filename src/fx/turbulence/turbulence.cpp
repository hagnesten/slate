#include "fx/turbulence/turbulence.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

float fx::turbulent_value ( const float values [ param_room ] [ 4 ], float width, float height, float px, float py ) {
	float type = base::clamp ( base::floor ( values [ 0 ] [ 0 ] + 0.5f ), 0.0f, 3.0f );
	float scale = base::most ( values [ 3 ] [ 0 ], 1.0f );
	int32_t layers = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 4 ] [ 0 ] + 0.5f ), 1.0f, 10.0f ) );
	float depth = values [ 5 ] [ 0 ] / 360.0f;
	float x = ( px + ( values [ 6 ] [ 0 ] - 50.0f ) / 100.0f * width ) / scale;
	float y = ( py + ( values [ 6 ] [ 1 ] - 50.0f ) / 100.0f * height ) / scale;
	float turbulent = type >= 0.5f ? 1.0f : 0.0f;
	float sharp = type >= 1.5f && type < 2.5f ? 1.0f : 0.0f;
	float dynamic = type >= 2.5f ? 1.0f : 0.0f;
	float sum = 0.0f;
	float total = 0.0f;
	float weight = 0.5f;
	float last = 0.0f;

	for ( int32_t i = 0; i < layers; i++ ) {
		float n = noise_smooth ( x + last * dynamic, y + last * dynamic, depth, 3u + static_cast < uint32_t > ( i ) * 101u );
		float ridge = base::absolute ( n * 2.0f - 1.0f );
		float made = base::mix ( n, base::mix ( ridge * ridge, ridge, sharp ), turbulent );

		sum += made * weight;
		total += weight;
		last = made * 0.75f;
		weight *= 0.5f;
		x *= 2.0f;
		y *= 2.0f;
	}

	float level = base::clamp ( ( sum / total - 0.5f ) * values [ 1 ] [ 0 ] / 100.0f + 0.5f + values [ 2 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	return values [ 7 ] [ 0 ] >= 0.5f ? 1.0f - level : level;
}

void fx::turbulent_noise ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float gray = draw::to_linear ( turbulent_value ( values, static_cast < float > ( picture.width ), static_cast < float > ( picture.height ), static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f ) );
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			pixel [ 0 ] = gray;
			pixel [ 1 ] = gray;
			pixel [ 2 ] = gray;
			pixel [ 3 ] = 1.0f;
		}
	}
}

void fx::turbulence_add ( ) {
	kind& noise = catalog_add ( "turbulent_noise", "Turbulent noise", "Noise", "Fills the layer with fractal noise, basic, turbulent smooth, turbulent sharp or dynamic, with contrast, brightness, scale, complexity, evolution, an offset and invert.", turbulent_noise );

	with_number ( noise, "fractal_type", 1.0f, 0.0f, 3.0f, "0 basic, 1 turbulent smooth, 2 turbulent sharp, 3 dynamic" );
	with_number ( noise, "contrast", 100.0f, 0.0f, 1000.0f, "Contrast in percent" );
	with_number ( noise, "brightness", 0.0f, -100.0f, 100.0f, "Brightness shift in percent" );
	with_number ( noise, "scale", 100.0f, 1.0f, 10000.0f, "Size of the largest features in pixels" );
	with_number ( noise, "complexity", 6.0f, 1.0f, 10.0f, "Layers of finer noise" );
	with_number ( noise, "evolution", 0.0f, -36000.0f, 36000.0f, "Shape of the noise, in degrees; key it to make the noise move" );
	with_point ( noise, "offset_turbulence", 50.0f, 50.0f, "Moves the noise, in percent of width and height" );
	with_number ( noise, "invert", 0.0f, 0.0f, 1.0f, "1 swaps light and dark" );
	with_shade ( noise,
		"spot = pos + 0.5; area = size;"
		"type = clamp(floor(p0.x + 0.5), 0, 3); scale = max(p3.x, 1); count = clamp(floor(p4.x + 0.5), 1, 10); depth = p5.x / 360;"
		"x = (spot.x + (p6.x - 50) / 100 * area.x) / scale; y = (spot.y + (p6.y - 50) / 100 * area.y) / scale;"
		"turb = step(0.5, type); sharp = step(1.5, type) * (1 - step(2.5, type)); dyn = step(2.5, type);"
		"sum = 0; total = 0; w = 0.5; last = 0;"
		"repeat i from 0 to count - 1 {"
		"  n = noise(vec(x + last * dyn, y + last * dyn, depth, 3 + i * 101));"
		"  ridge = abs(n * 2 - 1); made = mix(n, mix(ridge * ridge, ridge, sharp), turb);"
		"  sum = sum + made * w; total = total + w; last = made * 0.75; w = w * 0.5; x = x * 2; y = y * 2;"
		"}"
		"level = clamp((sum / total - 0.5) * (p1.x / 100) + 0.5 + p2.x / 100, 0, 1);"
		"level = mix(level, 1 - level, step(0.5, p7.x));"
		"g = decode(vec(level, level, level, 0));"
		"out = vec(g.x, g.y, g.z, 1);" );
}