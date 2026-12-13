#include "fx/brush_shaders/brush_shaders.h"

void fx::brush_shaders_add ( ) {
	shade_named ( "color_emboss",
		"a = p0.x * 3.14159265 / 180;"
		"dx = cos(a) * p1.x; dy = -sin(a) * p1.x;"
		"spot = pos + 0.5;"
		"ahead = sample(vec(spot.x + dx, spot.y + dy, 0, 0));"
		"behind = sample(vec(spot.x - dx, spot.y - dy, 0, 0));"
		"lift = ((ahead.x + ahead.y + ahead.z) - (behind.x + behind.y + behind.z)) / 3 * (p2.x / 100);"
		"rgb = min(max(under + lift * under.w, 0), under.w);"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "motion_tile",
		"spot = pos + 0.5; area = size;"
		"tx = clamp(p0.x, 1, 100) / 100 * area.x; ty = clamp(p1.x, 1, 100) / 100 * area.y;"
		"cx = area.x * 0.5; cy = area.y * 0.5;"
		"u = (spot.x - cx) / tx + 0.5; v = (spot.y - cy) / ty + 0.5;"
		"row = floor(v); u = u + p3.x / 100 * row;"
		"column = floor(u); fu = u - column; fv = v - row;"
		"mirror = 1 - step(p2.x, 0.5);"
		"odd_column = abs(column - 2 * floor(column * 0.5)); odd_row = abs(row - 2 * floor(row * 0.5));"
		"fu = mix(fu, 1 - fu, mirror * odd_column); fv = mix(fv, 1 - fv, mirror * odd_row);"
		"out = sample(vec(cx + (fu - 0.5) * tx, cy + (fv - 0.5) * ty, 0, 0));" );

	shade_named ( "smart_blur",
		"r = clamp(floor(p0.x + 0.5), 1, 16); limit = p1.x / 100;"
		"here = fetch_edge(in0, 0, 0); sum = 0; weight = 0;"
		"repeat j from -r to r { repeat k from -r to r {"
		"other = fetch_edge(in0, k, j);"
		"gap = abs(other.x - here.x) + abs(other.y - here.y) + abs(other.z - here.z) + abs(other.w - here.w);"
		"keep = step(gap, limit); sum = sum + other * keep; weight = weight + keep; } }"
		"out = sum / max(weight, 1);" );
}