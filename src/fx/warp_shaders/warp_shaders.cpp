#include "fx/warp_shaders/warp_shaders.h"

void fx::warp_shaders_add ( ) {
	shade_named ( "turbulent_displace",
		"spot = pos + 0.5;"
		"cell = max(p1.x, 1);"
		"depth = p2.x / 360 + p14.x * p3.x;"
		"px = (layers(vec(spot.x / cell, spot.y / cell, depth, 5), 3) - 0.5) * 2 * p0.x;"
		"py = (layers(vec(spot.x / cell, spot.y / cell, depth, 911), 3) - 0.5) * 2 * p0.x;"
		"out = sample(vec(spot.x + px, spot.y + py, 0, 0));" );

	shade_named ( "polar",
		"spot = pos + 0.5; area = size;"
		"reach = min(area.x, area.y) * 0.5;"
		"dx = spot.x - area.x * 0.5; dy = spot.y - area.y * 0.5;"
		"turn = angle(vec(dx, -dy, 0, 0)) / 6.2831853;"
		"turn = turn + 1 - step(0, turn);"
		"wrapped = sample(vec(turn * area.x, sqrt(dx * dx + dy * dy) / reach * area.y, 0, 0));"
		"a = spot.x / area.x * 6.2831853; far = spot.y / area.y * reach;"
		"flat = sample(vec(area.x * 0.5 + sin(a) * far, area.y * 0.5 - cos(a) * far, 0, 0));"
		"out = mix(flat, wrapped, step(0.5, p0.x));" );

	shade_named ( "kaleidoscope",
		"spot = pos + 0.5; area = size;"
		"cx = area.x * p0.x / 100; cy = area.y * p0.y / 100;"
		"wedge = 6.2831853 / clamp(floor(p1.x + 0.5), 2, 64);"
		"spin = p2.x * 3.14159265 / 180;"
		"dx = spot.x - cx; dy = spot.y - cy;"
		"far = sqrt(dx * dx + dy * dy);"
		"a = angle(vec(dy, dx, 0, 0)) - spin;"
		"a = a - wedge * floor(a / wedge);"
		"a = mix(a, wedge - a, 1 - step(a, wedge * 0.5));"
		"out = sample(vec(cx + cos(a + spin) * far, cy + sin(a + spin) * far, 0, 0));" );

	shade_named ( "tile",
		"spot = pos + 0.5; area = size;"
		"columns = clamp(floor(p0.x + 0.5), 1, 64); rows = clamp(floor(p1.x + 0.5), 1, 64);"
		"across = spot.x / area.x * columns; down = spot.y / area.y * rows;"
		"column = floor(across); row = floor(down);"
		"across = across - column; down = down - row;"
		"flip = step(0.5, p2.x);"
		"across = mix(across, 1 - across, flip * (column - 2 * floor(column * 0.5)));"
		"down = mix(down, 1 - down, flip * (row - 2 * floor(row * 0.5)));"
		"out = sample(vec(across * area.x, down * area.y, 0, 0));" );

	shade_named ( "lens_distortion",
		"spot = pos + 0.5; area = size;"
		"cx = area.x * 0.5; cy = area.y * 0.5;"
		"reach = sqrt(cx * cx + cy * cy);"
		"dx = (spot.x - cx) / reach; dy = (spot.y - cy) / reach;"
		"scale = 1 + p0.x / 100 * 0.5 * (dx * dx + dy * dy);"
		"out = sample(vec(cx + dx * scale * reach, cy + dy * scale * reach, 0, 0));" );

	shade_named ( "chromatic_aberration",
		"spot = pos + 0.5; area = size;"
		"cx = area.x * 0.5; cy = area.y * 0.5;"
		"reach = sqrt(cx * cx + cy * cy);"
		"sx = (spot.x - cx) / reach * p0.x; sy = (spot.y - cy) / reach * p0.x;"
		"first = sample(vec(spot.x + sx, spot.y + sy, 0, 0));"
		"middle = sample(vec(spot.x, spot.y, 0, 0));"
		"last = sample(vec(spot.x - sx, spot.y - sy, 0, 0));"
		"out = vec(first.x, middle.y, last.z, max(middle.w, max(first.w, last.w)));" );

	shade_named ( "rgb_split",
		"spot = pos + 0.5;"
		"a = p1.x * 3.14159265 / 180;"
		"sx = cos(a) * p0.x; sy = sin(a) * p0.x;"
		"first = sample(vec(spot.x + sx, spot.y + sy, 0, 0));"
		"middle = sample(vec(spot.x, spot.y, 0, 0));"
		"last = sample(vec(spot.x - sx, spot.y - sy, 0, 0));"
		"out = vec(first.x, middle.y, last.z, max(middle.w, max(first.w, last.w)));" );

	shade_named ( "glitch",
		"spot = pos; area = size;"
		"bands = clamp(floor(p1.x + 0.5), 1, 512);"
		"band = floor(spot.y * bands / max(area.y, 1) + 0.00001);"
		"tick = floor(p14.x * p2.x);"
		"seed = p3.x - fract(abs(p3.x)) * (step(0, p3.x) * 2 - 1);"
		"torn = 1 - step(hash(vec(band, tick, seed + 17, 0)), 0.55);"
		"shift = (hash(vec(band, tick, seed, 0)) - 0.5) * 2 * p0.x * torn;"
		"split = shift * 0.25;"
		"x = spot.x + 0.5 - shift; y = spot.y + 0.5;"
		"first = sample(vec(x + split, y, 0, 0));"
		"middle = sample(vec(x, y, 0, 0));"
		"last = sample(vec(x - split, y, 0, 0));"
		"out = vec(first.x, middle.y, last.z, max(middle.w, max(first.w, last.w)));" );

	shade_named ( "transform",
		"spot = pos + 0.5; area = size;"
		"cx = area.x * 0.5; cy = area.y * 0.5;"
		"tx = area.x * p0.x / 100; ty = area.y * p0.y / 100;"
		"scale = max(abs(p1.x) / 100, 0.0001);"
		"a = -p2.x * 3.14159265 / 180;"
		"c = cos(a); s = sin(a);"
		"dx = (spot.x - tx) / scale; dy = (spot.y - ty) / scale;"
		"out = sample(vec(cx + dx * c - dy * s, cy + dx * s + dy * c, 0, 0));" );
}