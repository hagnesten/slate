#include "fx/channel_shaders/channel_shaders.h"

void fx::channel_shaders_add ( ) {
	shade_named ( "shift_channels",
		"c = encode(under / max(under.w, 0.00000001));"
		"light = dot3(c, vec(0.2126, 0.7152, 0.0722, 0));"
		"r = mix(mix(mix(mix(c.x, c.y, step(0.5, p0.x)), c.z, step(1.5, p0.x)), light, step(2.5, p0.x)), under.w, step(3.5, p0.x));"
		"g = mix(mix(mix(mix(c.x, c.y, step(0.5, p1.x)), c.z, step(1.5, p1.x)), light, step(2.5, p1.x)), under.w, step(3.5, p1.x));"
		"b = mix(mix(mix(mix(c.x, c.y, step(0.5, p2.x)), c.z, step(1.5, p2.x)), light, step(2.5, p2.x)), under.w, step(3.5, p2.x));"
		"rgb = decode(vec(r, g, b, 0)) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "alpha_from_luma",
		"c = encode(under / max(under.w, 0.00000001));"
		"light = dot3(c, vec(0.2126, 0.7152, 0.0722, 0));"
		"out = under * mix(light, 1 - light, step(0.5, p0.x));" );

	shade_named ( "solid_composite",
		"behind = (1 - under.w) * clamp(p1.x / 100, 0, 1);"
		"rgb = under + decode(p0) * behind;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w + behind);" );

	shade_named ( "extract",
		"c = encode(under / max(under.w, 0.00000001));"
		"light = dot3(c, vec(0.2126, 0.7152, 0.0722, 0));"
		"soft = max(p2.x / 100, 0.0001);"
		"keep = clamp((light - p0.x / 100) / soft + 1, 0, 1) * clamp((p1.x / 100 - light) / soft + 1, 0, 1);"
		"out = under * keep;" );

	shade_named ( "thermal",
		"c = encode(under / max(under.w, 0.00000001));"
		"place = clamp(dot3(c, vec(0.2126, 0.7152, 0.0722, 0)), 0, 1) * 5;"
		"heat = vec(0, 0, 0.1, 0);"
		"heat = heat + vec(0.25, 0, 0.5, 0) * clamp(place, 0, 1);"
		"heat = heat + vec(0.6, 0.1, -0.25, 0) * clamp(place - 1, 0, 1);"
		"heat = heat + vec(0.15, 0.45, -0.35, 0) * clamp(place - 2, 0, 1);"
		"heat = heat + vec(0, 0.35, 0.3, 0) * clamp(place - 3, 0, 1);"
		"heat = heat + vec(0, 0.1, 0.7, 0) * clamp(place - 4, 0, 1);"
		"c = mix(c, heat, clamp(p0.x / 100, 0, 1));"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "photo_filter",
		"c = encode(under / max(under.w, 0.00000001));"
		"weights = vec(0.2126, 0.7152, 0.0722, 0);"
		"before = dot3(c, weights);"
		"tinted = c * mix(1, p0, clamp(p1.x / 100, 0, 1));"
		"after = dot3(tinted, weights);"
		"gain = mix(1, before / max(after, 0.00000001), step(0.0001, after));"
		"c = clamp(tinted * gain, 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "white_balance",
		"c = encode(under / max(under.w, 0.00000001));"
		"gray = dot3(p0, vec(0.2126, 0.7152, 0.0722, 0));"
		"gains = clamp(gray / max(p0, 0.02), 0.1, 10);"
		"c = clamp(c * gains, 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "split_tone",
		"c = encode(under / max(under.w, 0.00000001));"
		"weights = vec(0.2126, 0.7152, 0.0722, 0);"
		"light = dot3(c, weights);"
		"upper = clamp((light - (p3.x / 200 + 0.5)) * 2 + 0.5, 0, 1);"
		"toned = mix(p0, p1, upper);"
		"ref = mix(dot3(p0, weights), dot3(p1, weights), 1 - step(upper, 0.5));"
		"c = clamp(mix(c, light + (toned - ref), clamp(p2.x / 100, 0, 1) * 0.5), 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "luma_contrast",
		"c = encode(under / max(under.w, 0.00000001));"
		"light = dot3(c, vec(0.2126, 0.7152, 0.0722, 0));"
		"gain = mix(1 + p0.x / 100, 1 + p0.x / 50, step(0, p0.x));"
		"c = clamp(c + ((light - 0.5) * gain + 0.5 - light), 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "clamp_levels",
		"c = encode(under / max(under.w, 0.00000001));"
		"low = p0.x / 100;"
		"c = clamp(c, low, max(p1.x / 100, low));"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "gamma_channels",
		"c = encode(under / max(under.w, 0.00000001));"
		"c = pow(max(c, 0.00001), 1 / max(vec(p0.x, p1.x, p2.x, 1), 0.01));"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "gain_channels",
		"c = encode(under / max(under.w, 0.00000001));"
		"c = clamp(c * vec(p0.x, p1.x, p2.x, 0) / 100 + p3.x / 100, 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "threshold_color",
		"c = encode(under / max(under.w, 0.00000001));"
		"upper = clamp((dot3(c, vec(0.2126, 0.7152, 0.0722, 0)) - p2.x / 100) / max(p3.x / 100, 0.0001) + 0.5, 0, 1);"
		"c = mix(p0, p1, upper);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );
}