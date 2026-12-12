#include "fx/finish_shaders/finish_shaders.h"

const char* const fx::unsharp_shade =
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
	"edge = in1 - under;"
	"rgb = mix(in1, clamp(in1 + edge * (p0.x / 100), 0, in1.w), step(p2.x / 100, abs(edge)));"
	"out = vec(rgb.x, rgb.y, rgb.z, in1.w);";

const char* const fx::tilt_shade =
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
	"sharp = max(p1.x / 200, 0.001);"
	"away = abs((pos.y + 0.5) / size.y - p0.x / 100);"
	"out = mix(in1, under, clamp((away - sharp) / sharp, 0, 1));";

const char* const fx::high_pass_shade =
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
	"c = encode(in1 / max(in1.w, 0.00000001));"
	"wide = encode(under / max(under.w, 0.00000001));"
	"rgb = decode(clamp(0.5 + c - wide, 0, 1)) * in1.w;"
	"made = vec(rgb.x, rgb.y, rgb.z, in1.w);"
	"out = mix(made, in1, step(under.w, 0));";

const char* const fx::inner_shadow_shade =
	"a = p2.x * 3.14159265 / 180;"
	"sx = floor(cos(a) * p3.x + 0.5); sy = floor(sin(a) * p3.x + 0.5);"
	"out = vec(0, 0, 0, 1 - fetch(in0, -sx, -sy).w);"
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
	"dark = clamp(under.w, 0, 1) * clamp(p1.x / 100, 0, 1);"
	"rgb = mix(in1, decode(p0) * in1.w, dark);"
	"out = vec(rgb.x, rgb.y, rgb.z, in1.w);";

const char* const fx::bevel_shade =
	"r = floor(max(p0.x, 1) * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(max(p0.x, 1) * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(max(p0.x, 1) * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(max(p0.x, 1) * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(max(p0.x, 1) * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(max(p0.x, 1) * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"a = p1.x * 3.14159265 / 180;"
	"left = fetch_edge(in0, -1, 0).w; right = fetch_edge(in0, 1, 0).w;"
	"above = fetch_edge(in0, 0, -1).w; below = fetch_edge(in0, 0, 1).w;"
	"lit = ((left - right) * cos(a) + (above - below) * sin(a)) * max(p0.x, 1) * (p2.x / 100);"
	"rgb = mix(in1 * (1 - min(-lit, 1)), mix(in1, in1.w, min(lit, 1)), step(0, lit));"
	"out = vec(rgb.x, rgb.y, rgb.z, in1.w);";

const char* const fx::roughen_shade =
	"r = floor(max(p0.x, 1) * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(max(p0.x, 1) * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(max(p0.x, 1) * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(max(p0.x, 1) * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(max(p0.x, 1) * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(max(p0.x, 1) * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"cell = max(p1.x, 1);"
	"spot = (pos + 0.5) / cell;"
	"rough = layers(vec(spot.x, spot.y, p2.x / 360 + p14.x * p3.x, 43), 3);"
	"out = in1 * clamp((under.w - 0.25 - rough * 0.5) * 8 + 0.5, 0, 1);";

void fx::finish_shaders_add ( ) {
	shade_named ( "roughen_edges", roughen_shade );

	shade_named ( "zoom_blur",
		"spot = pos + 0.5; area = size;"
		"cx = area.x * p0.x / 100; cy = area.y * p0.y / 100;"
		"amount = clamp(p1.x / 100, 0, 1);"
		"sum = 0;"
		"repeat i from 0 to 19 { along = i / 20 * amount; sum = sum + sample(vec(spot.x + (cx - spot.x) * along, spot.y + (cy - spot.y) * along, 0, 0)); }"
		"out = sum / 20;" );

	shade_named ( "spin_blur",
		"spot = pos + 0.5; area = size;"
		"cx = area.x * p0.x / 100; cy = area.y * p0.y / 100;"
		"sweep = p1.x * 3.14159265 / 180;"
		"dx = spot.x - cx; dy = spot.y - cy;"
		"sum = 0;"
		"repeat i from 0 to 19 { a = (i / 19 - 0.5) * sweep; c = cos(a); s = sin(a); sum = sum + sample(vec(cx + dx * c - dy * s, cy + dx * s + dy * c, 0, 0)); }"
		"out = sum / 20;" );

	shade_named ( "unsharp_mask", unsharp_shade );
	shade_named ( "tilt_shift", tilt_shade );
	shade_named ( "high_pass", high_pass_shade );
	shade_named ( "inner_shadow", inner_shadow_shade );
	shade_named ( "bevel", bevel_shade );

	shade_named ( "dither",
		"c = encode(under / max(under.w, 0.00000001));"
		"steps = clamp(floor(p0.x + 0.5), 2, 64) - 1;"
		"cell = clamp(floor(p1.x + 0.5), 1, 64);"
		"spot = pos;"
		"cx = floor(spot.x / cell + 0.00001); cy = floor(spot.y / cell + 0.00001);"
		"ax = cx - 2 * floor(cx * 0.5 + 0.00001); ay = cy - 2 * floor(cy * 0.5 + 0.00001);"
		"hx = floor(cx * 0.5 + 0.00001); hy = floor(cy * 0.5 + 0.00001);"
		"bx = hx - 2 * floor(hx * 0.5 + 0.00001); by = hy - 2 * floor(hy * 0.5 + 0.00001);"
		"order = 4 * (2 * ax + 3 * ay - 4 * ax * ay) + (2 * bx + 3 * by - 4 * bx * by);"
		"c = clamp(floor(c * steps + (order + 0.5) / 16) / steps, 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "long_shadow",
		"a = p2.x * 3.14159265 / 180;"
		"sx = cos(a); sy = sin(a);"
		"length = clamp(floor(p3.x + 0.5), 0, 4000);"
		"cast = 0;"
		"repeat i from 1 to length { cast = max(cast, fetch(in0, -floor(sx * i + 0.5), -floor(sy * i + 0.5)).w); }"
		"shade = cast * clamp(p1.x / 100, 0, 1) * (1 - under.w) * (1 - step(1, under.w));"
		"rgb = under + decode(p0) * shade;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w + shade);" );

	shade_named ( "cartoon",
		"weights = vec(0.2126, 0.7152, 0.0722, 0);"
		"c = encode(under / max(under.w, 0.00000001));"
		"light = dot3(c, weights);"
		"n = fetch_edge(in0, -1, 0); a0 = mix(dot3(encode(n / max(n.w, 0.00000001)), weights), light, step(n.w, 0));"
		"n = fetch_edge(in0, 1, 0); a1 = mix(dot3(encode(n / max(n.w, 0.00000001)), weights), light, step(n.w, 0));"
		"n = fetch_edge(in0, 0, -1); a2 = mix(dot3(encode(n / max(n.w, 0.00000001)), weights), light, step(n.w, 0));"
		"n = fetch_edge(in0, 0, 1); a3 = mix(dot3(encode(n / max(n.w, 0.00000001)), weights), light, step(n.w, 0));"
		"edge = clamp((abs(a0 - a1) + abs(a2 - a3)) * (p1.x / 100 * 4), 0, 1);"
		"steps = clamp(floor(p0.x + 0.5), 2, 64) - 1;"
		"c = clamp(floor(c * steps + 0.5) / steps, 0, 1) * (1 - edge);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "strobe",
		"beats = p14.x * max(p0.x, 0);"
		"off = step(clamp(p1.x / 100, 0, 1), beats - floor(beats));"
		"amount = clamp(p3.x / 100, 0, 1);"
		"hidden = under * (1 - amount);"
		"rgb = mix(under, decode(p2) * under.w, amount);"
		"flashed = mix(vec(rgb.x, rgb.y, rgb.z, under.w), hidden, step(0.5, p4.x));"
		"out = mix(under, flashed, off);" );
}