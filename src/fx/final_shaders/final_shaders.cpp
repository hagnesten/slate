#include "fx/final_shaders/final_shaders.h"

void fx::final_shaders_add ( ) {
	shade_named ( "hexagons",
		"spot = pos + 0.5;"
		"cell = max(p0.x, 4);"
		"tall = cell * 1.7320508;"
		"ax = abs(spot.x - (floor(spot.x / cell) + 0.5) * cell);"
		"ay = abs(spot.y - (floor(spot.y / tall) + 0.5) * tall);"
		"bx = abs(spot.x - floor(spot.x / cell + 0.5) * cell);"
		"by = abs(spot.y - floor(spot.y / tall + 0.5) * tall);"
		"first = max(ax, ax * 0.5 + ay * 0.8660254);"
		"second = max(bx, bx * 0.5 + by * 0.8660254);"
		"edge = cell * 0.5 - min(first, second);"
		"cover = clamp(p1.x * 0.5 - edge + 0.5, 0, 1);"
		"tint = decode(p2); tint = vec(tint.x, tint.y, tint.z, 1);"
		"out = tint * cover + under * (1 - cover);" );

	shade_named ( "triangles",
		"cell = max(p0.x, 4);"
		"spot = (pos + 0.5) / cell;"
		"ix = spot.x - floor(spot.x); iy = spot.y - floor(spot.y);"
		"sum = floor(spot.x) + floor(spot.y);"
		"flip = sum - 2 * floor(sum * 0.5 + 0.00001);"
		"upper = mix(1 - step(ix, iy), 1 - step(1, ix + iy), flip);"
		"first = decode(p1); first = vec(first.x, first.y, first.z, 1);"
		"second = decode(p2); second = vec(second.x, second.y, second.z, 1);"
		"out = mix(second, first, upper);" );

	shade_named ( "waves",
		"cell = max(p0.x, 4);"
		"spot = pos;"
		"lifted = spot.y + sin((spot.x + p14.x * p2.x) / cell * 3.14159265) * p1.x;"
		"band = lifted / cell;"
		"edge = abs(band - floor(band) - 0.5) * 2;"
		"cover = clamp((0.5 - edge) * cell * 0.5 + 0.5, 0, 1);"
		"tint = decode(p3); tint = vec(tint.x, tint.y, tint.z, 1);"
		"out = tint * cover + under * (1 - cover);" );

	shade_named ( "zigzag",
		"cell = max(p0.x, 4);"
		"spot = pos;"
		"across = (spot.x + 0.5) / cell;"
		"tooth = abs(across - floor(across) - 0.5) * cell;"
		"band = (spot.y + tooth) / cell;"
		"edge = abs(band - floor(band) - 0.5) * 2;"
		"cover = clamp((0.5 - edge) * cell * 0.5 + 0.5, 0, 1);"
		"tint = decode(p1); tint = vec(tint.x, tint.y, tint.z, 1);"
		"out = tint * cover + under * (1 - cover);" );

	shade_named ( "nested_squares",
		"cell = max(p0.x, 4);"
		"spot = pos + 0.5; area = size;"
		"dx = abs(spot.x - area.x * 0.5); dy = abs(spot.y - area.y * 0.5);"
		"band = (max(dx, dy) - p14.x * p1.x) / cell;"
		"edge = abs(band - floor(band) - 0.5) * 2;"
		"cover = clamp((0.5 - edge) * cell * 0.5 + 0.5, 0, 1);"
		"tint = decode(p2); tint = vec(tint.x, tint.y, tint.z, 1);"
		"out = tint * cover + under * (1 - cover);" );

	shade_named ( "gradient_bars",
		"count = max(p0.x, 2);"
		"shade = clamp(floor((pos.x + 0.5) / size.x * count) / (count - 1), 0, 1);"
		"first = decode(p1); first = vec(first.x, first.y, first.z, 1);"
		"second = decode(p2); second = vec(second.x, second.y, second.z, 1);"
		"out = second * shade + first * (1 - shade);" );

	shade_named ( "noise_bars",
		"tick = floor(max(p14.x * p2.x, 0));"
		"shade = 1 - hash_layer(vec(floor(pos.x / max(p0.x, 1)), 5, tick * 19, 0)) * (p1.x / 100);"
		"out = vec(under.x * shade, under.y * shade, under.z * shade, under.w);" );

	shade_named ( "scan_sweep",
		"tall = size.y;"
		"band = max(p0.x / 100 * tall, 1);"
		"place = p14.x * p1.x / 100;"
		"center = (place - floor(place)) * (tall + band * 2) - band;"
		"away = abs(pos.y + 0.5 - center) / band;"
		"shine = (1 - step(1, away)) * (1 - away) * (p2.x / 100);"
		"rgb = min(under + shine * under.w, under.w);"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "spotlights",
		"spot = pos + 0.5; area = size;"
		"count = clamp(floor(p0.x + 0.5), 1, 12);"
		"radius = max(p1.x / 100 * area.y, 2);"
		"dark = clamp(p2.x / 100, 0, 1);"
		"pace = p14.x * p3.x;"
		"lit = 0;"
		"repeat i from 0 to count - 1 {"
		"  phase = i * 2.1;"
		"  cx = (0.5 + 0.4 * sin(pace * 0.7 + phase)) * area.x;"
		"  cy = (0.5 + 0.35 * cos(pace * 0.5 + phase * 1.7)) * area.y;"
		"  dx = spot.x - cx; dy = spot.y - cy;"
		"  lit = max(lit, clamp(1.5 - sqrt(dx * dx + dy * dy) / radius * 1.5, 0, 1));"
		"}"
		"keep = 1 - dark * (1 - lit);"
		"out = vec(under.x * keep, under.y * keep, under.z * keep, under.w);" );

	shade_named ( "bubbles",
		"spot = pos; area = size;"
		"count = clamp(floor(p0.x + 0.5), 0, 300);"
		"bubble = max(p1.x, 3);"
		"rise = p14.x * p2.x;"
		"tall = area.y + bubble * 4;"
		"tint = decode(p3); tint = vec(tint.x, tint.y, tint.z, 1);"
		"made = under;"
		"repeat i from 0 to count - 1 {"
		"  radius = bubble * (0.4 + hash_layer(vec(i, 1, 0, 0)) * 0.8);"
		"  lift = hash_layer(vec(i, 2, 0, 0)) * tall + rise * (0.6 + hash_layer(vec(i, 3, 0, 0)) * 0.8);"
		"  cy = tall - (lift - floor(lift / tall) * tall) - bubble * 2;"
		"  cx = hash_layer(vec(i, 4, 0, 0)) * area.x + sin(p14.x * 1.5 + i) * radius * 0.5;"
		"  lo = cx - radius - 2; hi = cx + radius + 2; top = cy - radius - 2; bottom = cy + radius + 2;"
		"  lo = max(lo - fract(abs(lo)) * (step(0, lo) * 2 - 1), 0); hi = min(hi - fract(abs(hi)) * (step(0, hi) * 2 - 1), area.x - 1);"
		"  top = max(top - fract(abs(top)) * (step(0, top) * 2 - 1), 0); bottom = min(bottom - fract(abs(bottom)) * (step(0, bottom) * 2 - 1), area.y - 1);"
		"  inside = step(lo, spot.x) * step(spot.x, hi) * step(top, spot.y) * step(spot.y, bottom);"
		"  dx = spot.x + 0.5 - cx; dy = spot.y + 0.5 - cy;"
		"  away = sqrt(dx * dx + dy * dy);"
		"  cover = clamp(min(radius - away + 0.5, away - radius + 3) * 0.8, 0, 1) * inside;"
		"  made = tint * cover + made * (1 - cover);"
		"}"
		"out = made;" );

	shade_named ( "meter_bars",
		"spot = pos; area = size;"
		"count = clamp(floor(p0.x + 0.5), 1, 200);"
		"pace = p14.x * p1.x;"
		"wide = area.x / count;"
		"bar = min(floor(spot.x / wide), count - 1);"
		"inside = spot.x / wide - bar;"
		"level = 0.15 + 0.75 * abs(sin(pace * (0.8 + hash_layer(vec(bar, 1, 0, 0))) + bar * 1.3));"
		"top = area.y * (1 - level);"
		"use = (1 - step(inside, 0.15)) * (1 - step(0.85, inside));"
		"cover = clamp(spot.y + 0.5 - top + 0.5, 0, 1) * use;"
		"tint = decode(p2); tint = vec(tint.x, tint.y, tint.z, 1);"
		"out = tint * cover + under * (1 - cover);" );

	shade_named ( "dot_wave",
		"cell = max(p0.x, 4);"
		"spot = pos;"
		"column = floor(spot.x / cell); row = floor(spot.y / cell);"
		"dx = spot.x + 0.5 - (column + 0.5) * cell; dy = spot.y + 0.5 - (row + 0.5) * cell;"
		"radius = cell * (0.12 + 0.3 * (0.5 + 0.5 * sin((column + row) * 0.5 - p14.x * p1.x)));"
		"cover = clamp(radius - sqrt(dx * dx + dy * dy) + 0.5, 0, 1);"
		"tint = decode(p2); tint = vec(tint.x, tint.y, tint.z, 1);"
		"out = tint * cover + under * (1 - cover);" );

	shade_named ( "plus_grid",
		"cell = max(p0.x, 6);"
		"arm = cell * clamp(p1.x / 100, 0.02, 0.5);"
		"thick = max(p2.x, 0.5);"
		"spot = pos;"
		"dx = abs(spot.x + 0.5 - (floor(spot.x / cell) + 0.5) * cell);"
		"dy = abs(spot.y + 0.5 - (floor(spot.y / cell) + 0.5) * cell);"
		"across = min(arm - dx, thick * 0.5 - dy);"
		"down = min(arm - dy, thick * 0.5 - dx);"
		"cover = clamp(max(across, down) + 0.5, 0, 1);"
		"tint = decode(p3); tint = vec(tint.x, tint.y, tint.z, 1);"
		"out = tint * cover + under * (1 - cover);" );

	shade_named ( "pinch",
		"spot = pos + 0.5; area = size;"
		"cx = p0.x / 100 * area.x; cy = p0.y / 100 * area.y;"
		"radius = max(p1.x / 100 * area.y, 2);"
		"dx = spot.x - cx; dy = spot.y - cy;"
		"away = sqrt(dx * dx + dy * dy) / radius;"
		"pull = 1 + clamp(p2.x / 100, -1, 1) * (1 - away) * (1 - away) * 1.5;"
		"out = mix(sample(vec(cx + dx * pull, cy + dy * pull, 0, 0)), under, step(1, away));" );

	shade_named ( "rotate_tiles",
		"spot = pos; area = size;"
		"cell = max(p0.x, 8);"
		"a = p1.x * 3.14159265 / 180;"
		"c = cos(a); s = sin(a);"
		"mx = (floor(spot.x / cell) + 0.5) * cell; my = (floor(spot.y / cell) + 0.5) * cell;"
		"dx = spot.x + 0.5 - mx; dy = spot.y + 0.5 - my;"
		"out = sample(vec(clamp(mx + dx * c + dy * s, 0.5, area.x - 0.5), clamp(my - dx * s + dy * c, 0.5, area.y - 0.5), 0, 0));" );

	shade_named ( "slices",
		"spot = pos;"
		"band = floor(spot.y / max(p0.x, 2));"
		"odd = band - 2 * floor(band * 0.5 + 0.00001);"
		"push = mix(-p1.x, p1.x, odd);"
		"out = sample(vec(spot.x + 0.5 - push, spot.y + 0.5, 0, 0));" );

	shade_named ( "wobble",
		"spot = pos;"
		"push = sin(spot.y / max(p1.x, 4) * 6.2831853 + p14.x * p2.x) * p0.x;"
		"out = sample(vec(spot.x + 0.5 - push, spot.y + 0.5, 0, 0));" );

	shade_named ( "gradient_overlay",
		"c = encode(under / max(under.w, 0.00000001));"
		"a = p3.x * 3.14159265 / 180;"
		"u = clamp((pos.x / size.x - 0.5) * cos(a) + (pos.y / size.y - 0.5) * sin(a) + 0.5, 0, 1);"
		"c = clamp(c + (p0 + (p1 - p0) * u - c) * (p2.x / 100), 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "flash",
		"rgb = under + (decode(p1) * under.w - under) * clamp(p0.x / 100, 0, 1);"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "show_channel",
		"which = clamp(floor(p0.x + 0.5), 0, 3);"
		"seen = mix(mix(mix(under.x, under.y, step(0.5, which)), under.z, step(1.5, which)), under.w, step(2.5, which));"
		"out = vec(seen, seen, seen, mix(under.w, 1, step(2.5, which)));" );

	shade_named ( "level_bands",
		"count = max(p0.x, 2);"
		"w = vec(0.2126, 0.7152, 0.0722, 0);"
		"a = floor(dot3(in0, w) * count);"
		"b = floor(dot3(fetch_edge(in0, 1, 0), w) * count);"
		"c = floor(dot3(fetch_edge(in0, 0, 1), w) * count);"
		"apart = max(step(0.5, abs(a - b)), step(0.5, abs(a - c)));"
		"cover = clamp(in0.w, 0, 1) * apart;"
		"tint = decode(p1); tint = vec(tint.x, tint.y, tint.z, 1);"
		"out = tint * cover + under * (1 - cover);" );

	shade_named ( "led_dots",
		"spot = pos; area = size;"
		"cell = max(p0.x, 3);"
		"fill = clamp(p1.x / 100, 0.1, 1);"
		"mx = (floor(spot.x / cell) + 0.5) * cell; my = (floor(spot.y / cell) + 0.5) * cell;"
		"dx = spot.x + 0.5 - mx; dy = spot.y + 0.5 - my;"
		"light = clamp(cell * 0.5 * fill - sqrt(dx * dx + dy * dy) + 0.5, 0, 1);"
		"seen = sample(vec(min(mx, area.x - 0.5), min(my, area.y - 0.5), 0, 0));"
		"out = vec(seen.x * light, seen.y * light, seen.z * light, seen.w);" );

	shade_named ( "block_shimmer",
		"cell = max(p0.x, 2);"
		"tick = floor(max(p14.x * p2.x, 0));"
		"shade = 1 + (hash_layer(vec(floor(pos.x / cell), floor(pos.y / cell), tick * 23, 0)) - 0.5) * 2 * (p1.x / 100);"
		"rgb = clamp(under * shade, 0, under.w);"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );
}