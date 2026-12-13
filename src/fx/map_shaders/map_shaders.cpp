#include "fx/map_shaders/map_shaders.h"

void fx::layer_displace_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	int32_t source = static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f );
	bool still = values [ 1 ] [ 0 ] == 0.0f && values [ 2 ] [ 0 ] == 0.0f;
	draw::canvas map;
	bool fetched = !still && source > 0 && when.fetch_layer && when.fetch_layer ( when.from, source, when.time, map ) && map.width == picture.width && map.height == picture.height;

	extra [ 0 ] = still || ( source > 0 && !fetched ) ? 1.0f : 0.0f;
	extra [ 1 ] = fetched ? 1.0f : 0.0f;

	if ( fetched )
		table = map.rgba;
}

void fx::environment_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	int32_t source = static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f );
	draw::canvas world;
	bool fetched = values [ 1 ] [ 0 ] > 0.0f && source >= 1 && when.fetch_layer && when.fetch_layer ( when.from, source, when.time, world ) && world.width >= 2 && world.height >= 2;

	extra [ 0 ] = fetched ? 1.0f : 0.0f;
	extra [ 1 ] = fetched ? static_cast < float > ( world.width ) : 1.0f;
	extra [ 2 ] = fetched ? static_cast < float > ( world.height ) : 1.0f;

	if ( fetched )
		table = world.rgba;
}

void fx::map_shaders_add ( ) {
	shade_named ( "environment",
		"weights = vec(0.2126, 0.7152, 0.0722, 0);"
		"r = fetch_edge(in1, 1, 0); l = fetch_edge(in1, -1, 0); d = fetch_edge(in1, 0, 1); t = fetch_edge(in1, 0, -1);"
		"lr = encode(vec(clamp(dot3(encode(clamp(r / max(r.w, 0.00000001), 0, 1)), weights), 0, 1), 0, 0, 0)).x * r.w;"
		"ll = encode(vec(clamp(dot3(encode(clamp(l / max(l.w, 0.00000001), 0, 1)), weights), 0, 1), 0, 0, 0)).x * l.w;"
		"ld = encode(vec(clamp(dot3(encode(clamp(d / max(d.w, 0.00000001), 0, 1)), weights), 0, 1), 0, 0, 0)).x * d.w;"
		"lt = encode(vec(clamp(dot3(encode(clamp(t / max(t.w, 0.00000001), 0, 1)), weights), 0, 1), 0, 0, 0)).x * t.w;"
		"gx = (lr - ll) * p2.x; gy = (ld - lt) * p2.x;"
		"nx = (pos.x + 0.5) / size.x * 2 - 1 - gx; ny = (pos.y + 0.5) / size.y * 2 - 1 - gy; nz = 0.5;"
		"span = sqrt(nx * nx + ny * ny + nz * nz);"
		"around = angle(vec(nx / span, nz / span, 0, 0)) / 6.2831853 + 0.5 + p3.x / 360;"
		"around = around - floor(around);"
		"up = clamp(0.5 + ny / span * 0.5, 0, 1);"
		"wide = p8.y; tall = p8.z;"
		"fx = around * wide - 0.5; fy = up * tall - 0.5;"
		"left = floor(fx); top = floor(fy); tx = fx - left; ty = fy - top;"
		"v00 = step(0, left) * step(0, top) * (1 - step(wide, left)) * (1 - step(tall, top)) * step(0.0000001, (1 - tx) * (1 - ty));"
		"v10 = step(0, left + 1) * step(0, top) * (1 - step(wide, left + 1)) * (1 - step(tall, top)) * step(0.0000001, tx * (1 - ty));"
		"v01 = step(0, left) * step(0, top + 1) * (1 - step(wide, left)) * (1 - step(tall, top + 1)) * step(0.0000001, (1 - tx) * ty);"
		"v11 = step(0, left + 1) * step(0, top + 1) * (1 - step(wide, left + 1)) * (1 - step(tall, top + 1)) * step(0.0000001, tx * ty);"
		"seen = item((top * wide + left) * v00) * (1 - tx) * (1 - ty) * v00 + item((top * wide + left + 1) * v10) * tx * (1 - ty) * v10"
		" + item(((top + 1) * wide + left) * v01) * (1 - tx) * ty * v01 + item(((top + 1) * wide + left + 1) * v11) * tx * ty * v11;"
		"strength = clamp(p1.x / 100, 0, 1);"
		"mixed = mix(under, seen * under.w, strength * seen.w);"
		"use = step(0.5, p8.x) * step(0.0000001, under.w);"
		"out = mix(under, vec(mixed.x, mixed.y, mixed.z, under.w), use);" );
	prepare_named ( "environment", environment_prepare );

	shade_named ( "layer_displace",
		"own = step(0.5, p8.y);"
		"guide = mix(under, item((pos.y * size.x + pos.x) * own), own);"
		"seen = step(0.0000001, guide.w);"
		"c = encode(clamp(guide / max(guide.w, 0.00000001), 0, 1));"
		"light = clamp(dot3(c, vec(0.2126, 0.7152, 0.0722, 0)), 0, 1);"
		"lift = (encode(vec(light, light, light, 0)).x - 0.5) * 2 * guide.w * seen;"
		"sx = pos.x + 0.5 + lift * p1.x; sy = pos.y + 0.5 + lift * p2.x;"
		"wrap = step(0.5, p3.x);"
		"sx = mix(sx, sx - floor(sx / size.x) * size.x, wrap);"
		"sy = mix(sy, sy - floor(sy / size.y) * size.y, wrap);"
		"out = mix(sample(vec(sx, sy, 0, 0)), under, step(0.5, p8.x));" );
	prepare_named ( "layer_displace", layer_displace_prepare );

	shade_named ( "mesh_warp",
		"u = (pos.x + 0.5) / size.x; v = (pos.y + 0.5) / size.y;"
		"a0 = (1 - u) * (1 - 2 * u); a1 = 4 * u * (1 - u); a2 = u * (2 * u - 1);"
		"b0 = (1 - v) * (1 - 2 * v); b1 = 4 * v * (1 - v); b2 = v * (2 * v - 1);"
		"mid = (p1 + p5 + p7 + p3) * 0.5 - (p0 + p2 + p6 + p4) * 0.25;"
		"shift = (p0 * a0 + p1 * a1 + p2 * a2) * b0 + (p7 * a0 + mid * a1 + p3 * a2) * b1 + (p6 * a0 + p5 * a1 + p4 * a2) * b2;"
		"total = abs(p0) + abs(p1) + abs(p2) + abs(p3) + abs(p4) + abs(p5) + abs(p6) + abs(p7);"
		"moved = step(0.0000001, total.x + total.y);"
		"out = mix(under, sample(vec(pos.x + 0.5 - shift.x, pos.y + 0.5 - shift.y, 0, 0)), moved);" );
}