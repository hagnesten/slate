#include "fx/color_tools/color_tools.h"
#include "fx/blend_picks/blend_picks.h"
#include "fx/channel_math/channel_math.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

float fx::level_value ( float value, float black, float white, float gamma, float out_black, float out_white ) {
	float high = base::most ( white, black + 0.0001f );
	float part = base::clamp ( ( value - black ) / ( high - black ), 0.0f, 1.0f );

	part = base::power ( part, 1.0f / base::most ( gamma, 0.01f ) );

	return base::clamp ( base::mix ( out_black, out_white, part ), 0.0f, 1.0f );
}

void fx::levels_channels ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float alpha = pixel [ 3 ];
		float safe = base::most ( alpha, 0.00000001f );
		float made [ 3 ];

		for ( int32_t c = 0; c < 3; c++ ) {
			float own = level_value ( encoded ( pixel [ c ] / safe ), values [ 0 ] [ c ] / 100.0f, values [ 1 ] [ c ] / 100.0f, values [ 2 ] [ c ], values [ 3 ] [ c ] / 100.0f, values [ 4 ] [ c ] / 100.0f );

			made [ c ] = level_value ( own, values [ 5 ] [ 0 ] / 100.0f, values [ 5 ] [ 1 ] / 100.0f, values [ 6 ] [ 0 ], values [ 5 ] [ 2 ] / 100.0f, values [ 5 ] [ 3 ] / 100.0f );
		}

		float shown = level_value ( alpha, values [ 0 ] [ 3 ] / 100.0f, values [ 1 ] [ 3 ] / 100.0f, values [ 2 ] [ 3 ], values [ 3 ] [ 3 ] / 100.0f, values [ 4 ] [ 3 ] / 100.0f );

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = linear ( made [ c ] ) * shown;

		pixel [ 3 ] = shown;
	}
}

bool fx::source_picture ( const draw::canvas& picture, const context& when, draw::canvas& out ) {
	return when.fetch_source && when.fetch_source ( when.from, when.time, out ) && out.width == picture.width && out.height == picture.height;
}

void fx::composite_original ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas original;
	float strength = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	int32_t mode = base::clamp ( static_cast < int32_t > ( base::floor ( values [ 1 ] [ 0 ] + 0.5f ) ), 0, blend_pick_count );
	bool behind = mode == 1;
	bool color_only = values [ 2 ] [ 0 ] >= 0.5f;
	int32_t pick = base::most ( mode - 1, 0 );

	if ( !source_picture ( picture, when, original ) )
		copy_canvas ( picture, original );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		const float* old = original.rgba.data ( ) + i * 4;
		float kept = pixel [ 3 ];
		float made [ 4 ];
		float top [ 3 ];

		if ( behind ) {
			float lift = 1.0f / base::most ( pixel [ 3 ], 0.000000000000000000000000000001f );

			for ( int32_t c = 0; c < 4; c++ )
				made [ c ] = old [ c ] * strength;

			for ( int32_t c = 0; c < 3; c++ )
				top [ c ] = pixel [ c ] * lift;

			blend_pick_over ( made, top, pixel [ 3 ], 0 );
		} else {
			float lift = 1.0f / base::most ( old [ 3 ], 0.000000000000000000000000000001f );

			for ( int32_t c = 0; c < 4; c++ )
				made [ c ] = pixel [ c ];

			for ( int32_t c = 0; c < 3; c++ )
				top [ c ] = old [ c ] * lift;

			blend_pick_over ( made, top, old [ 3 ] * strength, pick );
		}

		if ( color_only ) {
			float scale = kept / base::most ( made [ 3 ], 0.000000000000000000000000000001f );

			for ( int32_t c = 0; c < 3; c++ )
				made [ c ] *= scale;

			made [ 3 ] = kept;
		}

		for ( int32_t c = 0; c < 4; c++ )
			pixel [ c ] = made [ c ];
	}
}

void fx::composite_original_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	draw::canvas original;
	bool fetched = source_picture ( picture, when, original );

	extra [ 0 ] = fetched ? 1.0f : 0.0f;

	if ( fetched )
		table = original.rgba;
}

float fx::link_rank ( const base::list < int32_t >& counts, int32_t total, float part ) {
	int64_t wanted = base::clamp ( static_cast < int64_t > ( part * static_cast < float > ( total ) ), static_cast < int64_t > ( 0 ), static_cast < int64_t > ( base::most ( total - 1, 0 ) ) );
	int64_t seen = 0;

	for ( int32_t i = 0; i < link_bins; i++ ) {
		seen += counts [ i ];

		if ( seen > wanted )
			return ( static_cast < float > ( i ) + 0.5f ) / static_cast < float > ( link_bins );
	}

	return 1.0f;
}

void fx::link_sample ( const draw::canvas& from, int32_t method, float clip, float* out ) {
	base::list < int32_t > lumas;
	base::list < int32_t > channels [ 3 ];
	base::list < int32_t > alphas;
	float cut = base::clamp ( clip / 100.0f, 0.0f, 0.99f );
	int32_t count = from.width * from.height;
	int32_t seen = 0;
	float sums [ 4 ] = { };
	float alpha_sum = 0.0f;

	lumas.resize ( link_bins );
	alphas.resize ( link_bins );

	for ( int32_t c = 0; c < 3; c++ )
		channels [ c ].resize ( link_bins );

	for ( int32_t i = 0; i < link_bins; i++ ) {
		lumas [ i ] = 0;
		alphas [ i ] = 0;

		for ( int32_t c = 0; c < 3; c++ )
			channels [ c ] [ i ] = 0;
	}

	for ( int32_t i = 0; i < count; i++ ) {
		const float* pixel = from.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		alphas [ base::clamp ( static_cast < int32_t > ( pixel [ 3 ] * static_cast < float > ( link_bins ) ), 0, link_bins - 1 ) ]++;
		alpha_sum += pixel [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			channels [ c ] [ base::clamp ( static_cast < int32_t > ( rgb [ c ] * static_cast < float > ( link_bins ) ), 0, link_bins - 1 ) ]++;

		lumas [ base::clamp ( static_cast < int32_t > ( luma_of ( rgb ) * static_cast < float > ( link_bins ) ), 0, link_bins - 1 ) ]++;
		seen++;
	}

	int32_t low = static_cast < int32_t > ( link_rank ( lumas, seen, cut * 0.5f ) * static_cast < float > ( link_bins ) );
	int32_t high = static_cast < int32_t > ( link_rank ( lumas, seen, 1.0f - cut * 0.5f ) * static_cast < float > ( link_bins ) );

	if ( method == 2 || method == 3 ) {
		low = static_cast < int32_t > ( link_rank ( lumas, seen, method == 2 ? 1.0f - cut : cut ) * static_cast < float > ( link_bins ) );
		high = low;
	}

	for ( int32_t i = 0; i < count; i++ ) {
		const float* pixel = from.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		int32_t bin = base::clamp ( static_cast < int32_t > ( luma_of ( rgb ) * static_cast < float > ( link_bins ) ), 0, link_bins - 1 );

		if ( bin < low || bin > high )
			continue;

		for ( int32_t c = 0; c < 4; c++ )
			sums [ c ] += pixel [ c ];
	}

	for ( int32_t c = 0; c < 3; c++ )
		out [ c ] = sums [ 3 ] > 0.0f ? base::clamp ( sums [ c ] / sums [ 3 ], 0.0f, 1.0f ) : 0.0f;

	if ( method == 1 || method == 4 || method == 5 ) {
		float part = method == 1 ? 0.5f : method == 4 ? 1.0f - cut : cut;

		for ( int32_t c = 0; c < 3; c++ )
			out [ c ] = seen > 0 ? linear ( link_rank ( channels [ c ], seen, part ) ) : 0.0f;
	}

	out [ 3 ] = 1.0f;

	if ( method == 6 )
		out [ 3 ] = count > 0 ? alpha_sum / static_cast < float > ( count ) : 0.0f;
	else if ( method >= 7 )
		out [ 3 ] = link_rank ( alphas, count, method == 7 ? 0.5f : method == 8 ? 1.0f - cut : cut );
}

void fx::link_color ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* out ) {
	draw::canvas source;
	int32_t method = base::clamp ( static_cast < int32_t > ( base::floor ( values [ 1 ] [ 0 ] + 0.5f ) ), 0, 9 );

	if ( other_layer ( picture, values [ 0 ] [ 0 ], when, source ) )
		link_sample ( source, method, values [ 2 ] [ 0 ], out );
	else
		link_sample ( picture, method, values [ 2 ] [ 0 ], out );
}

void fx::color_link ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float sampled [ 4 ];
	float strength = base::clamp ( values [ 4 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	int32_t pick = blend_pick_index ( values [ 5 ] [ 0 ] );
	bool stencil = values [ 3 ] [ 0 ] >= 0.5f;

	link_color ( picture, values, when, sampled );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float kept = pixel [ 3 ];

		blend_pick_over ( pixel, sampled, sampled [ 3 ] * strength, pick );

		if ( !stencil )
			continue;

		float scale = kept / base::most ( pixel [ 3 ], 0.000000000000000000000000000001f );

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] *= scale;

		pixel [ 3 ] = kept;
	}
}

void fx::color_link_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	link_color ( picture, values, when, extra );
}

void fx::stabilize_area ( const draw::canvas& from, float x, float y, int32_t reach, float* out ) {
	int32_t cx = static_cast < int32_t > ( base::floor ( x ) );
	int32_t cy = static_cast < int32_t > ( base::floor ( y ) );
	float sums [ 4 ] = { };

	for ( int32_t py = base::most ( cy - reach, 0 ); py <= base::least ( cy + reach, from.height - 1 ); py++ )
		for ( int32_t px = base::most ( cx - reach, 0 ); px <= base::least ( cx + reach, from.width - 1 ); px++ )
			for ( int32_t c = 0; c < 4; c++ )
				sums [ c ] += from.rgba [ ( py * from.width + px ) * 4 + c ];

	for ( int32_t c = 0; c < 3; c++ )
		out [ c ] = sums [ 3 ] > 0.0f ? draw::to_encoded ( sums [ c ] / sums [ 3 ] ) : 0.0f;
}

void fx::stabilize_points ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* now, float* then ) {
	draw::canvas held;
	int32_t reach = base::clamp ( static_cast < int32_t > ( values [ 4 ] [ 0 ] + 0.5f ), 0, 500 );
	bool fetched = when.fetch && when.fetch ( when.from, values [ 5 ] [ 0 ], held ) && held.width == picture.width && held.height == picture.height;

	for ( int32_t k = 0; k < 3; k++ ) {
		float x = static_cast < float > ( picture.width ) * values [ 1 + k ] [ 0 ] / 100.0f;
		float y = static_cast < float > ( picture.height ) * values [ 1 + k ] [ 1 ] / 100.0f;

		stabilize_area ( picture, x, y, reach, now + k * 3 );
		stabilize_area ( fetched ? held : picture, x, y, reach, then + k * 3 );
	}
}

float fx::stabilize_value ( int32_t method, const float* now, const float* then, int32_t channel, float value ) {
	if ( method == 0 ) {
		float before = draw::to_linear ( now [ 3 ] ) * 0.2126f + draw::to_linear ( now [ 4 ] ) * 0.7152f + draw::to_linear ( now [ 5 ] ) * 0.0722f;
		float after = draw::to_linear ( then [ 3 ] ) * 0.2126f + draw::to_linear ( then [ 4 ] ) * 0.7152f + draw::to_linear ( then [ 5 ] ) * 0.0722f;
		float gain = base::clamp ( after / base::most ( before, 0.00001f ), 0.0f, 16.0f );

		return encoded ( linear ( value ) * gain );
	}

	float black = now [ channel ];
	float middle = now [ 3 + channel ];
	float white = now [ 6 + channel ];
	float to_black = then [ channel ];
	float to_middle = then [ 3 + channel ];
	float to_white = then [ 6 + channel ];

	if ( method == 1 )
		return base::clamp ( to_black + ( value - black ) * ( to_white - to_black ) / base::most ( white - black, 0.0001f ), 0.0f, 1.0f );

	if ( value >= middle )
		return base::clamp ( to_middle + ( value - middle ) * ( to_white - to_middle ) / base::most ( white - middle, 0.0001f ), 0.0f, 1.0f );

	return base::clamp ( to_black + ( value - black ) * ( to_middle - to_black ) / base::most ( middle - black, 0.0001f ), 0.0f, 1.0f );
}

void fx::color_stabilizer ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float now [ 9 ];
	float then [ 9 ];
	int32_t method = base::clamp ( static_cast < int32_t > ( base::floor ( values [ 0 ] [ 0 ] + 0.5f ) ), 0, 2 );

	stabilize_points ( picture, values, when, now, then );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float safe = base::most ( pixel [ 3 ], 0.00000001f );

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = linear ( stabilize_value ( method, now, then, c, encoded ( pixel [ c ] / safe ) ) ) * pixel [ 3 ];
	}
}

void fx::color_stabilizer_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	float now [ 9 ];
	float then [ 9 ];

	stabilize_points ( picture, values, when, now, then );

	for ( int32_t k = 0; k < 3; k++ ) {
		for ( int32_t c = 0; c < 3; c++ ) {
			extra [ k * 4 + c ] = now [ k * 3 + c ];
			extra [ 12 + k * 4 + c ] = then [ k * 3 + c ];
		}
	}

	float before = draw::to_linear ( now [ 3 ] ) * 0.2126f + draw::to_linear ( now [ 4 ] ) * 0.7152f + draw::to_linear ( now [ 5 ] ) * 0.0722f;
	float after = draw::to_linear ( then [ 3 ] ) * 0.2126f + draw::to_linear ( then [ 4 ] ) * 0.7152f + draw::to_linear ( then [ 5 ] ) * 0.0722f;

	extra [ 3 ] = base::clamp ( after / base::most ( before, 0.00001f ), 0.0f, 16.0f );
}

void fx::color_tools_add ( ) {
	const float none [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
	const float full [ 4 ] = { 100.0f, 100.0f, 100.0f, 100.0f };
	const float even [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const float master [ 4 ] = { 0.0f, 100.0f, 0.0f, 100.0f };
	kind& levels = catalog_add ( "levels_channels", "Levels (individual controls)", "Color", "Sets black point, white point, midtone curve and output range for red, green, blue and alpha one by one, then for all three colors together.", levels_channels );

	with_values ( levels, "input_black", none, 0.0f, 100.0f, "Input value that becomes black for red, green, blue and alpha, in percent" );
	with_values ( levels, "input_white", full, 0.0f, 100.0f, "Input value that becomes white for red, green, blue and alpha, in percent" );
	with_values ( levels, "gamma", even, 0.1f, 10.0f, "Midtone curve for red, green, blue and alpha; above 1 brightens" );
	with_values ( levels, "output_black", none, 0.0f, 100.0f, "Darkest output for red, green, blue and alpha, in percent" );
	with_values ( levels, "output_white", full, 0.0f, 100.0f, "Brightest output for red, green, blue and alpha, in percent" );
	with_values ( levels, "rgb_levels", master, 0.0f, 100.0f, "Input black, input white, output black and output white for all three colors, in percent" );
	with_number ( levels, "rgb_gamma", 1.0f, 0.1f, 10.0f, "Midtone curve for all three colors; above 1 brightens" );
	with_shade ( levels,
		"c = encode(under / max(under.w, 0.00000001));"
		"v = vec(c.x, c.y, c.z, under.w);"
		"lo = p0 / 100; hi = max(p1 / 100, lo + 0.0001);"
		"t = pow(clamp((v - lo) / (hi - lo), 0, 1), 1 / max(p2, 0.01));"
		"v = clamp(mix(p3 / 100, p4 / 100, t), 0, 1);"
		"lo = p5.x / 100; hi = max(p5.y / 100, lo + 0.0001);"
		"m = pow(clamp((v - lo) / (hi - lo), 0, 1), 1 / max(p6.x, 0.01));"
		"m = clamp(mix(p5.z / 100, p5.w / 100, m), 0, 1);"
		"rgb = decode(m) * v.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, v.w);" );

	kind& composite = catalog_add ( "composite_original", "Composite original", "Channel", "Lays the layer as it was before its effects back over, under or into the result, with a blend mode and strength.", composite_original );

	with_number ( composite, "opacity", 100.0f, 0.0f, 100.0f, "Strength of the original, in percent" );
	with_number ( composite, "mode", 0.0f, 0.0f, 13.0f, "0 original in front, 1 behind, 2 add, 3 multiply, 4 screen, 5 overlay, 6 soft light, 7 hard light, 8 darken, 9 lighten, 10 difference, 11 color dodge, 12 color burn, 13 exclusion" );
	with_number ( composite, "rgb_only", 0.0f, 0.0f, 1.0f, "1 keeps the result's transparency and changes only its colors" );
	with_shade ( composite, shade_join (
		"o = mix(in1, item(pos.y * size.x + pos.x), step(0.5, p8.x));"
		"k = clamp(p0.x / 100, 0, 1); m = clamp(floor(p1.x + 0.5), 0, 13);"
		"behind = step(0.5, m) * (1 - step(1.5, m));"
		"base = mix(under, o * k, behind);"
		"top = mix(o / max(o.w, 0.000000000000000000000000000001), under / max(under.w, 0.000000000000000000000000000001), behind);"
		"alpha = mix(o.w * k, under.w, behind);"
		"pick = max(m - 1, 0);",
		blend_pick_shade,
		"rgb = blended / max(blended.w, 0.000000000000000000000000000001) * under.w;"
		"out = mix(blended, vec(rgb.x, rgb.y, rgb.z, under.w), step(0.5, p2.x));" ) );
	prepare_named ( "composite_original", composite_original_prepare );

	kind& link = catalog_add ( "color_link", "Color link", "Color", "Takes one color from a layer, such as its average, median, brightest or darkest, and lays it over this layer with a blend mode, so the two stay matched as the source changes.", color_link );

	with_number ( link, "source_layer", 0.0f, 0.0f, 100000.0f, "Id of the layer the color comes from; 0 uses this layer" );
	with_number ( link, "sample", 0.0f, 0.0f, 9.0f, "0 average, 1 median, 2 brightest, 3 darkest, 4 highest of each channel, 5 lowest of each channel, 6 average alpha, 7 median alpha, 8 highest alpha, 9 lowest alpha" );
	with_number ( link, "clip", 0.0f, 0.0f, 100.0f, "Share of the most extreme values left out of the sample, in percent" );
	with_number ( link, "stencil", 0.0f, 0.0f, 1.0f, "1 keeps this layer's own transparency, so the color shows only where the layer does" );
	with_number ( link, "opacity", 100.0f, 0.0f, 100.0f, "Strength of the color, in percent" );
	with_number ( link, "mode", 0.0f, 0.0f, 12.0f, "0 normal, 1 add, 2 multiply, 3 screen, 4 overlay, 5 soft light, 6 hard light, 7 darken, 8 lighten, 9 difference, 10 color dodge, 11 color burn, 12 exclusion" );
	with_shade ( link, shade_join (
		"base = under; top = vec(p8.x, p8.y, p8.z, 0);"
		"alpha = p8.w * clamp(p4.x / 100, 0, 1); pick = clamp(floor(p5.x + 0.5), 0, 12);",
		blend_pick_shade,
		"rgb = blended / max(blended.w, 0.000000000000000000000000000001) * under.w;"
		"out = mix(blended, vec(rgb.x, rgb.y, rgb.z, under.w), step(0.5, p3.x));" ) );
	prepare_named ( "color_link", color_link_prepare );

	kind& steady = catalog_add ( "color_stabilizer", "Color stabilizer", "Color", "Holds brightness or color steady over time: samples small areas at a reference moment and now, then corrects every frame to match by gain, levels or a three-point curve.", color_stabilizer );

	with_number ( steady, "method", 0.0f, 0.0f, 2.0f, "0 brightness from the middle point, 1 levels from the black and white points, 2 curves through all three points" );
	with_point ( steady, "black_point", 20.0f, 80.0f, "Where a dark area is sampled, in percent of width and height" );
	with_point ( steady, "mid_point", 50.0f, 50.0f, "Where a middle area is sampled, in percent of width and height" );
	with_point ( steady, "white_point", 80.0f, 20.0f, "Where a bright area is sampled, in percent of width and height" );
	with_number ( steady, "sample_size", 5.0f, 0.0f, 500.0f, "Radius of each sampled square, in pixels" );
	with_number ( steady, "reference_time", 0.0f, 0.0f, 100000.0f, "The moment whose colors are kept, in seconds" );
	with_shade ( steady,
		"c = encode(under / max(under.w, 0.00000001));"
		"m = clamp(floor(p0.x + 0.5), 0, 2);"
		"bright = encode(decode(c) * p8.w);"
		"lev = clamp(p11 + (c - p8) * (p13 - p11) / max(p10 - p8, 0.0001), 0, 1);"
		"low = clamp(p11 + (c - p8) * (p12 - p11) / max(p9 - p8, 0.0001), 0, 1);"
		"high = clamp(p12 + (c - p9) * (p13 - p12) / max(p10 - p9, 0.0001), 0, 1);"
		"curve = mix(low, high, step(p9, c));"
		"made = mix(mix(bright, lev, step(0.5, m)), curve, step(1.5, m));"
		"rgb = decode(made) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );
	prepare_named ( "color_stabilizer", color_stabilizer_prepare );
}