#include "fx/lumetri/lumetri.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

float fx::lumetri_ease ( float low, float high, float value ) {
	float t = base::clamp ( ( value - low ) / ( high - low ), 0.0f, 1.0f );

	return t * t * ( 3.0f - 2.0f * t );
}

void fx::lumetri_basic ( const float values [ param_room ] [ 4 ], float* rgb ) {
	float gain = base::power ( 2.0f, base::clamp ( values [ 0 ] [ 2 ], -5.0f, 5.0f ) );
	float warm = base::clamp ( values [ 0 ] [ 0 ], -100.0f, 100.0f ) * 0.003f;
	float green = base::clamp ( values [ 0 ] [ 1 ], -100.0f, 100.0f ) * 0.003f;
	float contrast = 1.0f + base::clamp ( values [ 0 ] [ 3 ], -100.0f, 100.0f ) / 100.0f;
	float scale [ 3 ] = { gain * ( 1.0f + warm ), gain * ( 1.0f - green ), gain * ( 1.0f - warm ) };
	float white = 1.0f - base::clamp ( values [ 1 ] [ 2 ], -100.0f, 100.0f ) / 100.0f * 0.25f;
	float black = -base::clamp ( values [ 1 ] [ 3 ], -100.0f, 100.0f ) / 100.0f * 0.25f;
	float saturation = base::clamp ( values [ 2 ] [ 0 ], 0.0f, 200.0f ) / 100.0f;
	float vibrance = base::clamp ( values [ 2 ] [ 1 ], -100.0f, 100.0f ) / 100.0f;
	float fade = base::clamp ( values [ 2 ] [ 2 ] / 100.0f, 0.0f, 1.0f );

	for ( int32_t c = 0; c < 3; c++ ) {
		rgb [ c ] = base::clamp ( draw::to_encoded ( draw::to_linear ( rgb [ c ] ) * scale [ c ] ), 0.0f, 1.0f );
		rgb [ c ] = base::clamp ( ( rgb [ c ] - 0.5f ) * contrast + 0.5f, 0.0f, 1.0f );
	}

	float light = luma_of ( rgb );
	float bright = lumetri_ease ( 0.5f, 1.0f, light );
	float dark = 1.0f - lumetri_ease ( 0.0f, 0.5f, light );

	for ( int32_t c = 0; c < 3; c++ ) {
		rgb [ c ] = base::clamp ( rgb [ c ] + base::clamp ( values [ 1 ] [ 0 ], -100.0f, 100.0f ) / 200.0f * bright + base::clamp ( values [ 1 ] [ 1 ], -100.0f, 100.0f ) / 200.0f * dark, 0.0f, 1.0f );
		rgb [ c ] = base::clamp ( ( rgb [ c ] - black ) / ( white - black ), 0.0f, 1.0f );
	}

	light = luma_of ( rgb );

	for ( int32_t c = 0; c < 3; c++ )
		rgb [ c ] = base::clamp ( light + ( rgb [ c ] - light ) * saturation, 0.0f, 1.0f );

	float high = base::most ( rgb [ 0 ], base::most ( rgb [ 1 ], rgb [ 2 ] ) );
	float low = base::least ( rgb [ 0 ], base::least ( rgb [ 1 ], rgb [ 2 ] ) );
	float push = 1.0f + vibrance * ( 1.0f - ( high - low ) );

	light = luma_of ( rgb );

	for ( int32_t c = 0; c < 3; c++ ) {
		rgb [ c ] = base::clamp ( light + ( rgb [ c ] - light ) * push, 0.0f, 1.0f );
		rgb [ c ] = rgb [ c ] + fade * 0.2f * ( 1.0f - rgb [ c ] ) * ( 1.0f - rgb [ c ] );
	}
}

void fx::lumetri_finish ( const float values [ param_room ] [ 4 ], float width, float height, float px, float py, float* rgb ) {
	float hsl [ 3 ];

	to_hsl ( rgb, hsl );

	float d = hsl [ 0 ] - values [ 6 ] [ 0 ];

	d -= 360.0f * base::floor ( ( d + 180.0f ) / 360.0f );

	float band = base::most ( base::cosine ( d * base::pi / 180.0f ), 0.0f );
	float sat = hsl [ 1 ];

	band *= band;
	hsl [ 0 ] += band * base::clamp ( values [ 6 ] [ 2 ], -180.0f, 180.0f );
	hsl [ 0 ] -= 360.0f * base::floor ( hsl [ 0 ] / 360.0f );
	hsl [ 1 ] = base::clamp ( sat * ( 1.0f + band * base::clamp ( values [ 6 ] [ 1 ], -100.0f, 100.0f ) / 100.0f ), 0.0f, 1.0f );
	hsl [ 2 ] = base::clamp ( hsl [ 2 ] + band * sat * base::clamp ( values [ 6 ] [ 3 ], -100.0f, 100.0f ) / 200.0f, 0.0f, 1.0f );
	from_hsl ( hsl, rgb );

	float light = luma_of ( rgb );
	float weights [ 3 ] = { ( 1.0f - light ) * ( 1.0f - light ), 2.0f * light * ( 1.0f - light ), light * light };
	float diagonal = base::root ( width * width + height * height );
	float rounder = base::clamp ( values [ 7 ] [ 2 ] / 100.0f, 0.0f, 1.0f );
	float square = 2.0f + base::most ( -values [ 7 ] [ 2 ], 0.0f ) / 100.0f * 6.0f;
	float ax = base::mix ( ( px - width * 0.5f ) / ( width * 0.5f ), ( px - width * 0.5f ) / ( diagonal * 0.5f ), rounder );
	float ay = base::mix ( ( py - height * 0.5f ) / ( height * 0.5f ), ( py - height * 0.5f ) / ( diagonal * 0.5f ), rounder );
	float reach = base::power ( base::power ( base::most ( base::absolute ( ax ), 0.000001f ), square ) + base::power ( base::most ( base::absolute ( ay ), 0.000001f ), square ), 1.0f / square );
	float edge = base::clamp ( ( reach - ( 0.2f + base::clamp ( values [ 7 ] [ 1 ], 0.0f, 100.0f ) / 100.0f ) ) / base::most ( values [ 7 ] [ 3 ] / 100.0f, 0.01f ) + 0.5f, 0.0f, 1.0f );
	float amount = base::clamp ( values [ 7 ] [ 0 ], -100.0f, 100.0f ) / 100.0f;
	float target = amount >= 0.0f ? 1.0f : 0.0f;

	edge = edge * edge * ( 3.0f - 2.0f * edge );

	for ( int32_t c = 0; c < 3; c++ ) {
		float shift = 0.0f;

		for ( int32_t k = 0; k < 3; k++ )
			shift += ( base::clamp ( values [ 3 + k ] [ c ], -100.0f, 100.0f ) + base::clamp ( values [ 3 + k ] [ 3 ], -100.0f, 100.0f ) ) / 100.0f * 0.2f * weights [ k ];

		rgb [ c ] = base::clamp ( rgb [ c ] + shift, 0.0f, 1.0f );
		rgb [ c ] = rgb [ c ] + ( target - rgb [ c ] ) * base::absolute ( amount ) * edge;
	}
}

void fx::lumetri_color ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas graded;
	float sharpen = base::clamp ( values [ 2 ] [ 3 ], -100.0f, 200.0f ) / 100.0f;
	int32_t width = picture.width;
	int32_t height = picture.height;

	copy_canvas ( picture, graded );

	for ( int32_t i = 0; i < width * height; i++ ) {
		float* pixel = graded.rgba.data ( ) + i * 4;
		float safe = base::most ( pixel [ 3 ], 0.00000001f );
		float rgb [ 3 ] = { draw::to_encoded ( pixel [ 0 ] / safe ), draw::to_encoded ( pixel [ 1 ] / safe ), draw::to_encoded ( pixel [ 2 ] / safe ) };

		lumetri_basic ( values, rgb );

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = draw::to_linear ( rgb [ c ] ) * pixel [ 3 ];
	}

	for ( int32_t y = 0; y < height; y++ ) {
		for ( int32_t x = 0; x < width; x++ ) {
			const float* own = graded.rgba.data ( ) + ( y * width + x ) * 4;
			float* pixel = picture.rgba.data ( ) + ( y * width + x ) * 4;
			float average [ 3 ] = { };
			float alpha = own [ 3 ];

			for ( int32_t j = -1; j <= 1; j++ )
				for ( int32_t i = -1; i <= 1; i++ )
					for ( int32_t c = 0; c < 3; c++ )
						average [ c ] += graded.rgba [ ( base::clamp ( y + j, 0, height - 1 ) * width + base::clamp ( x + i, 0, width - 1 ) ) * 4 + c ];

			float safe = base::most ( alpha, 0.00000001f );
			float rgb [ 3 ];

			for ( int32_t c = 0; c < 3; c++ )
				rgb [ c ] = draw::to_encoded ( base::clamp ( own [ c ] + ( own [ c ] - average [ c ] / 9.0f ) * sharpen, 0.0f, alpha ) / safe );

			lumetri_finish ( values, static_cast < float > ( width ), static_cast < float > ( height ), static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f, rgb );

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = draw::to_linear ( rgb [ c ] ) * alpha;

			pixel [ 3 ] = alpha;
		}
	}
}

void fx::lumetri_add ( ) {
	const float basic [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
	const float color [ 4 ] = { 100.0f, 0.0f, 0.0f, 0.0f };
	const float vignette [ 4 ] = { 0.0f, 50.0f, 0.0f, 50.0f };
	kind& look = catalog_add ( "lumetri_color", "Lumetri color", "Color", "One grade in Lumetri's order: white balance and tone, saturation, vibrance, faded film and sharpening, a hue band that shifts hue, saturation and lightness, shadow, midtone and highlight wheels, and a vignette.", lumetri_color );

	with_values ( look, "basic", basic, -100.0f, 100.0f, "Temperature, tint, exposure in stops and contrast" );
	with_values ( look, "tone", basic, -100.0f, 100.0f, "Highlights, shadows, whites and blacks" );
	with_values ( look, "creative", color, -100.0f, 200.0f, "Saturation in percent, vibrance, faded film and sharpen" );
	with_values ( look, "shadow_wheel", basic, -100.0f, 100.0f, "Red, green and blue pushed into the shadows, then their lightness" );
	with_values ( look, "midtone_wheel", basic, -100.0f, 100.0f, "Red, green and blue pushed into the midtones, then their lightness" );
	with_values ( look, "highlight_wheel", basic, -100.0f, 100.0f, "Red, green and blue pushed into the highlights, then their lightness" );
	with_values ( look, "hue_curves", basic, -360.0f, 360.0f, "Center hue in degrees, then saturation, hue shift in degrees and lightness for the hues around it" );
	with_values ( look, "vignette", vignette, -100.0f, 100.0f, "Amount, midpoint, roundness and feather" );
	with_shade ( look,
		"c = encode(under / max(under.w, 0.00000001)); lumas = vec(0.2126, 0.7152, 0.0722, 0);"
		"gain = exp2(clamp(p0.z, -5, 5)); warm = clamp(p0.x, -100, 100) * 0.003; green = clamp(p0.y, -100, 100) * 0.003;"
		"c = clamp(encode(decode(c) * vec(gain * (1 + warm), gain * (1 - green), gain * (1 - warm), 0)), 0, 1);"
		"c = clamp((c - 0.5) * (1 + clamp(p0.w, -100, 100) / 100) + 0.5, 0, 1);"
		"light = dot3(c, lumas); t = clamp((light - 0.5) / 0.5, 0, 1); bright = t * t * (3 - 2 * t); t = clamp(light / 0.5, 0, 1); dark = 1 - t * t * (3 - 2 * t);"
		"white = 1 - clamp(p1.z, -100, 100) / 100 * 0.25; black = -clamp(p1.w, -100, 100) / 100 * 0.25;"
		"c = clamp(c + clamp(p1.x, -100, 100) / 200 * bright + clamp(p1.y, -100, 100) / 200 * dark, 0, 1);"
		"c = clamp((c - black) / (white - black), 0, 1);"
		"light = dot3(c, lumas); c = clamp(light + (c - light) * (clamp(p2.x, 0, 200) / 100), 0, 1);"
		"push = 1 + clamp(p2.y, -100, 100) / 100 * (1 - (max(c.x, max(c.y, c.z)) - min(c.x, min(c.y, c.z))));"
		"light = dot3(c, lumas); c = clamp(light + (c - light) * push, 0, 1);"
		"fade = clamp(p2.z / 100, 0, 1); c = c + (1 - c) * (1 - c) * (fade * 0.2);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);"
		"---"
		"k = clamp(p2.w, -100, 200) / 100; avg = 0;"
		"repeat j from -1 to 1 { repeat i from -1 to 1 { avg = avg + fetch_edge(in0, i, j); } }"
		"a = under.w; s = under + (under - avg / 9) * k;"
		"c = encode(vec(clamp(s.x, 0, a), clamp(s.y, 0, a), clamp(s.z, 0, a), 0) / max(a, 0.00000001));"
		"h = to_hsl(c); d = h.x - p6.x; d = d - 360 * floor((d + 180) / 360);"
		"band = max(cos(d * 3.14159265 / 180), 0); band = band * band; sat = h.y;"
		"hue = h.x + band * clamp(p6.z, -180, 180); hue = hue - 360 * floor(hue / 360);"
		"c = from_hsl(vec(hue, clamp(sat * (1 + band * clamp(p6.y, -100, 100) / 100), 0, 1), clamp(h.z + band * sat * clamp(p6.w, -100, 100) / 200, 0, 1), 0));"
		"light = dot3(c, vec(0.2126, 0.7152, 0.0722, 0)); ws = (1 - light) * (1 - light); wm = 2 * light * (1 - light); wh = light * light;"
		"shift = (clamp(p3, -100, 100) + clamp(p3.w, -100, 100)) / 100 * 0.2 * ws + (clamp(p4, -100, 100) + clamp(p4.w, -100, 100)) / 100 * 0.2 * wm + (clamp(p5, -100, 100) + clamp(p5.w, -100, 100)) / 100 * 0.2 * wh;"
		"c = clamp(c + shift, 0, 1);"
		"diag = sqrt(size.x * size.x + size.y * size.y); rnd = clamp(p7.z / 100, 0, 1); q = 2 + max(-p7.z, 0) / 100 * 6;"
		"ax = mix((pos.x + 0.5 - size.x * 0.5) / (size.x * 0.5), (pos.x + 0.5 - size.x * 0.5) / (diag * 0.5), rnd);"
		"ay = mix((pos.y + 0.5 - size.y * 0.5) / (size.y * 0.5), (pos.y + 0.5 - size.y * 0.5) / (diag * 0.5), rnd);"
		"reach = pow(pow(max(abs(ax), 0.000001), q) + pow(max(abs(ay), 0.000001), q), 1 / q);"
		"edge = clamp((reach - (0.2 + clamp(p7.y, 0, 100) / 100)) / max(p7.w / 100, 0.01) + 0.5, 0, 1); edge = edge * edge * (3 - 2 * edge);"
		"amount = clamp(p7.x, -100, 100) / 100;"
		"c = c + (step(0, amount) - c) * (abs(amount) * edge);"
		"rgb = decode(c) * a; out = vec(rgb.x, rgb.y, rgb.z, a);" );
}