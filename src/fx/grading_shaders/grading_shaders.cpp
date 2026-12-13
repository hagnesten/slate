#include "fx/grading_shaders/grading_shaders.h"
#include "fx/grading/grading.h"
#include "fx/table_shaders/table_shaders.h"

void fx::auto_color_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	float low [ 3 ];
	float range [ 3 ];
	bool ready = channel_bounds ( picture, values [ 0 ] [ 0 ], values [ 1 ] [ 0 ], low, range );

	for ( int32_t c = 0; c < 3; c++ ) {
		extra [ c ] = low [ c ];
		extra [ 4 + c ] = range [ c ];
	}

	extra [ 8 ] = ready ? 1.0f : 0.0f;
}

void fx::grading_shaders_add ( ) {
	shade_named ( "change_color",
		"c = encode(under / max(under.w, 0.00000001));"
		"h = to_hsl(c); aim = to_hsl(p3);"
		"gap = abs(h.x - aim.x); gap = gap - 360 * floor(gap / 360); gap = min(gap, 360 - gap);"
		"w = clamp(1 - (gap / 180 - p4.x / 100) / max(p5.x / 100, 0.0001), 0, 1) * min(h.y * 10, 1);"
		"c = from_hsl(vec(h.x + p0.x * w, clamp(h.y * (1 + p2.x / 100 * w), 0, 1), clamp(h.z + p1.x / 200 * w, 0, 1), 0));"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "change_to_color",
		"c = encode(under / max(under.w, 0.00000001));"
		"from = to_hsl(p0); to = to_hsl(p1);"
		"turn = to.x - from.x; turn = turn - 360 * floor((turn + 180) / 360);"
		"h = to_hsl(c);"
		"gap = abs(h.x - from.x); gap = gap - 360 * floor(gap / 360); gap = min(gap, 360 - gap);"
		"w = clamp(1 - (gap / 180 - p2.x / 100) / max(p3.x / 100, 0.0001), 0, 1) * min(h.y * 10, 1);"
		"s = mix(h.y, clamp(h.y + (to.y - from.y) * w, 0, 1), step(0.5, p4.x));"
		"l = mix(h.z, clamp(h.z + (to.z - from.z) * w, 0, 1), step(1.5, p4.x));"
		"c = from_hsl(vec(h.x + turn * w, s, l, 0));"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "color_balance_hls",
		"c = encode(under / max(under.w, 0.00000001));"
		"h = to_hsl(c);"
		"c = from_hsl(vec(h.x + p0.x, clamp(h.y * (1 + p2.x / 100), 0, 1), clamp(h.z + p1.x / 200, 0, 1), 0));"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "colorama",
		"c = encode(under / max(under.w, 0.00000001));"
		"t = fract(dot3(c, vec(0.2126, 0.7152, 0.0722, 0)) * p0.x + p1.x / 360);"
		"pal = clamp(floor(p3.x + 0.5), 0, 3);"
		"wheel = from_hsl(vec(t * 360, 1, 0.5, 0));"
		"fire = clamp(vec(t * 3, t * 3 - 1, t * 3 - 2, 0), 0, 1);"
		"ice = clamp(vec(t * 3 - 2, t * 3 - 1, t * 3, 0), 0, 1);"
		"made = mix(mix(mix(wheel, fire, step(0.5, pal)), ice, step(1.5, pal)), vec(t, t, t, 0), step(2.5, pal));"
		"c = mix(c, made, clamp(p2.x / 100, 0, 1));"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "selective_color",
		"c = encode(under / max(under.w, 0.00000001));"
		"fam = clamp(floor(p0.x + 0.5), 0, 8);"
		"black = p4.x / 100;"
		"shift = vec(p1.x / 100 + black, p2.x / 100 + black, p3.x / 100 + black, 0);"
		"h = to_hsl(c);"
		"chroma = max(c.x, max(c.y, c.z)) - min(c.x, min(c.y, c.z));"
		"light = dot3(c, vec(0.2126, 0.7152, 0.0722, 0));"
		"gap = abs(h.x - fam * 60); gap = gap - 360 * floor(gap / 360); gap = min(gap, 360 - gap);"
		"hues = clamp(1 - gap / 60, 0, 1) * chroma;"
		"whites = clamp((light - 0.5) * 2, 0, 1);"
		"neutrals = (1 - chroma) * (1 - abs(2 * light - 1));"
		"blacks = clamp((0.5 - light) * 2, 0, 1);"
		"w = mix(mix(mix(hues, whites, step(5.5, fam)), neutrals, step(6.5, fam)), blacks, step(7.5, fam));"
		"c = clamp(c - shift * w, 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "broadcast_colors",
		"c = encode(under / max(under.w, 0.00000001));"
		"luma = dot3(c, vec(0.299, 0.587, 0.114, 0));"
		"ip = dot3(c, vec(0.596, -0.274, -0.322, 0));"
		"qd = dot3(c, vec(0.211, -0.523, 0.312, 0));"
		"chroma = sqrt(ip * ip + qd * qd);"
		"limit = p1.x / 100;"
		"over = luma + chroma - limit;"
		"dark = clamp(c - over, 0, 1);"
		"scale = clamp((limit - luma) / max(chroma, 0.000001), 0, 1);"
		"ip = ip * scale; qd = qd * scale;"
		"cut = clamp(vec(luma + 0.956 * ip + 0.621 * qd, luma - 0.272 * ip - 0.647 * qd, luma - 1.106 * ip + 1.703 * qd, 0), 0, 1);"
		"c = mix(c, mix(cut, dark, step(0.5, p0.x)), step(0.0000001, over));"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "video_limiter",
		"c = encode(under / max(under.w, 0.00000001));"
		"luma = dot3(c, vec(0.2126, 0.7152, 0.0722, 0));"
		"blue = (c.z - luma) / 1.8556;"
		"red = (c.x - luma) / 1.5748;"
		"kept = clamp(luma, p0.x / 100, p1.x / 100);"
		"chroma = sqrt(blue * blue + red * red);"
		"scale = min(1, p2.x / 200 / max(chroma, 0.000000001));"
		"blue = blue * scale; red = red * scale;"
		"r = kept + 1.5748 * red; b = kept + 1.8556 * blue;"
		"g = (kept - 0.2126 * r - 0.0722 * b) / 0.7152;"
		"change = max(step(0.0000001, abs(kept - luma)), step(0.0000001, 1 - scale));"
		"c = mix(c, clamp(vec(r, g, b, 0), 0, 1), change);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "color_offset",
		"c = encode(under / max(under.w, 0.00000001));"
		"moved = c + vec(p0.x, p1.x, p2.x, 0) / 360;"
		"way = clamp(floor(p3.x + 0.5), 0, 2);"
		"half = fract(moved * 0.5);"
		"c = mix(mix(fract(moved), clamp(moved, 0, 1), step(0.5, way)), 1 - abs(2 * half - 1), step(1.5, way));"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "kernel",
		"sum = fetch_edge(in0, -1, -1) * p0.x + fetch_edge(in0, 0, -1) * p0.y + fetch_edge(in0, 1, -1) * p0.z;"
		"sum = sum + fetch_edge(in0, -1, 0) * p1.x + fetch_edge(in0, 0, 0) * p1.y + fetch_edge(in0, 1, 0) * p1.z;"
		"sum = sum + fetch_edge(in0, -1, 1) * p2.x + fetch_edge(in0, 0, 1) * p2.y + fetch_edge(in0, 1, 1) * p2.z;"
		"divide = mix(p3.x, 1, step(abs(p3.x), 0.0001));"
		"rgb = clamp(sum / divide + p4.x / 100 * under.w, 0, under.w);"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "color_neutralizer",
		"c = encode(under / max(under.w, 0.00000001));"
		"lumas = vec(0.2126, 0.7152, 0.0722, 0);"
		"fix_dark = dot3(p0, lumas) - p0;"
		"fix_mid = dot3(p1, lumas) - p1;"
		"fix_bright = dot3(p2, lumas) - p2;"
		"light = dot3(c, lumas);"
		"shadow = (1 - light) * (1 - light);"
		"bright = light * light;"
		"middle = max(1 - shadow - bright, 0);"
		"c = clamp(c + p3.x / 100 * (shadow * fix_dark + middle * fix_mid + bright * fix_bright), 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "arbitrary_map",
		"c = encode(under / max(under.w, 0.00000001));"
		"turn = 6.28318530;"
		"a = 3.14159265 * c * p0.x + p1.x * 3.14159265 / 180;"
		"a = a - floor(a / turn) * turn;"
		"curve = vec(0.5 - 0.5 * cos(a.x), 0.5 - 0.5 * cos(a.y), 0.5 - 0.5 * cos(a.z), 0);"
		"ch = clamp(floor(p3.x + 0.5), 0, 3);"
		"all = 1 - step(0.5, ch);"
		"mask = vec(max(all, step(0.5, ch) * (1 - step(1.5, ch))), max(all, step(1.5, ch) * (1 - step(2.5, ch))), max(all, step(2.5, ch)), 0);"
		"c = mix(c, mix(c, curve, clamp(p2.x / 100, 0, 1)), mask);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "basic_correction",
		"c = encode(under / max(under.w, 0.00000001));"
		"lumas = vec(0.2126, 0.7152, 0.0722, 0);"
		"gain = exp2(p2.x);"
		"warm = p0.x * 0.003; green = p1.x * 0.003;"
		"scale = vec(gain * (1 + warm), gain * (1 - green), gain * (1 - warm), 0);"
		"c = clamp((encode(decode(c) * scale) - 0.5) * (1 + p3.x / 100) + 0.5, 0, 1);"
		"light = dot3(c, lumas);"
		"t = clamp((light - 0.5) / 0.5, 0, 1); bright = t * t * (3 - 2 * t);"
		"t = clamp(light / 0.5, 0, 1); dark = 1 - t * t * (3 - 2 * t);"
		"c = clamp(c + p4.x / 200 * bright + p5.x / 200 * dark, 0, 1);"
		"light = dot3(c, lumas);"
		"c = clamp(light + (c - light) * (p6.x / 100), 0, 1);"
		"push = 1 + p7.x / 100 * (1 - (max(c.x, max(c.y, c.z)) - min(c.x, min(c.y, c.z))));"
		"light = dot3(c, lumas);"
		"c = clamp(light + (c - light) * push, 0, 1);"
		"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "auto_color",
		"c = encode(under / max(under.w, 0.00000001));"
		"c = mix(c, clamp((c - p8) / max(p9, 0.00000001), 0, 1), clamp(p2.x / 100, 0, 1));"
		"rgb = decode(c) * under.w;"
		"out = mix(under, vec(rgb.x, rgb.y, rgb.z, under.w), step(0.5, p10.x));" );
	prepare_named ( "auto_color", auto_color_prepare );

	shade_named ( "auto_contrast", auto_levels_shade );
	prepare_named ( "auto_contrast", auto_levels_prepare );
}