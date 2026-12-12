#include "fx/hue_shaders/hue_shaders.h"

void fx::hue_shaders_add ( ) {
	shade_named ( "hue_saturation",
		"c = encode(under / max(under.w, 0.00000001));"
		"h = to_hsl(c);"
		"c = from_hsl(vec(h.x + p0.x, clamp(h.y * (1 + p1.x / 100), 0, 1), clamp(h.z + p2.x / 100, 0, 1), 0));"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "luma_invert",
		"c = encode(under / max(under.w, 0.00000001));"
		"h = to_hsl(c);"
		"made = from_hsl(vec(h.x, h.y, 1 - h.z, 0));"
		"c = clamp(c + (made - c) * (p0.x / 100), 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "hue_key",
		"c = encode(under / max(under.w, 0.00000001));"
		"h = to_hsl(c);"
		"apart = abs(h.x - p0.x);"
		"apart = mix(apart, 360 - apart, 1 - step(apart, 180));"
		"keep = max(clamp((apart - max(p1.x, 0.1)) / max(p2.x, 0.1), 0, 1), 1 - clamp(h.y * 4, 0, 1));"
		"out = under * keep;" );

	shade_named ( "hue_cycle",
		"c = encode(under / max(under.w, 0.00000001));"
		"light = dot3(c, vec(0.2126, 0.7152, 0.0722, 0));"
		"phase = p1.x + p14.x * p2.x * 360;"
		"made = from_hsl(vec(light * p0.x * 360 + phase, 0.85, 0.5, 0));"
		"c = mix(c, made, clamp(p3.x / 100, 0, 1));"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "hue_range_shift",
		"c = encode(under / max(under.w, 0.00000001));"
		"from = to_hsl(p0);"
		"reach = max(p1.x, 2);"
		"h = to_hsl(c);"
		"apart = abs(h.x - from.x);"
		"apart = min(apart, 360 - apart);"
		"share = clamp((reach - apart) / (reach * 0.5), 0, 1) * clamp(h.y * 4, 0, 1);"
		"c = from_hsl(vec(h.x + p2.x * share, h.y, h.z, 0));"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );
}