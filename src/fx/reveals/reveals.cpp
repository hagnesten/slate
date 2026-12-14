#include "fx/reveals/reveals.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::split_open ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float ax = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float ay = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	float bx = static_cast < float > ( picture.width ) * values [ 1 ] [ 0 ] / 100.0f;
	float by = static_cast < float > ( picture.height ) * values [ 1 ] [ 1 ] / 100.0f;
	float lx = bx - ax;
	float ly = by - ay;
	float span = base::most ( lx * lx + ly * ly, 0.000001f );
	float reach = base::root ( span );
	float ux = lx / reach;
	float uy = ly / reach;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = static_cast < float > ( x ) + 0.5f - ax;
			float py = static_cast < float > ( y ) + 0.5f - ay;
			float t = ( px * lx + py * ly ) / span;
			float inside = t >= 0.0f && t <= 1.0f ? 1.0f : 0.0f;
			float gap = values [ 2 ] [ 0 ] * base::sine ( base::pi * base::clamp ( t, 0.0f, 1.0f ) ) * inside;
			float side = ux * py - uy * px;
			float sign = side >= 0.0f ? 1.0f : -1.0f;
			float open = base::clamp ( base::absolute ( side ) - gap * 0.5f + 0.5f, 0.0f, 1.0f );
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f + uy * sign * gap * 0.5f, static_cast < float > ( y ) + 0.5f - ux * sign * gap * 0.5f, pixel );

			for ( int32_t c = 0; c < 4; c++ )
				pixel [ c ] *= open;
		}
	}
}

void fx::light_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float cx = static_cast < float > ( picture.width ) * values [ 1 ] [ 0 ] / 100.0f;
	float cy = static_cast < float > ( picture.height ) * values [ 1 ] [ 1 ] / 100.0f;
	float glow = base::most ( values [ 2 ] [ 0 ], 0.5f );
	float wide = base::most ( cx, static_cast < float > ( picture.width ) - cx );
	float tall = base::most ( cy, static_cast < float > ( picture.height ) - cy );
	float far = base::root ( wide * wide + tall * tall );
	float radius = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f ) * ( far + glow + 1.0f ) - 0.5f;
	float color [ 3 ] = { linear ( values [ 3 ] [ 0 ] ), linear ( values [ 3 ] [ 1 ] ), linear ( values [ 3 ] [ 2 ] ) };

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float dx = static_cast < float > ( x ) + 0.5f - cx;
			float dy = static_cast < float > ( y ) + 0.5f - cy;
			float d = base::root ( dx * dx + dy * dy );
			float keep = base::clamp ( d - radius + 0.5f, 0.0f, 1.0f );
			float lit = base::clamp ( 1.0f - base::absolute ( d - radius ) / glow, 0.0f, 1.0f ) * keep;
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = pixel [ c ] * keep + color [ c ] * lit * pixel [ 3 ];

			pixel [ 3 ] *= keep;
		}
	}
}

void fx::radial_scale_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float cx = static_cast < float > ( picture.width ) * values [ 1 ] [ 0 ] / 100.0f;
	float cy = static_cast < float > ( picture.height ) * values [ 1 ] [ 1 ] / 100.0f;
	float wide = base::most ( cx, static_cast < float > ( picture.width ) - cx );
	float tall = base::most ( cy, static_cast < float > ( picture.height ) - cy );
	float far = base::root ( wide * wide + tall * tall );
	float radius = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f ) * ( far + 1.0f ) - 0.5f;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float dx = static_cast < float > ( x ) + 0.5f - cx;
			float dy = static_cast < float > ( y ) + 0.5f - cy;
			float d = base::root ( dx * dx + dy * dy );
			float scale = base::most ( d - base::most ( radius, 0.0f ), 0.0f ) / base::most ( d, 0.000001f );
			float keep = base::clamp ( d - radius + 0.5f, 0.0f, 1.0f );
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			draw::canvas_sample ( source, cx + dx * scale, cy + dy * scale, pixel );

			for ( int32_t c = 0; c < 4; c++ )
				pixel [ c ] *= keep;
		}
	}
}

void fx::scale_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float turn = values [ 1 ] [ 0 ] * base::pi / 180.0f;
	float wrapped = turn - 2.0f * base::pi * base::floor ( turn / ( 2.0f * base::pi ) );
	float ca = base::cosine ( wrapped );
	float sa = base::sine ( wrapped );
	float width = static_cast < float > ( picture.width );
	float height = static_cast < float > ( picture.height );
	float half = ( base::absolute ( ca ) * width + base::absolute ( sa ) * height ) * 0.5f;
	float edge = half - base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f ) * half * 2.0f;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = static_cast < float > ( x ) + 0.5f - width * 0.5f;
			float py = static_cast < float > ( y ) + 0.5f - height * 0.5f;
			float pull = base::most ( px * ca + py * sa - edge, 0.0f );

			draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f - ca * pull, static_cast < float > ( y ) + 0.5f - sa * pull, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::block_load ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float block = base::most ( base::floor ( base::mix ( base::most ( values [ 1 ] [ 0 ], 1.0f ), 1.0f, base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f ) ) + 0.5f ), 1.0f );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float sx = base::floor ( ( static_cast < float > ( x ) + 0.5f ) / block ) * block + block * 0.5f;
			float sy = base::floor ( ( static_cast < float > ( y ) + 0.5f ) / block ) * block + block * 0.5f;

			draw::canvas_sample ( source, sx, sy, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

float fx::glass_light ( const draw::canvas& source, int32_t x, int32_t y ) {
	if ( x < 0 || y < 0 || x >= source.width || y >= source.height )
		return 0.0f;

	const float* pixel = source.rgba.data ( ) + ( y * source.width + x ) * 4;

	return pixel [ 0 ] * 0.2126f + pixel [ 1 ] * 0.7152f + pixel [ 2 ] * 0.0722f;
}

void fx::glass_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float soft = base::most ( values [ 1 ] [ 0 ] / 100.0f, 0.0001f );
	float edge = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f ) * ( 1.0f + soft ) - soft;
	float bend = values [ 2 ] [ 0 ];

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float light = glass_light ( source, x, y );
			float keep = base::clamp ( ( light - edge ) / soft, 0.0f, 1.0f );
			float band = 1.0f - base::absolute ( keep * 2.0f - 1.0f );
			float gx = glass_light ( source, x + 1, y ) - glass_light ( source, x - 1, y );
			float gy = glass_light ( source, x, y + 1 ) - glass_light ( source, x, y - 1 );
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f + gx * bend * band, static_cast < float > ( y ) + 0.5f + gy * bend * band, pixel );

			for ( int32_t c = 0; c < 4; c++ )
				pixel [ c ] *= keep;
		}
	}
}

void fx::burn_film ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float level = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f ) * 1.2f - 0.1f;
	float size = base::most ( values [ 1 ] [ 0 ], 1.0f );
	uint32_t seed = static_cast < uint32_t > ( base::clamp ( base::floor ( values [ 2 ] [ 0 ] + 0.5f ), 0.0f, 100000.0f ) );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float grain = noise_smooth ( ( static_cast < float > ( x ) + 0.5f ) / size, ( static_cast < float > ( y ) + 0.5f ) / size, 0.0f, seed );
			float keep = base::clamp ( ( grain - level ) * 20.0f, 0.0f, 1.0f );
			float char_amount = base::clamp ( 1.0f - ( grain - level ) * 8.0f, 0.0f, 1.0f ) * 0.8f;
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] *= ( 1.0f - char_amount ) * keep;

			pixel [ 3 ] *= keep;
		}
	}
}

void fx::smear ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float ax = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float ay = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	float bx = static_cast < float > ( picture.width ) * values [ 1 ] [ 0 ] / 100.0f;
	float by = static_cast < float > ( picture.height ) * values [ 1 ] [ 1 ] / 100.0f;
	float radius = base::most ( values [ 2 ] [ 0 ], 1.0f );
	float amount = values [ 3 ] [ 0 ] / 100.0f;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float dx = static_cast < float > ( x ) + 0.5f - bx;
			float dy = static_cast < float > ( y ) + 0.5f - by;
			float fall = base::clamp ( 1.0f - base::root ( dx * dx + dy * dy ) / radius, 0.0f, 1.0f );
			float pull = fall * fall * amount;

			draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f - ( bx - ax ) * pull, static_cast < float > ( y ) + 0.5f - ( by - ay ) * pull, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::flow ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float k1x = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float k1y = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	float k2x = static_cast < float > ( picture.width ) * values [ 2 ] [ 0 ] / 100.0f;
	float k2y = static_cast < float > ( picture.height ) * values [ 2 ] [ 1 ] / 100.0f;
	float first = values [ 1 ] [ 0 ] / 100.0f;
	float second = values [ 3 ] [ 0 ] / 100.0f;
	float radius = base::most ( values [ 4 ] [ 0 ], 1.0f );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;
			float ax = k1x - px;
			float ay = k1y - py;
			float bx = k2x - px;
			float by = k2y - py;
			float fa = base::clamp ( 1.0f - base::root ( ax * ax + ay * ay ) / radius, 0.0f, 1.0f );
			float fb = base::clamp ( 1.0f - base::root ( bx * bx + by * by ) / radius, 0.0f, 1.0f );
			float pa = fa * fa * first;
			float pb = fb * fb * second;

			draw::canvas_sample ( source, px + ax * pa + bx * pb, py + ay * pa + by * pb, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::reveals_add ( ) {
	kind& split = catalog_add ( "split", "Split", "Distort", "Splits the picture open along a line between two points.", split_open );

	with_point ( split, "start", 30.0f, 50.0f, "One end of the split, in percent" );
	with_point ( split, "end", 70.0f, 50.0f, "The other end of the split, in percent" );
	with_number ( split, "opening", 20.0f, 0.0f, 10000.0f, "Widest opening in pixels" );
	with_shade ( split,
		"spot = pos + 0.5; area = size;"
		"ax = area.x * p0.x / 100; ay = area.y * p0.y / 100;"
		"lx = area.x * p1.x / 100 - ax; ly = area.y * p1.y / 100 - ay;"
		"span = max(lx * lx + ly * ly, 0.000001); reach = sqrt(span);"
		"ux = lx / reach; uy = ly / reach;"
		"px = spot.x - ax; py = spot.y - ay;"
		"t = (px * lx + py * ly) / span;"
		"gap = p2.x * sin(3.14159265 * clamp(t, 0, 1)) * step(0, t) * step(t, 1);"
		"side = ux * py - uy * px;"
		"sign = step(0, side) * 2 - 1;"
		"open = clamp(abs(side) - gap * 0.5 + 0.5, 0, 1);"
		"out = sample(vec(spot.x + uy * sign * gap * 0.5, spot.y - ux * sign * gap * 0.5, 0, 0)) * open;" );

	kind& light = catalog_add ( "light_wipe", "Light wipe", "Transition", "Opens a growing circle with a glowing rim until the layer is gone.", light_wipe );

	with_number ( light, "progress", 50.0f, 0.0f, 100.0f, "How far the circle has grown, in percent" );
	with_point ( light, "center", 50.0f, 50.0f, "Center of the circle, in percent" );
	with_number ( light, "glow", 12.0f, 0.5f, 10000.0f, "Width of the glowing rim in pixels" );
	with_color ( light, "color", 0xFFF0C8, "Color of the rim" );
	with_shade ( light,
		"spot = pos + 0.5; area = size;"
		"cx = area.x * p1.x / 100; cy = area.y * p1.y / 100;"
		"g = max(p2.x, 0.5);"
		"fx = max(cx, area.x - cx); fy = max(cy, area.y - cy);"
		"radius = clamp(p0.x / 100, 0, 1) * (sqrt(fx * fx + fy * fy) + g + 1) - 0.5;"
		"dx = spot.x - cx; dy = spot.y - cy; d = sqrt(dx * dx + dy * dy);"
		"keep = clamp(d - radius + 0.5, 0, 1);"
		"lit = clamp(1 - abs(d - radius) / g, 0, 1) * keep;"
		"col = decode(p3);"
		"rgb = under * keep + col * (lit * under.w);"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w * keep);" );

	kind& radial = catalog_add ( "radial_scale_wipe", "Radial scale wipe", "Transition", "Opens a hole that pushes the picture outward until it is gone.", radial_scale_wipe );

	with_number ( radial, "progress", 50.0f, 0.0f, 100.0f, "How far the hole has opened, in percent" );
	with_point ( radial, "center", 50.0f, 50.0f, "Center of the hole, in percent" );
	with_shade ( radial,
		"spot = pos + 0.5; area = size;"
		"cx = area.x * p1.x / 100; cy = area.y * p1.y / 100;"
		"fx = max(cx, area.x - cx); fy = max(cy, area.y - cy);"
		"radius = clamp(p0.x / 100, 0, 1) * (sqrt(fx * fx + fy * fy) + 1) - 0.5;"
		"dx = spot.x - cx; dy = spot.y - cy; d = sqrt(dx * dx + dy * dy);"
		"scale = max(d - max(radius, 0), 0) / max(d, 0.000001);"
		"out = sample(vec(cx + dx * scale, cy + dy * scale, 0, 0)) * clamp(d - radius + 0.5, 0, 1);" );

	kind& stretch = catalog_add ( "scale_wipe", "Scale wipe", "Transition", "Stretches the picture from a moving line until one row fills the layer.", scale_wipe );

	with_number ( stretch, "progress", 50.0f, 0.0f, 100.0f, "How far the line has moved, in percent" );
	with_number ( stretch, "angle", 0.0f, -3600.0f, 3600.0f, "Direction of the stretch, in degrees" );
	with_shade ( stretch,
		"spot = pos + 0.5; area = size;"
		"turn = p1.x * 3.14159265 / 180;"
		"wrapped = turn - 6.2831853 * floor(turn / 6.2831853);"
		"ca = cos(wrapped); sa = sin(wrapped);"
		"half = (abs(ca) * area.x + abs(sa) * area.y) * 0.5;"
		"edge = half - clamp(p0.x / 100, 0, 1) * half * 2;"
		"pull = max((spot.x - area.x * 0.5) * ca + (spot.y - area.y * 0.5) * sa - edge, 0);"
		"out = sample(vec(spot.x - ca * pull, spot.y - sa * pull, 0, 0));" );

	kind& blocks = catalog_add ( "block_load", "Block load", "Transition", "Builds the picture up from large blocks to full detail.", block_load );

	with_number ( blocks, "progress", 50.0f, 0.0f, 100.0f, "How far the picture has resolved, in percent" );
	with_number ( blocks, "start_size", 64.0f, 1.0f, 4096.0f, "Block size at the start, in pixels" );
	with_shade ( blocks,
		"spot = pos + 0.5;"
		"b = max(floor(mix(max(p1.x, 1), 1, clamp(p0.x / 100, 0, 1)) + 0.5), 1);"
		"out = sample(vec(floor(spot.x / b) * b + b * 0.5, floor(spot.y / b) * b + b * 0.5, 0, 0));" );

	kind& glass = catalog_add ( "glass_wipe", "Glass wipe", "Transition", "Wipes the layer away by its brightness, bending the picture like glass along the edge.", glass_wipe );

	with_number ( glass, "progress", 50.0f, 0.0f, 100.0f, "How much is wiped away, in percent" );
	with_number ( glass, "softness", 20.0f, 0.01f, 100.0f, "Width of the bending edge, in percent of brightness" );
	with_number ( glass, "bend", 40.0f, -10000.0f, 10000.0f, "How far the edge bends the picture, in pixels" );
	with_shade ( glass,
		"w = vec(0.2126, 0.7152, 0.0722, 0);"
		"soft = max(p1.x / 100, 0.0001);"
		"edge = clamp(p0.x / 100, 0, 1) * (1 + soft) - soft;"
		"keep = clamp((dot3(under, w) - edge) / soft, 0, 1);"
		"band = 1 - abs(keep * 2 - 1);"
		"gx = dot3(fetch(in0, 1, 0), w) - dot3(fetch(in0, -1, 0), w);"
		"gy = dot3(fetch(in0, 0, 1), w) - dot3(fetch(in0, 0, -1), w);"
		"spot = pos + 0.5;"
		"out = sample(vec(spot.x + gx * p2.x * band, spot.y + gy * p2.x * band, 0, 0)) * keep;" );

	kind& burn = catalog_add ( "burn_film", "Burn film", "Transition", "Burns holes through the layer with charred edges until it is gone.", burn_film );

	with_number ( burn, "progress", 50.0f, 0.0f, 100.0f, "How much has burned away, in percent" );
	with_number ( burn, "scale", 40.0f, 1.0f, 10000.0f, "Size of the burn pattern in pixels" );
	with_number ( burn, "seed", 1.0f, 0.0f, 100000.0f, "Picks a different pattern" );
	with_shade ( burn,
		"spot = pos + 0.5;"
		"level = clamp(p0.x / 100, 0, 1) * 1.2 - 0.1;"
		"s = max(p1.x, 1);"
		"grain = noise(vec(spot.x / s, spot.y / s, 0, clamp(floor(p2.x + 0.5), 0, 100000)));"
		"keep = clamp((grain - level) * 20, 0, 1);"
		"burnt = clamp(1 - (grain - level) * 8, 0, 1) * 0.8;"
		"rgb = under * ((1 - burnt) * keep);"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w * keep);" );

	kind& drag = catalog_add ( "smear", "Smear", "Distort", "Drags the picture from one point to another inside a soft round area.", smear );

	with_point ( drag, "from", 40.0f, 50.0f, "Where the smear starts, in percent" );
	with_point ( drag, "to", 60.0f, 50.0f, "Where the smear ends, in percent" );
	with_number ( drag, "radius", 80.0f, 1.0f, 10000.0f, "Size of the smeared area in pixels" );
	with_number ( drag, "amount", 100.0f, -1000.0f, 1000.0f, "Strength in percent" );
	with_shade ( drag,
		"spot = pos + 0.5; area = size;"
		"ax = area.x * p0.x / 100; ay = area.y * p0.y / 100;"
		"bx = area.x * p1.x / 100; by = area.y * p1.y / 100;"
		"dx = spot.x - bx; dy = spot.y - by;"
		"fall = clamp(1 - sqrt(dx * dx + dy * dy) / max(p2.x, 1), 0, 1);"
		"pull = fall * fall * p3.x / 100;"
		"out = sample(vec(spot.x - (bx - ax) * pull, spot.y - (by - ay) * pull, 0, 0));" );

	kind& stream = catalog_add ( "flow", "Flow", "Distort", "Pulls the picture toward one point and pushes it from another, like liquid.", flow );

	with_point ( stream, "first", 35.0f, 50.0f, "First point, in percent" );
	with_number ( stream, "first_amount", 50.0f, -200.0f, 200.0f, "Pull toward the first point; negative pushes" );
	with_point ( stream, "second", 65.0f, 50.0f, "Second point, in percent" );
	with_number ( stream, "second_amount", -50.0f, -200.0f, 200.0f, "Pull toward the second point; negative pushes" );
	with_number ( stream, "radius", 120.0f, 1.0f, 10000.0f, "Reach of each point in pixels" );
	with_shade ( stream,
		"spot = pos + 0.5; area = size;"
		"ax = area.x * p0.x / 100 - spot.x; ay = area.y * p0.y / 100 - spot.y;"
		"bx = area.x * p2.x / 100 - spot.x; by = area.y * p2.y / 100 - spot.y;"
		"r = max(p4.x, 1);"
		"fa = clamp(1 - sqrt(ax * ax + ay * ay) / r, 0, 1);"
		"fb = clamp(1 - sqrt(bx * bx + by * by) / r, 0, 1);"
		"pa = fa * fa * p1.x / 100; pb = fb * fb * p3.x / 100;"
		"out = sample(vec(spot.x + ax * pa + bx * pb, spot.y + ay * pa + by * pb, 0, 0));" );
}