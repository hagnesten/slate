#include "fx/utility/utility.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::magnify ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float cx = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float cy = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	float radius = values [ 1 ] [ 0 ];
	float scale = 100.0f / base::most ( values [ 2 ] [ 0 ], 1.0f );
	float soft = base::most ( values [ 3 ] [ 0 ], 0.0001f );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float dx = static_cast < float > ( x ) + 0.5f - cx;
			float dy = static_cast < float > ( y ) + 0.5f - cy;
			float inside = base::clamp ( ( radius - base::root ( dx * dx + dy * dy ) ) / soft, 0.0f, 1.0f );
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float seen [ 4 ];

			if ( inside <= 0.0f )
				continue;

			draw::canvas_sample ( source, cx + dx * scale, cy + dy * scale, seen );

			for ( int32_t c = 0; c < 4; c++ )
				pixel [ c ] = base::mix ( pixel [ c ], seen [ c ], inside );
		}
	}
}

void fx::color_range ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float soft = base::most ( values [ 2 ] [ 0 ] / 100.0f, 0.0001f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float far = 0.0f;

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ ) {
			float low = base::least ( values [ 0 ] [ c ], values [ 1 ] [ c ] );
			float high = base::most ( values [ 0 ] [ c ], values [ 1 ] [ c ] );

			far = base::most ( far, base::most ( low - rgb [ c ], rgb [ c ] - high ) );
		}

		float keep = base::clamp ( far / soft, 0.0f, 1.0f );

		for ( int32_t c = 0; c < 4; c++ )
			pixel [ c ] *= keep;
	}
}

void fx::difference_key ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t screen = static_cast < int32_t > ( base::clamp ( base::round ( values [ 0 ] [ 0 ] ), 0.0f, 2.0f ) );
	float level = values [ 1 ] [ 0 ] / 100.0f;
	float gain = values [ 2 ] [ 0 ] / 100.0f;
	int32_t main = screen == 0 ? 1 : screen == 1 ? 2 : 0;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float others = base::most ( rgb [ ( main + 1 ) % 3 ], rgb [ ( main + 2 ) % 3 ] );
		float keep = base::clamp ( 1.0f - ( rgb [ main ] - others - level ) * gain, 0.0f, 1.0f );

		for ( int32_t c = 0; c < 4; c++ )
			pixel [ c ] *= keep;
	}
}

void fx::hdr_compander ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	bool expand = values [ 0 ] [ 0 ] >= 0.5f;
	float gain = base::most ( values [ 1 ] [ 0 ], 0.0001f );
	float curve = base::most ( values [ 2 ] [ 0 ], 0.0001f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float alpha = pixel [ 3 ];

		if ( alpha <= 0.0f )
			continue;

		for ( int32_t c = 0; c < 3; c++ ) {
			float plain = base::most ( pixel [ c ] / alpha, 0.0f );

			pixel [ c ] = ( expand ? base::power ( plain, curve ) * gain : base::power ( plain / gain, 1.0f / curve ) ) * alpha;
		}
	}
}

void fx::overbrights ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float over [ 3 ];
	float under [ 3 ];

	for ( int32_t c = 0; c < 3; c++ ) {
		over [ c ] = linear ( values [ 0 ] [ c ] );
		under [ c ] = linear ( values [ 1 ] [ c ] );
	}

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float alpha = pixel [ 3 ];

		if ( alpha <= 0.0f )
			continue;

		float high = base::most ( pixel [ 0 ], base::most ( pixel [ 1 ], pixel [ 2 ] ) ) / alpha;
		float low = base::least ( pixel [ 0 ], base::least ( pixel [ 1 ], pixel [ 2 ] ) ) / alpha;
		const float* mark = low < -0.000001f ? under : high > 1.000001f ? over : nullptr;

		if ( !mark )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = mark [ c ] * alpha;
	}
}

void fx::flicker_filter ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float part = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f ) * 0.5f;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		int32_t above = base::most ( y - 1, 0 );
		int32_t below = base::least ( y + 1, picture.height - 1 );

		for ( int32_t x = 0; x < picture.width; x++ )
			for ( int32_t c = 0; c < 4; c++ )
				picture.rgba [ ( y * picture.width + x ) * 4 + c ] = source.rgba [ ( y * picture.width + x ) * 4 + c ] * ( 1.0f - part ) + ( source.rgba [ ( above * picture.width + x ) * 4 + c ] + source.rgba [ ( below * picture.width + x ) * 4 + c ] ) * ( part * 0.5f );
	}
}

void fx::ellipse_ring ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float cx = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float cy = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	float rx = base::most ( values [ 1 ] [ 0 ] * 0.5f, 0.5f );
	float ry = base::most ( values [ 2 ] [ 0 ] * 0.5f, 0.5f );
	float half = values [ 3 ] [ 0 ] * 0.5f;
	float soft = base::most ( values [ 4 ] [ 0 ], 0.5f );
	float color [ 3 ] = { linear ( values [ 5 ] [ 0 ] ), linear ( values [ 5 ] [ 1 ] ), linear ( values [ 5 ] [ 2 ] ) };

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float dx = ( static_cast < float > ( x ) + 0.5f - cx ) / rx;
			float dy = ( static_cast < float > ( y ) + 0.5f - cy ) / ry;
			float gap = ( base::root ( dx * dx + dy * dy ) - 1.0f ) * base::least ( rx, ry );
			float cover = base::clamp ( ( half - base::absolute ( gap ) ) / soft + 0.5f, 0.0f, 1.0f );
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = color [ c ] * cover + pixel [ c ] * ( 1.0f - cover );

			pixel [ 3 ] = cover + pixel [ 3 ] * ( 1.0f - cover );
		}
	}
}

void fx::eyedropper_fill ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float seen [ 4 ];
	float amount = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	draw::canvas_sample ( picture, static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f, static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f, seen );

	float plain [ 3 ];

	for ( int32_t c = 0; c < 3; c++ )
		plain [ c ] = seen [ c ] / base::most ( seen [ 3 ], 0.00000001f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = base::mix ( pixel [ c ], plain [ c ] * pixel [ 3 ], amount );
	}
}

void fx::line_sweep ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float turn = values [ 1 ] [ 0 ] * base::pi / 180.0f;
	float wrapped = turn - 2.0f * base::pi * base::floor ( turn / ( 2.0f * base::pi ) );
	float ca = base::cosine ( wrapped );
	float sa = base::sine ( wrapped );
	float width = static_cast < float > ( picture.width );
	float height = static_cast < float > ( picture.height );
	float band = base::most ( values [ 2 ] [ 0 ], 1.0f );
	float slant = values [ 3 ] [ 0 ];
	float half = ( base::absolute ( ca ) * width + base::absolute ( sa ) * height ) * 0.5f;
	float start = -half + base::least ( slant, 0.0f ) - 0.5f;
	float finish = half + base::most ( slant, 0.0f ) + 0.5f;
	float edge = base::mix ( start, finish, base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f ) );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = static_cast < float > ( x ) + 0.5f - width * 0.5f;
			float py = static_cast < float > ( y ) + 0.5f - height * 0.5f;
			float along = px * ca + py * sa;
			float across = ( py * ca - px * sa ) / band;
			float stair = ( across - base::floor ( across ) ) * slant;
			float keep = base::clamp ( along + stair - edge + 0.5f, 0.0f, 1.0f );
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			for ( int32_t c = 0; c < 4; c++ )
				pixel [ c ] *= keep;
		}
	}
}

void fx::jaws_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float width = base::most ( values [ 1 ] [ 0 ], 1.0f );
	float tall = values [ 2 ] [ 0 ];
	float middle = static_cast < float > ( picture.height ) * values [ 3 ] [ 0 ] / 100.0f;
	float reach = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f ) * ( static_cast < float > ( picture.height ) + tall * 2.0f + 1.0f ) - 0.5f;

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float part = ( static_cast < float > ( x ) + 0.5f ) / width;
			float tooth = base::absolute ( part - base::floor ( part ) - 0.5f ) * 2.0f * tall;
			float keep = base::clamp ( base::absolute ( static_cast < float > ( y ) + 0.5f - middle ) - reach + tooth + 0.5f, 0.0f, 1.0f );
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			for ( int32_t c = 0; c < 4; c++ )
				pixel [ c ] *= keep;
		}
	}
}

void fx::utility_add ( ) {
	kind& lens = catalog_add ( "magnify", "Magnify", "Distort", "Enlarges a round area of the picture like a loupe.", magnify );

	with_point ( lens, "center", 50.0f, 50.0f, "Center of the loupe, in percent of width and height" );
	with_number ( lens, "radius", 120.0f, 1.0f, 10000.0f, "Size of the loupe in pixels" );
	with_number ( lens, "magnification", 200.0f, 1.0f, 10000.0f, "Enlargement in percent; 200 doubles" );
	with_number ( lens, "feather", 1.0f, 0.0f, 1000.0f, "Soft edge of the loupe in pixels" );
	with_shade ( lens,
		"spot = pos + 0.5; area = size;"
		"cx = area.x * p0.x / 100; cy = area.y * p0.y / 100;"
		"dx = spot.x - cx; dy = spot.y - cy;"
		"k = 100 / max(p2.x, 1);"
		"inside = clamp((p1.x - sqrt(dx * dx + dy * dy)) / max(p3.x, 0.0001), 0, 1);"
		"out = mix(under, sample(vec(cx + dx * k, cy + dy * k, 0, 0)), inside);" );

	kind& range = catalog_add ( "color_range", "Color range", "Keying", "Makes every color between two colors transparent, channel by channel.", color_range );

	with_color ( range, "low", 0x00A000, "One end of the range" );
	with_color ( range, "high", 0x80FF80, "The other end of the range" );
	with_number ( range, "softness", 5.0f, 0.0f, 100.0f, "Width of the soft edge, in percent" );
	with_shade ( range,
		"c = encode(under / max(under.w, 0.00000001));"
		"low = min(p0, p1); high = max(p0, p1);"
		"o = max(low - c, c - high);"
		"far = max(max(o.x, max(o.y, o.z)), 0);"
		"out = under * clamp(far / max(p2.x / 100, 0.0001), 0, 1);" );

	kind& screen = catalog_add ( "difference_key", "Difference key", "Keying", "Keys a green, blue or red screen by how far its channel stands above the other two.", difference_key );

	with_number ( screen, "screen", 0.0f, 0.0f, 2.0f, "0 green, 1 blue, 2 red" );
	with_number ( screen, "threshold", 5.0f, -100.0f, 100.0f, "Difference that still counts as foreground, in percent" );
	with_number ( screen, "gain", 400.0f, 0.0f, 10000.0f, "How hard the matte cuts, in percent" );
	with_shade ( screen,
		"c = encode(under / max(under.w, 0.00000001));"
		"which = clamp(floor(p0.x + 0.5), 0, 2);"
		"g = c.y - max(c.z, c.x); b = c.z - max(c.x, c.y); r = c.x - max(c.y, c.z);"
		"excess = g * (1 - step(0.5, which)) + b * (step(0.5, which) - step(1.5, which)) + r * step(1.5, which);"
		"out = under * clamp(1 - (excess - p1.x / 100) * (p2.x / 100), 0, 1);" );

	kind& compander = catalog_add ( "hdr_compander", "HDR compander", "Utility", "Squeezes bright values into 0 to 1 for effects that clip, then stretches them back.", hdr_compander );

	with_number ( compander, "expand", 0.0f, 0.0f, 1.0f, "0 compresses, 1 expands" );
	with_number ( compander, "gain", 4.0f, 0.0001f, 1000.0f, "Range factor" );
	with_number ( compander, "gamma", 1.0f, 0.0001f, 10.0f, "Curve applied with the range" );
	with_shade ( compander,
		"u = max(under / max(under.w, 0.00000001), 0);"
		"g = max(p1.x, 0.0001); e = max(p2.x, 0.0001);"
		"down = pow(u / g, 1 / e);"
		"up = pow(u, e) * g;"
		"r = mix(down, up, step(0.5, p0.x)) * under.w;"
		"out = vec(r.x, r.y, r.z, under.w);" );

	kind& bright = catalog_add ( "overbrights", "Overbrights", "Utility", "Paints values above white and below black in warning colors.", overbrights );

	with_color ( bright, "over", 0xFF00FF, "Color for values above white" );
	with_color ( bright, "under", 0x00FFFF, "Color for values below black" );
	with_shade ( bright,
		"u = under / max(under.w, 0.00000001);"
		"high = max(u.x, max(u.y, u.z)); low = min(u.x, min(u.y, u.z));"
		"hot = step(1.000001, high) * step(0.0000001, under.w);"
		"cold = step(low, -0.000001) * step(0.0000001, under.w);"
		"a = decode(p0) * under.w; b = decode(p1) * under.w;"
		"r = mix(mix(under, a, hot), b, cold);"
		"out = vec(r.x, r.y, r.z, under.w);" );

	kind& flicker = catalog_add ( "flicker_filter", "Flicker filter", "Utility", "Softens thin horizontal lines that flicker on interlaced screens.", flicker_filter );

	with_number ( flicker, "softness", 50.0f, 0.0f, 100.0f, "How much each row blends with its neighbors, in percent" );
	with_shade ( flicker,
		"k = clamp(p0.x / 100, 0, 1) * 0.5;"
		"out = under * (1 - k) + (fetch_edge(in0, 0, -1) + fetch_edge(in0, 0, 1)) * (k * 0.5);" );

	kind& ring = catalog_add ( "ellipse", "Ellipse", "Generate", "Draws a soft-edged ellipse ring over the layer.", ellipse_ring );

	with_point ( ring, "center", 50.0f, 50.0f, "Center, in percent of width and height" );
	with_number ( ring, "width", 40.0f, 1.0f, 100000.0f, "Width in pixels" );
	with_number ( ring, "height", 30.0f, 1.0f, 100000.0f, "Height in pixels" );
	with_number ( ring, "thickness", 4.0f, 0.0f, 10000.0f, "Ring thickness in pixels" );
	with_number ( ring, "softness", 1.0f, 0.5f, 1000.0f, "Edge softness in pixels" );
	with_color ( ring, "color", 0xFFFFFF, "Ring color" );
	with_shade ( ring,
		"spot = pos + 0.5; area = size;"
		"rx = max(p1.x * 0.5, 0.5); ry = max(p2.x * 0.5, 0.5);"
		"dx = (spot.x - area.x * p0.x / 100) / rx; dy = (spot.y - area.y * p0.y / 100) / ry;"
		"gap = (sqrt(dx * dx + dy * dy) - 1) * min(rx, ry);"
		"cover = clamp((p3.x * 0.5 - abs(gap)) / max(p4.x, 0.5) + 0.5, 0, 1);"
		"col = decode(p5);"
		"out = vec(col.x, col.y, col.z, 1) * cover + under * (1 - cover);" );

	kind& dropper = catalog_add ( "eyedropper_fill", "Eyedropper fill", "Color", "Fills the layer with the color found at one point of it.", eyedropper_fill );

	with_point ( dropper, "point", 50.0f, 50.0f, "Where the color is picked, in percent of width and height" );
	with_number ( dropper, "amount", 100.0f, 0.0f, 100.0f, "Strength in percent" );
	with_shade ( dropper,
		"s = sample(vec(size.x * p0.x / 100, size.y * p0.y / 100, 0, 0));"
		"c = s / max(s.w, 0.00000001);"
		"r = mix(under, c * under.w, clamp(p1.x / 100, 0, 1));"
		"out = vec(r.x, r.y, r.z, under.w);" );

	kind& sweep = catalog_add ( "line_sweep", "Line sweep", "Transition", "Wipes the layer away along an edge broken into slanted steps.", line_sweep );

	with_number ( sweep, "progress", 50.0f, 0.0f, 100.0f, "How much is wiped away, in percent" );
	with_number ( sweep, "angle", 0.0f, -3600.0f, 3600.0f, "Direction of the sweep, in degrees" );
	with_number ( sweep, "thickness", 12.0f, 1.0f, 10000.0f, "Height of each step in pixels" );
	with_number ( sweep, "slant", 24.0f, -10000.0f, 10000.0f, "How far each step leans, in pixels" );
	with_shade ( sweep,
		"spot = pos + 0.5; area = size;"
		"turn = p1.x * 3.14159265 / 180;"
		"wrapped = turn - 6.2831853 * floor(turn / 6.2831853);"
		"ca = cos(wrapped); sa = sin(wrapped);"
		"half = (abs(ca) * area.x + abs(sa) * area.y) * 0.5;"
		"edge = mix(-half + min(p3.x, 0) - 0.5, half + max(p3.x, 0) + 0.5, clamp(p0.x / 100, 0, 1));"
		"px = spot.x - area.x * 0.5; py = spot.y - area.y * 0.5;"
		"across = (py * ca - px * sa) / max(p2.x, 1);"
		"stair = (across - floor(across)) * p3.x;"
		"out = under * clamp(px * ca + py * sa + stair - edge + 0.5, 0, 1);" );

	kind& jaws = catalog_add ( "jaws_wipe", "Jaws wipe", "Transition", "Opens a toothed gap across the layer until it is gone.", jaws_wipe );

	with_number ( jaws, "progress", 50.0f, 0.0f, 100.0f, "How far the gap has opened, in percent" );
	with_number ( jaws, "width", 16.0f, 1.0f, 10000.0f, "Width of each tooth in pixels" );
	with_number ( jaws, "height", 8.0f, 0.0f, 10000.0f, "Height of each tooth in pixels" );
	with_number ( jaws, "center", 50.0f, 0.0f, 100.0f, "Where the gap opens, in percent of the height" );
	with_shade ( jaws,
		"spot = pos + 0.5; area = size;"
		"part = spot.x / max(p1.x, 1);"
		"tooth = abs(part - floor(part) - 0.5) * 2 * p2.x;"
		"reach = clamp(p0.x / 100, 0, 1) * (area.y + p2.x * 2 + 1) - 0.5;"
		"out = under * clamp(abs(spot.y - area.y * p3.x / 100) - reach + tooth + 0.5, 0, 1);" );
}