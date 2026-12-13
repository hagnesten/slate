#include "fx/simulate_shaders/simulate_shaders.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::simulate_push ( base::list < float >& table, float a, float b, float c, float d ) {
	table.push ( a );
	table.push ( b );
	table.push ( c );
	table.push ( d );
}

void fx::particles_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	float px = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float py = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	double rate = values [ 1 ] [ 0 ];
	double life = base::most ( values [ 2 ] [ 0 ], 0.05f );
	float speed = values [ 3 ] [ 0 ];
	float gravity = values [ 4 ] [ 0 ];
	float size = values [ 5 ] [ 0 ];
	uint32_t seed = static_cast < uint32_t > ( values [ 7 ] [ 0 ] ) * 7919u + 17u;
	int32_t count = 0;

	extra [ 1 ] = linear ( values [ 6 ] [ 0 ] );
	extra [ 2 ] = linear ( values [ 6 ] [ 1 ] );
	extra [ 3 ] = linear ( values [ 6 ] [ 2 ] );

	if ( rate > 0.0 && when.time >= 0.0 ) {
		int32_t first = static_cast < int32_t > ( base::most ( base::ceil ( static_cast < float > ( ( when.time - life ) * rate ) ), 0.0f ) );
		int32_t last = static_cast < int32_t > ( base::floor ( static_cast < float > ( when.time * rate ) ) );

		first = base::most ( first, last - 20000 );

		for ( int32_t k = first; k <= last; k++ ) {
			float age = static_cast < float > ( when.time - static_cast < double > ( k ) / rate );
			float spent = base::clamp ( age / static_cast < float > ( life ), 0.0f, 1.0f );
			float angle = noise_at ( static_cast < uint32_t > ( k ), 1u, seed ) * 2.0f * base::pi;
			float pace = speed * ( 0.35f + 0.65f * noise_at ( static_cast < uint32_t > ( k ), 2u, seed ) );
			float x = px + base::cosine ( angle ) * pace * age;
			float y = py + base::sine ( angle ) * pace * age + 0.5f * gravity * age * age;

			simulate_push ( table, x, y, size * ( 1.0f - 0.6f * spent ), 1.0f - spent );
			count++;
		}
	}

	extra [ 0 ] = static_cast < float > ( count );
}

void fx::star_burst_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	float cx = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float cy = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	int32_t count = static_cast < int32_t > ( values [ 1 ] [ 0 ] + 0.5f );
	float speed = values [ 2 ] [ 0 ];
	float size = values [ 3 ] [ 0 ];
	uint32_t seed = static_cast < uint32_t > ( values [ 5 ] [ 0 ] ) * 7919u + 67u;
	float reach = base::root ( static_cast < float > ( picture.width * picture.width + picture.height * picture.height ) ) * 0.03f;

	extra [ 0 ] = static_cast < float > ( base::most ( count, 0 ) );
	extra [ 1 ] = linear ( values [ 4 ] [ 0 ] );
	extra [ 2 ] = linear ( values [ 4 ] [ 1 ] );
	extra [ 3 ] = linear ( values [ 4 ] [ 2 ] );

	for ( int32_t i = 0; i < count; i++ ) {
		uint32_t n = static_cast < uint32_t > ( i );
		float angle = noise_at ( n, 1u, seed ) * 2.0f * base::pi;
		float trip = noise_at ( n, 2u, seed ) - speed * ( 0.5f + 0.5f * noise_at ( n, 3u, seed ) ) * static_cast < float > ( when.time );
		float z = trip - base::floor ( trip );
		float distance = reach / base::most ( z, 0.02f );
		float near = 1.0f - z;

		simulate_push ( table, cx + base::cosine ( angle ) * distance, cy + base::sine ( angle ) * distance, size * ( 0.2f + near * 1.5f ), base::clamp ( near * 1.5f, 0.0f, 1.0f ) );
	}
}

void fx::shatter_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	int32_t across = base::clamp ( static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), 2, 64 );
	float hx = static_cast < float > ( picture.width ) * values [ 1 ] [ 0 ] / 100.0f;
	float hy = static_cast < float > ( picture.height ) * values [ 1 ] [ 1 ] / 100.0f;
	float age = static_cast < float > ( when.time ) - values [ 2 ] [ 0 ];
	float force = values [ 3 ] [ 0 ];
	float gravity = values [ 4 ] [ 0 ];
	float spin = values [ 5 ] [ 0 ] * base::pi / 180.0f;
	uint32_t seed = static_cast < uint32_t > ( values [ 6 ] [ 0 ] ) * 7919u + 79u;
	float cell = static_cast < float > ( picture.width ) / static_cast < float > ( across );
	int32_t down = static_cast < int32_t > ( base::ceil ( static_cast < float > ( picture.height ) / cell ) );
	float diagonal = base::root ( static_cast < float > ( picture.width * picture.width + picture.height * picture.height ) );
	int32_t count = 0;

	extra [ 1 ] = age > 0.0f ? 1.0f : 0.0f;
	extra [ 2 ] = cell * 0.5f;

	for ( int32_t row = 0; age > 0.0f && row < down; row++ ) {
		for ( int32_t column = 0; column < across; column++ ) {
			uint32_t n = static_cast < uint32_t > ( row * across + column );
			float cx = ( static_cast < float > ( column ) + 0.5f ) * cell;
			float cy = ( static_cast < float > ( row ) + 0.5f ) * cell;
			float dx = cx - hx;
			float dy = cy - hy;
			float distance = base::most ( base::root ( dx * dx + dy * dy ), 0.001f );
			float push = force * ( 0.6f + 0.8f * noise_at ( n, 1u, seed ) ) / ( 1.0f + distance / ( diagonal * 0.25f ) );
			float turn = spin * ( noise_at ( n, 2u, seed ) * 2.0f - 1.0f ) * age;
			float tx = cx + dx / distance * push * age;
			float ty = cy + dy / distance * push * age + 0.5f * gravity * age * age;
			float reach = cell * 0.75f;

			simulate_push ( table, tx, ty, base::cosine ( turn ), base::sine ( turn ) );
			simulate_push ( table, cx, cy, 0.0f, 0.0f );
			simulate_push ( table, static_cast < float > ( base::most ( static_cast < int32_t > ( tx - reach ), 0 ) ), static_cast < float > ( base::least ( static_cast < int32_t > ( tx + reach ) + 1, picture.width - 1 ) ), static_cast < float > ( base::most ( static_cast < int32_t > ( ty - reach ), 0 ) ), static_cast < float > ( base::least ( static_cast < int32_t > ( ty + reach ) + 1, picture.height - 1 ) ) );
			count++;
		}
	}

	extra [ 0 ] = static_cast < float > ( count );
}

void fx::drizzle_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	double rate = values [ 0 ] [ 0 ];
	double life = base::most ( values [ 1 ] [ 0 ], 0.1f );
	float speed = values [ 2 ] [ 0 ];
	float strength = values [ 3 ] [ 0 ];
	float width = base::most ( values [ 4 ] [ 0 ], 2.0f );
	uint32_t seed = static_cast < uint32_t > ( values [ 5 ] [ 0 ] ) * 7919u + 97u;
	int32_t count = 0;
	bool active = rate > 0.0 && strength > 0.0f && when.time >= 0.0;

	extra [ 1 ] = strength;
	extra [ 2 ] = width;
	extra [ 3 ] = active ? 1.0f : 0.0f;

	if ( active ) {
		int32_t first = static_cast < int32_t > ( base::most ( base::ceil ( static_cast < float > ( ( when.time - life ) * rate ) ), 0.0f ) );
		int32_t last = static_cast < int32_t > ( base::floor ( static_cast < float > ( when.time * rate ) ) );

		first = base::most ( first, last - 500 );

		for ( int32_t k = first; k <= last; k++ ) {
			uint32_t n = static_cast < uint32_t > ( k );
			float age = static_cast < float > ( when.time - static_cast < double > ( k ) / rate );
			float fade = 1.0f - base::clamp ( age / static_cast < float > ( life ), 0.0f, 1.0f );
			float cx = noise_at ( n, 1u, seed ) * static_cast < float > ( picture.width );
			float cy = noise_at ( n, 2u, seed ) * static_cast < float > ( picture.height );
			float radius = speed * age;
			float reach = radius + width;

			simulate_push ( table, cx, cy, radius, fade );
			simulate_push ( table, static_cast < float > ( base::most ( static_cast < int32_t > ( cx - reach ), 0 ) ), static_cast < float > ( base::least ( static_cast < int32_t > ( cx + reach ) + 1, picture.width - 1 ) ), static_cast < float > ( base::most ( static_cast < int32_t > ( cy - reach ), 0 ) ), static_cast < float > ( base::least ( static_cast < int32_t > ( cy + reach ) + 1, picture.height - 1 ) ) );
			count++;
		}
	}

	extra [ 0 ] = static_cast < float > ( count );
}

void fx::caustics_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	extra [ 0 ] = linear ( values [ 4 ] [ 0 ] );
	extra [ 1 ] = linear ( values [ 4 ] [ 1 ] );
	extra [ 2 ] = linear ( values [ 4 ] [ 2 ] );
	extra [ 3 ] = static_cast < float > ( static_cast < uint32_t > ( values [ 5 ] [ 0 ] ) );
	extra [ 4 ] = static_cast < float > ( when.time ) * values [ 1 ] [ 0 ];
}

void fx::ball_action_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	float spacing = base::most ( values [ 0 ] [ 0 ], 2.0f );
	float size = values [ 1 ] [ 0 ] / 100.0f;
	float scatter = values [ 2 ] [ 0 ];
	float twist = values [ 3 ] [ 0 ] * base::pi / 180.0f;
	uint32_t seed = static_cast < uint32_t > ( values [ 4 ] [ 0 ] ) * 7919u + 127u;
	float cx = static_cast < float > ( picture.width ) * 0.5f;
	float cy = static_cast < float > ( picture.height ) * 0.5f;
	float reach = base::root ( cx * cx + cy * cy );
	int32_t across = static_cast < int32_t > ( base::ceil ( static_cast < float > ( picture.width ) / spacing ) );
	int32_t down = static_cast < int32_t > ( base::ceil ( static_cast < float > ( picture.height ) / spacing ) );
	int32_t count = 0;

	for ( int32_t row = 0; row < down; row++ ) {
		for ( int32_t column = 0; column < across; column++ ) {
			uint32_t n = static_cast < uint32_t > ( row * across + column );
			float x = ( static_cast < float > ( column ) + 0.5f ) * spacing;
			float y = ( static_cast < float > ( row ) + 0.5f ) * spacing;
			float found [ 4 ];

			draw::canvas_sample ( picture, base::least ( x, static_cast < float > ( picture.width ) - 0.5f ), base::least ( y, static_cast < float > ( picture.height ) - 0.5f ), found );

			if ( found [ 3 ] <= 0.001f )
				continue;

			float dx = x - cx;
			float dy = y - cy;
			float turn = twist * base::root ( dx * dx + dy * dy ) / base::most ( reach, 1.0f );
			float c = base::cosine ( turn );
			float s = base::sine ( turn );
			float sx = cx + dx * c - dy * s + ( noise_at ( n, 1u, seed ) * 2.0f - 1.0f ) * scatter;
			float sy = cy + dx * s + dy * c + ( noise_at ( n, 2u, seed ) * 2.0f - 1.0f ) * scatter;

			simulate_push ( table, sx, sy, spacing * 0.5f * size, found [ 3 ] );
			simulate_push ( table, found [ 0 ] / found [ 3 ], found [ 1 ] / found [ 3 ], found [ 2 ] / found [ 3 ], 1.0f );
			count++;
		}
	}

	extra [ 0 ] = static_cast < float > ( count );
}

const char* const fx::simulate_dots_shade =
	"made = vec(0, 0, 0, 0);"
	"tint = vec(p8.y, p8.z, p8.w, 1);"
	"repeat i from 0 to p8.x - 1 {"
	"  d = item(i);"
	"  dx = pos.x + 0.5 - d.x; dy = pos.y + 0.5 - d.y;"
	"  cover = clamp(d.z + 0.5 - sqrt(dx * dx + dy * dy), 0, 1);"
	"  cover = cover * mix(1, d.z * 2, 1 - step(0.5, d.z));"
	"  cover = max(min(cover * d.w, 1), 0);"
	"  made = tint * cover + made * (1 - cover);"
	"}"
	"out = made;";

const char* const fx::caustics_shade =
	"scale = max(p0.x, 2); u = (pos.x + 0.5) / scale; v = (pos.y + 0.5) / scale; drift = p9.x;"
	"nx = u; ny = v; nz = drift; nlow = 109;"
	"nl = floor(nx); nt = floor(ny); nb = floor(nz);"
	"na = nx - nl; nd = ny - nt; ne = nz - nb;"
	"nex = na * na * na * (na * (na * 6 - 15) + 10);"
	"ney = nd * nd * nd * (nd * (nd * 6 - 15) + 10);"
	"ne = ne * ne * (3 - 2 * ne);"
	"g = floor(hash(vec(nl, nt, nlow, p8.w + nb)) * 8) * 0.78539816; c0 = cos(g) * na + sin(g) * nd;"
	"g = floor(hash(vec(nl + 1, nt, nlow, p8.w + nb)) * 8) * 0.78539816; c1 = cos(g) * (na - 1) + sin(g) * nd;"
	"g = floor(hash(vec(nl, nt + 1, nlow, p8.w + nb)) * 8) * 0.78539816; c2 = cos(g) * na + sin(g) * (nd - 1);"
	"g = floor(hash(vec(nl + 1, nt + 1, nlow, p8.w + nb)) * 8) * 0.78539816; c3 = cos(g) * (na - 1) + sin(g) * (nd - 1);"
	"r0 = mix(mix(c0, c1, nex), mix(c2, c3, nex), ney);"
	"g = floor(hash(vec(nl, nt, nlow, p8.w + nb + 1)) * 8) * 0.78539816; c0 = cos(g) * na + sin(g) * nd;"
	"g = floor(hash(vec(nl + 1, nt, nlow, p8.w + nb + 1)) * 8) * 0.78539816; c1 = cos(g) * (na - 1) + sin(g) * nd;"
	"g = floor(hash(vec(nl, nt + 1, nlow, p8.w + nb + 1)) * 8) * 0.78539816; c2 = cos(g) * na + sin(g) * (nd - 1);"
	"g = floor(hash(vec(nl + 1, nt + 1, nlow, p8.w + nb + 1)) * 8) * 0.78539816; c3 = cos(g) * (na - 1) + sin(g) * (nd - 1);"
	"r1 = mix(mix(c0, c1, nex), mix(c2, c3, nex), ney);"
	"first = clamp(0.5 + mix(r0, r1, ne) * 0.7071, 0, 1);"
	"nx = u * 1.31 + 5.2; ny = v * 1.31 + 3.7; nz = drift * 1.4 + 9; nlow = 110;"
	"nl = floor(nx); nt = floor(ny); nb = floor(nz);"
	"na = nx - nl; nd = ny - nt; ne = nz - nb;"
	"nex = na * na * na * (na * (na * 6 - 15) + 10);"
	"ney = nd * nd * nd * (nd * (nd * 6 - 15) + 10);"
	"ne = ne * ne * (3 - 2 * ne);"
	"g = floor(hash(vec(nl, nt, nlow, p8.w + nb)) * 8) * 0.78539816; c0 = cos(g) * na + sin(g) * nd;"
	"g = floor(hash(vec(nl + 1, nt, nlow, p8.w + nb)) * 8) * 0.78539816; c1 = cos(g) * (na - 1) + sin(g) * nd;"
	"g = floor(hash(vec(nl, nt + 1, nlow, p8.w + nb)) * 8) * 0.78539816; c2 = cos(g) * na + sin(g) * (nd - 1);"
	"g = floor(hash(vec(nl + 1, nt + 1, nlow, p8.w + nb)) * 8) * 0.78539816; c3 = cos(g) * (na - 1) + sin(g) * (nd - 1);"
	"r0 = mix(mix(c0, c1, nex), mix(c2, c3, nex), ney);"
	"g = floor(hash(vec(nl, nt, nlow, p8.w + nb + 1)) * 8) * 0.78539816; c0 = cos(g) * na + sin(g) * nd;"
	"g = floor(hash(vec(nl + 1, nt, nlow, p8.w + nb + 1)) * 8) * 0.78539816; c1 = cos(g) * (na - 1) + sin(g) * nd;"
	"g = floor(hash(vec(nl, nt + 1, nlow, p8.w + nb + 1)) * 8) * 0.78539816; c2 = cos(g) * na + sin(g) * (nd - 1);"
	"g = floor(hash(vec(nl + 1, nt + 1, nlow, p8.w + nb + 1)) * 8) * 0.78539816; c3 = cos(g) * (na - 1) + sin(g) * (nd - 1);"
	"r1 = mix(mix(c0, c1, nex), mix(c2, c3, nex), ney);"
	"second = clamp(0.5 + mix(r0, r1, ne) * 0.7071, 0, 1);"
	"line = 1 - clamp(abs(first - second) * max(p2.x, 0.5) * 4, 0, 1);"
	"light = line * line * line * line * (p3.x / 100) * under.w;"
	"lit = min(under + vec(p8.x, p8.y, p8.z, 0) * light, under.w);"
	"out = mix(under, vec(lit.x, lit.y, lit.z, under.w), step(0.0000001, under.w));";

void fx::simulate_shaders_add ( ) {
	shade_named ( "particles", simulate_dots_shade );
	prepare_named ( "particles", particles_prepare );
	shade_named ( "star_burst", simulate_dots_shade );
	prepare_named ( "star_burst", star_burst_prepare );

	shade_named ( "ball_action",
		"made = vec(0, 0, 0, 0);"
		"repeat i from 0 to p8.x - 1 {"
		"  d = item(i * 2); tint = item(i * 2 + 1);"
		"  dx = pos.x + 0.5 - d.x; dy = pos.y + 0.5 - d.y;"
		"  cover = clamp(d.z + 0.5 - sqrt(dx * dx + dy * dy), 0, 1);"
		"  cover = cover * mix(1, d.z * 2, 1 - step(0.5, d.z));"
		"  cover = max(min(cover * d.w, 1), 0);"
		"  made = tint * cover + made * (1 - cover);"
		"}"
		"out = made;" );
	prepare_named ( "ball_action", ball_action_prepare );

	shade_named ( "shatter",
		"made = vec(0, 0, 0, 0);"
		"repeat i from 0 to p8.x - 1 {"
		"  a = item(i * 3); b = item(i * 3 + 1); box = item(i * 3 + 2);"
		"  inbox = step(box.x, pos.x) * step(pos.x, box.y) * step(box.z, pos.y) * step(pos.y, box.w);"
		"  ox = pos.x + 0.5 - a.x; oy = pos.y + 0.5 - a.y;"
		"  lx = ox * a.z + oy * a.w; ly = -ox * a.w + oy * a.z;"
		"  inside = inbox * step(abs(lx), p8.z) * step(abs(ly), p8.z);"
		"  found = sample(vec(b.x + lx, b.y + ly, 0, 0));"
		"  made = mix(made, found + made * (1 - found.w), inside);"
		"}"
		"out = mix(under, made, step(0.5, p8.y));" );
	prepare_named ( "shatter", shatter_prepare );

	shade_named ( "drizzle",
		"sx = 0; sy = 0;"
		"repeat i from 0 to p8.x - 1 {"
		"  d = item(i * 2); box = item(i * 2 + 1);"
		"  inbox = step(box.x, pos.x) * step(pos.x, box.y) * step(box.z, pos.y) * step(pos.y, box.w);"
		"  dx = pos.x + 0.5 - d.x; dy = pos.y + 0.5 - d.y;"
		"  dist = sqrt(dx * dx + dy * dy);"
		"  band = (dist - d.z) / p8.z;"
		"  keep = inbox * (1 - step(band, -1)) * (1 - step(1, band)) * step(0.001, dist);"
		"  amount = p8.y * d.w * sin(clamp(band, -1, 1) * 3.14159265) * (1 - abs(band)) * keep;"
		"  sx = sx + dx / max(dist, 0.001) * amount; sy = sy + dy / max(dist, 0.001) * amount;"
		"}"
		"out = mix(under, sample(vec(pos.x + 0.5 + sx, pos.y + 0.5 + sy, 0, 0)), step(0.5, p8.w));" );
	prepare_named ( "drizzle", drizzle_prepare );

	shade_named ( "caustics", caustics_shade );
	prepare_named ( "caustics", caustics_prepare );
}