#include "fx/directed_blurs/directed_blurs.h"
#include "fx/channel_math/channel_math.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

fx::blur_line_state fx::blur_line_now;

base::writer fx::shake_shade_text;

int32_t fx::blur_reach ( float radius ) {
	return base::clamp ( static_cast < int32_t > ( radius * 0.6f + 0.5f ), 0, 600 );
}

void fx::blur_line ( const float* source, int32_t count, int32_t step, int32_t reach, bool edge, float* out ) {
	int32_t size = count + reach * 6;
	float scale = 1.0f / static_cast < float > ( reach * 2 + 1 );

	if ( blur_line_now.work.count ( ) < size ) {
		blur_line_now.work.resize ( size );
		blur_line_now.spare.resize ( size );
	}

	float* work = blur_line_now.work.data ( );
	float* spare = blur_line_now.spare.data ( );

	for ( int32_t i = 0; i < size; i++ ) {
		int32_t at = i - reach * 3;

		work [ i ] = at >= 0 && at < count ? source [ at * step ] : edge ? source [ base::clamp ( at, 0, count - 1 ) * step ] : 0.0f;
	}

	for ( int32_t pass = 1; pass <= 3; pass++ ) {
		int32_t low = pass * reach;
		int32_t high = size - pass * reach;
		float sum = 0.0f;

		for ( int32_t j = low - reach; j <= low + reach; j++ )
			sum += work [ j ];

		for ( int32_t i = low; i < high; i++ ) {
			spare [ i ] = sum * scale;

			if ( i + 1 < high )
				sum += work [ i + reach + 1 ] - work [ i - reach ];
		}

		float* swap = work;

		work = spare;
		spare = swap;
	}

	for ( int32_t k = 0; k < count; k++ )
		out [ k * step ] = work [ k + reach * 3 ];
}

void fx::blur_plane ( float* plane, int32_t width, int32_t height, int32_t channels, int32_t reach_x, int32_t reach_y, bool edge ) {
	for ( int32_t y = 0; reach_x > 0 && y < height; y++ )
		for ( int32_t c = 0; c < channels; c++ )
			blur_line ( plane + static_cast < int64_t > ( y ) * width * channels + c, width, channels, reach_x, edge, plane + static_cast < int64_t > ( y ) * width * channels + c );

	for ( int32_t x = 0; reach_y > 0 && x < width; x++ )
		for ( int32_t c = 0; c < channels; c++ )
			blur_line ( plane + x * channels + c, height, width * channels, reach_y, edge, plane + x * channels + c );
}

void fx::cross_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > across = picture.rgba;
	base::list < float > down = picture.rgba;
	int32_t mode = base::clamp ( static_cast < int32_t > ( base::floor ( values [ 2 ] [ 0 ] + 0.5f ) ), 0, 5 );
	bool edge = values [ 3 ] [ 0 ] >= 0.5f;

	blur_plane ( across.data ( ), picture.width, picture.height, 4, blur_reach ( values [ 0 ] [ 0 ] ), 0, edge );
	blur_plane ( down.data ( ), picture.width, picture.height, 4, 0, blur_reach ( values [ 1 ] [ 0 ] ), edge );

	for ( int32_t i = 0; i < picture.rgba.count ( ); i++ ) {
		float a = across [ i ];
		float b = down [ i ];

		picture.rgba [ i ] = mode == 0 ? ( a + b ) * 0.5f : mode == 1 ? base::least ( a + b, 1.0f ) : mode == 2 ? a + b - a * b : mode == 3 ? a * b : mode == 4 ? base::most ( a, b ) : base::least ( a, b );
	}
}

float fx::vector_property ( const float* pixel, int32_t property ) {
	float safe = base::most ( pixel [ 3 ], 0.00000001f );
	float rgb [ 3 ] = { draw::to_encoded ( pixel [ 0 ] / safe ), draw::to_encoded ( pixel [ 1 ] / safe ), draw::to_encoded ( pixel [ 2 ] / safe ) };
	float hsl [ 3 ];

	if ( property <= 2 )
		return rgb [ property ];

	if ( property == 3 )
		return pixel [ 3 ];

	if ( property == 4 )
		return luma_of ( rgb );

	to_hsl ( rgb, hsl );

	return property == 5 ? hsl [ 2 ] : property == 6 ? hsl [ 0 ] / 360.0f : base::clamp ( hsl [ 1 ], 0.0f, 1.0f );
}

int32_t fx::vector_taps ( float amount ) {
	return base::clamp ( static_cast < int32_t > ( base::floor ( base::absolute ( amount ) * 0.5f ) ) + 1, 1, 48 );
}

void fx::vector_field ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, base::list < float >& field ) {
	draw::canvas source;
	base::list < float > map;
	int32_t width = picture.width;
	int32_t height = picture.height;
	int32_t type = base::clamp ( static_cast < int32_t > ( base::floor ( values [ 0 ] [ 0 ] + 0.5f ) ), 0, 4 );
	int32_t property = base::clamp ( static_cast < int32_t > ( base::floor ( values [ 5 ] [ 0 ] + 0.5f ) ), 0, 7 );
	float amount = values [ 1 ] [ 0 ];
	float turn = values [ 2 ] [ 0 ] * base::pi / 180.0f;
	float ridge = base::most ( values [ 3 ] [ 0 ] / 100.0f, 0.0001f );
	const draw::canvas& from = other_layer ( picture, values [ 4 ] [ 0 ], when, source ) ? source : picture;

	turn -= 2.0f * base::pi * base::floor ( turn / ( 2.0f * base::pi ) );

	float co = base::cosine ( turn );
	float so = base::sine ( turn );

	map.resize ( width * height );
	field.resize ( width * height * 4 );

	for ( int32_t i = 0; i < width * height; i++ )
		map [ i ] = vector_property ( from.rgba.data ( ) + i * 4, property );

	blur_plane ( map.data ( ), width, height, 1, blur_reach ( values [ 6 ] [ 0 ] ), blur_reach ( values [ 6 ] [ 0 ] ), true );

	for ( int32_t y = 0; y < height; y++ ) {
		for ( int32_t x = 0; x < width; x++ ) {
			float level = map [ y * width + x ];
			float gx = ( map [ y * width + base::least ( x + 1, width - 1 ) ] - map [ y * width + base::most ( x - 1, 0 ) ] ) * 0.5f;
			float gy = ( map [ base::least ( y + 1, height - 1 ) * width + x ] - map [ base::most ( y - 1, 0 ) * width + x ] ) * 0.5f;
			float size = base::root ( gx * gx + gy * gy );
			float nx = gx / base::most ( size, 0.000001f );
			float ny = gy / base::most ( size, 0.000001f );
			float dx = nx * co - ny * so;
			float dy = nx * so + ny * co;
			float length = amount * base::clamp ( size / ridge, 0.0f, 1.0f );

			if ( type == 1 )
				length = size >= 0.000001f ? amount : 0.0f;

			if ( type == 2 ) {
				float kept = dx;

				dx = -dy;
				dy = kept;
			}

			if ( type >= 3 ) {
				float angle = level * 2.0f * base::pi + turn;

				angle -= 2.0f * base::pi * base::floor ( angle / ( 2.0f * base::pi ) );
				dx = base::cosine ( angle );
				dy = base::sine ( angle );
				length = type == 3 ? amount : amount * level;
			}

			float* spot = field.data ( ) + ( y * width + x ) * 4;

			spot [ 0 ] = dx * length;
			spot [ 1 ] = dy * length;
			spot [ 2 ] = 0.0f;
			spot [ 3 ] = 0.0f;
		}
	}
}

void fx::vector_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > field;
	draw::canvas source;
	int32_t taps = vector_taps ( values [ 1 ] [ 0 ] );

	vector_field ( picture, values, when, field );
	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			const float* spot = field.data ( ) + ( y * picture.width + x ) * 4;
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float sum [ 4 ] = { };

			for ( int32_t t = -taps; t <= taps; t++ ) {
				float seen [ 4 ];
				float step = static_cast < float > ( t );
				float span = static_cast < float > ( 2 * taps );

				draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f + spot [ 0 ] * step / span, static_cast < float > ( y ) + 0.5f + spot [ 1 ] * step / span, seen );

				for ( int32_t c = 0; c < 4; c++ )
					sum [ c ] += seen [ c ];
			}

			for ( int32_t c = 0; c < 4; c++ )
				pixel [ c ] = sum [ c ] / static_cast < float > ( taps * 2 + 1 );
		}
	}
}

void fx::vector_blur_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	vector_field ( picture, values, when, table );
	extra [ 0 ] = static_cast < float > ( vector_taps ( values [ 1 ] [ 0 ] ) );
}

void fx::shake_luma ( const draw::canvas& from, base::list < float >& out, int32_t& width, int32_t& height ) {
	width = base::most ( from.width / 4, 1 );
	height = base::most ( from.height / 4, 1 );
	out.resize ( width * height );

	for ( int32_t y = 0; y < height; y++ ) {
		for ( int32_t x = 0; x < width; x++ ) {
			float sum = 0.0f;
			int32_t count = 0;

			for ( int32_t py = y * 4; py < base::least ( y * 4 + 4, from.height ); py++ ) {
				for ( int32_t px = x * 4; px < base::least ( x * 4 + 4, from.width ); px++ ) {
					const float* pixel = from.rgba.data ( ) + ( py * from.width + px ) * 4;

					sum += pixel [ 0 ] * 0.2126f + pixel [ 1 ] * 0.7152f + pixel [ 2 ] * 0.0722f;
					count++;
				}
			}

			out [ y * width + x ] = count > 0 ? sum / static_cast < float > ( count ) : 0.0f;
		}
	}
}

float fx::shake_cost ( const base::list < float >& a, const base::list < float >& b, int32_t width, int32_t height, int32_t dx, int32_t dy ) {
	float sum = 0.0f;
	int32_t count = 0;

	for ( int32_t y = base::most ( 0, -dy ); y < base::least ( height, height - dy ); y++ ) {
		for ( int32_t x = base::most ( 0, -dx ); x < base::least ( width, width - dx ); x++ ) {
			sum += base::absolute ( a [ y * width + x ] - b [ ( y + dy ) * width + x + dx ] );
			count++;
		}
	}

	return count * 4 >= width * height ? sum / static_cast < float > ( count ) : 1.0e30f;
}

bool fx::shake_offset ( const base::list < float >& a, const base::list < float >& b, int32_t width, int32_t height, int32_t reach, float* out ) {
	float best = 1.0e30f;
	int32_t best_x = 0;
	int32_t best_y = 0;

	for ( int32_t dy = -reach; dy <= reach; dy++ ) {
		for ( int32_t dx = -reach; dx <= reach; dx++ ) {
			float cost = shake_cost ( a, b, width, height, dx, dy );

			if ( cost < best ) {
				best = cost;
				best_x = dx;
				best_y = dy;
			}
		}
	}

	if ( best >= 1.0e29f )
		return false;

	float left = shake_cost ( a, b, width, height, best_x - 1, best_y );
	float right = shake_cost ( a, b, width, height, best_x + 1, best_y );
	float up = shake_cost ( a, b, width, height, best_x, best_y - 1 );
	float down = shake_cost ( a, b, width, height, best_x, best_y + 1 );
	float bend_x = left + right - 2.0f * best;
	float bend_y = up + down - 2.0f * best;

	out [ 0 ] = static_cast < float > ( best_x ) + ( left < 1.0e29f && right < 1.0e29f && bend_x > 0.0000001f ? base::clamp ( ( left - right ) / ( 2.0f * bend_x ), -0.5f, 0.5f ) : 0.0f );
	out [ 1 ] = static_cast < float > ( best_y ) + ( up < 1.0e29f && down < 1.0e29f && bend_y > 0.0000001f ? base::clamp ( ( up - down ) / ( 2.0f * bend_y ), -0.5f, 0.5f ) : 0.0f );

	return true;
}

void fx::shake_plan ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* plan ) {
	base::list < float > now;
	base::list < float > other;
	draw::canvas frame;
	int32_t width = 0;
	int32_t height = 0;
	int32_t reach = base::clamp ( static_cast < int32_t > ( base::ceil ( values [ 3 ] [ 0 ] / 4.0f ) ), 1, 32 );
	float sum [ 2 ] = { };
	int32_t found = 0;
	double gap = 1.0 / base::most ( when.rate, 1.0 );

	plan [ 0 ] = 0.0f;
	plan [ 1 ] = 0.0f;
	plan [ 2 ] = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	plan [ 3 ] = static_cast < float > ( base::clamp ( static_cast < int32_t > ( base::floor ( values [ 2 ] [ 0 ] + 0.5f ) ), 1, 8 ) );
	plan [ 4 ] = 1.0f;

	if ( !when.fetch )
		return;

	shake_luma ( picture, now, width, height );

	for ( int32_t side = -1; side <= 1; side += 2 ) {
		float moved [ 2 ];
		int32_t other_width = 0;
		int32_t other_height = 0;

		if ( !when.fetch ( when.from, when.time + gap * side, frame ) || frame.width != picture.width || frame.height != picture.height )
			continue;

		shake_luma ( frame, other, other_width, other_height );

		if ( !shake_offset ( now, other, width, height, reach, moved ) )
			continue;

		sum [ 0 ] += moved [ 0 ] * 4.0f * static_cast < float > ( side );
		sum [ 1 ] += moved [ 1 ] * 4.0f * static_cast < float > ( side );
		found++;
	}

	if ( found == 0 )
		return;

	float duration = base::clamp ( values [ 0 ] [ 0 ], 0.0f, 4.0f );

	plan [ 0 ] = sum [ 0 ] / static_cast < float > ( found ) * duration;
	plan [ 1 ] = sum [ 1 ] / static_cast < float > ( found ) * duration;
	plan [ 4 ] = static_cast < float > ( base::clamp ( static_cast < int32_t > ( base::floor ( base::root ( plan [ 0 ] * plan [ 0 ] + plan [ 1 ] * plan [ 1 ] ) * 0.5f ) ) + 1, 1, 32 ) );
}

void fx::shake_deblur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float plan [ 5 ];
	draw::canvas start;
	draw::canvas guess;

	shake_plan ( picture, values, when, plan );
	copy_canvas ( picture, start );

	int32_t taps = static_cast < int32_t > ( plan [ 4 ] );
	int32_t rounds = static_cast < int32_t > ( plan [ 3 ] );
	float span = static_cast < float > ( 2 * taps );

	for ( int32_t round = 0; round < rounds; round++ ) {
		copy_canvas ( picture, guess );

		for ( int32_t y = 0; y < picture.height; y++ ) {
			for ( int32_t x = 0; x < picture.width; x++ ) {
				float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
				const float* seen = start.rgba.data ( ) + ( y * picture.width + x ) * 4;
				float blur [ 4 ] = { };

				for ( int32_t t = -taps; t <= taps; t++ ) {
					float tap [ 4 ];
					float step = static_cast < float > ( t );

					draw::canvas_sample ( guess, static_cast < float > ( x ) + 0.5f + plan [ 0 ] * step / span, static_cast < float > ( y ) + 0.5f + plan [ 1 ] * step / span, tap );

					for ( int32_t c = 0; c < 4; c++ )
						blur [ c ] += tap [ c ];
				}

				float made [ 4 ];

				for ( int32_t c = 0; c < 4; c++ )
					made [ c ] = pixel [ c ] + ( seen [ c ] - blur [ c ] / static_cast < float > ( taps * 2 + 1 ) ) * plan [ 2 ];

				float alpha = base::clamp ( made [ 3 ], 0.0f, 1.0f );

				for ( int32_t c = 0; c < 3; c++ )
					pixel [ c ] = base::clamp ( made [ c ], 0.0f, alpha );

				pixel [ 3 ] = alpha;
			}
		}
	}
}

void fx::shake_deblur_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	shake_plan ( picture, values, when, extra );
}

void fx::directed_blurs_add ( ) {
	kind& cross = catalog_add ( "cross_blur", "Cross blur", "Blur", "Blurs across and down separately and combines the two, for a soft cross-shaped spread instead of an even round one.", cross_blur );

	with_number ( cross, "radius_x", 12.0f, 0.0f, 1000.0f, "Blur across, in pixels" );
	with_number ( cross, "radius_y", 12.0f, 0.0f, 1000.0f, "Blur down, in pixels" );
	with_number ( cross, "transfer_mode", 0.0f, 0.0f, 5.0f, "How the two blurs combine: 0 blend, 1 add, 2 screen, 3 multiply, 4 lighten, 5 darken" );
	with_number ( cross, "repeat_edges", 0.0f, 0.0f, 1.0f, "1 repeats the edge pixels outward so the borders do not fade" );
	with_shade ( cross,
		"r = clamp(floor(p0.x * 0.6 + 0.5), 0, 600); n = r * 2 + 1; rep = step(0.5, p3.x); sum = 0;"
		"repeat k from -3 * r to 3 * r {"
		"  s = k + 3 * r; a = s + 2; b = s - n + 2; c = s - 2 * n + 2; d = s - 3 * n + 2;"
		"  wt = a * (a - 1) * 0.5 * step(2, a) - 3 * b * (b - 1) * 0.5 * step(2, b) + 3 * c * (c - 1) * 0.5 * step(2, c) - d * (d - 1) * 0.5 * step(2, d);"
		"  sum = sum + mix(fetch(in1, k, 0), fetch_edge(in1, k, 0), rep) * wt;"
		"}"
		"out = sum / (n * n * n);"
		"---"
		"r = clamp(floor(p1.x * 0.6 + 0.5), 0, 600); n = r * 2 + 1; rep = step(0.5, p3.x); sum = 0;"
		"repeat k from -3 * r to 3 * r {"
		"  s = k + 3 * r; a = s + 2; b = s - n + 2; c = s - 2 * n + 2; d = s - 3 * n + 2;"
		"  wt = a * (a - 1) * 0.5 * step(2, a) - 3 * b * (b - 1) * 0.5 * step(2, b) + 3 * c * (c - 1) * 0.5 * step(2, c) - d * (d - 1) * 0.5 * step(2, d);"
		"  sum = sum + mix(fetch(in1, 0, k), fetch_edge(in1, 0, k), rep) * wt;"
		"}"
		"h = under; v = sum / (n * n * n); m = clamp(floor(p2.x + 0.5), 0, 5);"
		"r = (h + v) * 0.5; r = mix(r, min(h + v, 1), step(0.5, m)); r = mix(r, h + v - h * v, step(1.5, m));"
		"r = mix(r, h * v, step(2.5, m)); r = mix(r, max(h, v), step(3.5, m)); r = mix(r, min(h, v), step(4.5, m));"
		"out = r;" );

	kind& vectors = catalog_add ( "vector_blur", "Vector blur", "Blur", "Smears the picture along the slopes of a map, by default its own brightness, for brushed, flowing or swirled looks.", vector_blur );

	with_number ( vectors, "type", 0.0f, 0.0f, 4.0f, "0 natural, along the slope and as long as it is steep; 1 constant length; 2 across the slope; 3 direction from the map's value; 4 the same, fading with the value" );
	with_number ( vectors, "amount", 10.0f, 0.0f, 500.0f, "Longest smear, in pixels" );
	with_number ( vectors, "angle_offset", 0.0f, -3600.0f, 3600.0f, "Turns every direction by this angle, in degrees" );
	with_number ( vectors, "ridge_smoothness", 1.0f, 0.01f, 100.0f, "Slope, in percent per pixel, that already gives the full length; higher evens out sharp ridges" );
	with_number ( vectors, "map_layer", 0.0f, 0.0f, 100000.0f, "Id of the layer whose values steer the smear; 0 uses this layer" );
	with_number ( vectors, "property", 4.0f, 0.0f, 7.0f, "Value read from the map: 0 red, 1 green, 2 blue, 3 alpha, 4 luminance, 5 lightness, 6 hue, 7 saturation" );
	with_number ( vectors, "map_softness", 4.0f, 0.0f, 100.0f, "Blur on the map before its slopes are read, in pixels" );
	with_shade ( vectors,
		"f = item(pos.y * size.x + pos.x); n = p8.x; sum = 0;"
		"repeat t from -n to n { sum = sum + sample1(vec(pos.x + 0.5 + f.x * t / (2 * n), pos.y + 0.5 + f.y * t / (2 * n), 0, 0)); }"
		"out = sum / (n * 2 + 1);" );
	prepare_named ( "vector_blur", vector_blur_prepare );

	kind& shake = catalog_add ( "shake_deblur", "Camera-shake deblur", "Blur", "Finds how the camera moved between this frame and its neighbors and takes the matching motion blur back out of the picture.", shake_deblur );

	with_number ( shake, "blur_duration", 0.5f, 0.0f, 4.0f, "How much of one frame's movement was smeared into the picture, in frames" );
	with_number ( shake, "strength", 60.0f, 0.0f, 100.0f, "How hard each pass sharpens back, in percent" );
	with_number ( shake, "iterations", 4.0f, 1.0f, 8.0f, "Number of sharpening passes" );
	with_number ( shake, "search_range", 16.0f, 1.0f, 128.0f, "Largest movement between frames that is looked for, in pixels" );

	base::writer& text = shake_shade_text;

	text.clear ( );

	for ( int32_t k = 1; k <= 8; k++ ) {
		if ( k > 1 )
			text.add ( "---" );

		text.add ( "n = p9.x; on = step(" ).number ( k ).add ( ", p8.w); blur = 0;" );
		text.add ( "repeat t from -n to n { blur = blur + sample(vec(pos.x + 0.5 + p8.x * t / (2 * n), pos.y + 0.5 + p8.y * t / (2 * n), 0, 0)); }" );
		text.add ( "e = under + (in1 - blur / (n * 2 + 1)) * p8.z;" );
		text.add ( "a = clamp(e.w, 0, 1); e = vec(clamp(e.x, 0, a), clamp(e.y, 0, a), clamp(e.z, 0, a), a);" );
		text.add ( "out = mix(under, e, on);" );
	}

	with_shade ( shake, text.get ( ) );
	prepare_named ( "shake_deblur", shake_deblur_prepare );
}