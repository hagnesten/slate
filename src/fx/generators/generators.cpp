#include "fx/generators/generators.h"
#include "fx/blend_picks/blend_picks.h"
#include "fx/directed_blurs/directed_blurs.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::fractal_color ( const float values [ param_room ] [ 4 ], float px, float py, float width, float height, float* out ) {
	float k = 3.0f / ( height * base::most ( values [ 2 ] [ 0 ], 0.0001f ) / 100.0f );
	float ax = values [ 1 ] [ 0 ] + ( px - width * 0.5f ) * k;
	float ay = values [ 1 ] [ 1 ] + ( py - height * 0.5f ) * k;
	float set = base::clamp ( base::floor ( values [ 0 ] [ 0 ] + 0.5f ), 0.0f, 3.0f );
	float inverse = set >= 1.5f ? 1.0f : 0.0f;
	float julia = ( set >= 0.5f && set < 1.5f ) || set >= 2.5f ? 1.0f : 0.0f;
	float r2 = base::most ( ax * ax + ay * ay, 0.000000000001f );
	float bx = base::mix ( ax, ax / r2, inverse );
	float by = base::mix ( ay, -ay / r2, inverse );
	float zx = base::mix ( 0.0f, bx, julia );
	float zy = base::mix ( 0.0f, by, julia );
	float cx = base::mix ( bx, values [ 3 ] [ 0 ], julia );
	float cy = base::mix ( by, values [ 3 ] [ 1 ], julia );
	float done = 0.0f;
	float n = 0.0f;
	int32_t limit = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 4 ] [ 0 ] + 0.5f ), 1.0f, 512.0f ) );

	for ( int32_t i = 0; i < limit; i++ ) {
		float nx = zx * zx - zy * zy + cx;
		float ny = 2.0f * zx * zy + cy;
		float go = 1.0f - done;

		zx = base::mix ( zx, nx, go );
		zy = base::mix ( zy, ny, go );

		float size = zx * zx + zy * zy;
		float gone = go * ( size > 256.0f ? 1.0f : 0.0f );

		n = base::mix ( n, static_cast < float > ( i + 1 ), gone );
		done = base::most ( done, gone );
	}

	float size = zx * zx + zy * zy;
	float mu = n + 1.0f - base::logarithm ( base::most ( 0.5f * base::logarithm ( base::most ( size, 1.0001f ) ) * 1.44269504f, 0.0001f ) ) * 1.44269504f;
	float t = mu / base::most ( values [ 6 ] [ 0 ], 0.01f ) + values [ 7 ] [ 0 ] / 360.0f;
	int32_t palette = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 5 ] [ 0 ] + 0.5f ), 0.0f, 3.0f ) );
	float shade [ 3 ];

	t -= base::floor ( t );

	if ( palette == 0 ) {
		float hsl [ 3 ] = { t * 360.0f, 1.0f, 0.5f };

		from_hsl ( hsl, shade );
	} else if ( palette == 1 ) {
		shade [ 0 ] = shade [ 1 ] = shade [ 2 ] = t;
	} else if ( palette == 2 ) {
		shade [ 0 ] = shade [ 1 ] = shade [ 2 ] = t >= 0.5f ? 1.0f : 0.0f;
	} else {
		shade [ 0 ] = base::clamp ( 3.0f * t, 0.0f, 1.0f );
		shade [ 1 ] = base::clamp ( 3.0f * t - 1.0f, 0.0f, 1.0f );
		shade [ 2 ] = base::clamp ( 3.0f * t - 2.0f, 0.0f, 1.0f );
	}

	for ( int32_t c = 0; c < 3; c++ )
		out [ c ] = draw::to_linear ( shade [ c ] * done );

	out [ 3 ] = 1.0f;
}

void fx::fractal ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	for ( int32_t y = 0; y < picture.height; y++ )
		for ( int32_t x = 0; x < picture.width; x++ )
			fractal_color ( values, static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f, static_cast < float > ( picture.width ), static_cast < float > ( picture.height ), picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
}

void fx::light_burst ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float cx = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float cy = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	float strength = values [ 1 ] [ 0 ] / 100.0f;
	float reach = values [ 2 ] [ 0 ] / 100.0f;
	int32_t burst = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 3 ] [ 0 ] + 0.5f ), 0.0f, 2.0f ) );
	bool tinted = values [ 4 ] [ 0 ] >= 0.5f;
	float tint [ 3 ];

	plain_color ( values [ 5 ], tint );
	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;
			float vx = cx - px;
			float vy = cy - py;
			float sum [ 4 ] = { };
			float weights = 0.0f;
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			for ( int32_t k = 0; k < burst_taps; k++ ) {
				float f = static_cast < float > ( k ) / static_cast < float > ( burst_taps - 1 );
				float w = burst == 0 ? 1.0f : burst == 1 ? 1.0f - f : f;
				float seen [ 4 ];

				draw::canvas_sample ( source, px + vx * reach * f, py + vy * reach * f, seen );

				for ( int32_t c = 0; c < 4; c++ )
					sum [ c ] += seen [ c ] * w;

				weights += w;
			}

			float rays [ 4 ];

			for ( int32_t c = 0; c < 4; c++ )
				rays [ c ] = sum [ c ] / base::most ( weights, 0.000001f );

			if ( tinted ) {
				float level = rays [ 0 ] * 0.2126f + rays [ 1 ] * 0.7152f + rays [ 2 ] * 0.0722f;

				for ( int32_t c = 0; c < 3; c++ )
					rays [ c ] = tint [ c ] * level;
			}

			for ( int32_t c = 0; c < 4; c++ )
				pixel [ c ] = base::clamp ( pixel [ c ] + rays [ c ] * strength, 0.0f, 1.0f );

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::least ( pixel [ c ], pixel [ 3 ] );
		}
	}
}

void fx::radio_table ( const float values [ param_room ] [ 4 ], const context& when, base::list < float >& table ) {
	double rate = base::most ( values [ 2 ] [ 0 ], 0.001f );
	double life = base::most ( values [ 4 ] [ 0 ], 0.001f );
	float spin = values [ 5 ] [ 0 ] * base::pi / 180.0f;
	int64_t last = static_cast < int64_t > ( base::floor_wide ( when.time * rate ) );

	table.clear ( );

	for ( int64_t k = last; k >= 0 && table.count ( ) < radio_most * 4; k-- ) {
		double age = when.time - static_cast < double > ( k ) / rate;

		if ( age > life )
			break;

		if ( age < 0.0 )
			continue;

		float part = static_cast < float > ( age / life );
		float turn = spin * static_cast < float > ( age );

		turn -= 2.0f * base::pi * base::floor ( turn / ( 2.0f * base::pi ) );
		table.push ( values [ 3 ] [ 0 ] * static_cast < float > ( age ) );
		table.push ( turn );
		table.push ( base::most ( base::mix ( values [ 7 ] [ 0 ], values [ 7 ] [ 1 ], part ), 0.1f ) * 0.5f );
		table.push ( base::clamp ( part / 0.1f, 0.0f, 1.0f ) * ( 1.0f - part ) );
	}
}

float fx::radio_cover ( const base::list < float >& table, float sides, float px, float py ) {
	float made = 0.0f;
	float n = base::floor ( sides + 0.5f );
	float polygon = n >= 2.5f ? 1.0f : 0.0f;
	float sector = 6.2831853f / base::most ( n, 3.0f );
	float lean = base::cosine ( 3.14159265f / base::most ( n, 3.0f ) );
	float reach = base::root ( px * px + py * py );
	float facing = base::angle_of ( py, px );

	for ( int32_t k = 0; k + 3 < table.count ( ); k += 4 ) {
		float th = facing - table [ k + 1 ];
		float local = th - sector * base::floor ( th / sector ) - sector * 0.5f;
		float flat = reach * base::cosine ( local ) - table [ k ] * lean;
		float d = base::mix ( reach - table [ k ], flat, polygon );
		float cover = base::clamp ( table [ k + 2 ] - base::absolute ( d ) + 0.5f, 0.0f, 1.0f ) * table [ k + 3 ];

		made = made + cover * ( 1.0f - made );
	}

	return made;
}

void fx::radio_waves ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	float shade [ 3 ];
	float ox = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float oy = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;

	radio_table ( values, when, table );
	plain_color ( values [ 6 ], shade );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float m = radio_cover ( table, values [ 1 ] [ 0 ], static_cast < float > ( x ) + 0.5f - ox, static_cast < float > ( y ) + 0.5f - oy );
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = shade [ c ] * m + pixel [ c ] * ( 1.0f - m );

			pixel [ 3 ] = m + pixel [ 3 ] * ( 1.0f - m );
		}
	}
}

void fx::radio_waves_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	radio_table ( values, when, table );

	if ( table.empty ( ) ) {
		table.push ( 0.0f );
		table.push ( 0.0f );
		table.push ( 0.0f );
		table.push ( 0.0f );
	}

	plain_color ( values [ 6 ], extra );
	extra [ 3 ] = static_cast < float > ( table.count ( ) / 4 );
}

void fx::threads_shade ( const float values [ param_room ] [ 4 ], float width, float height, float px, float py, float* out ) {
	float across = base::most ( values [ 0 ] [ 0 ], 1.0f );
	float down = base::most ( values [ 1 ] [ 0 ], 1.0f );
	float overlaps = base::clamp ( base::floor ( values [ 2 ] [ 0 ] + 0.5f ), 1.0f, 16.0f );
	float turn = values [ 3 ] [ 0 ] * base::pi / 180.0f;
	float cover = base::clamp ( values [ 5 ] [ 0 ] / 100.0f, 0.01f, 1.0f );
	float shadow = base::clamp ( values [ 6 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float grain = base::clamp ( values [ 7 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	turn -= 2.0f * base::pi * base::floor ( turn / ( 2.0f * base::pi ) );

	float c = base::cosine ( turn );
	float s = base::sine ( turn );
	float dx = px - width * values [ 4 ] [ 0 ] / 100.0f;
	float dy = py - height * values [ 4 ] [ 1 ] / 100.0f;
	float u = dx * c + dy * s;
	float v = -dx * s + dy * c;
	float column = base::floor ( u / across );
	float row = base::floor ( v / down );
	float sx = u / across - column;
	float ty = v / down - row;
	float far_v = base::absolute ( sx - 0.5f ) / ( cover * 0.5f );
	float far_h = base::absolute ( ty - 0.5f ) / ( cover * 0.5f );
	float on_v = far_v < 1.0f ? 1.0f : 0.0f;
	float on_h = far_h < 1.0f ? 1.0f : 0.0f;
	float pair = base::floor ( column / overlaps ) + row;
	float top_h = pair - 2.0f * base::floor ( pair * 0.5f ) < 0.5f ? 1.0f : 0.0f;
	float show_h = on_h * ( 1.0f - on_v * ( 1.0f - top_h ) );
	float show_v = on_v * ( 1.0f - on_h * top_h );
	float wave_h = u / 6.0f + ty * 2.0f;
	float wave_v = v / 6.0f + sx * 2.0f;

	wave_h = ( wave_h - base::floor ( wave_h ) ) * 6.2831853f;
	wave_v = ( wave_v - base::floor ( wave_v ) ) * 6.2831853f;

	float lit_h = ( 1.0f - shadow * far_h * far_h ) * ( 1.0f - grain * 0.5f * ( 0.5f + 0.5f * base::sine ( wave_h ) ) );
	float lit_v = ( 1.0f - shadow * far_v * far_v ) * ( 1.0f - grain * 0.5f * ( 0.5f + 0.5f * base::sine ( wave_v ) ) );

	out [ 0 ] = base::most ( show_h, show_v );
	out [ 1 ] = show_h * lit_h + show_v * lit_v;
}

void fx::threads ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float found [ 2 ];
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			threads_shade ( values, static_cast < float > ( picture.width ), static_cast < float > ( picture.height ), static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f, found );

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] *= found [ 1 ];

			pixel [ 3 ] *= found [ 0 ];
		}
	}
}

bool fx::bucket_alike ( const float* seed, const float* pixel, int32_t selector, float tolerance ) {
	float own [ 3 ] = { };
	float theirs [ 3 ] = { };
	float far = 0.0f;

	color_get ( seed, own );
	color_get ( pixel, theirs );

	if ( selector <= 1 )
		for ( int32_t c = 0; c < 3; c++ )
			far = base::most ( far, base::absolute ( own [ c ] - theirs [ c ] ) );

	if ( selector == 0 || selector >= 3 )
		far = base::most ( far, base::absolute ( seed [ 3 ] - pixel [ 3 ] ) );

	if ( selector == 2 )
		far = pixel [ 3 ];

	return far <= tolerance;
}

void fx::bucket_mask ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], base::list < float >& mask ) {
	int32_t width = picture.width;
	int32_t height = picture.height;
	int32_t sx = static_cast < int32_t > ( base::floor ( static_cast < float > ( width ) * values [ 0 ] [ 0 ] / 100.0f ) );
	int32_t sy = static_cast < int32_t > ( base::floor ( static_cast < float > ( height ) * values [ 0 ] [ 1 ] / 100.0f ) );
	int32_t selector = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 1 ] [ 0 ] + 0.5f ), 0.0f, 4.0f ) );
	float tolerance = base::clamp ( values [ 2 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	base::list < int32_t > waiting;

	mask.resize ( width * height * 4 );

	for ( int32_t i = 0; i < mask.count ( ); i++ )
		mask [ i ] = 0.0f;

	if ( sx < 0 || sy < 0 || sx >= width || sy >= height )
		return;

	const float* seed = picture.rgba.data ( ) + ( sy * width + sx ) * 4;

	waiting.push ( sy * width + sx );
	mask [ ( sy * width + sx ) * 4 ] = 1.0f;

	while ( !waiting.empty ( ) ) {
		int32_t at = waiting.back ( );
		int32_t x = at % width;
		int32_t y = at / width;
		const int32_t steps [ 4 ] [ 2 ] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };

		waiting.resize ( waiting.count ( ) - 1 );

		for ( const int32_t* step : steps ) {
			int32_t nx = x + step [ 0 ];
			int32_t ny = y + step [ 1 ];

			if ( nx < 0 || ny < 0 || nx >= width || ny >= height || mask [ ( ny * width + nx ) * 4 ] > 0.5f )
				continue;

			if ( !bucket_alike ( seed, picture.rgba.data ( ) + ( ny * width + nx ) * 4, selector, tolerance ) )
				continue;

			mask [ ( ny * width + nx ) * 4 ] = 1.0f;
			waiting.push ( ny * width + nx );
		}
	}

	int32_t reach = blur_reach ( values [ 5 ] [ 0 ] );

	if ( reach > 0 )
		blur_plane ( mask.data ( ), width, height, 4, reach, reach, false );
}

void fx::paint_bucket ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > mask;
	float shade [ 3 ];
	float strength = base::clamp ( values [ 4 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	int32_t style = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 6 ] [ 0 ] + 0.5f ), 0.0f, 2.0f ) );

	bucket_mask ( picture, values, mask );
	plain_color ( values [ 3 ], shade );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float m = mask [ i * 4 ] * strength;

		if ( style == 2 ) {
			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = shade [ c ] * m;

			pixel [ 3 ] = m;
		} else if ( style == 1 ) {
			float room = 1.0f - pixel [ 3 ];

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] += shade [ c ] * m * room;

			pixel [ 3 ] += m * room;
		} else {
			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = shade [ c ] * m + pixel [ c ] * ( 1.0f - m );

			pixel [ 3 ] = m + pixel [ 3 ] * ( 1.0f - m );
		}
	}
}

void fx::paint_bucket_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	bucket_mask ( picture, values, table );
	plain_color ( values [ 3 ], extra );
}

void fx::generators_add ( ) {
	kind& set = catalog_add ( "fractal", "Fractal", "Generate", "Draws the Mandelbrot or Julia set, plain or inverted, colored through a cycling palette.", fractal );

	with_number ( set, "set", 0.0f, 0.0f, 3.0f, "0 Mandelbrot, 1 Julia, 2 inverted Mandelbrot, 3 inverted Julia" );
	with_point ( set, "center", -0.5f, 0.0f, "Point of the complex plane at the middle of the layer" );
	with_number ( set, "zoom", 100.0f, 0.01f, 100000000.0f, "Magnification in percent; 100 fits the whole set in the height" );
	with_point ( set, "julia", -0.4f, 0.6f, "The constant of the Julia set" );
	with_number ( set, "escape_limit", 64.0f, 1.0f, 512.0f, "Most steps tried before a point counts as inside the set" );
	with_number ( set, "palette", 0.0f, 0.0f, 3.0f, "0 hue cycle, 1 lightness, 2 black and white, 3 fire" );
	with_number ( set, "cycle_steps", 24.0f, 0.01f, 10000.0f, "Steps for one trip through the palette" );
	with_number ( set, "cycle_offset", 0.0f, -36000.0f, 36000.0f, "Turns the palette, in degrees; key it to make the colors flow" );
	with_shade ( set,
		"spot = pos + 0.5; area = size;"
		"k = 3 / (area.y * max(p2.x, 0.0001) / 100);"
		"ax = p1.x + (spot.x - area.x * 0.5) * k; ay = p1.y + (spot.y - area.y * 0.5) * k;"
		"s = clamp(floor(p0.x + 0.5), 0, 3); inv = step(1.5, s); jul = step(0.5, s) * (1 - step(1.5, s)) + step(2.5, s);"
		"r2 = max(ax * ax + ay * ay, 0.000000000001);"
		"bx = mix(ax, ax / r2, inv); by = mix(ay, -ay / r2, inv);"
		"zx = mix(0, bx, jul); zy = mix(0, by, jul); cx = mix(bx, p3.x, jul); cy = mix(by, p3.y, jul);"
		"done = 0; n = 0; lim = clamp(floor(p4.x + 0.5), 1, 512);"
		"repeat i from 0 to lim - 1 {"
		"  nx = zx * zx - zy * zy + cx; ny = 2 * zx * zy + cy; go = 1 - done;"
		"  zx = mix(zx, nx, go); zy = mix(zy, ny, go);"
		"  gone = go * (1 - step(zx * zx + zy * zy, 256));"
		"  n = mix(n, i + 1, gone); done = max(done, gone);"
		"}"
		"m = zx * zx + zy * zy;"
		"mu = n + 1 - log2(max(0.5 * log2(max(m, 1.0001)), 0.0001));"
		"t = mu / max(p6.x, 0.01) + p7.x / 360; t = t - floor(t);"
		"c0 = from_hsl(vec(t * 360, 1, 0.5, 0)); c1 = vec(t, t, t, 0); c2 = step(0.5, c1);"
		"c3 = clamp(vec(3 * t, 3 * t - 1, 3 * t - 2, 0), 0, 1);"
		"pal = clamp(floor(p5.x + 0.5), 0, 3);"
		"col = mix(mix(mix(c0, c1, step(0.5, pal)), c2, step(1.5, pal)), c3, step(2.5, pal)) * done;"
		"rgb = decode(col);"
		"out = vec(rgb.x, rgb.y, rgb.z, 1);" );

	kind& burst = catalog_add ( "light_burst", "Light burst", "Generate", "Throws rays of the layer's own light out from a center, straight, fading or gathering toward the center, in the picture's colors or one color.", light_burst );

	with_point ( burst, "center", 50.0f, 50.0f, "Where the rays come from, in percent of width and height" );
	with_number ( burst, "intensity", 100.0f, 0.0f, 1000.0f, "Strength of the rays, in percent" );
	with_number ( burst, "ray_length", 50.0f, 0.0f, 100.0f, "Length of the rays toward the center, in percent" );
	with_number ( burst, "burst", 1.0f, 0.0f, 2.0f, "0 straight, 1 fade, 2 center" );
	with_number ( burst, "set_color", 0.0f, 0.0f, 1.0f, "1 paints the rays in one color" );
	with_color ( burst, "color", 0xFFE7A8, "Ray color when set_color is on" );
	with_shade ( burst,
		"spot = pos + 0.5; area = size;"
		"vx = area.x * p0.x / 100 - spot.x; vy = area.y * p0.y / 100 - spot.y; reach = p2.x / 100;"
		"b = clamp(floor(p3.x + 0.5), 0, 2); sum = 0; total = 0;"
		"repeat k from 0 to 31 {"
		"  f = k / 31; w = mix(mix(1, 1 - f, step(0.5, b)), f, step(1.5, b));"
		"  sum = sum + sample(vec(spot.x + vx * reach * f, spot.y + vy * reach * f, 0, 0)) * w; total = total + w;"
		"}"
		"rays = sum / max(total, 0.000001);"
		"level = rays.x * 0.2126 + rays.y * 0.7152 + rays.z * 0.0722;"
		"tinted = decode(p5) * level;"
		"rays = mix(rays, vec(tinted.x, tinted.y, tinted.z, rays.w), step(0.5, p4.x));"
		"r = clamp(under + rays * (p1.x / 100), 0, 1);"
		"out = vec(min(r.x, r.w), min(r.y, r.w), min(r.z, r.w), r.w);" );

	kind& radio = catalog_add ( "radio_waves", "Radio waves", "Generate", "Sends out rings or polygons from a producer point at a steady rate; they grow, spin, thin out and fade over their life.", radio_waves );

	with_point ( radio, "producer", 50.0f, 50.0f, "Where the waves start, in percent of width and height" );
	with_number ( radio, "sides", 0.0f, 0.0f, 64.0f, "0 for circles, or the number of sides of a polygon" );
	with_number ( radio, "frequency", 2.0f, 0.001f, 1000.0f, "Waves sent out each second" );
	with_number ( radio, "velocity", 300.0f, -100000.0f, 100000.0f, "How fast the waves grow, in pixels a second" );
	with_number ( radio, "lifespan", 3.0f, 0.001f, 1000.0f, "Seconds each wave lasts" );
	with_number ( radio, "spin", 0.0f, -36000.0f, 36000.0f, "How fast polygons turn, in degrees a second" );
	with_color ( radio, "color", 0xE6C34A, "Wave color" );
	with_point ( radio, "stroke_width", 8.0f, 2.0f, "Width of a new wave and of a dying one, in pixels" );
	with_shade ( radio,
		"px = pos.x + 0.5 - size.x * p0.x / 100; py = pos.y + 0.5 - size.y * p0.y / 100;"
		"n = floor(p1.x + 0.5); poly = step(2.5, n); sector = 6.2831853 / max(n, 3); lean = cos(3.14159265 / max(n, 3));"
		"reach = sqrt(px * px + py * py); facing = angle(vec(py, px, 0, 0)); m = 0;"
		"repeat k from 0 to p8.w - 1 {"
		"  w = item(k); th = facing - w.y;"
		"  local = th - sector * floor(th / sector) - sector * 0.5;"
		"  d = mix(reach - w.x, reach * cos(local) - w.x * lean, poly);"
		"  c = clamp(w.z - abs(d) + 0.5, 0, 1) * w.w;"
		"  m = m + c * (1 - m);"
		"}"
		"rgb = vec(p8.x, p8.y, p8.z, 0) * m + under * (1 - m);"
		"out = vec(rgb.x, rgb.y, rgb.z, m + under.w * (1 - m));" );
	prepare_named ( "radio_waves", radio_waves_prepare );

	kind& weave = catalog_add ( "threads", "Threads", "Generate", "Weaves the layer into threads running across and down, passing over and under each other, with rounded shading and a fiber texture.", threads );

	with_number ( weave, "width", 24.0f, 1.0f, 2000.0f, "Spacing of the threads running down, in pixels" );
	with_number ( weave, "height", 24.0f, 1.0f, 2000.0f, "Spacing of the threads running across, in pixels" );
	with_number ( weave, "overlaps", 1.0f, 1.0f, 16.0f, "How many threads one thread passes over before it goes under" );
	with_number ( weave, "direction", 0.0f, -3600.0f, 3600.0f, "Turn of the weave, in degrees" );
	with_point ( weave, "center", 50.0f, 50.0f, "Center of the weave, in percent of width and height" );
	with_number ( weave, "coverage", 80.0f, 1.0f, 100.0f, "How much of each cell the thread fills, in percent" );
	with_number ( weave, "shadowing", 50.0f, 0.0f, 100.0f, "How dark the threads get toward their edges, in percent" );
	with_number ( weave, "texture", 20.0f, 0.0f, 100.0f, "Strength of the fiber texture, in percent" );
	with_shade ( weave,
		"spot = pos + 0.5; area = size;"
		"across = max(p0.x, 1); down = max(p1.x, 1); ov = clamp(floor(p2.x + 0.5), 1, 16);"
		"a = p3.x * 3.14159265 / 180; a = a - 6.2831853 * floor(a / 6.2831853); c = cos(a); s = sin(a);"
		"cov = clamp(p5.x / 100, 0.01, 1); shadow = clamp(p6.x / 100, 0, 1); grain = clamp(p7.x / 100, 0, 1);"
		"dx = spot.x - area.x * p4.x / 100; dy = spot.y - area.y * p4.y / 100;"
		"u = dx * c + dy * s; v = -dx * s + dy * c;"
		"col = floor(u / across); row = floor(v / down); sx = u / across - col; ty = v / down - row;"
		"farv = abs(sx - 0.5) / (cov * 0.5); farh = abs(ty - 0.5) / (cov * 0.5);"
		"onv = 1 - step(1, farv); onh = 1 - step(1, farh);"
		"pair = floor(col / ov) + row; toph = 1 - step(0.5, pair - 2 * floor(pair * 0.5));"
		"showh = onh * (1 - onv * (1 - toph)); showv = onv * (1 - onh * toph);"
		"wh = u / 6 + ty * 2; wh = (wh - floor(wh)) * 6.2831853;"
		"wv = v / 6 + sx * 2; wv = (wv - floor(wv)) * 6.2831853;"
		"lith = (1 - shadow * farh * farh) * (1 - grain * 0.5 * (0.5 + 0.5 * sin(wh)));"
		"litv = (1 - shadow * farv * farv) * (1 - grain * 0.5 * (0.5 + 0.5 * sin(wv)));"
		"seen = max(showh, showv); lit = showh * lith + showv * litv;"
		"rgb = under * lit;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w * seen);" );

	kind& bucket = catalog_add ( "paint_bucket", "Paint bucket", "Generate", "Floods the area around a point with a color, spreading through pixels alike in color, straight color, transparency, opacity or alpha, with a soft edge.", paint_bucket );

	with_point ( bucket, "fill_point", 50.0f, 50.0f, "Where the fill starts, in percent of width and height" );
	with_number ( bucket, "fill_selector", 0.0f, 0.0f, 4.0f, "What must match: 0 color and alpha, 1 straight color, 2 transparency, 3 opacity, 4 alpha channel" );
	with_number ( bucket, "tolerance", 10.0f, 0.0f, 100.0f, "How different a pixel may be and still fill, in percent" );
	with_color ( bucket, "color", 0xE6C34A, "Fill color" );
	with_number ( bucket, "opacity", 100.0f, 0.0f, 100.0f, "Strength of the fill, in percent" );
	with_number ( bucket, "feather", 0.0f, 0.0f, 500.0f, "Softness of the fill's edge, in pixels" );
	with_number ( bucket, "blend", 0.0f, 0.0f, 2.0f, "0 over the picture, 1 behind it, 2 the fill alone" );
	with_shade ( bucket,
		"m = item(pos.y * size.x + pos.x).x * clamp(p4.x / 100, 0, 1);"
		"st = clamp(floor(p6.x + 0.5), 0, 2); fill = vec(p8.x, p8.y, p8.z, 1);"
		"over = fill * m + under * (1 - m);"
		"behind = under + fill * (m * (1 - under.w));"
		"out = mix(mix(over, behind, step(0.5, st)), fill * m, step(1.5, st));" );
	prepare_named ( "paint_bucket", paint_bucket_prepare );
}