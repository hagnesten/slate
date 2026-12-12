#include "fx/stylize_shaders/stylize_shaders.h"

const char* const fx::glow_shade =
	"c = encode(under / max(under.w, 0.00000001));"
	"keep = clamp((dot3(c, vec(0.2126, 0.7152, 0.0722, 0)) - p0.x / 100) / max(1 - p0.x / 100, 0.0001), 0, 1);"
	"out = under * keep;"
	"---"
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
	"s = p2.x / 100;"
	"alpha = min(in1.w + under.w * s, 1);"
	"rgb = min(in1 + under * s, alpha);"
	"out = vec(rgb.x, rgb.y, rgb.z, alpha);";

const char* const fx::drop_shadow_shade =
	"a = p2.x * 3.14159265 / 180;"
	"sx = floor(cos(a) * p3.x + 0.5);"
	"sy = floor(sin(a) * p3.x + 0.5);"
	"out = vec(0, 0, 0, fetch(in0, -sx, -sy).w);"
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
	"shade = under.w * clamp(p1.x / 100, 0, 1) * (1 - in1.w);"
	"rgb = in1 + decode(p0) * shade;"
	"out = vec(rgb.x, rgb.y, rgb.z, in1.w + shade);";

const char* const fx::outline_shade =
	"r = floor(max(p1.x, 0.5) * 1.2 * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(max(p1.x, 0.5) * 1.2 * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(max(p1.x, 0.5) * 1.2 * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(max(p1.x, 0.5) * 1.2 * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(max(p1.x, 0.5) * 1.2 * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(max(p1.x, 0.5) * 1.2 * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"around = clamp(under.w * 4, 0, 1) * (1 - in1.w);"
	"rgb = in1 + decode(p0) * around;"
	"out = vec(rgb.x, rgb.y, rgb.z, in1.w + around);";

const char* const fx::emboss_shade =
	"a = p0.x * 3.14159265 / 180;"
	"ox = cos(a) * p1.x; oy = sin(a) * p1.x;"
	"fx = floor(ox); fy = floor(oy); tx = ox - fx; ty = oy - fy;"
	"ahead = fetch(in0, fx, fy) * (1 - tx) * (1 - ty) + fetch(in0, fx + 1, fy) * tx * (1 - ty) + fetch(in0, fx, fy + 1) * (1 - tx) * ty + fetch(in0, fx + 1, fy + 1) * tx * ty;"
	"bx = floor(-ox); by = floor(-oy); ux = -ox - bx; uy = -oy - by;"
	"behind = fetch(in0, bx, by) * (1 - ux) * (1 - uy) + fetch(in0, bx + 1, by) * ux * (1 - uy) + fetch(in0, bx, by + 1) * (1 - ux) * uy + fetch(in0, bx + 1, by + 1) * ux * uy;"
	"slope = (ahead.x + ahead.y + ahead.z - behind.x - behind.y - behind.z) / 3;"
	"made = decode(clamp(0.5 + slope * 2, 0, 1)) * under.w;"
	"out = vec(made, made, made, under.w);";

void fx::stylize_shaders_add ( ) {
	shade_named ( "vignette",
		"half = size * 0.5;"
		"spot = pos + 0.5;"
		"dx = (spot.x - half.x) / half.x; dy = (spot.y - half.y) / half.y;"
		"far = sqrt(dx * dx + dy * dy) / 1.41421356;"
		"edge = clamp((far - max(p1.x / 100, 0.01)) / max(p2.x / 100, 0.01), 0, 1);"
		"keep = 1 - p0.x / 100 * edge * edge * (3 - 2 * edge);"
		"out = vec(under.x * keep, under.y * keep, under.z * keep, under.w);" );

	shade_named ( "scanlines",
		"gap = clamp(floor(p0.x + 0.5), 2, 1024);"
		"y = pos.y;"
		"row = y - floor(y / gap + 0.0001) * gap;"
		"dark = 1 - step(floor(gap / 2 + 0.0001), row);"
		"keep = 1 - dark * clamp(p1.x / 100, 0, 1);"
		"out = vec(under.x * keep, under.y * keep, under.z * keep, under.w);" );

	shade_named ( "halftone",
		"c = encode(under / max(under.w, 0.00000001));"
		"cell = max(p0.x, 2);"
		"spot = pos;"
		"cx = (floor(spot.x / cell) + 0.5) * cell; cy = (floor(spot.y / cell) + 0.5) * cell;"
		"dx = spot.x + 0.5 - cx; dy = spot.y + 0.5 - cy;"
		"reach = sqrt(max(1 - dot3(c, vec(0.2126, 0.7152, 0.0722, 0)), 0)) * cell * 0.7071;"
		"c = 1 - clamp(reach - sqrt(dx * dx + dy * dy) + 0.5, 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "noise",
		"c = encode(under / max(under.w, 0.00000001));"
		"use = step(0.5, p2.x);"
		"gray = mix(grain(7), grain_layer(0), use) - 0.5;"
		"r = mix(grain(38), grain_layer(31), use) - 0.5;"
		"g = mix(grain(69), grain_layer(62), use) - 0.5;"
		"b = mix(grain(100), grain_layer(93), use) - 0.5;"
		"each = mix(vec(gray, gray, gray, 0), vec(r, g, b, 0), step(0.5, p1.x));"
		"c = clamp(c + each * (p0.x / 100), 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "find_edges",
		"gx = 0; gy = 0;"
		"repeat j from -1 to 1 { repeat i from -1 to 1 {"
		"  near = fetch_edge(in0, i, j);"
		"  gx = gx + near * (i * (2 - abs(j)));"
		"  gy = gy + near * (j * (2 - abs(i)));"
		"} }"
		"rgb = clamp(sqrt(gx * gx + gy * gy) * (p0.x / 100), 0, under.w);"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "emboss", emboss_shade );

	shade_named ( "mosaic",
		"cell = clamp(floor(p0.x + 0.5), 1, 4096);"
		"x = pos.x;"
		"left = floor(x / cell + 0.0001) * cell;"
		"right = min(left + cell, size.x);"
		"sum = 0; repeat k from left - x to right - 1 - x { sum = sum + fetch(in0, k, 0); }"
		"out = sum;"
		"---"
		"cell = clamp(floor(p0.x + 0.5), 1, 4096);"
		"spot = pos;"
		"left = floor(spot.x / cell + 0.0001) * cell;"
		"right = min(left + cell, size.x);"
		"top = floor(spot.y / cell + 0.0001) * cell;"
		"bottom = min(top + cell, size.y);"
		"sum = 0; repeat k from top - spot.y to bottom - 1 - spot.y { sum = sum + fetch(in0, 0, k); }"
		"out = sum / ((right - left) * (bottom - top));" );

	shade_named ( "glow", glow_shade );
	shade_named ( "drop_shadow", drop_shadow_shade );
	shade_named ( "outline", outline_shade );

	shade_named ( "minimax",
		"r = clamp(floor(p0.x + 0.5), 0, 64);"
		"grow = step(0.5, p1.x);"
		"keep = in0;"
		"repeat k from -r to r { other = fetch_edge(in0, k, 0); keep = mix(min(keep, other), max(keep, other), grow); }"
		"out = keep;"
		"---"
		"r = clamp(floor(p0.x + 0.5), 0, 64);"
		"grow = step(0.5, p1.x);"
		"keep = in0;"
		"repeat k from -r to r { other = fetch_edge(in0, 0, k); keep = mix(min(keep, other), max(keep, other), grow); }"
		"out = keep;" );
}