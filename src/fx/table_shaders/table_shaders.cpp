#include "fx/table_shaders/table_shaders.h"
#include "fx/looks/looks.h"
#include "fx/grades/grades.h"
#include "fx/point_curves/point_curves.h"
#include "base/math/math.h"

const char* const fx::lut_shade =
	"c = encode(under / max(under.w, 0.00000001));"
	"n = max(p8.x, 2);"
	"span = p10 - p9;"
	"flat = step(abs(span), 0);"
	"place = clamp((c - p9) / mix(span, 1, flat) * (1 - flat), 0, 1) * (n - 1);"
	"low = min(floor(place), n - 2);"
	"t = place - low;"
	"base = (low.z * n + low.y) * n + low.x;"
	"c000 = item(base); c100 = item(base + 1); c010 = item(base + n); c110 = item(base + n + 1);"
	"c001 = item(base + n * n); c101 = item(base + n * n + 1); c011 = item(base + n * n + n); c111 = item(base + n * n + n + 1);"
	"near = mix(mix(c000, c100, t.x), mix(c010, c110, t.x), t.y);"
	"far = mix(mix(c001, c101, t.x), mix(c011, c111, t.x), t.y);"
	"graded = mix(near, far, t.z);"
	"c = clamp(mix(c, graded, clamp(p1.x / 100, 0, 1)), 0, 1);"
	"rgb = decode(c) * under.w;"
	"out = mix(under, vec(rgb.x, rgb.y, rgb.z, under.w), step(0.5, p8.y));";

const char* const fx::curves_shade =
	"c = encode(under / max(under.w, 0.00000001));"
	"ch = floor(p5.x + 0.5);"
	"place = clamp(c, 0, 1) * 4;"
	"at = min(floor(place), 3);"
	"t = place - at;"
	"k = max(at - 1, 0); before = mix(mix(mix(mix(p0.x, p1.x, step(0.5, k)), p2.x, step(1.5, k)), p3.x, step(2.5, k)), p4.x, step(3.5, k)) / 100;"
	"k = min(at + 2, 4); after = mix(mix(mix(mix(p0.x, p1.x, step(0.5, k)), p2.x, step(1.5, k)), p3.x, step(2.5, k)), p4.x, step(3.5, k)) / 100;"
	"k = at; from = mix(mix(mix(mix(p0.x, p1.x, step(0.5, k)), p2.x, step(1.5, k)), p3.x, step(2.5, k)), p4.x, step(3.5, k)) / 100;"
	"k = at + 1; to = mix(mix(mix(mix(p0.x, p1.x, step(0.5, k)), p2.x, step(1.5, k)), p3.x, step(2.5, k)), p4.x, step(3.5, k)) / 100;"
	"lean_from = (to - before) * 0.5; lean_to = (after - from) * 0.5;"
	"t2 = t * t; t3 = t2 * t;"
	"curved = clamp((2 * t3 - 3 * t2 + 1) * from + (t3 - 2 * t2 + t) * lean_from + (-2 * t3 + 3 * t2) * to + (t3 - t2) * lean_to, 0, 1);"
	"all = 1 - step(0.5, ch);"
	"mask = vec(max(all, step(0.5, ch) * (1 - step(1.5, ch))), max(all, step(1.5, ch) * (1 - step(2.5, ch))), max(all, step(2.5, ch) * (1 - step(3.5, ch))), 0);"
	"c = mix(c, curved, mask);"
	"rgb = decode(c) * under.w; out = vec(rgb.x, rgb.y, rgb.z, under.w);";

void fx::lut_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	const media::lut* given = looks_source ? looks_source ( static_cast < uint64_t > ( values [ 0 ] [ 0 ] + 0.5f ) ) : nullptr;
	media::lut baked;
	const media::lut* found = given;

	extra [ 1 ] = 0.0f;

	if ( !given || !media::lut_ready ( *given ) )
		return;

	if ( given->line >= 2 ) {
		media::lut_bake ( *given, media::lut_bake_size, baked );
		found = &baked;
	}

	extra [ 0 ] = static_cast < float > ( found->size );
	extra [ 1 ] = 1.0f;

	for ( int32_t c = 0; c < 3; c++ ) {
		extra [ 4 + c ] = found->low [ c ];
		extra [ 8 + c ] = found->high [ c ];
	}

	for ( int32_t i = 0; i < found->size * found->size * found->size; i++ ) {
		table.push ( found->rgb [ i * 3 ] );
		table.push ( found->rgb [ i * 3 + 1 ] );
		table.push ( found->rgb [ i * 3 + 2 ] );
		table.push ( 0.0f );
	}
}

const char* const fx::auto_levels_shade =
	"c = encode(under / max(under.w, 0.00000001));"
	"c = clamp((c - p8.x) / max(p8.y, 0.00000001), 0, 1);"
	"rgb = decode(c) * under.w;"
	"out = mix(under, vec(rgb.x, rgb.y, rgb.z, under.w), step(0.5, p8.z));";

void fx::auto_levels_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	int32_t counts [ 256 ];
	int32_t total = tones_count ( picture, counts );
	int32_t skip = static_cast < int32_t > ( static_cast < float > ( total ) * base::clamp ( values [ 0 ] [ 0 ], 0.0f, 25.0f ) / 100.0f );
	int32_t low = 0;
	int32_t high = 255;

	for ( int32_t seen = 0; low < 255 && seen + counts [ low ] <= skip; low++ )
		seen += counts [ low ];

	for ( int32_t seen = 0; high > low && seen + counts [ high ] <= skip; high-- )
		seen += counts [ high ];

	extra [ 0 ] = static_cast < float > ( low ) / 255.0f;
	extra [ 1 ] = static_cast < float > ( high - low ) / 255.0f;
	extra [ 2 ] = total >= 1 && high > low ? 1.0f : 0.0f;
}

void fx::equalize_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	int32_t counts [ 256 ];
	int32_t total = tones_count ( picture, counts );
	int32_t seen = 0;

	extra [ 0 ] = total >= 1 ? 1.0f : 0.0f;

	for ( int32_t i = 0; i < 256; i++ ) {
		seen += counts [ i ];
		table.push ( total >= 1 ? static_cast < float > ( seen ) / static_cast < float > ( total ) : 0.0f );
		table.push ( 0.0f );
		table.push ( 0.0f );
		table.push ( 0.0f );
	}
}

const char* const fx::point_curves_shade =
	"c = encode(under / max(under.w, 0.00000001));"
	"px = clamp(c.x, 0, 1) * 256; lx = min(floor(px), 255); mx = mix(item(lx).x, item(lx + 1).x, px - lx);"
	"py = clamp(c.y, 0, 1) * 256; ly = min(floor(py), 255); my = mix(item(ly).x, item(ly + 1).x, py - ly);"
	"pz = clamp(c.z, 0, 1) * 256; lz = min(floor(pz), 255); mz = mix(item(lz).x, item(lz + 1).x, pz - lz);"
	"qx = clamp(mx, 0, 1) * 256; kx = min(floor(qx), 255); rx = mix(item(kx).y, item(kx + 1).y, qx - kx);"
	"qy = clamp(my, 0, 1) * 256; ky = min(floor(qy), 255); gy = mix(item(ky).z, item(ky + 1).z, qy - ky);"
	"qz = clamp(mz, 0, 1) * 256; kz = min(floor(qz), 255); bz = mix(item(kz).w, item(kz + 1).w, qz - kz);"
	"rgb = decode(vec(rx, gy, bz, 0)) * under.w;"
	"out = vec(rgb.x, rgb.y, rgb.z, under.w);";

void fx::point_curves_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	float tables [ 4 ] [ curve_steps + 1 ];

	for ( int32_t channel = 0; channel < 4; channel++ ) {
		float pairs [ curve_points * 2 ];

		for ( int32_t k = 0; k < 4; k++ ) {
			pairs [ k ] = values [ channel * 2 ] [ k ];
			pairs [ 4 + k ] = values [ channel * 2 + 1 ] [ k ];
		}

		curve_table ( pairs, tables [ channel ] );
	}

	for ( int32_t step = 0; step <= curve_steps; step++ )
		for ( int32_t channel = 0; channel < 4; channel++ )
			table.push ( tables [ channel ] [ step ] );
}

void fx::table_shaders_add ( ) {
	shade_named ( "point_curves", point_curves_shade );
	prepare_named ( "point_curves", point_curves_prepare );
	shade_named ( "lut", lut_shade );
	prepare_named ( "lut", lut_prepare );
	shade_named ( "curves", curves_shade );

	shade_named ( "auto_levels", auto_levels_shade );
	prepare_named ( "auto_levels", auto_levels_prepare );

	shade_named ( "equalize",
		"c = encode(under / max(under.w, 0.00000001));"
		"light = dot3(c, vec(0.2126, 0.7152, 0.0722, 0));"
		"index = clamp(floor(light * 255 + 0.5), 0, 255);"
		"change = (item(index).x - light) * clamp(p0.x / 100, 0, 1);"
		"c = clamp(c + change, 0, 1);"
		"rgb = decode(c) * under.w;"
		"out = mix(under, vec(rgb.x, rgb.y, rgb.z, under.w), step(0.5, p8.x));" );
	prepare_named ( "equalize", equalize_prepare );
}