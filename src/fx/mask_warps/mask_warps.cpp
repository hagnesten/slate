#include "fx/mask_warps/mask_warps.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::outline_resample ( const draw::outline& from, int32_t count, base::list < float >& out ) {
	int32_t end = from.ends.empty ( ) ? from.xs.count ( ) : from.ends [ 0 ];
	bool closed = from.open.empty ( ) || !from.open [ 0 ];
	int32_t edges = closed ? end : end - 1;
	float total = 0.0f;

	out.clear ( );

	if ( end < 1 || count < 1 )
		return;

	for ( int32_t i = 0; i < edges; i++ ) {
		int32_t next = ( i + 1 ) % end;
		float dx = from.xs [ next ] - from.xs [ i ];
		float dy = from.ys [ next ] - from.ys [ i ];

		total += base::root ( dx * dx + dy * dy );
	}

	int32_t edge = 0;
	float walked = 0.0f;

	for ( int32_t k = 0; k < count; k++ ) {
		float wanted = closed ? total * static_cast < float > ( k ) / static_cast < float > ( count ) : total * static_cast < float > ( k ) / static_cast < float > ( base::most ( count - 1, 1 ) );
		float x = from.xs [ 0 ];
		float y = from.ys [ 0 ];

		while ( edge < edges ) {
			int32_t next = ( edge + 1 ) % end;
			float dx = from.xs [ next ] - from.xs [ edge ];
			float dy = from.ys [ next ] - from.ys [ edge ];
			float length = base::root ( dx * dx + dy * dy );

			if ( walked + length >= wanted || edge == edges - 1 ) {
				float part = length > 0.0f ? base::clamp ( ( wanted - walked ) / length, 0.0f, 1.0f ) : 0.0f;

				x = from.xs [ edge ] + dx * part;
				y = from.ys [ edge ] + dy * part;

				break;
			}

			walked += length;
			edge++;
		}

		out.push ( x );
		out.push ( y );
	}
}

void fx::liquify_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	draw::outline path;
	base::list < float > points;
	int32_t tool = base::clamp ( static_cast < int32_t > ( base::floor ( values [ 0 ] [ 0 ] + 0.5f ) ), 0, 7 );
	float radius = base::most ( values [ 2 ] [ 0 ], 1.0f );
	float spacing = base::most ( radius * 0.25f, 1.0f );
	uint32_t seed = static_cast < uint32_t > ( base::clamp ( values [ 6 ] [ 0 ], 0.0f, 100000.0f ) ) * 7919u + 211u;

	table.clear ( );
	extra [ 0 ] = 0.0f;
	extra [ 1 ] = radius;
	extra [ 2 ] = base::clamp ( values [ 3 ] [ 0 ] / 100.0f, 0.0f, 1.0f ) * values [ 4 ] [ 0 ] / 100.0f;
	extra [ 3 ] = spacing;
	extra [ 4 ] = static_cast < float > ( tool );
	extra [ 5 ] = values [ 5 ] [ 0 ] / 100.0f;

	if ( !when.fetch_mask || !when.fetch_mask ( when.from, static_cast < int32_t > ( values [ 1 ] [ 0 ] + 0.5f ), when.time, path ) )
		return;

	int32_t end = path.ends.empty ( ) ? path.xs.count ( ) : path.ends [ 0 ];
	bool closed = path.open.empty ( ) || !path.open [ 0 ];
	float length = 0.0f;

	for ( int32_t i = 0; i < ( closed ? end : end - 1 ); i++ ) {
		float dx = path.xs [ ( i + 1 ) % end ] - path.xs [ i ];
		float dy = path.ys [ ( i + 1 ) % end ] - path.ys [ i ];

		length += base::root ( dx * dx + dy * dy );
	}

	int32_t count = base::clamp ( static_cast < int32_t > ( length / spacing ) + 1, 1, liquify_dabs );

	outline_resample ( path, count, points );

	for ( int32_t k = 0; k < count; k++ ) {
		int32_t ahead = closed ? ( k + 1 ) % count : base::least ( k + 1, count - 1 );
		int32_t behind = closed ? ( k + count - 1 ) % count : base::most ( k - 1, 0 );
		float tx = points [ ahead * 2 ] - points [ behind * 2 ];
		float ty = points [ ahead * 2 + 1 ] - points [ behind * 2 + 1 ];
		float size = base::root ( tx * tx + ty * ty );

		tx = size > 0.000001f ? tx / size : 1.0f;
		ty = size > 0.000001f ? ty / size : 0.0f;

		float vx = tool == 6 ? -ty : tx;
		float vy = tool == 6 ? tx : ty;

		if ( tool == 1 ) {
			float angle = noise_at ( static_cast < uint32_t > ( k ), 1u, seed ) * 2.0f * base::pi;

			vx = base::cosine ( angle );
			vy = base::sine ( angle );
		}

		table.push ( points [ k * 2 ] );
		table.push ( points [ k * 2 + 1 ] );
		table.push ( vx );
		table.push ( vy );
	}

	extra [ 0 ] = static_cast < float > ( count );
}

void fx::liquify_shift ( const base::list < float >& table, const float* extra, float px, float py, float* out ) {
	int32_t count = static_cast < int32_t > ( extra [ 0 ] );
	float radius = extra [ 1 ];
	float strength = extra [ 2 ];
	float spacing = extra [ 3 ];
	float tool = extra [ 4 ];
	float sum_x = 0.0f;
	float sum_y = 0.0f;

	for ( int32_t i = 0; i < count; i++ ) {
		const float* dab = table.data ( ) + i * 4;
		float rx = px - dab [ 0 ];
		float ry = py - dab [ 1 ];
		float d = base::root ( rx * rx + ry * ry ) / radius;
		float fade = base::most ( 1.0f - d * d, 0.0f );
		float w = fade * fade * strength;
		float a = w * 0.5f * ( tool < 2.5f ? 1.0f : -1.0f );
		float c = base::cosine ( a );
		float s = base::sine ( a );
		float along = rx * dab [ 2 ] + ry * dab [ 3 ];
		float dx = 0.0f;
		float dy = 0.0f;

		if ( tool < 0.5f ) {
			dx = -dab [ 2 ] * spacing * w;
			dy = -dab [ 3 ] * spacing * w;
		} else if ( tool < 1.5f ) {
			dx = dab [ 2 ] * spacing * w * extra [ 5 ];
			dy = dab [ 3 ] * spacing * w * extra [ 5 ];
		} else if ( tool < 3.5f ) {
			dx = rx * c + ry * s - rx;
			dy = -rx * s + ry * c - ry;
		} else if ( tool < 4.5f ) {
			dx = rx * w * 0.25f;
			dy = ry * w * 0.25f;
		} else if ( tool < 5.5f ) {
			dx = -rx * w * 0.25f;
			dy = -ry * w * 0.25f;
		} else if ( tool < 6.5f ) {
			dx = dab [ 2 ] * spacing * w;
			dy = dab [ 3 ] * spacing * w;
		} else {
			dx = ( 2.0f * along * dab [ 2 ] - 2.0f * rx ) * w;
			dy = ( 2.0f * along * dab [ 3 ] - 2.0f * ry ) * w;
		}

		sum_x += dx;
		sum_y += dy;
	}

	out [ 0 ] = sum_x;
	out [ 1 ] = sum_y;
}

void fx::liquify ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	draw::canvas source;
	float extra [ 8 ] = { };

	liquify_table ( picture, values, when, extra, table );

	if ( extra [ 0 ] < 0.5f )
		return;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;
			float shift [ 2 ];

			liquify_shift ( table, extra, px, py, shift );
			draw::canvas_sample ( source, px + shift [ 0 ], py + shift [ 1 ], picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::liquify_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	liquify_table ( picture, values, when, extra, table );
}

void fx::reshape_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	draw::outline from;
	draw::outline to;
	draw::outline fence;
	base::list < float > start;
	base::list < float > goal;
	base::list < float > edge;
	float amount = base::clamp ( values [ 3 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	bool fenced = values [ 2 ] [ 0 ] >= 0.5f && when.fetch_mask && when.fetch_mask ( when.from, static_cast < int32_t > ( values [ 2 ] [ 0 ] + 0.5f ), when.time, fence );

	table.clear ( );
	extra [ 0 ] = 0.0f;
	extra [ 1 ] = 1.0f;
	extra [ 2 ] = base::most ( values [ 4 ] [ 0 ], 0.5f );
	extra [ 3 ] = 0.0f;

	if ( !when.fetch_mask || !when.fetch_mask ( when.from, static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), when.time, from ) || !when.fetch_mask ( when.from, static_cast < int32_t > ( values [ 1 ] [ 0 ] + 0.5f ), when.time, to ) )
		return;

	outline_resample ( from, reshape_points, start );
	outline_resample ( to, reshape_points, goal );

	float around = 0.0f;

	for ( int32_t k = 0; k < reshape_points; k++ ) {
		float tx = base::mix ( start [ k * 2 ], goal [ k * 2 ], amount );
		float ty = base::mix ( start [ k * 2 + 1 ], goal [ k * 2 + 1 ], amount );
		int32_t next = ( k + 1 ) % reshape_points;
		float nx = base::mix ( start [ next * 2 ], goal [ next * 2 ], amount );
		float ny = base::mix ( start [ next * 2 + 1 ], goal [ next * 2 + 1 ], amount );

		around += base::root ( ( nx - tx ) * ( nx - tx ) + ( ny - ty ) * ( ny - ty ) );
		table.push ( tx );
		table.push ( ty );
		table.push ( start [ k * 2 ] - tx );
		table.push ( start [ k * 2 + 1 ] - ty );
	}

	if ( fenced ) {
		outline_resample ( fence, reshape_points, edge );

		for ( int32_t k = 0; k < reshape_points; k++ ) {
			table.push ( edge [ k * 2 ] );
			table.push ( edge [ k * 2 + 1 ] );
			table.push ( 0.0f );
			table.push ( 0.0f );
		}
	}

	extra [ 0 ] = static_cast < float > ( reshape_points );
	extra [ 1 ] = base::most ( around / static_cast < float > ( reshape_points ), 1.0f );
	extra [ 3 ] = fenced ? 1.0f : 0.0f;
}

void fx::reshape_shift ( const base::list < float >& table, const float* extra, float px, float py, float* out ) {
	int32_t count = static_cast < int32_t > ( extra [ 0 ] );
	float soft = extra [ 1 ] * extra [ 1 ];
	float crossings = 0.0f;
	float fence_crossings = 0.0f;
	float nearest = 1.0e30f;
	float sum_w = 0.0f;
	float sum_x = 0.0f;
	float sum_y = 0.0f;

	for ( int32_t k = 0; k < count; k++ ) {
		const float* a = table.data ( ) + k * 4;
		const float* b = table.data ( ) + ( ( k + 1 ) % count ) * 4;
		float rx = px - a [ 0 ];
		float ry = py - a [ 1 ];
		float w = 1.0f / ( rx * rx + ry * ry + soft );
		float ex = b [ 0 ] - a [ 0 ];
		float ey = b [ 1 ] - a [ 1 ];
		float t = base::clamp ( ( rx * ex + ry * ey ) / base::most ( ex * ex + ey * ey, 0.000000001f ), 0.0f, 1.0f );
		float qx = rx - ex * t;
		float qy = ry - ey * t;
		float rise = base::absolute ( ey ) <= 0.000000001f ? 1.0f : ey;
		float differ = base::absolute ( ( a [ 1 ] > py ? 1.0f : 0.0f ) - ( b [ 1 ] > py ? 1.0f : 0.0f ) );
		float cross_x = a [ 0 ] + ( py - a [ 1 ] ) * ex / rise;

		sum_w += w;
		sum_x += a [ 2 ] * w;
		sum_y += a [ 3 ] * w;
		nearest = base::least ( nearest, qx * qx + qy * qy );
		crossings += differ * ( px < cross_x ? 1.0f : 0.0f );
	}

	for ( int32_t k = 0; extra [ 3 ] > 0.5f && k < count; k++ ) {
		const float* a = table.data ( ) + ( count + k ) * 4;
		const float* b = table.data ( ) + ( count + ( k + 1 ) % count ) * 4;
		float ex = b [ 0 ] - a [ 0 ];
		float ey = b [ 1 ] - a [ 1 ];
		float rise = base::absolute ( ey ) <= 0.000000001f ? 1.0f : ey;
		float differ = base::absolute ( ( a [ 1 ] > py ? 1.0f : 0.0f ) - ( b [ 1 ] > py ? 1.0f : 0.0f ) );
		float cross_x = a [ 0 ] + ( py - a [ 1 ] ) * ex / rise;

		fence_crossings += differ * ( px < cross_x ? 1.0f : 0.0f );
	}

	float inside = crossings * 0.5f - base::floor ( crossings * 0.5f ) > 0.25f ? 1.0f : 0.0f;
	float fenced = extra [ 3 ] > 0.5f ? ( fence_crossings * 0.5f - base::floor ( fence_crossings * 0.5f ) > 0.25f ? 1.0f : 0.0f ) : 1.0f;
	float reach = base::clamp ( 1.0f - base::root ( nearest ) / extra [ 2 ], 0.0f, 1.0f );
	float fall = base::most ( inside, reach * reach * ( 3.0f - 2.0f * reach ) ) * fenced;

	out [ 0 ] = count > 0 ? sum_x / sum_w * fall : 0.0f;
	out [ 1 ] = count > 0 ? sum_y / sum_w * fall : 0.0f;
}

void fx::reshape ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	draw::canvas source;
	float extra [ 8 ] = { };

	reshape_table ( picture, values, when, extra, table );

	if ( extra [ 0 ] < 0.5f )
		return;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;
			float shift [ 2 ];

			reshape_shift ( table, extra, px, py, shift );
			draw::canvas_sample ( source, px + shift [ 0 ], py + shift [ 1 ], picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::reshape_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	reshape_table ( picture, values, when, extra, table );
}

void fx::mask_warps_add ( ) {
	kind& liquid = catalog_add ( "liquify", "Liquify", "Distort", "Paints a distortion along one of the layer's masks as a brush stroke: push, turbulence, twirl either way, pucker, bloat, shift or reflect.", liquify );

	with_number ( liquid, "tool", 0.0f, 0.0f, 7.0f, "0 warp, 1 turbulence, 2 twirl clockwise, 3 twirl counterclockwise, 4 pucker, 5 bloat, 6 shift pixels, 7 reflection" );
	with_number ( liquid, "mask", 1.0f, 1.0f, 100.0f, "Mask whose path is the brush stroke, counting from 1" );
	with_number ( liquid, "brush_size", 64.0f, 1.0f, 2000.0f, "Radius of the brush in pixels" );
	with_number ( liquid, "brush_pressure", 50.0f, 0.0f, 100.0f, "How hard each dab of the brush works, in percent" );
	with_number ( liquid, "distortion", 100.0f, -400.0f, 400.0f, "Overall strength, in percent; key it to grow the distortion in" );
	with_number ( liquid, "turbulent_jitter", 50.0f, 0.0f, 100.0f, "How far the turbulence tool scatters, in percent" );
	with_number ( liquid, "seed", 1.0f, 0.0f, 100000.0f, "Picks a different turbulence" );
	with_shade ( liquid,
		"px = pos.x + 0.5; py = pos.y + 0.5; sx = 0; sy = 0; tool = p8.w; r = p8.y; k = p8.z; gap = p8.w;"
		"tool = p9.x; gap = p8.w; jitter = p9.y;"
		"repeat i from 0 to p8.x - 1 {"
		"  dab = item(i); rx = px - dab.x; ry = py - dab.y;"
		"  d = sqrt(rx * rx + ry * ry) / r; fade = max(1 - d * d, 0); w = fade * fade * k;"
		"  a = w * 0.5 * (1 - 2 * step(2.5, tool)); c = cos(a); s = sin(a);"
		"  along = rx * dab.z + ry * dab.w;"
		"  dx = -dab.z * gap * w; dy = -dab.w * gap * w;"
		"  t = step(0.5, tool); dx = mix(dx, dab.z * gap * w * jitter, t); dy = mix(dy, dab.w * gap * w * jitter, t);"
		"  t = step(1.5, tool); dx = mix(dx, rx * c + ry * s - rx, t); dy = mix(dy, -rx * s + ry * c - ry, t);"
		"  t = step(3.5, tool); dx = mix(dx, rx * w * 0.25, t); dy = mix(dy, ry * w * 0.25, t);"
		"  t = step(4.5, tool); dx = mix(dx, -rx * w * 0.25, t); dy = mix(dy, -ry * w * 0.25, t);"
		"  t = step(5.5, tool); dx = mix(dx, dab.z * gap * w, t); dy = mix(dy, dab.w * gap * w, t);"
		"  t = step(6.5, tool); dx = mix(dx, (2 * along * dab.z - 2 * rx) * w, t); dy = mix(dy, (2 * along * dab.w - 2 * ry) * w, t);"
		"  sx = sx + dx; sy = sy + dy;"
		"}"
		"out = mix(under, sample(vec(px + sx, py + sy, 0, 0)), step(0.5, p8.x));" );
	prepare_named ( "liquify", liquify_prepare );

	kind& shape = catalog_add ( "reshape", "Reshape", "Distort", "Moves what lies inside one mask into the shape of another, easing the rest of the picture along, with an optional boundary mask that holds everything outside it still.", reshape );

	with_number ( shape, "source_mask", 1.0f, 1.0f, 100.0f, "Mask around the area to move, counting from 1" );
	with_number ( shape, "destination_mask", 2.0f, 1.0f, 100.0f, "Mask with the shape it moves into, counting from 1" );
	with_number ( shape, "boundary_mask", 0.0f, 0.0f, 100.0f, "Mask outside which nothing moves; 0 for none" );
	with_number ( shape, "percent", 100.0f, 0.0f, 100.0f, "How far along the change is, in percent" );
	with_number ( shape, "elasticity", 60.0f, 0.5f, 10000.0f, "How far outside the shape the movement eases out, in pixels" );
	with_shade ( shape,
		"px = pos.x + 0.5; py = pos.y + 0.5; n = p8.x; soft = p8.y * p8.y;"
		"cross = 0; fcross = 0; near = 1000000000000; sw = 0; sx = 0; sy = 0;"
		"repeat k from 0 to n - 1 {"
		"  a = item(k); b = item(k + 1 - n * step(n - 1.5, k));"
		"  rx = px - a.x; ry = py - a.y; w = 1 / (rx * rx + ry * ry + soft);"
		"  ex = b.x - a.x; ey = b.y - a.y;"
		"  t = clamp((rx * ex + ry * ey) / max(ex * ex + ey * ey, 0.000000001), 0, 1);"
		"  qx = rx - ex * t; qy = ry - ey * t;"
		"  rise = mix(ey, 1, step(abs(ey), 0.000000001));"
		"  differ = abs((1 - step(a.y, py)) - (1 - step(b.y, py)));"
		"  cx = a.x + (py - a.y) * ex / rise;"
		"  sw = sw + w; sx = sx + a.z * w; sy = sy + a.w * w;"
		"  near = min(near, qx * qx + qy * qy);"
		"  cross = cross + differ * (1 - step(cx, px));"
		"}"
		"repeat k from 0 to (n - 1) * step(0.5, p8.w) {"
		"  a = item(n + k); b = item(n + k + 1 - n * step(n - 1.5, k));"
		"  ex = b.x - a.x; ey = b.y - a.y;"
		"  rise = mix(ey, 1, step(abs(ey), 0.000000001));"
		"  differ = abs((1 - step(a.y, py)) - (1 - step(b.y, py)));"
		"  cx = a.x + (py - a.y) * ex / rise;"
		"  fcross = fcross + differ * (1 - step(cx, px)) * step(0.5, p8.w);"
		"}"
		"inside = step(0.25, cross * 0.5 - floor(cross * 0.5));"
		"fenced = mix(1, step(0.25, fcross * 0.5 - floor(fcross * 0.5)), step(0.5, p8.w));"
		"reach = clamp(1 - sqrt(near) / p8.z, 0, 1);"
		"fall = max(inside, reach * reach * (3 - 2 * reach)) * fenced;"
		"ox = sx / max(sw, 0.000000000000000000000000000001) * fall; oy = sy / max(sw, 0.000000000000000000000000000001) * fall;"
		"out = mix(under, sample(vec(px + ox, py + oy, 0, 0)), step(0.5, n));" );
	prepare_named ( "reshape", reshape_prepare );
}