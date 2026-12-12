#include "fx/grade_shaders/grade_shaders.h"

void fx::grade_shaders_add ( ) {
	shade_named ( "gamma",
		"c = encode(under / max(under.w, 0.00000001));"
		"c = pow(max(c, 0.00001), 1 / max(p0.x, 0.01));"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "channel_mixer",
		"c = encode(under / max(under.w, 0.00000001));"
		"c = clamp(vec(dot3(p0, c), dot3(p1, c), dot3(p2, c), 0), 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "shadows_highlights",
		"c = encode(under / max(under.w, 0.00000001));"
		"light = dot3(c, vec(0.2126, 0.7152, 0.0722, 0));"
		"change = p0.x / 100 * 0.4 * (1 - light) * (1 - light) - p1.x / 100 * 0.4 * light * light;"
		"c = clamp(c + change, 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "lift_gamma_gain",
		"c = encode(under / max(under.w, 0.00000001));"
		"c = pow(clamp(c * (p2.x / 100) + p0.x / 100 * (1 - c), 0.00001, 1), 1 / max(p1.x, 0.01));"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "color_replace",
		"c = encode(under / max(under.w, 0.00000001));"
		"d = c - p0;"
		"match = 1 - clamp((sqrt(dot3(d, d)) - p2.x / 100) / max(p3.x / 100, 0.0001), 0, 1);"
		"c = clamp(c + (p1 - p0) * match, 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "leave_color",
		"c = encode(under / max(under.w, 0.00000001));"
		"d = c - p0;"
		"drained = clamp((sqrt(dot3(d, d)) - p1.x / 100) / max(p2.x / 100, 0.0001), 0, 1) * clamp(p3.x / 100, 0, 1);"
		"c = mix(c, dot3(c, vec(0.2126, 0.7152, 0.0722, 0)), drained);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "bleach_bypass",
		"c = encode(under / max(under.w, 0.00000001));"
		"light = dot3(c, vec(0.2126, 0.7152, 0.0722, 0));"
		"laid = mix(2 * light * c, 1 - 2 * (1 - light) * (1 - c), step(0.5, light));"
		"c = clamp(mix(c, laid, clamp(p0.x / 100, 0, 1)), 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "s_curve",
		"c = encode(under / max(under.w, 0.00000001));"
		"amount = clamp(p0.x / 100, -1, 1);"
		"steep = c * c * (3 - 2 * c);"
		"flat = 0.5 + (c - 0.5) * 0.5;"
		"c = mix(mix(c, flat, -amount), mix(c, steep, amount), step(0, amount));"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "fade",
		"c = encode(under / max(under.w, 0.00000001));"
		"amount = clamp(p0.x / 100, 0, 1);"
		"c = c * (1 - amount * 0.4) + amount * 0.2;"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "alpha_levels",
		"low = p0.x / 100;"
		"high = max(p1.x / 100, low + 0.0001);"
		"cover = clamp((under.w - low) / (high - low), 0, 1);"
		"scale = pow(cover, 1 / max(p2.x, 0.01)) / max(under.w, 0.00000001);"
		"out = under * scale;" );

	shade_named ( "invert_alpha",
		"cover = mix(under.w, 1 - under.w, clamp(p0.x / 100, 0, 1));"
		"rgb = under * (cover / max(under.w, 0.00000001));"
		"out = vec(rgb.x, rgb.y, rgb.z, cover);" );

	shade_named ( "unmultiply",
		"brightest = max(under.x, max(under.y, under.z));"
		"out = vec(under.x, under.y, under.z, mix(under.w, min(brightest, under.w), clamp(p0.x / 100, 0, 1)));" );

	shade_named ( "spill_suppress",
		"c = encode(under / max(under.w, 0.00000001));"
		"amount = clamp(p1.x / 100, 0, 1);"
		"green_limit = (c.x + c.z) * 0.5;"
		"blue_limit = (c.x + c.y) * 0.5;"
		"green = mix(c.y, green_limit, amount * (1 - step(c.y, green_limit)));"
		"blue = mix(c.z, blue_limit, amount * (1 - step(c.z, blue_limit)));"
		"c = mix(vec(c.x, green, c.z, 0), vec(c.x, c.y, blue, 0), step(0.5, p0.x));"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );
}