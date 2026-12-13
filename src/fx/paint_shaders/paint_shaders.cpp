#include "fx/paint_shaders/paint_shaders.h"
#include "base/math/math.h"

const char* const fx::brush_strokes_shade =
	"patch = max(p3.x, 2); nx = pos.x / patch; ny = pos.y / patch;"
	"nl = floor(nx); nt = floor(ny);"
	"na = nx - nl; nd = ny - nt;"
	"nex = na * na * na * (na * (na * 6 - 15) + 10);"
	"ney = nd * nd * nd * (nd * (nd * 6 - 15) + 10);"
	"g = floor(hash(vec(nl, nt, 3, p8.x)) * 8) * 0.78539816; c0 = cos(g) * na + sin(g) * nd;"
	"g = floor(hash(vec(nl + 1, nt, 3, p8.x)) * 8) * 0.78539816; c1 = cos(g) * (na - 1) + sin(g) * nd;"
	"g = floor(hash(vec(nl, nt + 1, 3, p8.x)) * 8) * 0.78539816; c2 = cos(g) * na + sin(g) * (nd - 1);"
	"g = floor(hash(vec(nl + 1, nt + 1, 3, p8.x)) * 8) * 0.78539816; c3 = cos(g) * (na - 1) + sin(g) * (nd - 1);"
	"found = clamp(0.5 + mix(mix(c0, c1, nex), mix(c2, c3, nex), ney) * 0.7071, 0, 1);"
	"turn = p0.x * 3.14159265 / 180 + (found - 0.5) * 2 * 3.14159265 * (p2.x / 100);"
	"ax = cos(turn); ay = 0 - sin(turn);"
	"length = max(p1.x, 1);"
	"steps = clamp(floor(length), 2, 48);"
	"sum = 0;"
	"repeat s from 0 to steps - 1 {"
	"  along = (s / (steps - 1) - 0.5) * length;"
	"  sum = sum + sample(vec(pos.x + 0.5 + ax * along, pos.y + 0.5 + ay * along, 0, 0));"
	"}"
	"out = sum / steps;";

const char* const fx::compound_blur_shade =
	"r = p8.x; n = p8.y; index = pos.y * size.x + pos.x;"
	"sum = 0;"
	"repeat k from -r to r {"
	"  x = pos.x + k; inside = step(0, x) * (1 - step(size.x, x));"
	"  sum = sum + item(index + k * inside) * inside;"
	"}"
	"out = sum / (r * 2 + 1);"
	"---"
	"r = p8.x; sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = p8.x; sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = p8.x; sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = p8.x; sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = p8.x; sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"map = item(p8.y + pos.y * size.x + pos.x);"
	"c = encode(clamp(map / max(map.w, 0.00000001), 0, 1));"
	"light = clamp(dot3(c, vec(0.2126, 0.7152, 0.0722, 0)), 0, 1);"
	"amount = encode(vec(light, light, light, 0)).x * map.w * step(0.0000001, map.w);"
	"amount = mix(amount, 1 - amount, step(0.5, p2.x));"
	"stage = amount * 4;"
	"low = clamp(floor(stage), 0, 3);"
	"t = stage - low;"
	"weight = (1 - step(0.5, abs(p8.z - low))) * (1 - t) + (1 - step(0.5, abs(p8.z - low - 1))) * t;"
	"out = in1 * (1 - p8.w) + under * weight;";

void fx::brush_strokes_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	extra [ 0 ] = static_cast < float > ( static_cast < uint32_t > ( values [ 4 ] [ 0 ] ) );
}

bool fx::compound_blur_rounds ( const draw::canvas& picture, const draw::canvas& now, const float values [ param_room ] [ 4 ], const context& when, int32_t round, float* extra, base::list < float >& table ) {
	int32_t source = static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f );
	float most = values [ 1 ] [ 0 ];
	draw::canvas map;

	if ( round > 4 || most < 0.25f || source < 1 || !when.fetch_layer || !when.fetch_layer ( when.from, source, when.time, map ) || map.width != picture.width || map.height != picture.height )
		return false;

	float radius = most * static_cast < float > ( round ) / 4.0f;
	int32_t reach = round == 0 ? 0 : static_cast < int32_t > ( radius * 0.6f + 0.5f );

	extra [ 0 ] = static_cast < float > ( base::most ( reach, 0 ) );
	extra [ 1 ] = static_cast < float > ( picture.width * picture.height );
	extra [ 2 ] = static_cast < float > ( round );
	extra [ 3 ] = round == 0 ? 1.0f : 0.0f;
	table = picture.rgba;

	for ( int32_t i = 0; i < map.rgba.count ( ); i++ )
		table.push ( map.rgba [ i ] );

	return true;
}

void fx::paint_shaders_add ( ) {
	shade_named ( "brush_strokes", brush_strokes_shade );
	prepare_named ( "brush_strokes", brush_strokes_prepare );
	shade_named ( "compound_blur", compound_blur_shade );
	rounds_named ( "compound_blur", compound_blur_rounds );
}