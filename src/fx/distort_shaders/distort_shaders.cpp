#include "fx/distort_shaders/distort_shaders.h"

void fx::distort_shaders_add ( ) {
	shade_named ( "offset",
		"spot = pos; area = size;"
		"fx = spot.x - floor(p0.x + 0.5); fy = spot.y - floor(p0.y + 0.5);"
		"mx = fx - floor(fx / area.x) * area.x; my = fy - floor(fy / area.y) * area.y;"
		"mx = mx - area.x * step(area.x, mx) + area.x * (1 - step(0, mx));"
		"my = my - area.y * step(area.y, my) + area.y * (1 - step(0, my));"
		"out = fetch(in0, mx - spot.x, my - spot.y);" );

	shade_named ( "flip",
		"spot = pos; area = size;"
		"dx = (area.x - 1 - spot.x - spot.x) * step(0.5, p0.x);"
		"dy = (area.y - 1 - spot.y - spot.y) * step(0.5, p1.x);"
		"out = fetch(in0, dx, dy);" );

	shade_named ( "mirror",
		"x = pos.x;"
		"middle = floor(size.x * clamp(p0.x / 100, 0, 1));"
		"out = mix(under, fetch(in0, middle * 2 - 1 - x - x, 0), step(middle, x));" );

	shade_named ( "wave",
		"spot = pos;"
		"phase = p2.x * 3.14159265 / 180 + p14.x * p3.x * 6.2831853;"
		"turn = spot.x / max(p1.x, 1) * 6.2831853 + phase;"
		"wrapped = turn - 6.2831853 * floor(turn / 6.2831853);"
		"out = sample(vec(spot.x + 0.5, spot.y + 0.5 + sin(wrapped) * p0.x, 0, 0));" );

	shade_named ( "bulge",
		"spot = pos + 0.5; area = size;"
		"cx = area.x * p0.x / 100; cy = area.y * p0.y / 100;"
		"dx = spot.x - cx; dy = spot.y - cy;"
		"far = sqrt(dx * dx + dy * dy) / max(p1.x, 1);"
		"pull = 1 - clamp(p2.x / 100, -1, 1) * (1 - far) * (1 - far);"
		"out = mix(sample(vec(cx + dx * pull, cy + dy * pull, 0, 0)), under, step(1, far));" );

	shade_named ( "twirl",
		"spot = pos + 0.5; area = size;"
		"cx = area.x * p0.x / 100; cy = area.y * p0.y / 100;"
		"dx = spot.x - cx; dy = spot.y - cy;"
		"far = sqrt(dx * dx + dy * dy) / max(p1.x, 1);"
		"turn = p2.x * 3.14159265 / 180 * (1 - far) * (1 - far);"
		"wrapped = turn - 6.2831853 * floor(turn / 6.2831853);"
		"c = cos(wrapped); s = sin(wrapped);"
		"out = mix(sample(vec(cx + dx * c + dy * s, cy - dx * s + dy * c, 0, 0)), under, step(1, far));" );

	shade_named ( "ripple",
		"spot = pos + 0.5; area = size;"
		"cx = area.x * p0.x / 100; cy = area.y * p0.y / 100;"
		"dx = spot.x - cx; dy = spot.y - cy;"
		"far = sqrt(dx * dx + dy * dy);"
		"turn = far / max(p2.x, 1) * 6.2831853 - p14.x * p3.x * 6.2831853;"
		"wrapped = turn - 6.2831853 * floor(turn / 6.2831853);"
		"push = sin(wrapped) * p1.x / max(far, 0.000001) * (1 - step(far, 0.001));"
		"out = sample(vec(cx + dx * (1 + push), cy + dy * (1 + push), 0, 0));" );
}