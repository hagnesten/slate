#include "fx/color_shaders/color_shaders.h"

void fx::color_shaders_add ( ) {
	shade_named ( "tint",
		"c = encode(under / max(under.w, 0.00000001));"
		"light = dot3(c, vec(0.2126, 0.7152, 0.0722, 0));"
		"c = mix(c, mix(p0, p1, light), clamp(p2.x / 100, 0, 1));"
		"rgb = decode(c) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "tritone",
		"c = encode(under / max(under.w, 0.00000001));"
		"light = dot3(c, vec(0.2126, 0.7152, 0.0722, 0));"
		"c = mix(mix(p0, p1, light * 2), mix(p1, p2, light * 2 - 1), step(0.5, light));"
		"rgb = decode(c) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "fill",
		"c = encode(under / max(under.w, 0.00000001));"
		"c = mix(c, p0, clamp(p1.x / 100, 0, 1));"
		"rgb = decode(c) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "posterize",
		"c = encode(under / max(under.w, 0.00000001));"
		"steps = clamp(floor(p0.x + 0.5), 2, 256) - 1;"
		"c = floor(c * steps + 0.5) / steps;"
		"rgb = decode(c) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "threshold",
		"c = encode(under / max(under.w, 0.00000001));"
		"c = step(p0.x / 100, dot3(c, vec(0.2126, 0.7152, 0.0722, 0)));"
		"rgb = decode(c) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "black_white",
		"c = encode(under / max(under.w, 0.00000001));"
		"c = mix(c, dot3(c, vec(0.2126, 0.7152, 0.0722, 0)), clamp(p0.x / 100, 0, 1));"
		"rgb = decode(c) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "color_balance",
		"c = encode(under / max(under.w, 0.00000001));"
		"c = clamp(c + vec(p0.x, p1.x, p2.x, 0) / 100, 0, 1);"
		"rgb = decode(c) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "vibrance",
		"c = encode(under / max(under.w, 0.00000001));"
		"high = max(c.x, max(c.y, c.z));"
		"low = min(c.x, min(c.y, c.z));"
		"light = dot3(c, vec(0.2126, 0.7152, 0.0722, 0));"
		"push = 1 + p0.x / 100 * (1 - (high - low));"
		"c = clamp(light + (c - light) * push, 0, 1);"
		"rgb = decode(c) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "temperature",
		"c = encode(under / max(under.w, 0.00000001));"
		"warm = p0.x / 100 * 0.3;"
		"green = p1.x / 100 * 0.3;"
		"c = clamp(c * vec(1 + warm, 1 - green, 1 - warm, 1), 0, 1);"
		"rgb = decode(c) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "sepia",
		"c = encode(under / max(under.w, 0.00000001));"
		"r = min(dot3(c, vec(0.393, 0.769, 0.189, 0)), 1);"
		"g = min(dot3(c, vec(0.349, 0.686, 0.168, 0)), 1);"
		"b = min(dot3(c, vec(0.272, 0.534, 0.131, 0)), 1);"
		"c = mix(c, vec(r, g, b, 0), clamp(p0.x / 100, 0, 1));"
		"rgb = decode(c) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "solarize",
		"c = encode(under / max(under.w, 0.00000001));"
		"flip = 1 - step(c, p0.x / 100);"
		"c = c + (1 - c - c) * flip;"
		"rgb = decode(c) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "luma_key",
		"c = encode(under / max(under.w, 0.00000001));"
		"light = dot3(c, vec(0.2126, 0.7152, 0.0722, 0));"
		"soft = max(p1.x / 100, 0.0001);"
		"level = p0.x / 100;"
		"keep = clamp(mix((light - level) / soft, (level - light) / soft + 1, step(0.5, p2.x)), 0, 1);"
		"out = under * keep;" );

	shade_named ( "color_key",
		"c = encode(under / max(under.w, 0.00000001));"
		"d = c - p0;"
		"far = sqrt(dot3(d, d));"
		"keep = clamp((far - p1.x / 100) / max(p2.x / 100, 0.0001), 0, 1);"
		"out = under * keep;" );
}