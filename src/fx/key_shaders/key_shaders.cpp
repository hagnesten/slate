#include "fx/key_shaders/key_shaders.h"

const char* const fx::soften_shade =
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
	"color = mix(under, in1, 1 - step(in1.w, 0.001));"
	"had = color.w;"
	"cover = clamp(under.w, 0, 1);"
	"rgb = clamp(color / max(had, 0.00000001), 0, 1) * cover * (1 - step(had, 0.0001));"
	"out = mix(vec(rgb.x, rgb.y, rgb.z, cover), in1, 1 - step(0.25, p0.x));";

const char* const fx::edge_tint_shade =
	"r = floor(max(p1.x, 0.5) * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(max(p1.x, 0.5) * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(max(p1.x, 0.5) * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(max(p1.x, 0.5) * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(max(p1.x, 0.5) * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(max(p1.x, 0.5) * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"rim = clamp((in1.w - under.w) * 2.5, 0, 1) * clamp(p2.x / 100, 0, 1);"
	"rgb = in1 * (1 - rim) + decode(p0) * in1.w * rim;"
	"out = vec(rgb.x, rgb.y, rgb.z, in1.w);";

const char* const fx::choke_shade =
	"r = floor(abs(p0.x) * 2 * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(abs(p0.x) * 2 * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(abs(p0.x) * 2 * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(abs(p0.x) * 2 * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(abs(p0.x) * 2 * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(abs(p0.x) * 2 * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"amount = p0.x;"
	"soft = max(p1.x / 100, 0.02);"
	"wide = under;"
	"a = in1.w;"
	"grow = 1 - step(amount, 0);"
	"cover = clamp(mix((wide.w - 0.1) / soft, (wide.w - 0.9) / soft + 1, grow), 0, 1);"
	"tighter = in1 * (min(cover, a) / max(a, 0.00000001)) * (1 - step(a, 0));"
	"rgb = min(in1 + wide / max(wide.w, 0.00000001) * (cover - a), cover);"
	"looser = mix(vec(rgb.x, rgb.y, rgb.z, cover), in1, max(step(cover, a), step(wide.w, 0)));"
	"made = mix(looser, tighter, grow);"
	"out = mix(made, in1, 1 - step(0.5, abs(amount)));";

const char* const fx::channel_blur_shade =
	"r = floor(vec(p0.x, p1.x, p2.x, 0) * 0.6 + 0.5); m = max(r.x, max(r.y, r.z)); sum = 0; repeat k from -m to m { sum = sum + fetch(in0, k, 0) * step(abs(k), r); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(vec(p0.x, p1.x, p2.x, 0) * 0.6 + 0.5); m = max(r.x, max(r.y, r.z)); sum = 0; repeat k from -m to m { sum = sum + fetch(in0, 0, k) * step(abs(k), r); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(vec(p0.x, p1.x, p2.x, 0) * 0.6 + 0.5); m = max(r.x, max(r.y, r.z)); sum = 0; repeat k from -m to m { sum = sum + fetch(in0, k, 0) * step(abs(k), r); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(vec(p0.x, p1.x, p2.x, 0) * 0.6 + 0.5); m = max(r.x, max(r.y, r.z)); sum = 0; repeat k from -m to m { sum = sum + fetch(in0, 0, k) * step(abs(k), r); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(vec(p0.x, p1.x, p2.x, 0) * 0.6 + 0.5); m = max(r.x, max(r.y, r.z)); sum = 0; repeat k from -m to m { sum = sum + fetch(in0, k, 0) * step(abs(k), r); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(vec(p0.x, p1.x, p2.x, 0) * 0.6 + 0.5); m = max(r.x, max(r.y, r.z)); sum = 0; repeat k from -m to m { sum = sum + fetch(in0, 0, k) * step(abs(k), r); } out = sum / (r * 2 + 1);"
	"---"
	"use = step(0.5, vec(p0.x, p1.x, p2.x, 0));"
	"rgb = mix(in1, min(under, in1.w), use);"
	"out = vec(rgb.x, rgb.y, rgb.z, in1.w);";

void fx::key_shaders_add ( ) {
	shade_named ( "screen_key",
		"c = encode(under / max(under.w, 0.00000001));"
		"gl = step(p0.x, p0.y) * step(p0.z, p0.y);"
		"bl = (1 - gl) * step(p0.x, p0.z);"
		"rl = 1 - gl - bl;"
		"lead = vec(rl, gl, bl, 0);"
		"first = vec(1 - rl, rl, 0, 0);"
		"second = vec(0, bl, 1 - bl, 0);"
		"balance = clamp(p2.x / 100, 0, 1);"
		"black = p3.x / 100;"
		"white = max(p4.x / 100, black + 0.001);"
		"full = max(dot3(p0, lead) - (dot3(p0, first) * balance + dot3(p0, second) * (1 - balance)), 0.02);"
		"others = dot3(c, first) * balance + dot3(c, second) * (1 - balance);"
		"main = dot3(c, lead);"
		"solid = clamp((1 - max(main - others, 0) / full * (p1.x / 100) - black) / (white - black), 0, 1);"
		"cleaned = mix(main, min(main, others), clamp(p5.x / 100, 0, 1));"
		"c = c + lead * (cleaned - main);"
		"alpha = under.w * solid;"
		"rgb = decode(c) * alpha;"
		"out = vec(rgb.x, rgb.y, rgb.z, alpha);" );

	shade_named ( "soften_matte", soften_shade );
	shade_named ( "edge_tint", edge_tint_shade );
	shade_named ( "matte_choke", choke_shade );
	shade_named ( "channel_blur", channel_blur_shade );

	shade_named ( "median",
		"reach = clamp(floor(p0.x + 0.5), 1, 4);"
		"side = reach * 2 + 1;"
		"middle = floor(side * side / 2 + 0.00001);"
		"found = 0; result = 0;"
		"repeat j from 0 to side * side - 1 {"
		"  jy = floor(j / side + 0.00001); jx = j - jy * side;"
		"  value = fetch_edge(in0, jx - reach, jy - reach);"
		"  less = 0; same = 0;"
		"  repeat i from 0 to side * side - 1 {"
		"    iy = floor(i / side + 0.00001); ix = i - iy * side;"
		"    other = fetch_edge(in0, ix - reach, iy - reach);"
		"    less = less + (1 - step(value, other));"
		"    same = same + step(other, value);"
		"  }"
		"  pick = step(less, middle) * (1 - step(same, middle)) * (1 - found);"
		"  result = result * (1 - pick) + value * pick;"
		"  found = max(found, pick);"
		"}"
		"out = vec(min(result.x, result.w), min(result.y, result.w), min(result.z, result.w), result.w);" );
}