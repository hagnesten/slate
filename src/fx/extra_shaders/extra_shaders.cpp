#include "fx/extra_shaders/extra_shaders.h"

const char* const fx::neon_shade =
	"w = vec(0.2126, 0.7152, 0.0722, 0.5);"
	"a0 = dot(fetch_edge(in0, -1, -1), w); a1 = dot(fetch_edge(in0, 0, -1), w); a2 = dot(fetch_edge(in0, 1, -1), w);"
	"a3 = dot(fetch_edge(in0, -1, 0), w); a5 = dot(fetch_edge(in0, 1, 0), w);"
	"a6 = dot(fetch_edge(in0, -1, 1), w); a7 = dot(fetch_edge(in0, 0, 1), w); a8 = dot(fetch_edge(in0, 1, 1), w);"
	"across = a2 + 2 * a5 + a8 - a0 - 2 * a3 - a6;"
	"down = a6 + 2 * a7 + a8 - a0 - 2 * a1 - a2;"
	"edge = clamp(sqrt(across * across + down * down) * (p1.x / 100 * 5), 0, 1);"
	"tint = decode(p0);"
	"out = vec(tint.x, tint.y, tint.z, 1) * edge;"
	"---"
	"r = floor(p2.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p2.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p2.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p2.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p2.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p2.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"w = vec(0.2126, 0.7152, 0.0722, 0.5);"
	"a0 = dot(fetch_edge(in1, -1, -1), w); a1 = dot(fetch_edge(in1, 0, -1), w); a2 = dot(fetch_edge(in1, 1, -1), w);"
	"a3 = dot(fetch_edge(in1, -1, 0), w); a5 = dot(fetch_edge(in1, 1, 0), w);"
	"a6 = dot(fetch_edge(in1, -1, 1), w); a7 = dot(fetch_edge(in1, 0, 1), w); a8 = dot(fetch_edge(in1, 1, 1), w);"
	"across = a2 + 2 * a5 + a8 - a0 - 2 * a3 - a6;"
	"down = a6 + 2 * a7 + a8 - a0 - 2 * a1 - a2;"
	"edge = clamp(sqrt(across * across + down * down) * (p1.x / 100 * 5), 0, 1);"
	"tint = decode(p0);"
	"lines = vec(tint.x, tint.y, tint.z, 1) * edge;"
	"made = clamp(lines + under * 0.8, 0, 1);"
	"out = vec(made.x, made.y, made.z, max(made.w, max(made.x, max(made.y, made.z))));";

void fx::extra_shaders_add ( ) {
	shade_named ( "camera_shake",
		"spot = pos + 0.5;"
		"beat = p14.x * max(p1.x, 0.01);"
		"k = floor(max(p2.x, 0));"
		"mx = (noise_layer(vec(beat, 0.5, 0, k)) - 0.5) * 2 * p0.x;"
		"my = (noise_layer(vec(beat, 7.5, 0, k + 31)) - 0.5) * 2 * p0.x;"
		"out = sample(vec(spot.x - mx, spot.y - my, 0, 0));" );

	shade_named ( "jitter_rows",
		"spot = pos;"
		"band = max(p1.x, 1);"
		"tick = floor(max(p14.x * p2.x, 0));"
		"push = (hash_layer(vec(floor(spot.y / band), 3, tick * 131, 0)) - 0.5) * 2 * p0.x;"
		"out = sample(vec(spot.x + 0.5 - push, spot.y + 0.5, 0, 0));" );

	shade_named ( "pixel_stretch",
		"spot = pos + 0.5; area = size;"
		"line = p0.x / 100 * area.x;"
		"right = step(0.5, p1.x);"
		"beyond = mix(1 - step(line, spot.x), 1 - step(spot.x, line), right);"
		"got = sample(vec(clamp(line, 0.5, area.x - 0.5), spot.y, 0, 0));"
		"out = mix(under, got, beyond);" );

	shade_named ( "mirror_tile",
		"spot = pos + 0.5; area = size;"
		"scale = max(p0.x / 100, 0.02);"
		"u = ((spot.x - area.x * 0.5) / scale + area.x * 0.5 + p1.x / 100 * area.x) / area.x;"
		"v = ((spot.y - area.y * 0.5) / scale + area.y * 0.5 + p1.y / 100 * area.y) / area.y;"
		"u = u * 0.5 - floor(u * 0.5); v = v * 0.5 - floor(v * 0.5);"
		"u = mix(u * 2, 2 - u * 2, step(0.5, u)); v = mix(v * 2, 2 - v * 2, step(0.5, v));"
		"out = sample(vec(clamp(u * area.x, 0.5, area.x - 0.5), clamp(v * area.y, 0.5, area.y - 0.5), 0, 0));" );

	shade_named ( "squeeze",
		"spot = pos + 0.5; area = size;"
		"sx = area.x * 0.5 + (spot.x - area.x * 0.5) / max(p0.x / 100, 0.01);"
		"sy = area.y * 0.5 + (spot.y - area.y * 0.5) / max(p1.x / 100, 0.01);"
		"inside = step(0, sx) * step(0, sy) * step(sx, area.x) * step(sy, area.y);"
		"out = sample(vec(sx, sy, 0, 0)) * inside;" );

	shade_named ( "channel_swap",
		"i = clamp(floor(p0.x + 0.5), 0, 5);"
		"s1 = step(0.5, i); s2 = step(1.5, i); s3 = step(2.5, i); s4 = step(3.5, i); s5 = step(4.5, i);"
		"r = mix(mix(mix(mix(mix(under.x, under.x, s1), under.y, s2), under.y, s3), under.z, s4), under.z, s5);"
		"g = mix(mix(mix(mix(mix(under.y, under.z, s1), under.x, s2), under.z, s3), under.x, s4), under.y, s5);"
		"b = mix(mix(mix(mix(mix(under.z, under.y, s1), under.z, s2), under.x, s3), under.y, s4), under.x, s5);"
		"out = vec(r, g, b, under.w);" );

	shade_named ( "shadow_tint",
		"c = encode(under / max(under.w, 0.00000001));"
		"share = clamp(1 - dot3(c, vec(0.2126, 0.7152, 0.0722, 0)) / max(p2.x / 100, 0.01), 0, 1) * (p1.x / 100);"
		"c = clamp(c + (p0 - c) * share * 0.6, 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "hatch",
		"gap = max(p0.x, 2);"
		"spot = pos;"
		"light = mix(0, dot3(under, vec(0.2126, 0.7152, 0.0722, 0)) / max(under.w, 0.0001), 1 - step(under.w, 0.0001));"
		"gloom = 1 - clamp(sqrt(max(light, 0)), 0, 1);"
		"dark = gloom * gloom * 1.6;"
		"one = (spot.x + spot.y) / gap; two = (spot.x - spot.y) / gap;"
		"first = abs(one - floor(one) - 0.5) * 2; second = abs(two - floor(two) - 0.5) * 2;"
		"line = clamp((dark * 1.2 - first) * gap * 0.5, 0, 1);"
		"line = max(line, clamp(((dark - 0.5) * 1.6 - second) * gap * 0.5, 0, 1));"
		"rgb = (decode(p1) * (1 - line) + decode(p2) * line) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "line_screen",
		"gap = max(p0.x, 2);"
		"place = (pos.y + 0.5) / gap;"
		"away = abs(place - floor(place) - 0.5) * 2;"
		"light = mix(0, dot3(under, vec(0.2126, 0.7152, 0.0722, 0)) / max(under.w, 0.0001), 1 - step(under.w, 0.0001));"
		"gloom = 1 - clamp(sqrt(max(light, 0)), 0, 1);"
		"dark = gloom * gloom * 1.6;"
		"line = clamp((dark - away) * gap * 0.5 + 0.5, 0, 1);"
		"rgb = (decode(p1) * (1 - line) + decode(p2) * line) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "neon_edges", neon_shade );

	shade_named ( "tiles_shuffle",
		"spot = pos; area = size;"
		"cell = max(p0.x, 4);"
		"k = floor(max(p2.x, 0));"
		"column = floor(spot.x / cell); row = floor(spot.y / cell);"
		"sx = spot.x + 0.5 + (hash_layer(vec(column, row, k, 0)) - 0.5) * 2 * p1.x;"
		"sy = spot.y + 0.5 + (hash_layer(vec(column, row, k + 53, 0)) - 0.5) * 2 * p1.x;"
		"out = sample(vec(clamp(sx, 0.5, area.x - 0.5), clamp(sy, 0.5, area.y - 0.5), 0, 0));" );

	shade_named ( "rain",
		"spot = pos;"
		"amount = clamp(p0.x / 100, 0, 1);"
		"length = max(p1.x, 2);"
		"fall = p14.x * p3.x;"
		"slanted = spot.x + spot.y * (p2.x / 100);"
		"column = floor(slanted / 3) + 100000;"
		"drop = hash_layer(vec(column, 1, 0, 0));"
		"speed = 0.7 + hash_layer(vec(column, 2, 0, 0)) * 0.6;"
		"place = (spot.y - fall * speed) / (length * 6) + drop * 17;"
		"along = place - floor(place);"
		"use = (1 - step(amount * 0.35, drop)) * (1 - step(0.16666667, along));"
		"cover = clamp(along * 6 * 0.45, 0, 1) * use;"
		"out = vec(0.75, 0.8, 0.9, 1) * cover + under * (1 - cover);" );

	shade_named ( "snow",
		"spot = pos;"
		"amount = clamp(p0.x / 100, 0, 1);"
		"flake = max(p1.x, 1);"
		"fall = p14.x * p2.x;"
		"cell = flake * 8;"
		"made = under;"
		"repeat l from 0 to 2 {"
		"  depth = 1 - l * 0.28;"
		"  drift = sin(p14.x * 0.8 + l * 2) * cell * 0.3;"
		"  px = (spot.x + drift) / (cell * depth); py = (spot.y - fall * depth) / (cell * depth);"
		"  column = floor(px) + 100000; row = floor(py) + 100000;"
		"  use = step(hash_layer(vec(column, row, l * 71, 0)), amount * 0.6);"
		"  dx = px - floor(px) - (0.2 + hash_layer(vec(column, row, l * 71 + 1, 0)) * 0.6);"
		"  dy = py - floor(py) - (0.2 + hash_layer(vec(column, row, l * 71 + 2, 0)) * 0.6);"
		"  away = sqrt(dx * dx + dy * dy) * cell * depth;"
		"  cover = clamp((flake * depth * 0.5 - away + 0.5) * (0.5 + 0.5 * depth), 0, 1) * use;"
		"  made = vec(1, 1, 1, 1) * cover + made * (1 - cover);"
		"}"
		"out = made;" );

	shade_named ( "bokeh",
		"spot = pos; area = size;"
		"count = clamp(floor(p0.x + 0.5), 0, 400);"
		"disc_size = max(p1.x, 2);"
		"glow = p2.x / 100;"
		"tint = decode(p3);"
		"k = floor(max(p4.x, 0));"
		"made = under;"
		"repeat i from 0 to count - 1 {"
		"  cx = hash_layer(vec(i, 1, k, 0)) * area.x;"
		"  cy = hash_layer(vec(i, 2, k, 0)) * area.y + sin(p14.x * 0.4 + i) * disc_size * 0.3;"
		"  radius = disc_size * (0.4 + hash_layer(vec(i, 3, k, 0)) * 0.9);"
		"  bright = glow * (0.25 + hash_layer(vec(i, 4, k, 0)) * 0.5);"
		"  lo = cx - radius - 2; hi = cx + radius + 2; top = cy - radius - 2; bottom = cy + radius + 2;"
		"  lo = max(lo - fract(abs(lo)) * (step(0, lo) * 2 - 1), 0); hi = min(hi - fract(abs(hi)) * (step(0, hi) * 2 - 1), area.x - 1);"
		"  top = max(top - fract(abs(top)) * (step(0, top) * 2 - 1), 0); bottom = min(bottom - fract(abs(bottom)) * (step(0, bottom) * 2 - 1), area.y - 1);"
		"  inside = step(lo, spot.x) * step(spot.x, hi) * step(top, spot.y) * step(spot.y, bottom);"
		"  dx = spot.x + 0.5 - cx; dy = spot.y + 0.5 - cy;"
		"  away = sqrt(dx * dx + dy * dy);"
		"  disc = clamp(radius - away + 0.5, 0, 1) * (0.7 + 0.3 * clamp(away / radius, 0, 1));"
		"  lit = clamp(made + tint * disc * bright, 0, 1);"
		"  lit = vec(lit.x, lit.y, lit.z, clamp(max(made.w, max(lit.x, max(lit.y, lit.z))), 0, 1));"
		"  made = made * (1 - inside) + lit * inside;"
		"}"
		"out = made;" );

	shade_named ( "speed_lines",
		"spot = pos + 0.5; area = size;"
		"cx = p0.x / 100 * area.x; cy = p0.y / 100 * area.y;"
		"count = max(p1.x, 4);"
		"clear = p2.x / 100 * min(area.x, area.y) * 0.5;"
		"tick = floor(max(p14.x * p4.x, 0));"
		"dx = spot.x - cx; dy = spot.y - cy;"
		"away = sqrt(dx * dx + dy * dy);"
		"around = (angle(vec(dy, dx, 0, 0)) / 6.2831853 + 0.5) * count;"
		"wedge = floor(around);"
		"inside = around - floor(around);"
		"thick = 0.1 + hash_layer(vec(wedge, 1, tick * 17, 0)) * 0.35;"
		"start = clear * (0.8 + hash_layer(vec(wedge, 2, tick * 17, 0)) * 1.2);"
		"edge = (thick - abs(inside - 0.5)) * away / count * 6;"
		"use = (1 - step(0.7, hash_layer(vec(wedge, 3, tick * 17, 0)))) * (1 - step(away, start));"
		"cover = clamp(min(edge, (away - start) / 40), 0, 1) * use;"
		"tint = decode(p3);"
		"out = vec(tint.x, tint.y, tint.z, 1) * cover + under * (1 - cover);" );

	shade_named ( "floor_grid",
		"spot = pos + 0.5; area = size;"
		"horizon = p0.x / 100 * area.y;"
		"cell = max(p1.x, 0.05);"
		"below = spot.y - horizon;"
		"depth = (area.y - horizon) / max(below, 1);"
		"fade = clamp(1.4 - depth * 0.12, 0, 1);"
		"row = depth / cell + p14.x * p2.x;"
		"row_line = abs(row - floor(row) - 0.5) * 2;"
		"row_wide = depth * depth / cell / (area.y - horizon) * 2.5;"
		"column = (spot.x - area.x * 0.5) * depth / (area.x * 0.25 * cell);"
		"column_line = abs(column - floor(column) - 0.5) * 2;"
		"column_wide = depth / (area.x * 0.25 * cell) * 2.5;"
		"line = max(clamp((row_line - 1) / max(row_wide, 0.0001) + 1, 0, 1), clamp((column_line - 1) / max(column_wide, 0.0001) + 1, 0, 1));"
		"cover = clamp(line * fade, 0, 1) * (1 - step(below, 1));"
		"tint = decode(p3);"
		"out = vec(tint.x, tint.y, tint.z, 1) * cover + under * (1 - cover);" );

	shade_named ( "frame",
		"spot = pos + 0.5; area = size;"
		"edge = min(min(spot.x, area.x - spot.x), min(spot.y, area.y - spot.y)) - p1.x;"
		"cover = clamp(min(edge + 0.5, p0.x - edge + 0.5), 0, 1);"
		"tint = decode(p2);"
		"out = vec(tint.x, tint.y, tint.z, 1) * cover + under * (1 - cover);" );

	shade_named ( "confetti",
		"spot = pos; area = size;"
		"count = clamp(floor(p0.x + 0.5), 0, 1500);"
		"piece = max(p1.x, 2);"
		"fall = p14.x * p2.x;"
		"tall = area.y + piece * 4;"
		"k = floor(max(p3.x, 0));"
		"made = under;"
		"repeat i from 0 to count - 1 {"
		"  speed = 0.6 + hash_layer(vec(i, 2, k, 0)) * 0.8;"
		"  drop = hash_layer(vec(i, 3, k, 0)) * tall + fall * speed;"
		"  cy = drop - floor(drop / tall) * tall - piece * 2;"
		"  sway = p14.x * 2 + i;"
		"  turn = p14.x * (2 + hash_layer(vec(i, 4, k, 0)) * 4) + i;"
		"  sway = sway - floor(sway / 6.2831853) * 6.2831853;"
		"  turn = turn - floor(turn / 6.2831853) * 6.2831853;"
		"  cx = hash_layer(vec(i, 1, k, 0)) * area.x + sin(sway) * piece;"
		"  hw = piece * 0.5;"
		"  ht = piece * 0.3 * abs(cos(turn)) + 1;"
		"  which = i - 5 * floor(i / 5 + 0.00001);"
		"  shade = mix(mix(mix(mix(vec(0.9, 0.76, 0.29, 0), vec(0.9, 0.28, 0.3, 0), step(0.5, which)), vec(0.24, 0.48, 0.84, 0), step(1.5, which)), vec(0.18, 0.62, 0.27, 0), step(2.5, which)), vec(0.95, 0.95, 0.95, 0), step(3.5, which));"
		"  tint = decode(shade); tint = vec(tint.x, tint.y, tint.z, 1);"
		"  lo = cx - hw - 1; hi = cx + hw + 1; top = cy - ht - 1; bottom = cy + ht + 1;"
		"  lo = max(lo - fract(abs(lo)) * (step(0, lo) * 2 - 1), 0); hi = min(hi - fract(abs(hi)) * (step(0, hi) * 2 - 1), area.x - 1);"
		"  top = max(top - fract(abs(top)) * (step(0, top) * 2 - 1), 0); bottom = min(bottom - fract(abs(bottom)) * (step(0, bottom) * 2 - 1), area.y - 1);"
		"  inside = step(lo, spot.x) * step(spot.x, hi) * step(top, spot.y) * step(spot.y, bottom);"
		"  cover = clamp(min(hw - abs(spot.x + 0.5 - cx) + 0.5, ht - abs(spot.y + 0.5 - cy) + 0.5), 0, 1) * inside;"
		"  made = tint * cover + made * (1 - cover);"
		"}"
		"out = made;" );

	shade_named ( "weave",
		"c = encode(under / max(under.w, 0.00000001));"
		"cell = max(p0.x, 2);"
		"u = pos.x / cell; v = pos.y / cell;"
		"sum = floor(u) + floor(v);"
		"over = 1 - (sum - 2 * floor(sum * 0.5 + 0.00001));"
		"along = mix(v - floor(v), u - floor(u), over);"
		"depth = p1.x / 100;"
		"shade = 1 - depth * (0.5 - sin(along * 3.14159265) * 0.5) - depth * 0.12 * (1 - over);"
		"c = clamp(c * shade, 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );
}