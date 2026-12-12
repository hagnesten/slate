#include "fx/wipe_shaders/wipe_shaders.h"

const char* const fx::blur_wipe_shade =
	"r = floor(p1.x * clamp(p0.x / 100, 0, 1) * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p1.x * clamp(p0.x / 100, 0, 1) * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p1.x * clamp(p0.x / 100, 0, 1) * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p1.x * clamp(p0.x / 100, 0, 1) * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p1.x * clamp(p0.x / 100, 0, 1) * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p1.x * clamp(p0.x / 100, 0, 1) * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"g = clamp(p0.x / 100, 0, 1);"
	"out = under * clamp(1 - g * g, 0, 1);";

void fx::wipe_shaders_add ( ) {
	shade_named ( "linear_wipe",
		"spot = pos + 0.5; half = size * 0.5;"
		"g = clamp(p0.x / 100, 0, 1);"
		"a = p1.x * 3.14159265 / 180; ax = cos(a); ay = sin(a);"
		"soft = max(p2.x, 0.5);"
		"span = abs(ax) * half.x + abs(ay) * half.y + soft;"
		"edge = -span + g * span * 2;"
		"out = under * clamp(((spot.x - half.x) * ax + (spot.y - half.y) * ay - edge) / soft + 0.5, 0, 1);" );

	shade_named ( "radial_wipe",
		"spot = pos + 0.5; area = size;"
		"g = clamp(p0.x / 100, 0, 1);"
		"dx = spot.x - area.x * p2.x / 100; dy = spot.y - area.y * p2.y / 100;"
		"turn = (angle(vec(dx, -dy, 0, 0)) - p1.x * 3.14159265 / 180) / 6.2831853;"
		"turn = turn - floor(turn);"
		"keep = clamp((turn - g) * sqrt(dx * dx + dy * dy) * 6.2831853 + 0.5, 0, 1) * (1 - step(1, g));"
		"out = under * keep;" );

	shade_named ( "iris_wipe",
		"spot = pos + 0.5; area = size;"
		"g = clamp(p0.x / 100, 0, 1);"
		"cx = area.x * p1.x / 100; cy = area.y * p1.y / 100;"
		"soft = max(p2.x, 0.5);"
		"fx = max(cx, area.x - cx); fy = max(cy, area.y - cy);"
		"radius = (sqrt(fx * fx + fy * fy) + soft) * (1 - g) - soft * 0.5;"
		"dx = spot.x - cx; dy = spot.y - cy;"
		"out = under * clamp((radius - sqrt(dx * dx + dy * dy)) / soft + 0.5, 0, 1);" );

	shade_named ( "blinds",
		"spot = pos + 0.5;"
		"g = clamp(p0.x / 100, 0, 1);"
		"wide = max(p1.x, 2);"
		"a = p2.x * 3.14159265 / 180;"
		"along = (spot.x * cos(a) + spot.y * sin(a)) / wide;"
		"keep = clamp((along - floor(along) - g) * wide + 0.5, 0, 1);"
		"keep = mix(mix(keep, 1, step(g, 0)), 0, step(1, g));"
		"out = under * keep;" );

	shade_named ( "checker_wipe",
		"spot = pos;"
		"g = clamp(p0.x / 100, 0, 1);"
		"cell = clamp(floor(p1.x + 0.5), 2, 4096);"
		"cx = floor(spot.x / cell + 0.00001); cy = floor(spot.y / cell + 0.00001);"
		"sum = cx + cy;"
		"odd = sum - 2 * floor(sum * 0.5 + 0.00001);"
		"local = mix(g * 2, g * 2 - 1, odd);"
		"inside = (spot.x - cx * cell) / cell;"
		"keep = clamp((inside - local) * cell + 0.5, 0, 1);"
		"keep = mix(mix(keep, 1, step(local, 0)), 0, step(1, local));"
		"out = under * keep;" );

	shade_named ( "dissolve",
		"spot = pos;"
		"g = clamp(p0.x / 100, 0, 1);"
		"cell = clamp(floor(p1.x + 0.5), 1, 1024);"
		"seed = p2.x - fract(abs(p2.x)) * (step(0, p2.x) * 2 - 1);"
		"n = hash(vec(floor(spot.x / cell + 0.00001), floor(spot.y / cell + 0.00001), seed, 0));"
		"out = under * (step(g, n) * (1 - step(1, g)));" );

	shade_named ( "gradient_wipe",
		"c = encode(under / max(under.w, 0.00000001));"
		"g = clamp(p0.x / 100, 0, 1);"
		"soft = max(p1.x / 100, 0.001);"
		"edge = -soft + g * (1 + soft * 2);"
		"light = dot3(c, vec(0.2126, 0.7152, 0.0722, 0));"
		"light = mix(light, 1 - light, step(0.5, p2.x));"
		"out = under * clamp((light - edge) / soft + 0.5, 0, 1);" );

	shade_named ( "slide",
		"spot = pos + 0.5; area = size;"
		"g = clamp(p0.x / 100, 0, 1);"
		"a = p1.x * 3.14159265 / 180;"
		"mx = cos(a) * area.x * g; my = sin(a) * area.y * g;"
		"out = mix(sample(vec(spot.x - mx, spot.y - my, 0, 0)), under, step(g, 0));" );

	shade_named ( "barn_doors",
		"spot = pos; area = size;"
		"g = clamp(p0.x / 100, 0, 1);"
		"up = step(0.5, p1.x);"
		"soft = max(p2.x, 0.5);"
		"half = mix(area.x, area.y, up) * 0.5;"
		"open = (half + soft) * g - soft * 0.5;"
		"v = mix(spot.x, spot.y, up);"
		"out = under * clamp((abs(v + 0.5 - half) - open) / soft + 0.5, 0, 1);" );

	shade_named ( "diamond_wipe",
		"spot = pos + 0.5; area = size;"
		"cx = p1.x / 100 * area.x; cy = p1.y / 100 * area.y;"
		"soft = max(p2.x, 0.5);"
		"ratio = area.x / area.y;"
		"reach = max(cx, area.x - cx) + max(cy, area.y - cy) * ratio;"
		"edge = (1 - clamp(p0.x / 100, 0, 1)) * (reach + soft) - soft * 0.5;"
		"away = abs(spot.x - cx) + abs(spot.y - cy) * ratio;"
		"out = under * clamp((edge - away) / soft + 0.5, 0, 1);" );

	shade_named ( "random_bars",
		"g = clamp(p0.x / 100, 0, 1);"
		"line = hash_layer(vec(floor(pos.x / max(p1.x, 1)), 7, floor(max(p2.x, 0)), 0)) * 0.98 + 0.01;"
		"out = under * step(g, line);" );

	shade_named ( "wave_wipe",
		"spot = pos + 0.5; area = size;"
		"swing = p2.x / 100 * area.x;"
		"edge = clamp(p0.x / 100, 0, 1) * (area.x + swing * 2 + 2) - swing - 1;"
		"bend = sin(spot.y / area.y * p1.x * 6.2831853) * swing;"
		"out = under * clamp(spot.x + bend - edge + 0.5, 0, 1);" );

	shade_named ( "spiral_wipe",
		"spot = pos + 0.5; area = size;"
		"turns = max(p1.x, 0.5);"
		"g = clamp(p0.x / 100, 0, 1);"
		"reach = sqrt(area.x * area.x + area.y * area.y) * 0.5;"
		"dx = spot.x - area.x * 0.5; dy = spot.y - area.y * 0.5;"
		"around = angle(vec(dy, dx, 0, 0)) / 6.2831853 + 0.5;"
		"order = (floor(sqrt(dx * dx + dy * dy) / reach * turns - around + 1) + around) / (turns + 1);"
		"out = under * step(g * 1.001, order);" );

	shade_named ( "pixel_wipe",
		"spot = pos; area = size;"
		"g = clamp(p0.x / 100, 0, 1);"
		"block = 1 + g * max(p1.x - 1, 0);"
		"keep = 1 - clamp((g - 0.5) * 2, 0, 1);"
		"sx = min((floor(spot.x / block) + 0.5) * block, area.x - 0.5);"
		"sy = min((floor(spot.y / block) + 0.5) * block, area.y - 0.5);"
		"out = fetch(in0, floor(sx) - spot.x, floor(sy) - spot.y) * keep;" );

	shade_named ( "blur_wipe", blur_wipe_shade );

	shade_named ( "zoom_wipe",
		"spot = pos + 0.5; area = size;"
		"g = clamp(p0.x / 100, 0, 1);"
		"scale = 1 + g * g * max(p1.x, 0) / 100;"
		"cx = area.x * 0.5; cy = area.y * 0.5;"
		"out = sample(vec(cx + (spot.x - cx) / scale, cy + (spot.y - cy) / scale, 0, 0)) * (1 - g);" );

	shade_named ( "shrink_away",
		"spot = pos + 0.5; area = size;"
		"left = 1 - clamp(p0.x / 100, 0, 1);"
		"cx = p1.x / 100 * area.x; cy = p1.y / 100 * area.y;"
		"sx = cx + (spot.x - cx) / max(left, 0.0001); sy = cy + (spot.y - cy) / max(left, 0.0001);"
		"inside = step(0, sx) * step(0, sy) * step(sx, area.x) * step(sy, area.y);"
		"out = sample(vec(sx, sy, 0, 0)) * inside * (1 - step(left, 0.001));" );

	shade_named ( "card_wipe",
		"spot = pos; area = size;"
		"g = clamp(p0.x / 100, 0, 1);"
		"columns = clamp(floor(p1.x + 0.5), 1, 200); rows = clamp(floor(p2.x + 0.5), 1, 200);"
		"cw = area.x / columns; ch = area.y / rows;"
		"column = min(floor(spot.x / cw), columns - 1); row = min(floor(spot.y / ch), rows - 1);"
		"wait = (column / columns + row / rows) * 0.25;"
		"turned = clamp(g * 1.5 - wait, 0, 1);"
		"open = cos(turned * 1.5707963);"
		"middle = (column + 0.5) * cw;"
		"across = mix(cw, (spot.x + 0.5 - middle) / max(open, 0.000001), 1 - step(open, 0.001));"
		"visible = (1 - step(cw * 0.5, abs(across))) * (1 - step(1, turned));"
		"got = sample(vec(middle + across, spot.y + 0.5, 0, 0));"
		"light = 0.55 + 0.45 * open;"
		"out = vec(got.x * light, got.y * light, got.z * light, got.w) * visible;" );

	shade_named ( "page_turn",
		"spot = pos + 0.5; area = size;"
		"g = clamp(p0.x / 100, 0, 1);"
		"fold = area.x * (1 - g);"
		"back = min(area.x - fold, fold) * 0.4;"
		"pale = clamp(p1.x / 100, 0, 1);"
		"near = clamp(1 - (fold - back - spot.x) / (area.x * 0.04), 0, 1) * 0.35 * (1 - step(back, 1));"
		"flat = vec(under.x * (1 - near), under.y * (1 - near), under.z * (1 - near), under.w);"
		"curl = (fold - spot.x) / max(back, 1);"
		"shade = 0.75 + 0.25 * curl;"
		"got = sample(vec(fold + (fold - spot.x), spot.y, 0, 0));"
		"lit = (got * (1 - pale) + got.w * pale) * shade;"
		"flap = vec(lit.x, lit.y, lit.z, got.w) + under * (1 - got.w);"
		"made = mix(flap, flat, 1 - step(fold - back, spot.x));"
		"out = made * (1 - step(fold, spot.x));" );
}