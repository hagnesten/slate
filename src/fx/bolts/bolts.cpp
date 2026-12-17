#include "fx/bolts/bolts.h"
#include "fx/tools/tools.h"
#include "fx/blend_picks/blend_picks.h"
#include "base/math/math.h"

float fx::bolt_random ( uint32_t index, uint32_t salt, float seed ) {
	float whole = base::floor ( seed );
	uint32_t first = static_cast < uint32_t > ( static_cast < int32_t > ( whole ) );
	float a = noise_at ( index, salt, first );
	float b = noise_at ( index, salt, first + 1u );

	return base::mix ( a, b, seed - whole ) * 2.0f - 1.0f;
}

void fx::bolt_add ( base::list < float >& table, float ax, float ay, float bx, float by, float amplitude, int32_t depth, float fork, float seed, float width, int32_t branch_depth ) {
	base::list < float > points;
	base::list < float > next;
	float length = base::root ( ( bx - ax ) * ( bx - ax ) + ( by - ay ) * ( by - ay ) );
	float amp = amplitude;
	uint32_t salt = static_cast < uint32_t > ( branch_depth ) * 31u + 7u;

	if ( length < 0.5f || table.count ( ) >= bolt_segments * 8 )
		return;

	points.push ( ax );
	points.push ( ay );
	points.push ( bx );
	points.push ( by );

	for ( int32_t level = 0; level < depth; level++ ) {
		next.clear ( );

		for ( int32_t i = 0; i + 3 < points.count ( ); i += 2 ) {
			float px = points [ i ];
			float py = points [ i + 1 ];
			float qx = points [ i + 2 ];
			float qy = points [ i + 3 ];
			float span = base::most ( base::root ( ( qx - px ) * ( qx - px ) + ( qy - py ) * ( qy - py ) ), 0.0001f );
			float shift = amp * bolt_random ( static_cast < uint32_t > ( i / 2 ), salt + static_cast < uint32_t > ( level ), seed );

			next.push ( px );
			next.push ( py );
			next.push ( ( px + qx ) * 0.5f - ( qy - py ) / span * shift );
			next.push ( ( py + qy ) * 0.5f + ( qx - px ) / span * shift );
		}

		next.push ( points [ points.count ( ) - 2 ] );
		next.push ( points [ points.count ( ) - 1 ] );
		points = next;
		amp *= 0.5f;
	}

	for ( int32_t i = 0; i + 3 < points.count ( ) && table.count ( ) < bolt_segments * 8; i += 2 ) {
		table.push ( points [ i ] );
		table.push ( points [ i + 1 ] );
		table.push ( points [ i + 2 ] );
		table.push ( points [ i + 3 ] );
		table.push ( width );
		table.push ( 0.0f );
		table.push ( 0.0f );
		table.push ( 0.0f );
	}

	if ( branch_depth > 0 || fork <= 0.0f )
		return;

	float dx = ( bx - ax ) / length;
	float dy = ( by - ay ) / length;

	for ( int32_t i = 2; i + 2 < points.count ( ); i += 4 ) {
		uint32_t at = static_cast < uint32_t > ( i / 2 );

		if ( noise_at ( at, 97u, static_cast < uint32_t > ( static_cast < int32_t > ( base::floor ( seed ) ) ) ) >= fork )
			continue;

		float turn = ( noise_at ( at, 98u, 5u ) * 2.0f - 1.0f ) * 0.9f;
		float reach = length * ( 0.15f + 0.25f * noise_at ( at, 99u, 5u ) );
		float c = base::cosine ( turn );
		float s = base::sine ( turn );

		bolt_add ( table, points [ i ], points [ i + 1 ], points [ i ] + ( dx * c - dy * s ) * reach, points [ i + 1 ] + ( dx * s + dy * c ) * reach, amplitude * 0.5f, base::most ( depth - 1, 1 ), 0.0f, seed + static_cast < float > ( at ) * 13.0f, width * 0.55f, branch_depth + 1 );
	}
}

float fx::bolt_light ( const base::list < float >& table, float core, float glow, float px, float py, float* glow_out ) {
	float lit = 0.0f;
	float shine = 0.0f;

	for ( int32_t k = 0; k + 7 < table.count ( ); k += 8 ) {
		float ax = table [ k ];
		float ay = table [ k + 1 ];
		float ex = table [ k + 2 ] - ax;
		float ey = table [ k + 3 ] - ay;
		float w = table [ k + 4 ];
		float rx = px - ax;
		float ry = py - ay;
		float t = base::clamp ( ( rx * ex + ry * ey ) / base::most ( ex * ex + ey * ey, 0.000001f ), 0.0f, 1.0f );
		float qx = rx - ex * t;
		float qy = ry - ey * t;
		float d = base::root ( qx * qx + qy * qy );
		float spread = base::most ( glow * w, 0.01f );

		lit = base::most ( lit, base::clamp ( core * w - d + 0.5f, 0.0f, 1.0f ) );
		shine = base::most ( shine, base::exponent ( -d * d / ( 2.0f * spread * spread ) ) );
	}

	*glow_out = shine;

	return lit;
}

void fx::bolt_draw ( draw::canvas& picture, const base::list < float >& table, float core, float glow, const float* core_rgb, const float* glow_rgb ) {
	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float shine = 0.0f;
			float lit = bolt_light ( table, core, glow, static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f, &shine );
			float halo = shine * 0.9f * ( 1.0f - lit );
			float alpha = lit + halo;
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = core_rgb [ c ] * lit + glow_rgb [ c ] * halo + pixel [ c ] * ( 1.0f - alpha );

			pixel [ 3 ] = alpha + pixel [ 3 ] * ( 1.0f - alpha );
		}
	}
}

void fx::beam ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float sx = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float sy = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	float ex = static_cast < float > ( picture.width ) * values [ 1 ] [ 0 ] / 100.0f - sx;
	float ey = static_cast < float > ( picture.height ) * values [ 1 ] [ 1 ] / 100.0f - sy;
	float span = base::clamp ( values [ 2 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float head = base::clamp ( values [ 3 ] [ 0 ] / 100.0f * ( 1.0f + span ), 0.0f, 1.0f );
	float tail = base::clamp ( values [ 3 ] [ 0 ] / 100.0f * ( 1.0f + span ) - span, 0.0f, 1.0f );
	float soft = base::most ( values [ 5 ] [ 0 ] / 100.0f, 0.001f );
	float inside [ 3 ];
	float outside [ 3 ];

	plain_color ( values [ 6 ], inside );
	plain_color ( values [ 7 ], outside );

	if ( head <= tail )
		return;

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float rx = static_cast < float > ( x ) + 0.5f - sx;
			float ry = static_cast < float > ( y ) + 0.5f - sy;
			float t = base::clamp ( ( rx * ex + ry * ey ) / base::most ( ex * ex + ey * ey, 0.000001f ), tail, head );
			float qx = rx - ex * t;
			float qy = ry - ey * t;
			float half = base::most ( base::mix ( values [ 4 ] [ 0 ], values [ 4 ] [ 1 ], t ) * 0.5f, 0.5f );
			float d = base::root ( qx * qx + qy * qy ) / half;
			float alpha = base::clamp ( ( 1.0f - d ) / soft, 0.0f, 1.0f );
			float blend = base::clamp ( d, 0.0f, 1.0f );
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::mix ( inside [ c ], outside [ c ], blend ) * alpha + pixel [ c ] * ( 1.0f - alpha );

			pixel [ 3 ] = alpha + pixel [ 3 ] * ( 1.0f - alpha );
		}
	}
}

void fx::lightning_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, base::list < float >& table ) {
	float ax = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float ay = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	float bx = static_cast < float > ( picture.width ) * values [ 1 ] [ 0 ] / 100.0f;
	float by = static_cast < float > ( picture.height ) * values [ 1 ] [ 1 ] / 100.0f;
	int32_t parts = base::clamp ( static_cast < int32_t > ( base::floor ( values [ 2 ] [ 0 ] + 0.5f ) ), 1, 64 );
	float length = base::root ( ( bx - ax ) * ( bx - ax ) + ( by - ay ) * ( by - ay ) );
	float amp = length * values [ 3 ] [ 0 ] / 100.0f;
	float seed = static_cast < float > ( when.time ) * values [ 5 ] [ 0 ];
	float fork = base::clamp ( values [ 4 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float last_x = ax;
	float last_y = ay;

	table.clear ( );

	if ( length < 0.5f )
		return;

	for ( int32_t k = 1; k <= parts; k++ ) {
		float along = static_cast < float > ( k ) / static_cast < float > ( parts );
		float shift = k == parts ? 0.0f : amp * bolt_random ( static_cast < uint32_t > ( k ), 3u, seed );
		float x = ax + ( bx - ax ) * along - ( by - ay ) / length * shift;
		float y = ay + ( by - ay ) * along + ( bx - ax ) / length * shift;

		bolt_add ( table, last_x, last_y, x, y, amp / static_cast < float > ( parts ) * 1.5f, 3, fork, seed + static_cast < float > ( k ) * 7.0f, 1.0f, 0 );
		last_x = x;
		last_y = y;
	}
}

void fx::lightning ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	float glow [ 3 ];
	const float white [ 3 ] = { 1.0f, 1.0f, 1.0f };
	float width = base::most ( values [ 6 ] [ 0 ], 0.1f );

	lightning_table ( picture, values, when, table );
	plain_color ( values [ 7 ], glow );
	bolt_draw ( picture, table, width * 0.5f, width * 3.0f, white, glow );
}

void fx::lightning_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	float width = base::most ( values [ 6 ] [ 0 ], 0.1f );

	lightning_table ( picture, values, when, table );
	extra [ 0 ] = static_cast < float > ( table.count ( ) / 8 );
	extra [ 1 ] = width * 0.5f;
	extra [ 2 ] = width * 3.0f;
	plain_color ( values [ 7 ], extra + 4 );
	extra [ 8 ] = 1.0f;
	extra [ 9 ] = 1.0f;
	extra [ 10 ] = 1.0f;
}

void fx::advanced_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, base::list < float >& table ) {
	int32_t type = base::clamp ( static_cast < int32_t > ( base::floor ( values [ 0 ] [ 0 ] + 0.5f ) ), 0, 7 );
	float ox = static_cast < float > ( picture.width ) * values [ 1 ] [ 0 ] / 100.0f;
	float oy = static_cast < float > ( picture.height ) * values [ 1 ] [ 1 ] / 100.0f;
	float tx = static_cast < float > ( picture.width ) * values [ 2 ] [ 0 ] / 100.0f;
	float ty = static_cast < float > ( picture.height ) * values [ 2 ] [ 1 ] / 100.0f;
	float seed = values [ 3 ] [ 0 ];
	float fork = base::clamp ( values [ 7 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float length = base::most ( base::root ( ( tx - ox ) * ( tx - ox ) + ( ty - oy ) * ( ty - oy ) ), 1.0f );
	float amp = length * ( type == 2 ? 0.16f : 0.08f );

	table.clear ( );

	if ( type == 0 )
		bolt_add ( table, ox, oy, ox + ( tx - ox ) * 1.5f, oy + ( ty - oy ) * 1.5f, amp * 1.5f, 6, fork, seed, 1.0f, 0 );
	else if ( type == 1 || type == 2 )
		bolt_add ( table, ox, oy, tx, ty, amp, 6, type == 2 ? base::most ( fork, 0.5f ) : fork, seed, 1.0f, 0 );
	else if ( type == 3 ) {
		bolt_add ( table, ox, oy, tx, ty, amp, 6, fork, seed, 1.0f, 0 );
		bolt_add ( table, tx, ty, tx + ( tx - ox ) * 0.6f + ( ty - oy ) * 0.5f, ty - ( ty - oy ) * 0.6f + ( tx - ox ) * 0.5f, amp * 0.6f, 5, fork, seed + 50.0f, 0.8f, 0 );
	} else if ( type == 4 || type == 5 ) {
		int32_t count = type == 4 ? 6 : 4;

		for ( int32_t k = 0; k < count; k++ ) {
			float turn = type == 4 ? static_cast < float > ( k ) / static_cast < float > ( count ) * 2.0f * base::pi : noise_at ( static_cast < uint32_t > ( k ), 61u, static_cast < uint32_t > ( static_cast < int32_t > ( base::floor ( seed ) ) ) ) * 2.0f * base::pi;
			float reach = type == 4 ? length : length * ( 0.4f + 0.6f * noise_at ( static_cast < uint32_t > ( k ), 62u, static_cast < uint32_t > ( static_cast < int32_t > ( base::floor ( seed ) ) ) ) );

			bolt_add ( table, ox, oy, ox + base::cosine ( turn ) * reach, oy + base::sine ( turn ) * reach, amp, 5, fork, seed + static_cast < float > ( k ) * 17.0f, 1.0f, 0 );
		}
	} else if ( type == 6 ) {
		float drop = base::most ( static_cast < float > ( picture.height ) - oy, 1.0f );

		bolt_add ( table, ox, oy, ox, oy + drop, drop * 0.08f, 6, fork, seed, 1.0f, 0 );
	} else {
		float mx = ( ox + tx ) * 0.5f + bolt_random ( 1u, 63u, seed ) * length * 0.1f;
		float my = ( oy + ty ) * 0.5f + bolt_random ( 2u, 63u, seed ) * length * 0.1f;

		bolt_add ( table, ox, oy, mx, my, amp * 0.6f, 5, fork, seed, 1.0f, 0 );
		bolt_add ( table, tx, ty, mx, my, amp * 0.6f, 5, fork, seed + 30.0f, 1.0f, 0 );
	}
}

void fx::advanced_lightning ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	float glow [ 3 ];
	const float white [ 3 ] = { 1.0f, 1.0f, 1.0f };

	advanced_table ( picture, values, when, table );
	plain_color ( values [ 6 ], glow );
	bolt_draw ( picture, table, base::most ( values [ 4 ] [ 0 ], 0.05f ), base::most ( values [ 5 ] [ 0 ], 0.05f ), white, glow );
}

void fx::advanced_lightning_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	advanced_table ( picture, values, when, table );
	extra [ 0 ] = static_cast < float > ( table.count ( ) / 8 );
	extra [ 1 ] = base::most ( values [ 4 ] [ 0 ], 0.05f );
	extra [ 2 ] = base::most ( values [ 5 ] [ 0 ], 0.05f );
	plain_color ( values [ 6 ], extra + 4 );
	extra [ 8 ] = 1.0f;
	extra [ 9 ] = 1.0f;
	extra [ 10 ] = 1.0f;
}

void fx::bolts_add ( ) {
	const char* const bolt_shade =
		"px = pos.x + 0.5; py = pos.y + 0.5; lit = 0; shine = 0;"
		"repeat k from 0 to p8.x - 1 {"
		"  s = item(k * 2); w = item(k * 2 + 1).x;"
		"  ex = s.z - s.x; ey = s.w - s.y; rx = px - s.x; ry = py - s.y;"
		"  t = clamp((rx * ex + ry * ey) / max(ex * ex + ey * ey, 0.000001), 0, 1);"
		"  qx = rx - ex * t; qy = ry - ey * t; d = sqrt(qx * qx + qy * qy);"
		"  spread = max(p8.z * w, 0.01);"
		"  lit = max(lit, clamp(p8.y * w - d + 0.5, 0, 1));"
		"  shine = max(shine, exp2(-d * d / (2 * spread * spread) * 1.44269504));"
		"}"
		"halo = shine * 0.9 * (1 - lit); alpha = lit + halo;"
		"rgb = vec(p10.x, p10.y, p10.z, 0) * lit + vec(p9.x, p9.y, p9.z, 0) * halo + under * (1 - alpha);"
		"out = vec(rgb.x, rgb.y, rgb.z, alpha + under.w * (1 - alpha));";
	kind& ray = catalog_add ( "beam", "Beam", "Generate", "Fires a beam of light along a line from a start to an end point, with its length, travel, thickness at each end, softness and inside and outside colors.", beam );

	with_point ( ray, "start", 20.0f, 50.0f, "Where the beam starts, in percent of width and height" );
	with_point ( ray, "end", 80.0f, 50.0f, "Where it ends, in percent of width and height" );
	with_number ( ray, "length", 30.0f, 0.0f, 100.0f, "Length of the beam as a share of the line, in percent" );
	with_number ( ray, "time", 50.0f, 0.0f, 100.0f, "How far the beam has travelled, in percent; key it to fire" );
	with_point ( ray, "thickness", 20.0f, 20.0f, "Thickness at the start and at the end, in pixels" );
	with_number ( ray, "softness", 40.0f, 0.0f, 100.0f, "Share of the edge that fades, in percent" );
	with_color ( ray, "inside_color", 0xFFFFFF, "Color along the middle" );
	with_color ( ray, "outside_color", 0x4FA3FF, "Color at the edge" );
	with_shade ( ray,
		"spot = pos + 0.5; area = size;"
		"sx = area.x * p0.x / 100; sy = area.y * p0.y / 100; ex = area.x * p1.x / 100 - sx; ey = area.y * p1.y / 100 - sy;"
		"span = clamp(p2.x / 100, 0, 1); head = clamp(p3.x / 100 * (1 + span), 0, 1); tail = clamp(p3.x / 100 * (1 + span) - span, 0, 1);"
		"rx = spot.x - sx; ry = spot.y - sy;"
		"t = clamp((rx * ex + ry * ey) / max(ex * ex + ey * ey, 0.000001), tail, head);"
		"qx = rx - ex * t; qy = ry - ey * t;"
		"half = max(mix(p4.x, p4.y, t) * 0.5, 0.5);"
		"d = sqrt(qx * qx + qy * qy) / half;"
		"alpha = clamp((1 - d) / max(p5.x / 100, 0.001), 0, 1) * (1 - step(head, tail));"
		"c = mix(decode(p6), decode(p7), clamp(d, 0, 1));"
		"rgb = c * alpha + under * (1 - alpha);"
		"out = vec(rgb.x, rgb.y, rgb.z, alpha + under.w * (1 - alpha));" );

	kind& bolt = catalog_add ( "lightning", "Lightning", "Generate", "Draws a branching bolt of lightning between two points that flickers and rewrites itself over time.", lightning );

	with_point ( bolt, "start", 20.0f, 25.0f, "Where the bolt starts, in percent of width and height" );
	with_point ( bolt, "end", 80.0f, 75.0f, "Where it ends, in percent of width and height" );
	with_number ( bolt, "segments", 7.0f, 1.0f, 64.0f, "Number of main zigzags" );
	with_number ( bolt, "amplitude", 10.0f, 0.0f, 100.0f, "How far the bolt strays from the line, in percent of its length" );
	with_number ( bolt, "branching", 25.0f, 0.0f, 100.0f, "Chance of a branch at each bend, in percent" );
	with_number ( bolt, "speed", 10.0f, 0.0f, 1000.0f, "How fast the bolt changes shape, per second" );
	with_number ( bolt, "width", 3.0f, 0.1f, 500.0f, "Width of the bright core in pixels" );
	with_color ( bolt, "outside_color", 0x5A78FF, "Color of the glow" );
	with_shade ( bolt, bolt_shade );
	prepare_named ( "lightning", lightning_prepare );

	kind& storm = catalog_add ( "advanced_lightning", "Advanced lightning", "Generate", "Lightning that strikes, breaks, bounces, spreads in all directions, falls straight down or meets in the middle, with a core, a glow, forks and an evolving conductivity.", advanced_lightning );

	with_number ( storm, "type", 1.0f, 0.0f, 7.0f, "0 direction, 1 strike, 2 breaking, 3 bounce, 4 omni, 5 anywhere, 6 vertical, 7 two-way strike" );
	with_point ( storm, "origin", 50.0f, 10.0f, "Where the lightning starts, in percent of width and height" );
	with_point ( storm, "direction", 50.0f, 85.0f, "Where it heads or strikes, in percent of width and height" );
	with_number ( storm, "conductivity", 10.0f, 0.0f, 100000.0f, "Key this to make the lightning wander smoothly from one shape to the next" );
	with_number ( storm, "core_radius", 3.0f, 0.05f, 500.0f, "Radius of the bright core in pixels" );
	with_number ( storm, "glow_radius", 20.0f, 0.05f, 2000.0f, "Radius of the glow in pixels" );
	with_color ( storm, "glow_color", 0x8C64FF, "Color of the glow" );
	with_number ( storm, "forking", 25.0f, 0.0f, 100.0f, "Chance of a fork at each bend, in percent" );
	with_shade ( storm, bolt_shade );
	prepare_named ( "advanced_lightning", advanced_lightning_prepare );
}