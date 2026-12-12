#include "fx/craft_shaders/craft_shaders.h"

const char* const fx::radial_shadow_shade =
	"spot = pos + 0.5; area = size;"
	"lx = p0.x / 100 * area.x; ly = p0.y / 100 * area.y;"
	"reach = 1 + max(p1.x, 0) / 100;"
	"seen = sample(vec(lx + (spot.x - lx) / reach, ly + (spot.y - ly) / reach, 0, 0));"
	"tint = decode(p2);"
	"strength = p3.x / 100;"
	"out = vec(tint.x * seen.w * strength, tint.y * seen.w * strength, tint.z * seen.w * strength, seen.w * strength);"
	"---"
	"r = floor(p4.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p4.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p4.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p4.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p4.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p4.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"out = in1 + under * (1 - in1.w);";

const char* const fx::glass_shade =
	"r = floor(p1.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p1.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p1.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p1.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p1.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p1.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"w = vec(0.2126, 0.7152, 0.0722, 0);"
	"left = dot3(fetch_edge(in0, -1, 0), w); right = dot3(fetch_edge(in0, 1, 0), w);"
	"up = dot3(fetch_edge(in0, 0, -1), w); below = dot3(fetch_edge(in0, 0, 1), w);"
	"amount = p0.x * 12;"
	"spot = pos + 0.5;"
	"out = sample1(vec(spot.x + (right - left) * amount, spot.y + (below - up) * amount, 0, 0));";

void fx::perspective_shaders_add ( ) {
	shade_named ( "corner_pin",
		"area = size; spot = pos + 0.5;"
		"c0x = p0.x / 100 * area.x; c0y = p0.y / 100 * area.y;"
		"c1x = p1.x / 100 * area.x; c1y = p1.y / 100 * area.y;"
		"c2x = p3.x / 100 * area.x; c2y = p3.y / 100 * area.y;"
		"c3x = p2.x / 100 * area.x; c3y = p2.y / 100 * area.y;"
		"dx1 = c1x - c2x; dx2 = c3x - c2x; dy1 = c1y - c2y; dy2 = c3y - c2y;"
		"sx = c0x - c1x + c2x - c3x; sy = c0y - c1y + c2y - c3y;"
		"all = dx1 * dy2 - dy1 * dx2;"
		"safe = mix(all, 1, step(abs(all), 0.0001));"
		"g = (sx * dy2 - sy * dx2) / safe; h = (dx1 * sy - dy1 * sx) / safe;"
		"a = c1x - c0x + g * c1x; b = c3x - c0x + h * c3x; c = c0x;"
		"d = c1y - c0y + g * c1y; e = c3y - c0y + h * c3y; f = c0y;"
		"b8 = a * e - b * d;"
		"sign = 1 - 2 * (1 - step(0, b8));"
		"w = ((d * h - e * g) * spot.x + (b * g - a * h) * spot.y + b8) * sign;"
		"ws = max(w, 0.000001);"
		"u = ((e - f * h) * spot.x + (c * h - b) * spot.y + (b * f - c * e)) * sign / ws;"
		"v = ((f * g - d) * spot.x + (a - c * g) * spot.y + (c * d - a * f)) * sign / ws;"
		"keep = step(0.000001, w) * step(-0.01, u) * step(-0.01, v) * step(u, 1.01) * step(v, 1.01) * (1 - step(abs(all), 0.0001));"
		"out = sample(vec(u * area.x, v * area.y, 0, 0)) * keep;" );

	shade_named ( "basic_3d",
		"area = size; spot = pos + 0.5;"
		"hw = area.x * 0.5; ht = area.y * 0.5;"
		"sw = p0.x * 3.14159265 / 180; tl = p1.x * 3.14159265 / 180;"
		"eye = max(hw, ht) * 2 * max(p2.x, 10) / 100;"
		"cs = cos(sw); ss = sin(sw); ct = cos(tl); st = sin(tl);"
		"x = -hw; y = -ht; tx = x * cs; dp = x * ss; ty = y * ct - dp * st; dd = y * st + dp * ct; k = eye / max(eye + dd, eye * 0.05); c0x = hw + tx * k; c0y = ht + ty * k;"
		"x = hw; y = -ht; tx = x * cs; dp = x * ss; ty = y * ct - dp * st; dd = y * st + dp * ct; k = eye / max(eye + dd, eye * 0.05); c1x = hw + tx * k; c1y = ht + ty * k;"
		"x = hw; y = ht; tx = x * cs; dp = x * ss; ty = y * ct - dp * st; dd = y * st + dp * ct; k = eye / max(eye + dd, eye * 0.05); c2x = hw + tx * k; c2y = ht + ty * k;"
		"x = -hw; y = ht; tx = x * cs; dp = x * ss; ty = y * ct - dp * st; dd = y * st + dp * ct; k = eye / max(eye + dd, eye * 0.05); c3x = hw + tx * k; c3y = ht + ty * k;"
		"dx1 = c1x - c2x; dx2 = c3x - c2x; dy1 = c1y - c2y; dy2 = c3y - c2y;"
		"sx = c0x - c1x + c2x - c3x; sy = c0y - c1y + c2y - c3y;"
		"all = dx1 * dy2 - dy1 * dx2;"
		"safe = mix(all, 1, step(abs(all), 0.0001));"
		"g = (sx * dy2 - sy * dx2) / safe; h = (dx1 * sy - dy1 * sx) / safe;"
		"a = c1x - c0x + g * c1x; b = c3x - c0x + h * c3x; c = c0x;"
		"d = c1y - c0y + g * c1y; e = c3y - c0y + h * c3y; f = c0y;"
		"b8 = a * e - b * d;"
		"sign = 1 - 2 * (1 - step(0, b8));"
		"w = ((d * h - e * g) * spot.x + (b * g - a * h) * spot.y + b8) * sign;"
		"ws = max(w, 0.000001);"
		"u = ((e - f * h) * spot.x + (c * h - b) * spot.y + (b * f - c * e)) * sign / ws;"
		"v = ((f * g - d) * spot.x + (a - c * g) * spot.y + (c * d - a * f)) * sign / ws;"
		"keep = step(0.000001, w) * step(-0.01, u) * step(-0.01, v) * step(u, 1.01) * step(v, 1.01) * (1 - step(abs(all), 0.0001));"
		"out = sample(vec(u * area.x, v * area.y, 0, 0)) * keep;" );

	shade_named ( "radial_shadow", radial_shadow_shade );

	shade_named ( "sphere",
		"area = size; spot = pos + 0.5;"
		"cx = p0.x / 100 * area.x; cy = p0.y / 100 * area.y;"
		"radius = max(p1.x / 100 * area.y, 1);"
		"dx = (spot.x - cx) / radius; dy = (spot.y - cy) / radius;"
		"away = sqrt(dx * dx + dy * dy);"
		"cover = clamp((1 - away) * radius + 0.5, 0, 1);"
		"scale = mix(1, 0.999 / max(away, 0.000001), 1 - step(away, 0.999));"
		"nx = dx * scale; ny = dy * scale;"
		"nz = sqrt(max(1 - nx * nx - ny * ny, 0));"
		"across = angle(vec(nx, nz, 0, 0)) / 6.2831853 + 0.5 + p2.x / 360;"
		"down = angle(vec(ny, sqrt(max(1 - ny * ny, 0)), 0, 0)) / 3.14159265 + 0.5;"
		"light = p3.x / 100;"
		"shade = (1 - light) + light * (0.25 + 0.75 * nz);"
		"across = across - floor(across);"
		"got = sample(vec(across * area.x, down * area.y, 0, 0));"
		"out = vec(got.x * shade * cover, got.y * shade * cover, got.z * shade * cover, got.w * cover);" );

	shade_named ( "cylinder",
		"area = size; spot = pos + 0.5;"
		"radius = max(p0.x / 100 * area.x * 0.5, 1);"
		"dx = (spot.x - area.x * 0.5) / radius;"
		"cover = clamp((1 - abs(dx)) * radius + 0.5, 0, 1);"
		"nx = clamp(dx, -0.999, 0.999);"
		"nz = sqrt(1 - nx * nx);"
		"across = angle(vec(nx, nz, 0, 0)) / 6.2831853 + 0.5 + p1.x / 360;"
		"light = p2.x / 100;"
		"shade = (1 - light) + light * (0.25 + 0.75 * nz);"
		"across = across - floor(across);"
		"got = sample(vec(across * area.x, spot.y, 0, 0));"
		"out = vec(got.x * shade * cover, got.y * shade * cover, got.z * shade * cover, got.w * cover);" );

	shade_named ( "anaglyph",
		"spot = pos + 0.5;"
		"shift = p0.x * 0.5;"
		"left = sample(vec(spot.x + shift, spot.y, 0, 0));"
		"right = sample(vec(spot.x - shift, spot.y, 0, 0));"
		"out = vec(left.x, right.y, right.z, max(left.w, right.w));" );

	shade_named ( "reflection",
		"area = size; spot = pos + 0.5;"
		"ground = p0.x / 100 * area.y;"
		"length = max(p2.x / 100 * area.y, 1);"
		"below = spot.y - ground;"
		"fade = p1.x / 100 * clamp(1 - below / length, 0, 1);"
		"seen = sample(vec(spot.x, ground - below, 0, 0)) * fade;"
		"use = (1 - step(below, 0)) * (1 - step(fade, 0));"
		"out = mix(under, under + seen * (1 - under.w), use);" );

	shade_named ( "extrude",
		"spot = pos + 0.5;"
		"depth = clamp(floor(p0.x + 0.5), 0, 400);"
		"a = p1.x * 3.14159265 / 180;"
		"sx = cos(a); sy = sin(a);"
		"keep = 1 - clamp(p2.x / 100, 0, 1);"
		"made = under;"
		"repeat k from 1 to depth {"
		"  seen = sample(vec(spot.x - sx * k, spot.y - sy * k, 0, 0));"
		"  seen = vec(seen.x * keep, seen.y * keep, seen.z * keep, seen.w);"
		"  made = made + seen * (1 - made.w) * (1 - step(0.999, made.w));"
		"}"
		"out = made;" );
}

void fx::craft_shaders_add ( ) {
	shade_named ( "bilateral_blur",
		"radius = clamp(floor(p0.x + 0.5), 0, 64);"
		"stride = max(floor(radius / 4 + 0.00001), 1);"
		"tolerance = max(p1.x / 100, 0.005);"
		"sharp = 1 / (2 * tolerance * tolerance);"
		"here = in0;"
		"count = floor(radius * 2 / stride + 0.00001);"
		"sum = 0; weight = 0;"
		"repeat j from 0 to count { repeat i from 0 to count {"
		"  other = fetch_edge(in0, -radius + i * stride, -radius + j * stride);"
		"  gap = dot(other - here, other - here);"
		"  share = exp2(-gap * sharp * 1.44269504);"
		"  sum = sum + other * share; weight = weight + share;"
		"} }"
		"out = mix(under, sum / max(weight, 0.000000000000000000000000000001), 1 - step(radius, 0));" );

	shade_named ( "denoise",
		"amount = p0.x / 100;"
		"tolerance = 0.01 + amount * 0.14;"
		"sharp = 1 / (2 * tolerance * tolerance);"
		"here = in0;"
		"sum = 0; weight = 0;"
		"repeat j from -3 to 3 { repeat i from -3 to 3 {"
		"  other = fetch_edge(in0, i, j);"
		"  gap = dot(other - here, other - here);"
		"  share = exp2(-gap * sharp * 1.44269504);"
		"  sum = sum + other * share; weight = weight + share;"
		"} }"
		"out = mix(under, sum / max(weight, 0.000000000000000000000000000001), 1 - step(amount, 0));" );

	shade_named ( "lens_blur",
		"radius = clamp(floor(p0.x + 0.5), 0, 96);"
		"stride = max(floor(radius / 6 + 0.00001), 1);"
		"boost = p1.x / 100 * 8;"
		"count = floor(radius * 2 / stride + 0.00001);"
		"sum = 0; weight = 0;"
		"repeat j from 0 to count { repeat i from 0 to count {"
		"  dx = -radius + i * stride; dy = -radius + j * stride;"
		"  inside = step(dx * dx + dy * dy, radius * radius);"
		"  other = fetch_edge(in0, dx, dy);"
		"  light = dot3(other, vec(0.2126, 0.7152, 0.0722, 0));"
		"  share = (1 + boost * light * light * light * light) * inside;"
		"  sum = sum + other * share; weight = weight + share;"
		"} }"
		"out = mix(under, sum / max(weight, 0.000000000000000000000000000001), step(1, radius));" );

	shade_named ( "film_grain",
		"c = encode(under / max(under.w, 0.00000001));"
		"spot = pos;"
		"cell = max(p1.x, 0.25);"
		"gx = floor(spot.x / cell); gy = floor(spot.y / cell);"
		"tick = floor(p14.x * 24 + 0.5) * step(0.5, p3.x);"
		"tinted = step(0.5, p2.x);"
		"light = clamp(dot3(c, vec(0.2126, 0.7152, 0.0722, 0)), 0, 1);"
		"mask = 0.35 + 2.6 * light * (1 - light);"
		"r = hash_layer(vec(gx, gy, 0, tick)) - 0.5;"
		"g = hash_layer(vec(gx, gy, 101 * tinted, tick)) - 0.5;"
		"b = hash_layer(vec(gx, gy, 202 * tinted, tick)) - 0.5;"
		"c = clamp(c + vec(r, g, b, 0) * (p0.x / 100) * mask, 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "lens_flare",
		"area = size; spot = pos + 0.5;"
		"sunx = p0.x / 100 * area.x; suny = p0.y / 100 * area.y;"
		"power = p1.x / 100;"
		"reach = max(area.x, area.y) * max(p2.x, 1) / 100;"
		"tint = decode(p3);"
		"dx = spot.x - sunx; dy = spot.y - suny;"
		"away = sqrt(dx * dx + dy * dy) / reach;"
		"core = exp2(-away * away * 60 * 1.44269504) * 1.4 + exp2(-away * 6 * 1.44269504) * 0.45;"
		"streak = exp2(-abs(dy) / (reach * 0.012) * 1.44269504) * exp2(-abs(dx) / (reach * 0.9) * 1.44269504) * 0.6;"
		"total = core + streak;"
		"gx = sunx + (area.x * 0.5 - sunx) * 2 * -0.45; gy = suny + (area.y * 0.5 - suny) * 2 * -0.45; span = sqrt((spot.x - gx) * (spot.x - gx) + (spot.y - gy) * (spot.y - gy)) / (reach * 0.10); total = total + (1 - step(1, span)) * 0.22 * (0.4 + 0.6 * span * span) * clamp((1 - span) * 12, 0, 1);"
		"gx = sunx + (area.x * 0.5 - sunx) * 2 * 0.35; gy = suny + (area.y * 0.5 - suny) * 2 * 0.35; span = sqrt((spot.x - gx) * (spot.x - gx) + (spot.y - gy) * (spot.y - gy)) / (reach * 0.05); total = total + (1 - step(1, span)) * 0.3 * (0.4 + 0.6 * span * span) * clamp((1 - span) * 12, 0, 1);"
		"gx = sunx + (area.x * 0.5 - sunx) * 2 * 0.7; gy = suny + (area.y * 0.5 - suny) * 2 * 0.7; span = sqrt((spot.x - gx) * (spot.x - gx) + (spot.y - gy) * (spot.y - gy)) / (reach * 0.16); total = total + (1 - step(1, span)) * 0.12 * (0.4 + 0.6 * span * span) * clamp((1 - span) * 12, 0, 1);"
		"gx = sunx + (area.x * 0.5 - sunx) * 2 * 1.2; gy = suny + (area.y * 0.5 - suny) * 2 * 1.2; span = sqrt((spot.x - gx) * (spot.x - gx) + (spot.y - gy) * (spot.y - gy)) / (reach * 0.08); total = total + (1 - step(1, span)) * 0.25 * (0.4 + 0.6 * span * span) * clamp((1 - span) * 12, 0, 1);"
		"gx = sunx + (area.x * 0.5 - sunx) * 2 * 1.6; gy = suny + (area.y * 0.5 - suny) * 2 * 1.6; span = sqrt((spot.x - gx) * (spot.x - gx) + (spot.y - gy) * (spot.y - gy)) / (reach * 0.22); total = total + (1 - step(1, span)) * 0.1 * (0.4 + 0.6 * span * span) * clamp((1 - span) * 12, 0, 1);"
		"added = total * power * (0.35 + 0.65 * tint);"
		"rgb = clamp(under + added, 0, 1);"
		"out = vec(rgb.x, rgb.y, rgb.z, clamp(max(under.w, max(rgb.x, max(rgb.y, rgb.z))), 0, 1));" );

	shade_named ( "texturize",
		"c = encode(under / max(under.w, 0.00000001));"
		"cell = max(p0.x, 0.5);"
		"depth = p1.x / 100 * 3;"
		"a = p2.x * 3.14159265 / 180;"
		"sx = cos(a) * 0.5; sy = sin(a) * 0.5;"
		"fx = pos.x / cell; fy = pos.y / cell;"
		"lift = noise_layer(vec(fx + sx, fy + sy, 0, 5)) - noise_layer(vec(fx - sx, fy - sy, 0, 5));"
		"c = clamp(c * (1 + lift * depth), 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "oil_paint",
		"radius = clamp(floor(p0.x + 0.5), 0, 24);"
		"count = (radius + 1) * (radius + 1);"
		"best = 1000000000000; made = under;"
		"repeat corner from 0 to 3 {"
		"  ox = (1 - (corner - 2 * floor(corner * 0.5 + 0.00001))) * -radius;"
		"  oy = (1 - step(1.5, corner)) * -radius;"
		"  sum = 0; light = 0; squares = 0;"
		"  repeat j from 0 to radius { repeat i from 0 to radius {"
		"    other = fetch_edge(in0, ox + i, oy + j);"
		"    seen = dot3(other, vec(0.2126, 0.7152, 0.0722, 0));"
		"    sum = sum + other; light = light + seen; squares = squares + seen * seen;"
		"  } }"
		"  spread = squares / count - (light / count) * (light / count);"
		"  better = 1 - step(best - 0.000001, spread);"
		"  best = best * (1 - better) + spread * better;"
		"  made = mix(made, sum / count, better);"
		"}"
		"out = mix(under, made, step(1, radius));" );

	shade_named ( "crystallize",
		"area = size; spot = pos + 0.5;"
		"cell = max(p0.x, 2);"
		"extra = floor(max(p1.x, 0));"
		"column = floor(spot.x / cell); row = floor(spot.y / cell);"
		"first = 1000000000000; second = 1000000000000; bestx = 0; besty = 0;"
		"repeat dy from -1 to 1 { repeat dx from -1 to 1 {"
		"  cx = column + dx; cy = row + dy;"
		"  px = (cx + hash_layer(vec(cx, cy, extra, 0))) * cell;"
		"  py = (cy + hash_layer(vec(cx, cy, extra + 17, 0))) * cell;"
		"  away = sqrt((px - spot.x) * (px - spot.x) + (py - spot.y) * (py - spot.y));"
		"  nearer = 1 - step(first, away);"
		"  closer = (1 - step(second, away)) * (1 - nearer);"
		"  second = second * (1 - closer) * (1 - nearer) + away * closer + first * nearer;"
		"  first = first * (1 - nearer) + away * nearer;"
		"  bestx = mix(bestx, px, nearer); besty = mix(besty, py, nearer);"
		"} }"
		"out = sample(vec(clamp(bestx, 1, area.x - 1), clamp(besty, 1, area.y - 1), 0, 0));" );

	shade_named ( "pointillize",
		"area = size; spot = pos + 0.5;"
		"cell = max(p0.x, 2);"
		"column = floor(spot.x / cell); row = floor(spot.y / cell);"
		"first = 1000000000000; second = 1000000000000; bestx = 0; besty = 0;"
		"repeat dy from -1 to 1 { repeat dx from -1 to 1 {"
		"  cx = column + dx; cy = row + dy;"
		"  px = (cx + hash_layer(vec(cx, cy, 3, 0))) * cell;"
		"  py = (cy + hash_layer(vec(cx, cy, 20, 0))) * cell;"
		"  away = sqrt((px - spot.x) * (px - spot.x) + (py - spot.y) * (py - spot.y));"
		"  nearer = 1 - step(first, away);"
		"  closer = (1 - step(second, away)) * (1 - nearer);"
		"  second = second * (1 - closer) * (1 - nearer) + away * closer + first * nearer;"
		"  first = first * (1 - nearer) + away * nearer;"
		"  bestx = mix(bestx, px, nearer); besty = mix(besty, py, nearer);"
		"} }"
		"seen = sample(vec(clamp(bestx, 1, area.x - 1), clamp(besty, 1, area.y - 1), 0, 0));"
		"paper = decode(p1); paper = vec(paper.x, paper.y, paper.z, 1);"
		"dot_cover = clamp((cell * 0.42 - first) + 0.5, 0, 1);"
		"made = seen * dot_cover + paper * under.w * (1 - dot_cover * seen.w);"
		"out = vec(made.x, made.y, made.z, clamp(made.w, 0, 1));" );

	shade_named ( "stained_glass",
		"area = size; spot = pos + 0.5;"
		"cell = max(p0.x, 4);"
		"column = floor(spot.x / cell); row = floor(spot.y / cell);"
		"first = 1000000000000; second = 1000000000000; bestx = 0; besty = 0;"
		"repeat dy from -1 to 1 { repeat dx from -1 to 1 {"
		"  cx = column + dx; cy = row + dy;"
		"  px = (cx + hash_layer(vec(cx, cy, 9, 0))) * cell;"
		"  py = (cy + hash_layer(vec(cx, cy, 26, 0))) * cell;"
		"  away = sqrt((px - spot.x) * (px - spot.x) + (py - spot.y) * (py - spot.y));"
		"  nearer = 1 - step(first, away);"
		"  closer = (1 - step(second, away)) * (1 - nearer);"
		"  second = second * (1 - closer) * (1 - nearer) + away * closer + first * nearer;"
		"  first = first * (1 - nearer) + away * nearer;"
		"  bestx = mix(bestx, px, nearer); besty = mix(besty, py, nearer);"
		"} }"
		"got = sample(vec(clamp(bestx, 1, area.x - 1), clamp(besty, 1, area.y - 1), 0, 0));"
		"edge = clamp((p1.x - (second - first)) * 0.5 + 0.5, 0, 1) * got.w;"
		"rgb = got * (1 - edge) + decode(p2) * edge * got.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, got.w);" );

	shade_named ( "sketch",
		"w = vec(0.2126, 0.7152, 0.0722, 0);"
		"a0 = dot3(fetch_edge(in0, -1, -1), w); a1 = dot3(fetch_edge(in0, 0, -1), w); a2 = dot3(fetch_edge(in0, 1, -1), w);"
		"a3 = dot3(fetch_edge(in0, -1, 0), w); a5 = dot3(fetch_edge(in0, 1, 0), w);"
		"a6 = dot3(fetch_edge(in0, -1, 1), w); a7 = dot3(fetch_edge(in0, 0, 1), w); a8 = dot3(fetch_edge(in0, 1, 1), w);"
		"across = a2 + 2 * a5 + a8 - a0 - 2 * a3 - a6;"
		"down = a6 + 2 * a7 + a8 - a0 - 2 * a1 - a2;"
		"line = clamp(sqrt(across * across + down * down) * (p0.x / 100 * 6), 0, 1);"
		"rgb = (decode(p1) * (1 - line) + decode(p2) * line) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "displacement_map",
		"spot = pos + 0.5;"
		"push = (dot3(in0, vec(0.2126, 0.7152, 0.0722, 0)) / max(in0.w, 0.00000001) - 0.5) * (1 - step(in0.w, 0));"
		"out = sample(vec(spot.x + push * p0.x, spot.y + push * p1.x, 0, 0));" );

	shade_named ( "glass", glass_shade );

	shade_named ( "light_rays",
		"area = size; spot = pos + 0.5;"
		"cx = p0.x / 100 * area.x; cy = p0.y / 100 * area.y;"
		"length = clamp(p1.x / 100, 0, 1);"
		"line = p2.x / 100; power = p3.x / 100;"
		"added = 0;"
		"repeat i from 0 to 23 {"
		"  along = i / 24 * length;"
		"  seen = sample(vec(spot.x + (cx - spot.x) * along, spot.y + (cy - spot.y) * along, 0, 0));"
		"  bright = clamp((dot3(seen, vec(0.2126, 0.7152, 0.0722, 0)) - line) / max(1 - line, 0.01), 0, 1) * (1 - i / 24);"
		"  added = added + seen * bright * power / 8;"
		"}"
		"rgb = clamp(under + added, 0, 1);"
		"out = vec(rgb.x, rgb.y, rgb.z, clamp(max(under.w, max(rgb.x, max(rgb.y, rgb.z))), 0, 1));" );

	shade_named ( "light_sweep",
		"area = size; spot = pos + 0.5;"
		"a = p1.x * 3.14159265 / 180;"
		"center = (p0.x / 100 * 1.6 - 0.3) * area.x;"
		"band = max(p2.x / 100 * area.x, 1);"
		"along = spot.x * cos(a) + (spot.y - area.y * 0.5) * sin(a);"
		"away = abs(along - center) / band;"
		"shine = (1 - step(1, away)) * (1 - away) * (1 - away) * (p3.x / 100) * under.w;"
		"rgb = min(under + decode(p4) * shine, under.w);"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );
}