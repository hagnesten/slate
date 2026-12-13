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

void fx::map_shaders_add ( ) {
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
}