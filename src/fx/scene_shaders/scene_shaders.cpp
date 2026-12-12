#include "fx/scene_shaders/scene_shaders.h"

const char* const fx::edge_fade_shade =
	"r = floor(p0.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p0.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p0.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p0.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p0.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p0.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"keep = clamp((under.w / max(in1.w, 0.00000001) - 0.5) * 2, 0, 1) * (1 - step(in1.w, 0));"
	"out = mix(in1 * keep, in1, 1 - step(0.5, p0.x));";

void fx::scene_shaders_add ( ) {
	shade_named ( "vhs",
		"spot = pos;"
		"tick = floor(p14.x * 30);"
		"slip = (noise(vec(spot.y / 24, tick * 0.37, 0, 77)) - 0.5) * 2 * p1.x;"
		"fuzz = 1 - clamp(p2.x / 100, 0, 1) * 0.35 * hash(vec(0, spot.y, tick, 0));"
		"px = spot.x + 0.5 + slip; py = spot.y + 0.5;"
		"middle = sample(vec(px, py, 0, 0));"
		"red = sample(vec(px - p0.x, py, 0, 0));"
		"blue = sample(vec(px + p0.x, py, 0, 0));"
		"out = vec(red.x * fuzz, middle.y * fuzz, blue.z * fuzz, max(middle.w, max(red.w, blue.w)));" );

	shade_named ( "crt",
		"spot = pos; area = size;"
		"cx = area.x * 0.5; cy = area.y * 0.5;"
		"row = spot.y - floor(spot.y / 3 + 0.00001) * 3;"
		"dim = 1 - clamp(p1.x / 100, 0, 1) * 0.55 * step(1.5, row);"
		"dx = (spot.x + 0.5 - cx) / cx; dy = (spot.y + 0.5 - cy) / cy;"
		"far = dx * dx + dy * dy;"
		"scale = 1 + p0.x / 100 * 0.25 * far;"
		"light = dim * (1 - clamp(p2.x / 100, 0, 1) * clamp(far * 0.5, 0, 1));"
		"got = sample(vec(cx + dx * scale * cx, cy + dy * scale * cy, 0, 0));"
		"out = vec(got.x * light, got.y * light, got.z * light, got.w);" );

	shade_named ( "light_leak",
		"spot = pos + 0.5; area = size;"
		"reach = max(p2.x / 100, 0.01) * area.x;"
		"cx = area.x * (0.5 + 0.5 * sin(p14.x * p3.x * 6.2831853)); cy = area.y * 0.2;"
		"dx = spot.x - cx; dy = (spot.y - cy) * 0.6;"
		"glow = clamp(1 - sqrt(dx * dx + dy * dy) / reach, 0, 1);"
		"glow = glow * glow * clamp(p1.x / 100, 0, 1);"
		"rgb = min(under + decode(p0) * glow * under.w, under.w);"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "spotlight",
		"spot = pos + 0.5; area = size;"
		"dx = spot.x - area.x * p0.x / 100; dy = spot.y - area.y * p0.y / 100;"
		"outside = clamp((sqrt(dx * dx + dy * dy) - p1.x) / max(p2.x, 1), 0, 1);"
		"keep = 1 - clamp(p3.x / 100, 0, 1) * outside;"
		"out = vec(under.x * keep, under.y * keep, under.z * keep, under.w);" );

	shade_named ( "edge_fade", edge_fade_shade );

	shade_named ( "shear",
		"spot = pos + 0.5; area = size;"
		"cx = area.x * 0.5; cy = area.y * 0.5;"
		"out = sample(vec(spot.x - (spot.y - cy) * (p0.x / 100), spot.y - (spot.x - cx) * (p1.x / 100), 0, 0));" );

	shade_named ( "mirror_four",
		"spot = pos + 0.5; area = size;"
		"cx = area.x * p0.x / 100; cy = area.y * p0.y / 100;"
		"out = sample(vec(cx - abs(spot.x - cx), cy - abs(spot.y - cy), 0, 0));" );

	shade_named ( "block_displace",
		"spot = pos;"
		"cell = clamp(floor(p0.x + 0.5), 2, 4096);"
		"whole = p2.x - fract(abs(p2.x)) * (step(0, p2.x) * 2 - 1);"
		"seed = whole + floor(p14.x * p3.x) * 131;"
		"bx = floor(spot.x / cell + 0.00001); by = floor(spot.y / cell + 0.00001);"
		"dx = floor((hash(vec(bx, by, seed, 0)) - 0.5) * 2 * p1.x + 0.5);"
		"dy = floor((hash(vec(bx, by, seed + 9, 0)) - 0.5) * 2 * p1.x + 0.5);"
		"out = fetch(in0, dx, dy);" );

	shade_named ( "scatter",
		"use = step(0.5, p1.x);"
		"nx = mix(grain(7), grain_layer(0), use);"
		"ny = mix(grain(12), grain_layer(5), use);"
		"dx = floor((nx - 0.5) * 2 * p0.x + 0.5);"
		"dy = floor((ny - 0.5) * 2 * p0.x + 0.5);"
		"out = fetch_edge(in0, dx, dy);" );

	shade_named ( "engrave",
		"c = encode(under / max(under.w, 0.00000001));"
		"spot = pos + 0.5;"
		"pitch = max(p2.x, 2);"
		"a = p3.x * 3.14159265 / 180;"
		"across = (spot.x * -sin(a) + spot.y * cos(a)) / pitch;"
		"inside = abs(across - floor(across) - 0.5) * 2;"
		"ink = clamp(((1 - dot3(c, vec(0.2126, 0.7152, 0.0722, 0))) - inside) * pitch * 0.5 + 0.5, 0, 1);"
		"rgb = decode(mix(p1, p0, ink)) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "color_vignette",
		"spot = pos + 0.5; area = size;"
		"cx = area.x * 0.5; cy = area.y * 0.5;"
		"dx = (spot.x - cx) / cx; dy = (spot.y - cy) / cy;"
		"open = clamp(p2.x / 100, 0, 1);"
		"edge = clamp((sqrt(dx * dx + dy * dy) - open) / max(1.4142 - open, 0.01), 0, 1);"
		"edge = edge * edge * clamp(p1.x / 100, 0, 1);"
		"rgb = mix(under, decode(p0) * under.w, edge);"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "crop",
		"spot = pos + 0.5; area = size;"
		"left = area.x * p0.x / 100; right = area.x * (1 - p1.x / 100);"
		"top = area.y * p2.x / 100; bottom = area.y * (1 - p3.x / 100);"
		"inside = min(min(spot.x - left, right - spot.x), min(spot.y - top, bottom - spot.y));"
		"out = under * clamp(inside / max(p4.x, 0.5) + 0.5, 0, 1);" );

	shade_named ( "color_bars",
		"spot = pos; area = size;"
		"bar = clamp(floor(spot.x * 7 / max(area.x, 1) + 0.00001), 0, 6);"
		"level = clamp(p0.x / 75, 0, 1.3333);"
		"red = 0.75 * (1 - step(1.5, bar) + step(3.5, bar) - step(5.5, bar));"
		"green = 0.75 * (1 - step(3.5, bar));"
		"blue = 0.75 * (1 - (bar - 2 * floor(bar * 0.5 + 0.00001)));"
		"bars = clamp(vec(red, green, blue, 0) * level, 0, 1);"
		"ramp = spot.x / max(area.x - 1, 1);"
		"c = mix(bars, vec(ramp, ramp, ramp, 0), step(area.y * 3, spot.y * 4));"
		"rgb = decode(c) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "plasma",
		"cell = max(p0.x, 4);"
		"spot = (pos + 0.5) / cell;"
		"drift = p14.x * p1.x + p2.x / 360;"
		"wave = sin(spot.x + drift * 6.2832) + sin(spot.y * 1.3 - drift * 4) + sin((spot.x + spot.y) * 0.7 + drift * 2) + sin(sqrt(spot.x * spot.x + spot.y * spot.y) - drift * 5);"
		"rgb = decode(from_hsl(vec((wave + 4) * 45 + p3.x, 0.75, 0.5, 0))) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "sunburst",
		"spot = pos + 0.5; area = size;"
		"dx = spot.x - area.x * p2.x / 100; dy = spot.y - area.y * p2.y / 100;"
		"far = sqrt(dx * dx + dy * dy);"
		"count = clamp(floor(p3.x + 0.5), 2, 200);"
		"turn = (p4.x + p14.x * p5.x) * 3.14159265 / 180;"
		"slice = (angle(vec(dy, dx, 0, 0)) - turn) / 6.2831853 * count;"
		"inside = abs(slice - floor(slice) - 0.5) * 2;"
		"edge = clamp((inside - 0.5) * far * 6.2831853 / count * 0.5 + 0.5, 0, 1);"
		"rgb = mix(decode(p0), decode(p1), edge) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "rings",
		"spot = pos + 0.5; area = size;"
		"dx = spot.x - area.x * p2.x / 100; dy = spot.y - area.y * p2.y / 100;"
		"wide = max(p3.x, 2);"
		"band = sqrt(dx * dx + dy * dy) / wide - p14.x * p4.x;"
		"inside = abs(band - 2 * floor(band * 0.5) - 1);"
		"edge = clamp((inside - 0.5) * wide + 0.5, 0, 1);"
		"rgb = mix(decode(p0), decode(p1), edge) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "starfield",
		"spot = pos;"
		"cell = clamp(floor(p2.x + 0.5), 4, 2048);"
		"seed = p4.x - fract(abs(p4.x)) * (step(0, p4.x) * 2 - 1);"
		"gx = floor(spot.x / cell + 0.00001); gy = floor(spot.y / cell + 0.00001);"
		"light = 0;"
		"repeat v from -1 to 1 { repeat h from -1 to 1 {"
		"  bx = gx + h; by = gy + v;"
		"  sx = (bx + hash(vec(bx, by, seed, 0))) * cell;"
		"  sy = (by + hash(vec(bx, by, seed + 3, 0))) * cell;"
		"  radius = 0.6 + 1.6 * hash(vec(bx, by, seed + 11, 0));"
		"  pulse = 0.6 + 0.4 * sin((p14.x * p3.x + hash(vec(bx, by, seed + 17, 0))) * 6.2831853);"
		"  dx = spot.x + 0.5 - sx; dy = spot.y + 0.5 - sy;"
		"  light = max(light, clamp(radius - sqrt(dx * dx + dy * dy), 0, 1) * pulse);"
		"} }"
		"rgb = mix(decode(p1), decode(p0), light) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "spiral",
		"spot = pos + 0.5; area = size;"
		"dx = spot.x - area.x * p2.x / 100; dy = spot.y - area.y * p2.y / 100;"
		"far = sqrt(dx * dx + dy * dy);"
		"arms = clamp(floor(p3.x + 0.5), 1, 64);"
		"tight = max(p4.x, 2);"
		"band = angle(vec(dy, dx, 0, 0)) / 6.2831853 * arms + far / tight - p14.x * p5.x;"
		"inside = abs(band - floor(band) - 0.5) * 2;"
		"edge = clamp((inside - 0.5) * min(tight, far * 6.2831853 / arms) * 0.5 + 0.5, 0, 1);"
		"rgb = mix(decode(p0), decode(p1), edge) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "gradient_three",
		"spot = pos + 0.5; half = size * 0.5;"
		"a = p3.x * 3.14159265 / 180;"
		"ax = cos(a); ay = sin(a);"
		"span = max(abs(ax) * half.x + abs(ay) * half.y, 0.001);"
		"middle = clamp(p4.x / 100, 0.01, 0.99);"
		"t = clamp(((spot.x - half.x) * ax + (spot.y - half.y) * ay) / span * 0.5 + 0.5, 0, 1);"
		"low = mix(decode(p0), decode(p1), t / middle);"
		"high = mix(decode(p1), decode(p2), (t - middle) / (1 - middle));"
		"rgb = mix(low, high, step(middle, t)) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );
}