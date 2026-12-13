#include "fx/channel_math_shaders/channel_math_shaders.h"
#include "fx/channel_math/channel_math.h"

void fx::layer_table ( const draw::canvas& picture, float id, const context& when, float* extra, base::list < float >& table ) {
	draw::canvas other;
	bool fetched = other_layer ( picture, id, when, other );

	extra [ 0 ] = fetched ? 1.0f : 0.0f;

	if ( fetched )
		table = other.rgba;
}

void fx::first_layer_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	layer_table ( picture, values [ 0 ] [ 0 ], when, extra, table );
}

void fx::second_layer_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	layer_table ( picture, values [ 1 ] [ 0 ], when, extra, table );
}

void fx::channel_math_shaders_add ( ) {
	shade_named ( "arithmetic",
		"c = encode(under / max(under.w, 0.00000001));"
		"op = clamp(floor(p0.x + 0.5), 0, 12);"
		"a = floor(c * 255 + 0.5);"
		"k = floor(clamp(vec(p1.x, p2.x, p3.x, 0), 0, 255) + 0.5);"
		"band = vec(0, 0, 0, 0); bor = band; bxor = band; place = 1; shrink = 1;"
		"repeat bit from 0 to 7 {"
		"ab = fract(floor(a * shrink) * 0.5) * 2; kb = fract(floor(k * shrink) * 0.5) * 2;"
		"band = band + ab * kb * place; bor = bor + max(ab, kb) * place; bxor = bxor + abs(ab - kb) * place;"
		"place = place * 2; shrink = shrink * 0.5; }"
		"r = mix(band, bor, step(0.5, op)); r = mix(r, bxor, step(1.5, op)); r = mix(r, a + k, step(2.5, op));"
		"r = mix(r, a - k, step(3.5, op)); r = mix(r, abs(a - k), step(4.5, op)); r = mix(r, min(a, k), step(5.5, op));"
		"r = mix(r, max(a, k), step(6.5, op)); r = mix(r, a * (1 - step(k + 0.5, a)), step(7.5, op));"
		"r = mix(r, a * step(k - 0.5, a), step(8.5, op)); r = mix(r, 255 * step(k - 0.5, a), step(9.5, op));"
		"r = mix(r, a * k / 255, step(10.5, op)); r = mix(r, 255 - (255 - a) * (255 - k) / 255, step(11.5, op));"
		"r = mix(r - 256 * floor(r * 0.00390625), clamp(r, 0, 255), step(0.5, p4.x));"
		"rgb = decode(r / 255) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "set_channels",
		"lumas = vec(0.2126, 0.7152, 0.0722, 0);"
		"src = item(pos.y * size.x + pos.x);"
		"sc = encode(src / max(src.w, 0.00000001)); sh = to_hsl(sc);"
		"pa = vec(sc.x, sc.y, sc.z, src.w); pb = vec(dot3(sc, lumas), sh.x / 360, sh.z, clamp(sh.y, 0, 1));"
		"w = p1.x; ww = vec(w, w, w, w);"
		"red = dot(pa, step(vec(-0.5, 0.5, 1.5, 2.5), ww) * (1 - step(vec(0.5, 1.5, 2.5, 3.5), ww))) + dot(pb, step(vec(3.5, 4.5, 5.5, 6.5), ww) * (1 - step(vec(4.5, 5.5, 6.5, 7.5), ww))) + step(7.5, w) * (1 - step(8.5, w));"
		"w = p2.x; ww = vec(w, w, w, w);"
		"green = dot(pa, step(vec(-0.5, 0.5, 1.5, 2.5), ww) * (1 - step(vec(0.5, 1.5, 2.5, 3.5), ww))) + dot(pb, step(vec(3.5, 4.5, 5.5, 6.5), ww) * (1 - step(vec(4.5, 5.5, 6.5, 7.5), ww))) + step(7.5, w) * (1 - step(8.5, w));"
		"w = p3.x; ww = vec(w, w, w, w);"
		"blue = dot(pa, step(vec(-0.5, 0.5, 1.5, 2.5), ww) * (1 - step(vec(0.5, 1.5, 2.5, 3.5), ww))) + dot(pb, step(vec(3.5, 4.5, 5.5, 6.5), ww) * (1 - step(vec(4.5, 5.5, 6.5, 7.5), ww))) + step(7.5, w) * (1 - step(8.5, w));"
		"w = p4.x; ww = vec(w, w, w, w);"
		"alpha = clamp(dot(pa, step(vec(-0.5, 0.5, 1.5, 2.5), ww) * (1 - step(vec(0.5, 1.5, 2.5, 3.5), ww))) + dot(pb, step(vec(3.5, 4.5, 5.5, 6.5), ww) * (1 - step(vec(4.5, 5.5, 6.5, 7.5), ww))) + step(7.5, w) * (1 - step(8.5, w)), 0, 1);"
		"rgb = decode(vec(red, green, blue, 0)) * alpha;"
		"out = mix(under, vec(rgb.x, rgb.y, rgb.z, alpha), step(0.5, p8.x));" );
	prepare_named ( "set_channels", first_layer_prepare );

	shade_named ( "set_matte",
		"lumas = vec(0.2126, 0.7152, 0.0722, 0);"
		"src = item(pos.y * size.x + pos.x);"
		"sc = encode(src / max(src.w, 0.00000001)); sh = to_hsl(sc);"
		"pa = vec(sc.x, sc.y, sc.z, src.w); pb = vec(dot3(sc, lumas), sh.x / 360, sh.z, clamp(sh.y, 0, 1));"
		"w = p1.x; ww = vec(w, w, w, w);"
		"m = clamp(dot(pa, step(vec(-0.5, 0.5, 1.5, 2.5), ww) * (1 - step(vec(0.5, 1.5, 2.5, 3.5), ww))) + dot(pb, step(vec(3.5, 4.5, 5.5, 6.5), ww) * (1 - step(vec(4.5, 5.5, 6.5, 7.5), ww))) + step(7.5, w) * (1 - step(8.5, w)), 0, 1);"
		"m = mix(m, 1 - m, step(0.5, p2.x));"
		"alpha = mix(m, under.w * m, step(0.5, p3.x));"
		"rgb = under / max(under.w, 0.00000001) * alpha;"
		"out = mix(under, vec(rgb.x, rgb.y, rgb.z, alpha), step(0.5, p8.x));" );
	prepare_named ( "set_matte", first_layer_prepare );

	shade_named ( "channel_combiner",
		"c = encode(under / max(under.w, 0.00000001)); h = to_hsl(c);"
		"light = dot3(c, vec(0.2126, 0.7152, 0.0722, 0));"
		"high = max(c.x, max(c.y, c.z)); low = min(c.x, min(c.y, c.z));"
		"mode = clamp(floor(p0.x + 0.5), 0, 10);"
		"m0 = vec(h.x / 360, h.z, clamp(h.y, 0, 1), 0);"
		"m1 = from_hsl(vec(c.x * 360, c.z, c.y, 0));"
		"m2 = vec(light, (c.z - light) / 1.8556 + 0.5, (c.x - light) / 1.5748 + 0.5, 0);"
		"r3 = c.x + 1.5748 * (c.z - 0.5); b3 = c.x + 1.8556 * (c.y - 0.5);"
		"m3 = vec(r3, (c.x - 0.2126 * r3 - 0.0722 * b3) / 0.7152, b3, 0);"
		"one = mix(light, h.x / 360, step(4.5, mode)); one = mix(one, h.z, step(5.5, mode)); one = mix(one, clamp(h.y, 0, 1), step(6.5, mode));"
		"one = mix(one, under.w, step(7.5, mode)); one = mix(one, high, step(8.5, mode)); one = mix(one, low, step(9.5, mode));"
		"made = mix(mix(mix(mix(m0, m1, step(0.5, mode)), m2, step(1.5, mode)), m3, step(2.5, mode)), vec(one, one, one, 0), step(3.5, mode));"
		"rgb = decode(clamp(made, 0, 1)) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	shade_named ( "layer_blend",
		"o = item(pos.y * size.x + pos.x);"
		"mode = clamp(floor(p1.x + 0.5), 0, 4); t = clamp(p2.x / 100, 0, 1);"
		"c = encode(under / max(under.w, 0.00000001)); oc = encode(o / max(o.w, 0.00000001));"
		"h = to_hsl(c); oh = to_hsl(oc);"
		"made = from_hsl(vec(oh.x, mix(oh.y, h.y, step(1.5, mode)), h.z, 0));"
		"made = mix(made, min(c, oc), step(2.5, mode)); made = mix(made, max(c, oc), step(3.5, mode));"
		"rgb = decode(mix(c, made, t)) * under.w;"
		"done = mix(mix(under, o, t), vec(rgb.x, rgb.y, rgb.z, under.w), step(0.5, mode));"
		"out = mix(under, done, step(0.5, p8.x));" );
	prepare_named ( "layer_blend", first_layer_prepare );

	shade_named ( "calculations",
		"lumas = vec(0.2126, 0.7152, 0.0722, 0);"
		"o = item(pos.y * size.x + pos.x);"
		"c = encode(under / max(under.w, 0.00000001)); h = to_hsl(c);"
		"pa = vec(c.x, c.y, c.z, under.w); pb = vec(dot3(c, lumas), h.x / 360, h.z, clamp(h.y, 0, 1));"
		"w = p0.x; ww = vec(w, w, w, w);"
		"a = dot(pa, step(vec(-0.5, 0.5, 1.5, 2.5), ww) * (1 - step(vec(0.5, 1.5, 2.5, 3.5), ww))) + dot(pb, step(vec(3.5, 4.5, 5.5, 6.5), ww) * (1 - step(vec(4.5, 5.5, 6.5, 7.5), ww))) + step(7.5, w) * (1 - step(8.5, w));"
		"oc = encode(o / max(o.w, 0.00000001)); oh = to_hsl(oc);"
		"pa = vec(oc.x, oc.y, oc.z, o.w); pb = vec(dot3(oc, lumas), oh.x / 360, oh.z, clamp(oh.y, 0, 1));"
		"w = p2.x; ww = vec(w, w, w, w);"
		"b = dot(pa, step(vec(-0.5, 0.5, 1.5, 2.5), ww) * (1 - step(vec(0.5, 1.5, 2.5, 3.5), ww))) + dot(pb, step(vec(3.5, 4.5, 5.5, 6.5), ww) * (1 - step(vec(4.5, 5.5, 6.5, 7.5), ww))) + step(7.5, w) * (1 - step(8.5, w));"
		"b = mix(b, 1 - b, step(0.5, p5.x));"
		"mode = clamp(floor(p4.x + 0.5), 0, 8);"
		"over = mix(2 * a * b, 1 - 2 * (1 - a) * (1 - b), step(0.5, a));"
		"r = mix(b, a * b, step(0.5, mode)); r = mix(r, 1 - (1 - a) * (1 - b), step(1.5, mode)); r = mix(r, over, step(2.5, mode));"
		"r = mix(r, a + b, step(3.5, mode)); r = mix(r, a - b, step(4.5, mode)); r = mix(r, abs(a - b), step(5.5, mode));"
		"r = mix(r, min(a, b), step(6.5, mode)); r = mix(r, max(a, b), step(7.5, mode));"
		"gray = clamp(mix(a, r, clamp(p3.x / 100, 0, 1)), 0, 1);"
		"alpha = mix(1, under.w, step(0.5, p6.x));"
		"lit = decode(vec(gray, gray, gray, 0)).x * alpha;"
		"out = mix(under, vec(lit, lit, lit, alpha), step(0.5, p8.x));" );
	prepare_named ( "calculations", second_layer_prepare );

	shade_named ( "compound_arithmetic",
		"o = item(pos.y * size.x + pos.x);"
		"c = encode(under / max(under.w, 0.00000001)); oc = encode(o / max(o.w, 0.00000001));"
		"own = vec(c.x, c.y, c.z, under.w); theirs = vec(oc.x, oc.y, oc.z, o.w);"
		"mode = clamp(floor(p1.x + 0.5), 0, 7);"
		"r = mix(theirs, own + theirs, step(0.5, mode)); r = mix(r, own - theirs, step(1.5, mode)); r = mix(r, own * theirs, step(2.5, mode));"
		"r = mix(r, abs(own - theirs), step(3.5, mode)); r = mix(r, min(own, theirs), step(4.5, mode)); r = mix(r, max(own, theirs), step(5.5, mode));"
		"r = mix(r, 1 - (1 - own) * (1 - theirs), step(6.5, mode));"
		"r = mix(clamp(r, 0, 1), own, clamp(p3.x / 100, 0, 1));"
		"ch = clamp(floor(p2.x + 0.5), 0, 2); color = 1 - step(1.5, ch);"
		"made = mix(own, r, vec(color, color, color, step(0.5, ch)));"
		"rgb = decode(made) * made.w;"
		"out = mix(under, vec(rgb.x, rgb.y, rgb.z, made.w), step(0.5, p8.x));" );
	prepare_named ( "compound_arithmetic", first_layer_prepare );

	shade_named ( "remove_color_matting",
		"s = under / max(under.w, 0.00000001);"
		"n = clamp(s - decode(p0) * (1 - under.w), 0, under.w);"
		"out = vec(n.x, n.y, n.z, under.w);" );
}