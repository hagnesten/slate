#include "fx/grain_noise_shaders/grain_noise_shaders.h"
#include "fx/grain_noise/grain_noise.h"

void fx::noise_seeds_put ( uint32_t base, float* extra ) {
	seed_split ( base + 31u, extra );
	seed_split ( base + 62u, extra + 2 );
	seed_split ( base + 93u, extra + 4 );
}

void fx::noise_alpha_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	seed_split ( noise_seed ( when, values [ 2 ] [ 0 ] >= 0.5f, 0u ), extra );
}

void fx::noise_hls_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	noise_seeds_put ( noise_seed ( when, values [ 5 ] [ 0 ] >= 0.5f, 0u ), extra );
	extra [ 6 ] = values [ 4 ] [ 0 ] >= 0.5f ? 1.0f : 0.0f;
}

void fx::noise_hls_auto_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	noise_seeds_put ( noise_auto_seed ( when, values [ 4 ] [ 0 ] ), extra );
	extra [ 6 ] = 0.0f;
}

const char* const fx::noise_hls_shade =
	"c = encode(under / max(under.w, 0.00000001));"
	"grain = max(p3.x, 1);"
	"cx = floor(pos.x / grain + 0.00001); cy = floor(pos.y / grain + 0.00001);"
	"dh = (hash(vec(cx, cy, p8.x, p8.y)) - 0.5) * 2; dl = (hash(vec(cx, cy, p8.z, p8.w)) - 0.5) * 2; ds = (hash(vec(cx, cy, p9.x, p9.y)) - 0.5) * 2;"
	"sq = step(0.5, p9.z);"
	"dh = mix(dh, dh * abs(dh), sq); dl = mix(dl, dl * abs(dl), sq); ds = mix(ds, ds * abs(ds), sq);"
	"h = to_hsl(c);"
	"c = from_hsl(vec(h.x + dh * (p0.x / 100 * 180), clamp(h.y + ds * (p2.x / 200), 0, 1), clamp(h.z + dl * (p1.x / 200), 0, 1), 0));"
	"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);";

void fx::grain_noise_shaders_add ( ) {
	shade_named ( "noise_alpha",
		"d = (hash(vec(pos.x, pos.y, p8.x, p8.y)) - 0.5) * 2;"
		"d = mix(d, d * abs(d), step(0.5, p1.x));"
		"made = clamp(under.w + d * 0.5 * (p0.x / 100), 0, 1);"
		"rgb = under / max(under.w, 0.00000001) * made;"
		"out = mix(under, vec(rgb.x, rgb.y, rgb.z, made), step(0.0000001, under.w));" );
	prepare_named ( "noise_alpha", noise_alpha_prepare );

	shade_named ( "noise_hls", noise_hls_shade );
	prepare_named ( "noise_hls", noise_hls_prepare );
	shade_named ( "noise_hls_auto", noise_hls_shade );
	prepare_named ( "noise_hls_auto", noise_hls_auto_prepare );

	shade_named ( "dust_and_scratches",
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
		"calm = vec(min(result.x, result.w), min(result.y, result.w), min(result.z, result.w), result.w);"
		"kept = mix(under, calm, step(p1.x / 255, abs(under - calm)));"
		"out = vec(min(kept.x, kept.w), min(kept.y, kept.w), min(kept.z, kept.w), kept.w);" );

	shade_named ( "curl_noise",
		"spot = pos + 0.5;"
		"cell = max(p1.x, 1);"
		"depth = p2.x / 360 + p14.x * p3.x;"
		"u = spot.x / cell; v = spot.y / cell; amount = p0.x * 2;"
		"px = (layers(vec(u, v + 0.25, depth, 23), 3) - layers(vec(u, v - 0.25, depth, 23), 3)) * amount;"
		"py = (layers(vec(u - 0.25, v, depth, 23), 3) - layers(vec(u + 0.25, v, depth, 23), 3)) * amount;"
		"out = sample(vec(spot.x + px, spot.y + py, 0, 0));" );
}