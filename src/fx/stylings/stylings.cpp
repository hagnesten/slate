#include "fx/stylings/stylings.h"
#include "fx/directed_blurs/directed_blurs.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::hex_cell ( float x, float y, float radius, float* out ) {
	float q = ( 0.57735027f * x - 0.33333333f * y ) / radius;
	float r = ( 0.66666667f * y ) / radius;
	float s = -q - r;
	float rq = base::floor ( q + 0.5f );
	float rr = base::floor ( r + 0.5f );
	float rs = base::floor ( s + 0.5f );
	float dq = base::absolute ( rq - q );
	float dr = base::absolute ( rr - r );
	float ds = base::absolute ( rs - s );

	if ( dq > dr && dq > ds )
		rq = -rr - rs;
	else if ( dr > ds )
		rr = -rq - rs;

	out [ 0 ] = radius * 1.73205081f * ( rq + rr * 0.5f );
	out [ 1 ] = radius * 1.5f * rr;
}

void fx::hex_tile_source ( const float values [ param_room ] [ 4 ], float width, float height, float px, float py, float* out ) {
	float radius = base::most ( values [ 0 ] [ 0 ], 2.0f );
	float cx = width * values [ 1 ] [ 0 ] / 100.0f;
	float cy = height * values [ 1 ] [ 1 ] / 100.0f;
	float turn = values [ 2 ] [ 0 ] * base::pi / 180.0f;
	float smear = base::clamp ( values [ 3 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	turn -= 2.0f * base::pi * base::floor ( turn / ( 2.0f * base::pi ) );

	float c = base::cosine ( turn );
	float s = base::sine ( turn );
	float dx = px - cx;
	float dy = py - cy;
	float lx = dx * c + dy * s;
	float ly = -dx * s + dy * c;
	float middle [ 2 ];

	hex_cell ( lx, ly, radius, middle );

	float ox = base::mix ( lx - middle [ 0 ], lx, smear );
	float oy = base::mix ( ly - middle [ 1 ], ly, smear );

	out [ 0 ] = cx + ox * c - oy * s;
	out [ 1 ] = cy + ox * s + oy * c;
}

void fx::hex_tile ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float found [ 2 ];

			hex_tile_source ( values, static_cast < float > ( picture.width ), static_cast < float > ( picture.height ), static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f, found );
			draw::canvas_sample ( source, found [ 0 ], found [ 1 ], picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

float fx::smoothie_property ( const float* pixel, int32_t property ) {
	float safe = base::most ( pixel [ 3 ], 0.00000001f );
	float rgb [ 3 ] = { draw::to_encoded ( pixel [ 0 ] / safe ), draw::to_encoded ( pixel [ 1 ] / safe ), draw::to_encoded ( pixel [ 2 ] / safe ) };
	float hsl [ 3 ];

	if ( property == 0 )
		return luma_of ( rgb );

	if ( property <= 3 )
		return rgb [ property - 1 ];

	if ( property == 4 )
		return pixel [ 3 ];

	to_hsl ( rgb, hsl );

	return property == 5 ? hsl [ 0 ] / 360.0f : base::clamp ( hsl [ 1 ], 0.0f, 1.0f );
}

void fx::smoothie_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], base::list < float >& table ) {
	draw::canvas soft;
	int32_t reach = blur_reach ( values [ 1 ] [ 0 ] );
	float ax = static_cast < float > ( picture.width ) * values [ 2 ] [ 0 ] / 100.0f;
	float ay = static_cast < float > ( picture.height ) * values [ 2 ] [ 1 ] / 100.0f;
	float bx = static_cast < float > ( picture.width ) * values [ 3 ] [ 0 ] / 100.0f;
	float by = static_cast < float > ( picture.height ) * values [ 3 ] [ 1 ] / 100.0f;
	int32_t count = picture.width * picture.height;

	copy_canvas ( picture, soft );
	blur_plane ( soft.rgba.data ( ), soft.width, soft.height, 4, reach, reach, true );
	table.resize ( ( smoothie_steps + count ) * 4 );

	for ( int32_t k = 0; k < smoothie_steps; k++ ) {
		float along = static_cast < float > ( k ) / static_cast < float > ( smoothie_steps - 1 );

		draw::canvas_sample ( soft, base::mix ( ax, bx, along ), base::mix ( ay, by, along ), table.data ( ) + k * 4 );
	}

	for ( int32_t i = 0; i < count * 4; i++ )
		table [ smoothie_steps * 4 + i ] = soft.rgba [ i ];
}

void fx::mr_smoothie ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	int32_t property = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 0 ] [ 0 ] + 0.5f ), 0.0f, 6.0f ) );
	float loops = base::clamp ( base::floor ( values [ 5 ] [ 0 ] + 0.5f ), 1.0f, 64.0f );
	float phase = values [ 4 ] [ 0 ] / 360.0f;
	bool flip = values [ 6 ] [ 0 ] >= 0.5f;

	smoothie_table ( picture, values, table );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float t = smoothie_property ( table.data ( ) + ( smoothie_steps + i ) * 4, property ) * loops + phase;

		t -= base::floor ( t );
		t = flip ? 1.0f - t : t;

		float spot = t * static_cast < float > ( smoothie_steps - 1 );
		float whole = base::least ( base::floor ( spot ), static_cast < float > ( smoothie_steps - 2 ) );
		int32_t at = static_cast < int32_t > ( whole );
		float keep = pixel [ 3 ];
		float mixed [ 4 ];

		for ( int32_t c = 0; c < 4; c++ )
			mixed [ c ] = base::mix ( table [ at * 4 + c ], table [ at * 4 + 4 + c ], spot - whole );

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = base::least ( mixed [ c ] / base::most ( mixed [ 3 ], 0.00000001f ), 1.0f ) * keep;
	}
}

void fx::mr_smoothie_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	smoothie_table ( picture, values, table );
}

void fx::plastic_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], base::list < float >& table ) {
	int32_t count = picture.width * picture.height;
	int32_t reach = blur_reach ( values [ 1 ] [ 0 ] );
	float cut = base::clamp ( values [ 2 ] [ 0 ] / 100.0f, 0.0f, 0.99f );

	table.resize ( count * 4 );

	for ( int32_t i = 0; i < count; i++ ) {
		const float* pixel = picture.rgba.data ( ) + i * 4;
		float safe = base::most ( pixel [ 3 ], 0.00000001f );
		float rgb [ 3 ] = { draw::to_encoded ( pixel [ 0 ] / safe ), draw::to_encoded ( pixel [ 1 ] / safe ), draw::to_encoded ( pixel [ 2 ] / safe ) };

		table [ i * 4 ] = base::most ( luma_of ( rgb ) * pixel [ 3 ] - cut, 0.0f ) / ( 1.0f - cut );
		table [ i * 4 + 1 ] = 0.0f;
		table [ i * 4 + 2 ] = 0.0f;
		table [ i * 4 + 3 ] = 0.0f;
	}

	blur_plane ( table.data ( ), picture.width, picture.height, 4, reach, reach, true );
}

void fx::plastic_light ( const float values [ param_room ] [ 4 ], float* light ) {
	float turn = values [ 3 ] [ 0 ] * base::pi / 180.0f;

	turn -= 2.0f * base::pi * base::floor ( turn / ( 2.0f * base::pi ) );

	float lx = base::cosine ( turn ) * 0.70710678f;
	float ly = base::sine ( turn ) * 0.70710678f;
	float lz = 0.70710678f;
	float hz = lz + 1.0f;
	float size = base::root ( lx * lx + ly * ly + hz * hz );

	light [ 0 ] = lx;
	light [ 1 ] = ly;
	light [ 2 ] = lz;
	light [ 3 ] = values [ 0 ] [ 0 ] / 100.0f * 20.0f;
	light [ 4 ] = lx / size;
	light [ 5 ] = ly / size;
	light [ 6 ] = hz / size;
	light [ 7 ] = 2.0f + ( 1.0f - base::clamp ( values [ 7 ] [ 0 ] / 100.0f, 0.0f, 1.0f ) ) * 100.0f;
}

void fx::plastic ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	float light [ 8 ];
	int32_t width = picture.width;
	int32_t height = picture.height;
	float intensity = values [ 4 ] [ 0 ] / 100.0f;
	float ambient = values [ 5 ] [ 0 ] / 100.0f;
	float specular = values [ 6 ] [ 0 ] / 100.0f;

	plastic_table ( picture, values, table );
	plastic_light ( values, light );

	for ( int32_t y = 0; y < height; y++ ) {
		for ( int32_t x = 0; x < width; x++ ) {
			float gx = ( table [ ( y * width + base::least ( x + 1, width - 1 ) ) * 4 ] - table [ ( y * width + base::most ( x - 1, 0 ) ) * 4 ] ) * 0.5f;
			float gy = ( table [ ( base::least ( y + 1, height - 1 ) * width + x ) * 4 ] - table [ ( base::most ( y - 1, 0 ) * width + x ) * 4 ] ) * 0.5f;
			float nx = -gx * light [ 3 ];
			float ny = -gy * light [ 3 ];
			float inverse = 1.0f / base::root ( nx * nx + ny * ny + 1.0f );
			float lit = base::most ( ( nx * light [ 0 ] + ny * light [ 1 ] + light [ 2 ] ) * inverse, 0.0f );
			float shine = base::power ( base::most ( ( nx * light [ 4 ] + ny * light [ 5 ] + light [ 6 ] ) * inverse, 0.0f ), light [ 7 ] ) * specular;
			float* pixel = picture.rgba.data ( ) + ( y * width + x ) * 4;

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::clamp ( pixel [ c ] * ( ambient + lit * intensity ) + shine * pixel [ 3 ], 0.0f, pixel [ 3 ] );
		}
	}
}

void fx::plastic_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	plastic_table ( picture, values, table );
	plastic_light ( values, extra );
}

void fx::stylings_add ( ) {
	kind& hex = catalog_add ( "hex_tile", "Hex tile", "Stylize", "Tiles the layer in hexagons that repeat its middle hexagon, turned and centered anywhere, with smearing back toward the untiled picture.", hex_tile );

	with_number ( hex, "radius", 60.0f, 2.0f, 4000.0f, "Size of a hexagon from its center to a corner, in pixels" );
	with_point ( hex, "center", 50.0f, 50.0f, "Center of the tiling, in percent of width and height" );
	with_number ( hex, "rotate", 0.0f, -3600.0f, 3600.0f, "Turn of the tiling, in degrees" );
	with_number ( hex, "smearing", 0.0f, 0.0f, 100.0f, "How far each tile slides back to its own part of the picture, in percent" );
	with_shade ( hex,
		"spot = pos + 0.5; area = size; radius = max(p0.x, 2);"
		"cx = area.x * p1.x / 100; cy = area.y * p1.y / 100;"
		"a = p2.x * 3.14159265 / 180; a = a - 6.2831853 * floor(a / 6.2831853); c = cos(a); s = sin(a);"
		"dx = spot.x - cx; dy = spot.y - cy; lx = dx * c + dy * s; ly = -dx * s + dy * c;"
		"q = (0.57735027 * lx - 0.33333333 * ly) / radius; r = (0.66666667 * ly) / radius; w = -q - r;"
		"rq = floor(q + 0.5); rr = floor(r + 0.5); rw = floor(w + 0.5);"
		"dq = abs(rq - q); dr = abs(rr - r); dw = abs(rw - w);"
		"fq = (1 - step(dq, dr)) * (1 - step(dq, dw)); fr = (1 - fq) * (1 - step(dr, dw));"
		"rq = mix(rq, -rr - rw, fq); rr = mix(rr, -rq - rw, fr);"
		"mx = radius * 1.73205081 * (rq + rr * 0.5); my = radius * 1.5 * rr;"
		"sm = clamp(p3.x / 100, 0, 1); ox = mix(lx - mx, lx, sm); oy = mix(ly - my, ly, sm);"
		"out = sample(vec(cx + ox * c - oy * s, cy + ox * s + oy * c, 0, 0));" );

	kind& smooth = catalog_add ( "mr_smoothie", "Mr. Smoothie", "Stylize", "Recolors the layer with a smooth, liquid palette taken from a line across the picture, indexed by a softened brightness, channel, hue or saturation.", mr_smoothie );

	with_number ( smooth, "property", 0.0f, 0.0f, 6.0f, "Value that picks the color: 0 luminance, 1 red, 2 green, 3 blue, 4 alpha, 5 hue, 6 saturation" );
	with_number ( smooth, "smoothness", 16.0f, 0.0f, 500.0f, "How much the picture is softened first, in pixels" );
	with_point ( smooth, "sample_a", 20.0f, 50.0f, "Start of the line the palette is taken from, in percent of width and height" );
	with_point ( smooth, "sample_b", 80.0f, 50.0f, "End of that line, in percent of width and height" );
	with_number ( smooth, "phase", 0.0f, -36000.0f, 36000.0f, "Shifts the palette, in degrees; key it to make the colors flow" );
	with_number ( smooth, "color_loop", 2.0f, 1.0f, 64.0f, "How many times the palette repeats" );
	with_number ( smooth, "flip", 0.0f, 0.0f, 1.0f, "1 runs the palette the other way" );
	with_shade ( smooth,
		"b = item(256 + pos.y * size.x + pos.x); p = clamp(floor(p0.x + 0.5), 0, 6);"
		"c = encode(b / max(b.w, 0.00000001)); h = to_hsl(c);"
		"v = dot3(c, vec(0.2126, 0.7152, 0.0722, 0));"
		"v = mix(v, c.x, step(0.5, p)); v = mix(v, c.y, step(1.5, p)); v = mix(v, c.z, step(2.5, p)); v = mix(v, b.w, step(3.5, p));"
		"v = mix(v, h.x / 360, step(4.5, p)); v = mix(v, clamp(h.y, 0, 1), step(5.5, p));"
		"t = v * clamp(floor(p5.x + 0.5), 1, 64) + p4.x / 360; t = t - floor(t); t = mix(t, 1 - t, step(0.5, p6.x));"
		"spot = t * 255; whole = min(floor(spot), 254);"
		"m = mix(item(whole), item(whole + 1), spot - whole); k = m / max(m.w, 0.00000001);"
		"out = vec(min(k.x, 1) * under.w, min(k.y, 1) * under.w, min(k.z, 1) * under.w, under.w);" );
	prepare_named ( "mr_smoothie", mr_smoothie_prepare );

	kind& shiny = catalog_add ( "plastic", "Plastic", "Stylize", "Raises the layer into a lit plastic relief shaped by its own brightness, with height, softness, cut, light direction and strength, ambient light, highlight and roughness.", plastic );

	with_number ( shiny, "height", 50.0f, -400.0f, 400.0f, "How tall the relief is, in percent" );
	with_number ( shiny, "softness", 4.0f, 0.0f, 400.0f, "How rounded the relief is, in pixels" );
	with_number ( shiny, "cut_min", 0.0f, 0.0f, 99.0f, "Brightness below which the surface stays flat, in percent" );
	with_number ( shiny, "light_direction", -45.0f, -3600.0f, 3600.0f, "Direction the light comes from, in degrees" );
	with_number ( shiny, "light_intensity", 100.0f, 0.0f, 400.0f, "Strength of the light, in percent" );
	with_number ( shiny, "ambient", 40.0f, 0.0f, 400.0f, "Light that reaches every part, in percent" );
	with_number ( shiny, "specular", 60.0f, 0.0f, 400.0f, "Strength of the highlight, in percent" );
	with_number ( shiny, "roughness", 20.0f, 0.0f, 100.0f, "How broad and dull the highlight is, in percent" );
	with_shade ( shiny,
		"w = size.x; h = size.y; row = pos.y * w;"
		"gx = (item(row + min(pos.x + 1, w - 1)).x - item(row + max(pos.x - 1, 0)).x) * 0.5;"
		"gy = (item(min(pos.y + 1, h - 1) * w + pos.x).x - item(max(pos.y - 1, 0) * w + pos.x).x) * 0.5;"
		"nx = -gx * p8.w; ny = -gy * p8.w; inv = 1 / sqrt(nx * nx + ny * ny + 1);"
		"lit = max((nx * p8.x + ny * p8.y + p8.z) * inv, 0);"
		"shine = pow(max((nx * p9.x + ny * p9.y + p9.z) * inv, 0), p9.w) * (p6.x / 100);"
		"rgb = clamp(under * (p5.x / 100 + lit * (p4.x / 100)) + shine * under.w, 0, under.w);"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );
	prepare_named ( "plastic", plastic_prepare );
}