#include "draw/gpu_mask/gpu_mask.h"
#include "draw/gpu_compose/gpu_compose.h"
#include "draw/shader_tree/shader_tree.h"
#include "draw/gpu_program/gpu_program.h"
#include "draw/gpu_blend/gpu_blend.h"
#include "draw/working/working.h"
#include "host/gpu/gpu.h"
#include "base/memory/memory.h"
#include "base/math/math.h"

draw::gpu_mask_state draw::gpu_mask_now;

const char* const draw::mask_cover_shade =
	"spot = pos;"
	"sum = 0;"
	"repeat i from 0 to p0.x - 1 {"
	"  e = item(i);"
	"  rise = e.w - e.y;"
	"  flat = 1 - step(0.000001, abs(rise));"
	"  low = min(e.y, e.w); high = max(e.y, e.w);"
	"  t0 = clamp(spot.y, low, high); t1 = clamp(spot.y + 1, low, high);"
	"  run = (e.z - e.x) / (rise + flat);"
	"  a = e.x + (t0 - e.y) * run - spot.x; b = e.x + (t1 - e.y) * run - spot.x;"
	"  ca = clamp(a, 0, 1); cb = clamp(b, 0, 1);"
	"  ga = min(a, 0) + ca - ca * ca * 0.5; gb = min(b, 0) + cb - cb * cb * 0.5;"
	"  wide = b - a;"
	"  thin = 1 - step(0.000001, abs(wide));"
	"  mid = clamp((a + b) * 0.5, 0, 1);"
	"  share = (1 - thin) * (gb - ga) / (wide + thin) + thin * (1 - mid);"
	"  way = step(e.y, e.w) * 2 - 1;"
	"  sum = sum + (1 - flat) * way * (t1 - t0) * share;"
	"}"
	"one = min(abs(sum), 1);"
	"one = mix(one, 1 - one, p0.w) * p0.z;"
	"was = under.x;"
	"got = p1.x * (was + one - was * one) + p1.y * was * (1 - one) + p1.z * was * one + p1.w * abs(was - one) + p2.x * max(was, one) + p2.y * min(was, one) + p2.z * was;"
	"out = vec(got, got, got, got);";

const char* const draw::fill_shade =
	"spot = pos;"
	"inside = step(p2.x, spot.x) * step(p2.y, spot.y) * (1 - step(p2.z, spot.x)) * (1 - step(p2.w, spot.y));"
	"count = p0.x * inside;"
	"sum = 0;"
	"repeat i from 0 to count - 1 {"
	"  e = item(i);"
	"  rise = e.w - e.y;"
	"  flat = 1 - step(0.000001, abs(rise));"
	"  low = min(e.y, e.w); high = max(e.y, e.w);"
	"  t0 = clamp(spot.y, low, high); t1 = clamp(spot.y + 1, low, high);"
	"  run = (e.z - e.x) / (rise + flat);"
	"  a = e.x + (t0 - e.y) * run - spot.x; b = e.x + (t1 - e.y) * run - spot.x;"
	"  ca = clamp(a, 0, 1); cb = clamp(b, 0, 1);"
	"  ga = min(a, 0) + ca - ca * ca * 0.5; gb = min(b, 0) + cb - cb * cb * 0.5;"
	"  wide = b - a;"
	"  thin = 1 - step(0.000001, abs(wide));"
	"  mid = clamp((a + b) * 0.5, 0, 1);"
	"  share = (1 - thin) * (gb - ga) / (wide + thin) + thin * (1 - mid);"
	"  way = step(e.y, e.w) * 2 - 1;"
	"  sum = sum + (1 - flat) * way * (t1 - t0) * share;"
	"}"
	"cover = min(abs(sum), 1) * p0.z;"
	"out = p1 * cover + under * (1 - cover);";

const char* const draw::fill_cover_shade =
	"kspot = pos;"
	"kinside = step(p2.x, kspot.x) * step(p2.y, kspot.y) * (1 - step(p2.z, kspot.x)) * (1 - step(p2.w, kspot.y));"
	"kcount = p0.x * kinside;"
	"ksum = 0;"
	"repeat i from 0 to kcount - 1 {"
	"  ke = item(i);"
	"  krise = ke.w - ke.y;"
	"  klevel = 1 - step(0.000001, abs(krise));"
	"  klow = min(ke.y, ke.w); khigh = max(ke.y, ke.w);"
	"  kt0 = clamp(kspot.y, klow, khigh); kt1 = clamp(kspot.y + 1, klow, khigh);"
	"  krun = (ke.z - ke.x) / (krise + klevel);"
	"  ka = ke.x + (kt0 - ke.y) * krun - kspot.x; kb = ke.x + (kt1 - ke.y) * krun - kspot.x;"
	"  kca = clamp(ka, 0, 1); kcb = clamp(kb, 0, 1);"
	"  kga = min(ka, 0) + kca - kca * kca * 0.5; kgb = min(kb, 0) + kcb - kcb * kcb * 0.5;"
	"  kwide = kb - ka;"
	"  kthin = 1 - step(0.000001, abs(kwide));"
	"  kmid = clamp((ka + kb) * 0.5, 0, 1);"
	"  kshare = (1 - kthin) * (kgb - kga) / (kwide + kthin) + kthin * (1 - kmid);"
	"  kway = step(ke.y, ke.w) * 2 - 1;"
	"  ksum = ksum + (1 - klevel) * kway * (kt1 - kt0) * kshare;"
	"}"
	"w = vec(0.2126, 0.7152, 0.0722, 0);"
	"straight = vec(p1.x, p1.y, p1.z, 1);"
	"ow = min(abs(ksum), 1) * p0.z;"
	"alpha = ow;"
	"ua = under.w;"
	"live = (1 - step(ow, 0)) * (1 - step(alpha, 0));";

const char* const draw::mask_apply_shade =
	"keep = clamp(in0.x, 0, 1);"
	"out = under * keep;";

void* draw::gpu_fill_kernel ( blend_mode mode ) {
	int32_t index = static_cast < int32_t > ( mode );
	base::writer text;
	base::writer error;
	base::list < uint8_t > code;

	if ( index < 0 || index >= blend_count || gpu_mask_now.fills_failed [ index ] )
		return nullptr;

	if ( gpu_mask_now.fills [ index ] )
		return gpu_mask_now.fills [ index ];

	text.add ( fill_cover_shade );
	blend_body ( mode, text );

	if ( shader_compile ( text.get ( ), code, error ) )
		gpu_mask_now.fills [ index ] = gpu_program ( code.data ( ), code.count ( ) );

	gpu_mask_now.fills_failed [ index ] = !gpu_mask_now.fills [ index ];

	return gpu_mask_now.fills [ index ];
}

void draw::gpu_mask_forget ( ) {
	for ( void* each : gpu_mask_now.fills )
		host::gpu_release ( each );

	host::gpu_release ( gpu_mask_now.cover );
	host::gpu_release ( gpu_mask_now.apply );
	host::gpu_release ( gpu_mask_now.fill );
	gpu_mask_now = gpu_mask_state { };
}

bool draw::gpu_mask_built ( ) {
	if ( !host::gpu_now.ready || gpu_mask_now.failed )
		return false;

	if ( gpu_mask_now.cover && gpu_mask_now.apply )
		return true;

	base::list < uint8_t > code;
	base::writer error;

	if ( shader_compile ( mask_cover_shade, code, error ) )
		gpu_mask_now.cover = gpu_program ( code.data ( ), code.count ( ) );

	code.clear ( );

	if ( shader_compile ( mask_apply_shade, code, error ) )
		gpu_mask_now.apply = gpu_program ( code.data ( ), code.count ( ) );

	code.clear ( );

	if ( shader_compile ( fill_shade, code, error ) )
		gpu_mask_now.fill = gpu_program ( code.data ( ), code.count ( ) );

	gpu_mask_now.failed = !gpu_mask_now.cover || !gpu_mask_now.apply || !gpu_mask_now.fill;

	return !gpu_mask_now.failed;
}

void draw::gpu_edges ( const outline& shape, canvas& edges, int32_t& count, float* box ) {
	int32_t begin = 0;

	count = 0;
	box [ 0 ] = 1.0e30f;
	box [ 1 ] = 1.0e30f;
	box [ 2 ] = -1.0e30f;
	box [ 3 ] = -1.0e30f;
	canvas_size ( edges, base::most ( shape.xs.count ( ), 1 ), 1 );

	for ( int32_t end : shape.ends ) {
		int32_t points = end - begin;

		for ( int32_t i = 0; i < points; i++ ) {
			int32_t next = begin + ( i + 1 ) % points;

			box [ 0 ] = base::least ( box [ 0 ], shape.xs [ begin + i ] );
			box [ 1 ] = base::least ( box [ 1 ], shape.ys [ begin + i ] );
			box [ 2 ] = base::most ( box [ 2 ], shape.xs [ begin + i ] );
			box [ 3 ] = base::most ( box [ 3 ], shape.ys [ begin + i ] );

			if ( shape.ys [ begin + i ] == shape.ys [ next ] )
				continue;

			edges.rgba [ count * 4 ] = shape.xs [ begin + i ];
			edges.rgba [ count * 4 + 1 ] = shape.ys [ begin + i ];
			edges.rgba [ count * 4 + 2 ] = shape.xs [ next ];
			edges.rgba [ count * 4 + 3 ] = shape.ys [ next ];
			count++;
		}

		begin = end;
	}
}

bool draw::gpu_mask_cover ( canvas& total, const outline& shape, int32_t mode, float strength, bool inverted ) {
	canvas edges;
	float params [ 60 ] = { };
	float box [ 4 ];
	int32_t count = 0;

	if ( !gpu_mask_built ( ) )
		return false;

	gpu_edges ( shape, edges, count, box );
	params [ 0 ] = static_cast < float > ( count );
	params [ 2 ] = strength;
	params [ 3 ] = inverted ? 1.0f : 0.0f;

	if ( mode >= 0 && mode < 6 )
		params [ 4 + mode ] = 1.0f;
	else
		params [ 10 ] = 1.0f;

	const canvas* inputs [ 3 ] = { &edges, &edges, &edges };

	return gpu_shade ( gpu_mask_now.cover, total, inputs, 3, params, 60 );
}

bool draw::gpu_mask_apply ( canvas& picture, const canvas& total ) {
	float params [ 60 ] = { };
	const canvas* inputs [ 1 ] = { &total };

	if ( !gpu_mask_built ( ) || total.width != picture.width || total.height != picture.height )
		return false;

	bool fine = gpu_shade ( gpu_mask_now.apply, picture, inputs, 1, params, 60 );

	gpu_mask_now.applied += fine ? 1 : 0;

	return fine;
}

bool draw::gpu_cover_fill ( canvas& target, const outline& shape, const float* encoded_rgba, float opacity, blend_mode mode, uint32_t seed ) {
	canvas total;
	canvas picture;
	float tint [ 3 ];
	float alpha = base::clamp ( encoded_rgba [ 3 ], 0.0f, 1.0f );
	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

	if ( !gpu_mask_built ( ) )
		return false;

	if ( alpha * opacity <= 0.0f || shape.xs.empty ( ) )
		return true;

	working_color ( encoded_rgba, tint );

	void* blending = mode == blend_mode::NORMAL ? nullptr : gpu_fill_kernel ( mode );

	if ( mode == blend_mode::NORMAL || blending ) {
		canvas& edges = gpu_mask_now.edges;
		float params [ 60 ] = { };
		float box [ 4 ];
		int32_t count = 0;

		gpu_edges ( shape, edges, count, box );
		base::copy ( &params [ 57 ], &seed, 4 );
		params [ 0 ] = static_cast < float > ( count );
		params [ 2 ] = base::clamp ( alpha * opacity, 0.0f, 1.0f );
		params [ 4 ] = tint [ 0 ];
		params [ 5 ] = tint [ 1 ];
		params [ 6 ] = tint [ 2 ];
		params [ 7 ] = 1.0f;
		params [ 8 ] = base::floor ( box [ 0 ] ) - 1.0f;
		params [ 9 ] = base::floor ( box [ 1 ] ) - 1.0f;
		params [ 10 ] = base::ceil ( box [ 2 ] ) + 1.0f;
		params [ 11 ] = base::ceil ( box [ 3 ] ) + 1.0f;

		if ( count == 0 )
			return true;

		const canvas* inputs [ 3 ] = { &edges, &edges, &edges };

		if ( !blending )
			return gpu_shade ( gpu_mask_now.fill, target, inputs, 3, params, 60 );

		if ( gpu_shade ( blending, target, inputs, 3, params, 60 ) ) {
			gpu_mask_now.blended++;

			return true;
		}
	}

	float fill [ 4 ] = { tint [ 0 ] * alpha, tint [ 1 ] * alpha, tint [ 2 ] * alpha, alpha };

	canvas_size ( total, target.width, target.height );
	canvas_clear ( total, clear );
	canvas_size ( picture, target.width, target.height );

	for ( int32_t i = 0; i < picture.rgba.count ( ); i++ )
		picture.rgba [ i ] = fill [ i & 3 ];

	return gpu_mask_cover ( total, shape, 0, 1.0f, false ) && gpu_mask_apply ( picture, total ) && gpu_merge ( target, picture, opacity, mode, seed );
}