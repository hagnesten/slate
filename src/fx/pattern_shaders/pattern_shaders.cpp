#include "fx/pattern_shaders/pattern_shaders.h"

void fx::pattern_shaders_add ( ) {
	shade_named ( "fractal_noise",
		"cell = max(p0.x, 1);"
		"spot = (pos + 0.5) / cell;"
		"cloud = layers(vec(spot.x, spot.y, p3.x / 360 + p14.x * p4.x, 3), clamp(floor(p1.x + 0.5), 1, 8));"
		"light = decode(clamp((cloud - 0.5) * (p2.x / 100) + 0.5, 0, 1)) * under.w;"
		"rgb = mix(under, light, clamp(p5.x / 100, 0, 1));"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "stripes",
		"spot = pos + 0.5;"
		"a = p3.x * 3.14159265 / 180;"
		"wide = max(p2.x, 1);"
		"along = (spot.x * cos(a) + spot.y * sin(a)) / wide;"
		"inside = along - 2 * floor(along * 0.5);"
		"edge = clamp((abs(inside - 1) - 0.5) * wide + 0.5, 0, 1);"
		"rgb = mix(decode(p1), decode(p0), edge) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "dots",
		"spot = pos + 0.5;"
		"space = max(p2.x, 2);"
		"radius = space * clamp(p3.x, 0, 150) / 200;"
		"dx = spot.x - (floor(spot.x / space) + 0.5) * space;"
		"dy = spot.y - (floor(spot.y / space) + 0.5) * space;"
		"cover = clamp(radius - sqrt(dx * dx + dy * dy) + 0.5, 0, 1);"
		"rgb = mix(decode(p1), decode(p0), cover) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "cells",
		"cell = max(p2.x, 2);"
		"spot = (pos + 0.5) / cell;"
		"depth = p3.x / 360 + p14.x * p4.x;"
		"cx = floor(spot.x); cy = floor(spot.y);"
		"nearest = 4;"
		"repeat v from -1 to 1 { repeat h from -1 to 1 {"
		"  turn = (hash(vec(cx + h, cy + v, 29, 0)) + depth) * 6.2831853;"
		"  reach = 0.15 + 0.3 * hash(vec(cx + h, cy + v, 71, 0));"
		"  dx = cx + h + 0.5 + cos(turn) * reach - spot.x;"
		"  dy = cy + v + 0.5 + sin(turn) * reach - spot.y;"
		"  nearest = min(nearest, dx * dx + dy * dy);"
		"} }"
		"rgb = mix(decode(p0), decode(p1), clamp(sqrt(nearest), 0, 1)) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "circle",
		"spot = pos + 0.5; area = size;"
		"dx = spot.x - area.x * p1.x / 100; dy = spot.y - area.y * p1.y / 100;"
		"cover = clamp((p2.x - sqrt(dx * dx + dy * dy)) / max(p3.x, 1) + 0.5, 0, 1) * clamp(p4.x / 100, 0, 1);"
		"rgb = mix(under, decode(p0) * under.w, cover);"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "four_color",
		"spot = (pos + 0.5) / size;"
		"upper = mix(decode(p0), decode(p1), spot.x);"
		"lower = mix(decode(p2), decode(p3), spot.x);"
		"rgb = mix(upper, lower, spot.y) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "gradient",
		"spot = pos + 0.5; half = size * 0.5;"
		"a = p2.x * 3.14159265 / 180;"
		"ax = cos(a); ay = sin(a);"
		"span = abs(ax) * half.x + abs(ay) * half.y;"
		"along = ((spot.x - half.x) * ax + (spot.y - half.y) * ay) / max(span, 0.001);"
		"rgb = mix(decode(p0), decode(p1), clamp(along * 0.5 + 0.5, 0, 1)) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "radial_gradient",
		"spot = pos + 0.5; area = size;"
		"dx = spot.x - area.x * p2.x / 100; dy = spot.y - area.y * p2.y / 100;"
		"rgb = mix(decode(p0), decode(p1), clamp(sqrt(dx * dx + dy * dy) / max(p3.x, 1), 0, 1)) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "checkerboard",
		"spot = pos;"
		"cell = clamp(floor(p2.x + 0.5), 1, 8192);"
		"sum = floor(spot.x / cell + 0.00001) + floor(spot.y / cell + 0.00001);"
		"odd = sum - 2 * floor(sum * 0.5 + 0.00001);"
		"rgb = decode(mix(p0, p1, odd)) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "grid",
		"spot = pos;"
		"cell = clamp(floor(p1.x + 0.5), 2, 8192);"
		"line = clamp(floor(p2.x + 0.5), 1, cell);"
		"mx = spot.x - floor(spot.x / cell + 0.00001) * cell;"
		"my = spot.y - floor(spot.y / cell + 0.00001) * cell;"
		"open = step(line, mx) * step(line, my);"
		"line_color = decode(p0) * under.w;"
		"rgb = mix(line_color, under, open);"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );
}