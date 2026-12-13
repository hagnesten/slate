#include "fx/matte_shaders/matte_shaders.h"
#include "fx/joins/joins.h"
#include "fx/maps/maps.h"
#include "base/math/math.h"

const char* const fx::join_shade =
	"kind = clamp(floor(p0.x + 0.5), 0, 11);"
	"own = step(0.5, p8.x); progress = p8.y; eased = p8.z; shift_x = p8.w; shift_y = p9.x;"
	"soft = max(p4.x, 0.5); wide = size.x; tall = size.y; x = pos.x; y = pos.y;"
	"a = item((y * wide + x) * own) * own; b = under;"
	"r0 = mix(a, b, progress);"
	"shade = 1 - step(0.5, abs(kind - 2)); plain = vec(shade, shade, shade, 1);"
	"r1 = mix(mix(a, plain, progress * 2), mix(plain, b, progress * 2 - 1), step(0.5, progress));"
	"across = 1 - step(4.5, kind);"
	"stepv = mix(shift_y, shift_x, across); span = mix(tall, wide, across); along = mix(y, x, across);"
	"forward = (1 - step(0.5, abs(kind - 3))) + (1 - step(0.5, abs(kind - 5)));"
	"moved = mix(along - stepv, along + stepv, forward);"
	"old = step(0, moved) * (1 - step(span, moved));"
	"fresh = mix(moved + span, moved - span, forward);"
	"ox = mix(x, moved, across); oy = mix(moved, y, across);"
	"ov = old * own * step(0, ox) * step(0, oy) * (1 - step(wide, ox)) * (1 - step(tall, oy));"
	"from_old = item((oy * wide + ox) * ov) * ov;"
	"from_new = fetch(in0, mix(x, fresh, across) - x, mix(fresh, y, across) - y);"
	"r3 = mix(from_new, from_old, old);"
	"gap = wide - shift_x;"
	"r7 = mix(a, fetch(in0, 0 - gap, 0), step(gap, x));"
	"edge = eased * (wide + soft * 2) - soft;"
	"r8 = mix(a, b, clamp((edge - x) / soft + 0.5, 0, 1));"
	"mx = wide * 0.5; my = tall * 0.5; reach = sqrt(mx * mx + my * my);"
	"dx = x + 0.5 - mx; dy = y + 0.5 - my;"
	"r9 = mix(a, b, clamp((eased * (reach + soft) - sqrt(dx * dx + dy * dy)) / soft + 0.5, 0, 1));"
	"grow = 1 + eased * 0.5; arrive = 0.6 + eased * 0.4;"
	"fx = mx + dx / grow - 0.5 - 0.5; fy = my + dy / grow - 0.5 - 0.5;"
	"left = floor(fx); top = floor(fy); tx = fx - left; ty = fy - top;"
	"v00 = own * step(0, left) * step(0, top) * (1 - step(wide, left)) * (1 - step(tall, top)) * step(0.0000001, (1 - tx) * (1 - ty));"
	"v10 = own * step(0, left + 1) * step(0, top) * (1 - step(wide, left + 1)) * (1 - step(tall, top)) * step(0.0000001, tx * (1 - ty));"
	"v01 = own * step(0, left) * step(0, top + 1) * (1 - step(wide, left)) * (1 - step(tall, top + 1)) * step(0.0000001, (1 - tx) * ty);"
	"v11 = own * step(0, left + 1) * step(0, top + 1) * (1 - step(wide, left + 1)) * (1 - step(tall, top + 1)) * step(0.0000001, tx * ty);"
	"far = item((top * wide + left) * v00) * (1 - tx) * (1 - ty) * v00 + item((top * wide + left + 1) * v10) * tx * (1 - ty) * v10"
	" + item(((top + 1) * wide + left) * v01) * (1 - tx) * ty * v01 + item(((top + 1) * wide + left + 1) * v11) * tx * ty * v11;"
	"near = sample(vec(mx + dx / arrive - 0.5, my + dy / arrive - 0.5, 0, 0));"
	"r10 = mix(far, near, progress);"
	"shown = dot3(a, vec(0.2126, 0.7152, 0.0722, 0)) / max(a.w, 0.00000001) * step(0.0000001, a.w);"
	"band = max(soft / 100, 0.01);"
	"r11 = mix(a, b, clamp((progress * (1 + band) - band * 0.5 - shown) / band + 0.5, 0, 1));"
	"e0 = 1 - step(0.5, kind); e1 = (1 - step(0.5, abs(kind - 1))) + (1 - step(0.5, abs(kind - 2)));"
	"e3 = step(2.5, kind) * (1 - step(6.5, kind)); e7 = 1 - step(0.5, abs(kind - 7)); e8 = 1 - step(0.5, abs(kind - 8));"
	"e9 = 1 - step(0.5, abs(kind - 9)); e10 = 1 - step(0.5, abs(kind - 10)); e11 = step(10.5, kind);"
	"out = r0 * e0 + r1 * e1 + r3 * e3 + r7 * e7 + r8 * e8 + r9 * e9 + r10 * e10 + r11 * e11;";

const char* const fx::refine_matte_shade =
	"stage = p8.x; r = p8.y; n = p8.z;"
	"sum = 0;"
	"repeat k from -r to r {"
	"  x = pos.x + k; inside = step(0, x) * (1 - step(size.x, x));"
	"  i = (pos.y * size.x + x) * inside;"
	"  p = item(i);"
	"  kin = 1 - step(p.w, 0.9); kout = 1 - step(0.1, p.w);"
	"  c = encode(clamp(p / max(p.w, 0.00000001), 0, 1)) * (1 - step(p.w, 0.0001));"
	"  g0 = vec(kin, kout, p.w, 0); g1 = vec(c.x, c.y, c.z, 0) * kin; g2 = vec(c.x, c.y, c.z, 0) * kout;"
	"  g4 = vec(item(n + i).x, 0, 0, 0);"
	"  e0 = 1 - step(0.5, stage); e1 = 1 - step(0.5, abs(stage - 1)); e2 = 1 - step(0.5, abs(stage - 2)); e4 = step(3.5, stage);"
	"  sum = sum + (g0 * e0 + g1 * e1 + g2 * e2 + g4 * e4) * inside;"
	"}"
	"out = sum / (min(pos.x + r + 1, size.x) - max(pos.x - r, 0));"
	"---"
	"r = p8.y; sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); }"
	"out = sum / (min(pos.y + r + 1, size.y) - max(pos.y - r, 0));"
	"---"
	"stage = p8.x; n = p8.z; index = pos.y * size.x + pos.x;"
	"p = item(index);"
	"c = encode(clamp(p / max(p.w, 0.00000001), 0, 1)) * (1 - step(p.w, 0.0001));"
	"solving = 1 - step(0.5, abs(stage - 3));"
	"g0 = item((n + index) * solving); g1 = item((n * 2 + index) * solving); g2 = item((n * 3 + index) * solving);"
	"front = g1 / max(g0.x, 0.00000001); back = g2 / max(g0.y, 0.00000001);"
	"along = dot3(c - back, front - back); spread = dot3(front - back, front - back);"
	"usable = step(0.0010001, g0.z) * (1 - step(0.999, g0.z)) * step(0.0001001, g0.x) * step(0.0001001, g0.y) * (1 - step(spread, 0.0025));"
	"solved = mix(p.w, clamp(along / max(spread, 0.00000001), 0, 1), usable);"
	"finishing = step(3.5, stage);"
	"before = item((n + index) * finishing).x;"
	"kept = clamp(mix(before, under.x, p9.x) - p9.y, 0, 1);"
	"rgb = decode(c) * kept;"
	"out = mix(mix(under, vec(solved, 0, 0, 0), solving), vec(rgb.x, rgb.y, rgb.z, kept), finishing);";

const char* const fx::match_grain_shade =
	"u1 = max(hash(vec(pos.x, pos.y, p8.x, p8.y)), 0.000001); u2 = hash(vec(pos.x, pos.y, p9.z, p9.w));"
	"gr = sqrt(-2 * log2(u1) * 0.69314718) * cos(6.2831853 * u2);"
	"u1 = max(hash(vec(pos.x, pos.y, p8.z, p8.w)), 0.000001); u2 = hash(vec(pos.x, pos.y, p10.x, p10.y));"
	"gg = sqrt(-2 * log2(u1) * 0.69314718) * cos(6.2831853 * u2);"
	"u1 = max(hash(vec(pos.x, pos.y, p9.x, p9.y)), 0.000001); u2 = hash(vec(pos.x, pos.y, p10.z, p10.w));"
	"gb = sqrt(-2 * log2(u1) * 0.69314718) * cos(6.2831853 * u2);"
	"out = vec(gr, gg, gb, 1);"
	"---"
	"r = p11.x; sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = p11.x; sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = p11.x; sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = p11.x; sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = p11.x; sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = p11.x; sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"added = clamp(in1 + under * vec(p11.y, p11.z, p11.w, 0) * in1.w, 0, in1.w);"
	"out = mix(in1, vec(added.x, added.y, added.z, in1.w), step(0.5, p12.x));";

void fx::match_grain_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	const uint32_t offsets [ 6 ] = { 0u, 1u, 2u, 101u, 102u, 103u };
	uint32_t seed = ( values [ 2 ] [ 0 ] > 0.5f ? when.seed : 77u ) * 3u;
	float amount = values [ 1 ] [ 0 ] / 100.0f;
	draw::canvas grain;
	float scales [ 3 ] = { 0.0f, 0.0f, 0.0f };
	float size = 0.0f;
	bool planned = match_grain_plan ( picture, values, when, grain, scales, size );

	for ( int32_t k = 0; k < 6; k++ ) {
		uint32_t at = seed + offsets [ k ];

		extra [ k * 2 ] = static_cast < float > ( at % 7919u );
		extra [ k * 2 + 1 ] = static_cast < float > ( at / 7919u );
	}

	extra [ 12 ] = static_cast < float > ( size > 0.0f ? base::most ( static_cast < int32_t > ( size * 0.6f + 0.5f ), 0 ) : 0 );

	for ( int32_t c = 0; c < 3; c++ )
		extra [ 13 + c ] = scales [ c ] * amount;

	extra [ 16 ] = planned ? 1.0f : 0.0f;
}

void fx::join_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	float length = base::most ( values [ 3 ] [ 0 ], 0.001f );
	float progress = base::clamp ( static_cast < float > ( when.time - values [ 2 ] [ 0 ] ) / length, 0.0f, 1.0f );
	float eased = progress * progress * ( 3.0f - 2.0f * progress );
	draw::canvas other;
	bool fetched = when.fetch_layer && when.fetch_layer ( when.from, static_cast < int32_t > ( values [ 1 ] [ 0 ] + 0.5f ), when.time, other ) && other.width == picture.width && other.height == picture.height;

	extra [ 0 ] = fetched ? 1.0f : 0.0f;
	extra [ 1 ] = progress;
	extra [ 2 ] = eased;
	extra [ 3 ] = static_cast < float > ( static_cast < int32_t > ( base::round ( eased * static_cast < float > ( picture.width ) ) ) );
	extra [ 4 ] = static_cast < float > ( static_cast < int32_t > ( base::round ( eased * static_cast < float > ( picture.height ) ) ) );

	if ( fetched )
		table = other.rgba;
}

bool fx::refine_matte_rounds ( const draw::canvas& picture, const draw::canvas& now, const float values [ param_room ] [ 4 ], const context& when, int32_t round, float* extra, base::list < float >& table ) {
	int32_t radius = base::clamp ( static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), 1, 200 );
	int32_t pixels = picture.width * picture.height;

	if ( round > 4 )
		return false;

	extra [ 0 ] = static_cast < float > ( round );
	extra [ 1 ] = static_cast < float > ( round <= 2 ? radius : round == 3 ? 0 : 1 );
	extra [ 2 ] = static_cast < float > ( pixels );
	extra [ 4 ] = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	extra [ 5 ] = values [ 2 ] [ 0 ] / 100.0f;

	if ( round == 0 || round == 4 )
		table.resize ( pixels * 4 );

	if ( round == 0 )
		for ( int32_t i = 0; i < pixels * 4; i++ )
			table [ i ] = picture.rgba [ i ];

	if ( round > 0 )
		for ( int32_t i = 0; i < now.rgba.count ( ); i++ )
			table.push ( now.rgba [ i ] );

	return true;
}

void fx::matte_shaders_add ( ) {
	shade_named ( "join", join_shade );
	prepare_named ( "join", join_prepare );
	shade_named ( "refine_matte", refine_matte_shade );
	rounds_named ( "refine_matte", refine_matte_rounds );
	shade_named ( "match_grain", match_grain_shade );
	prepare_named ( "match_grain", match_grain_prepare );
}