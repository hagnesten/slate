#include "fx/tone_shaders/tone_shaders.h"

void fx::tone_shaders_add ( ) {
	shade_named ( "night_vision",
		"c = encode(under / max(under.w, 0.00000001));"
		"light = clamp(dot3(c, vec(0.2126, 0.7152, 0.0722, 0)) * (p0.x / 100), 0, 1);"
		"made = vec(light * 0.18, light, light * 0.22, 0);"
		"c = clamp(c + (made - c) * (p1.x / 100), 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "cross_process",
		"c = encode(under / max(under.w, 0.00000001));"
		"made = vec(c.x * c.x * (3 - 2 * c.x), pow(max(c.y, 0.00001), 0.85), 0.15 + c.z * 0.6, 0);"
		"c = clamp(c + (made - c) * (p0.x / 100), 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "teal_orange",
		"c = encode(under / max(under.w, 0.00000001));"
		"light = dot3(c, vec(0.2126, 0.7152, 0.0722, 0));"
		"warm = clamp((light - 0.5 + p1.x / 100 * 0.5) * 2, -1, 1);"
		"made = vec(c.x + warm * 0.12, c.y + mix(-warm * 0.05, warm * 0.03, step(0, warm)), c.z - warm * 0.14, 0);"
		"c = clamp(c + (made - c) * (p0.x / 100), 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "duotone",
		"c = encode(under / max(under.w, 0.00000001));"
		"made = p0 + (p1 - p0) * dot3(c, vec(0.2126, 0.7152, 0.0722, 0));"
		"c = clamp(c + (made - c) * (p2.x / 100), 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "film_negative",
		"c = encode(under / max(under.w, 0.00000001));"
		"m = p0.x / 100;"
		"c = clamp(vec(1 - c.x * (1 - m * 0.15), (1 - c.y) * (1 - m * 0.35), (1 - c.z) * (1 - m * 0.7), 0), 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "infrared",
		"c = encode(under / max(under.w, 0.00000001));"
		"light = clamp(c.y * 1.6 - c.x * 0.3 - c.z * 0.3, 0, 1);"
		"t = p1.x / 100;"
		"made = vec(light + t * 0.12 * (1 - light), light, light - t * 0.08 * light, 0);"
		"c = clamp(c + (made - c) * (p0.x / 100), 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "cyanotype",
		"c = encode(under / max(under.w, 0.00000001));"
		"made = vec(0.02, 0.16, 0.33, 0) + vec(0.88, 0.78, 0.65, 0) * dot3(c, vec(0.2126, 0.7152, 0.0722, 0));"
		"c = clamp(c + (made - c) * (p0.x / 100), 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "two_strip",
		"c = encode(under / max(under.w, 0.00000001));"
		"cool = (c.y + c.z) * 0.5;"
		"made = vec(c.x, cool, cool, 0);"
		"c = clamp(c + (made - c) * (p0.x / 100), 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "pastel",
		"c = encode(under / max(under.w, 0.00000001));"
		"light = dot3(c, vec(0.2126, 0.7152, 0.0722, 0));"
		"made = 0.28 + (light + (c - light) * 0.6) * 0.7;"
		"c = clamp(c + (made - c) * (p0.x / 100), 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "four_shade",
		"c = encode(under / max(under.w, 0.00000001));"
		"shade = floor(clamp(dot3(c, vec(0.2126, 0.7152, 0.0722, 0)), 0, 0.999) * 4) / 3;"
		"c = clamp(p0 + (p1 - p0) * shade, 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "zone_saturation",
		"c = encode(under / max(under.w, 0.00000001));"
		"light = dot3(c, vec(0.2126, 0.7152, 0.0722, 0));"
		"low = p0.x / 100;"
		"scale = low + (p1.x / 100 - low) * clamp(light, 0, 1);"
		"c = clamp(light + (c - light) * scale, 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "dehaze",
		"c = encode(under / max(under.w, 0.00000001));"
		"a = clamp(p1.x / 100, 0, 0.95);"
		"c = clamp((c - p0 * a) / (1 - a), 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "log_convert",
		"c = encode(under / max(under.w, 0.00000001));"
		"flat = log2(1 + c * 63) / 6;"
		"bright = (exp2(c * 6) - 1) / 63;"
		"c = clamp(mix(bright, flat, step(0.5, p0.x)), 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "tone_map",
		"c = encode(under / max(under.w, 0.00000001));"
		"gain = exp2(p0.x);"
		"c = clamp(c * gain / (1 + c * gain) * ((1 + gain) / gain), 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "color_blind",
		"c = encode(under / max(under.w, 0.00000001));"
		"one = step(0.5, p0.x);"
		"two = step(1.5, p0.x);"
		"rr = mix(mix(vec(0.567, 0.433, 0, 0), vec(0.625, 0.375, 0, 0), one), vec(0.95, 0.05, 0, 0), two);"
		"gg = mix(mix(vec(0.558, 0.442, 0, 0), vec(0.7, 0.3, 0, 0), one), vec(0, 0.433, 0.567, 0), two);"
		"bb = mix(mix(vec(0, 0.242, 0.758, 0), vec(0, 0.3, 0.7, 0), one), vec(0, 0.475, 0.525, 0), two);"
		"made = vec(dot3(rr, c), dot3(gg, c), dot3(bb, c), 0);"
		"c = clamp(c + (made - c) * (p1.x / 100), 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );
}