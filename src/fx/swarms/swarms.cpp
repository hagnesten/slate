#include "fx/swarms/swarms.h"
#include "fx/simulate/simulate.h"
#include "fx/blend_picks/blend_picks.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::mercury_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	float px = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float py = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	float radius = base::most ( values [ 1 ] [ 0 ], 0.5f );
	double rate = values [ 2 ] [ 0 ];
	double life = base::most ( values [ 3 ] [ 0 ], 0.05f );
	float speed = values [ 4 ] [ 0 ];
	float gravity = values [ 5 ] [ 0 ];
	float reach = radius * base::most ( values [ 7 ] [ 0 ], 0.1f );
	float turn = values [ 6 ] [ 0 ] * base::pi / 180.0f;
	float seen [ 4 ];

	table.clear ( );
	turn -= 2.0f * base::pi * base::floor ( turn / ( 2.0f * base::pi ) );

	if ( rate > 0.0 && when.time >= 0.0 ) {
		int32_t first = static_cast < int32_t > ( base::most ( base::ceil ( static_cast < float > ( ( when.time - life ) * rate ) ), 0.0f ) );
		int32_t last = static_cast < int32_t > ( base::floor ( static_cast < float > ( when.time * rate ) ) );

		first = base::most ( first, last - ( mercury_most - 1 ) );

		for ( int32_t k = first; k <= last; k++ ) {
			uint32_t n = static_cast < uint32_t > ( k );
			float age = static_cast < float > ( when.time - static_cast < double > ( k ) / rate );
			float angle = -base::pi * 0.5f + ( noise_at ( n, 1u, 23u ) * 2.0f - 1.0f ) * 1.0471976f;
			float pace = speed * ( 0.6f + 0.4f * noise_at ( n, 2u, 23u ) );
			float shrink = 1.0f - 0.3f * base::clamp ( age / static_cast < float > ( life ), 0.0f, 1.0f );
			float size = reach * shrink;

			table.push ( px + base::cosine ( angle ) * pace * age );
			table.push ( py + base::sine ( angle ) * pace * age + 0.5f * gravity * age * age );
			table.push ( size * size );
			table.push ( 0.0f );
		}
	}

	draw::canvas_sample ( picture, px, py, seen );

	extra [ 0 ] = static_cast < float > ( table.count ( ) / 4 );
	extra [ 1 ] = base::cosine ( turn ) * 0.70710678f;
	extra [ 2 ] = base::sine ( turn ) * 0.70710678f;
	extra [ 3 ] = radius;

	for ( int32_t c = 0; c < 3; c++ )
		extra [ 4 + c ] = seen [ 3 ] > 0.0001f ? seen [ c ] / seen [ 3 ] : 0.7f;

	extra [ 7 ] = 0.0f;
}

void fx::mercury_shade ( const base::list < float >& table, const float* extra, float px, float py, float* out ) {
	int32_t count = static_cast < int32_t > ( extra [ 0 ] );
	float field = 0.0f;
	float gx = 0.0f;
	float gy = 0.0f;

	for ( int32_t k = 0; k < count; k++ ) {
		const float* b = table.data ( ) + k * 4;
		float dx = px - b [ 0 ];
		float dy = py - b [ 1 ];
		float under = dx * dx + dy * dy + 1.0f;

		field += b [ 2 ] / under;
		gx += -2.0f * b [ 2 ] * dx / ( under * under );
		gy += -2.0f * b [ 2 ] * dy / ( under * under );
	}

	float alpha = base::clamp ( ( field - 1.0f ) * 4.0f + 0.5f, 0.0f, 1.0f );
	float nx = -gx / base::most ( field, 0.0001f ) * extra [ 3 ] * 0.5f;
	float ny = -gy / base::most ( field, 0.0001f ) * extra [ 3 ] * 0.5f;
	float inverse = 1.0f / base::root ( nx * nx + ny * ny + 1.0f );
	float lit = base::most ( ( nx * extra [ 1 ] + ny * extra [ 2 ] + 0.70710678f ) * inverse, 0.0f );
	float hz = 1.70710678f;
	float size = base::root ( extra [ 1 ] * extra [ 1 ] + extra [ 2 ] * extra [ 2 ] + hz * hz );
	float shine = base::power ( base::most ( ( nx * extra [ 1 ] / size + ny * extra [ 2 ] / size + hz / size ) * inverse, 0.0f ), 40.0f );

	for ( int32_t c = 0; c < 3; c++ )
		out [ c ] = base::clamp ( extra [ 4 + c ] * ( 0.3f + 0.7f * lit ) + shine * 0.8f, 0.0f, 1.0f ) * alpha;

	out [ 3 ] = alpha;
}

void fx::mr_mercury ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	float extra [ 8 ];

	mercury_table ( picture, values, when, extra, table );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float blob [ 4 ];
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			mercury_shade ( table, extra, static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f, blob );

			for ( int32_t c = 0; c < 4; c++ )
				pixel [ c ] = blob [ c ] + pixel [ c ] * ( 1.0f - blob [ 3 ] );
		}
	}
}

void fx::mr_mercury_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	mercury_table ( picture, values, when, extra, table );

	if ( table.empty ( ) ) {
		table.push ( 0.0f );
		table.push ( 0.0f );
		table.push ( 0.0f );
		table.push ( 0.0f );
	}
}

void fx::foam_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	float px = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float py = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	float size = base::most ( values [ 1 ] [ 0 ], 0.5f );
	double rate = values [ 2 ] [ 0 ];
	double life = base::most ( values [ 3 ] [ 0 ], 0.05f );
	float rise = values [ 4 ] [ 0 ];
	float wobble = values [ 5 ] [ 0 ];
	uint32_t seed = static_cast < uint32_t > ( base::clamp ( values [ 7 ] [ 0 ], 0.0f, 100000.0f ) ) * 7919u + 13u;

	table.clear ( );

	if ( rate > 0.0 && when.time >= 0.0 ) {
		int32_t first = static_cast < int32_t > ( base::most ( base::ceil ( static_cast < float > ( ( when.time - life ) * rate ) ), 0.0f ) );
		int32_t last = static_cast < int32_t > ( base::floor ( static_cast < float > ( when.time * rate ) ) );

		first = base::most ( first, last - ( foam_most - 1 ) );

		for ( int32_t k = first; k <= last; k++ ) {
			uint32_t n = static_cast < uint32_t > ( k );
			float age = static_cast < float > ( when.time - static_cast < double > ( k ) / rate );
			float part = base::clamp ( age / static_cast < float > ( life ), 0.0f, 1.0f );
			float swing = age * 3.0f + noise_at ( n, 3u, seed ) * 6.2831853f;

			swing -= 6.2831853f * base::floor ( swing / 6.2831853f );
			table.push ( px + ( noise_at ( n, 1u, seed ) * 2.0f - 1.0f ) * size * 3.0f + wobble * base::sine ( swing ) );
			table.push ( py - rise * age );
			table.push ( size * ( 0.5f + 0.5f * noise_at ( n, 2u, seed ) ) * ( 1.0f + 0.2f * age ) );
			table.push ( base::clamp ( age / 0.15f, 0.0f, 1.0f ) * ( 1.0f - part * part * part ) );
		}
	}

	plain_color ( values [ 6 ], extra );
	extra [ 3 ] = static_cast < float > ( table.count ( ) / 4 );
}

void fx::foam ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	float extra [ 4 ];

	foam_table ( picture, values, when, extra, table );

	int32_t count = static_cast < int32_t > ( extra [ 3 ] );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;
			float made [ 4 ] = { };
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			for ( int32_t k = 0; k < count; k++ ) {
				const float* b = table.data ( ) + k * 4;
				float dx = px - b [ 0 ];
				float dy = py - b [ 1 ];
				float d = base::root ( dx * dx + dy * dy );
				float hx = px - ( b [ 0 ] - b [ 2 ] * 0.35f );
				float hy = py - ( b [ 1 ] - b [ 2 ] * 0.35f );
				float ring = base::clamp ( 1.0f - base::absolute ( d - b [ 2 ] * 0.9f ) / ( b [ 2 ] * 0.15f + 0.5f ), 0.0f, 1.0f );
				float inner = base::clamp ( b [ 2 ] - d + 0.5f, 0.0f, 1.0f ) * 0.15f;
				float spot = base::clamp ( b [ 2 ] * 0.2f - base::root ( hx * hx + hy * hy ) + 0.5f, 0.0f, 1.0f );
				float alpha = base::clamp ( ring + spot + inner, 0.0f, 1.0f ) * b [ 3 ];

				for ( int32_t c = 0; c < 3; c++ )
					made [ c ] = base::clamp ( ( extra [ c ] * ( ring + inner ) + spot ) / base::most ( ring + spot + inner, 0.0001f ), 0.0f, 1.0f ) * alpha + made [ c ] * ( 1.0f - alpha );

				made [ 3 ] = alpha + made [ 3 ] * ( 1.0f - alpha );
			}

			for ( int32_t c = 0; c < 4; c++ )
				pixel [ c ] = made [ c ] + pixel [ c ] * ( 1.0f - made [ 3 ] );
		}
	}
}

void fx::foam_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	foam_table ( picture, values, when, extra, table );

	if ( table.empty ( ) ) {
		table.push ( 0.0f );
		table.push ( 0.0f );
		table.push ( 0.0f );
		table.push ( 0.0f );
	}
}

void fx::playground_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	float px = static_cast < float > ( picture.width ) * values [ 1 ] [ 0 ] / 100.0f;
	float py = static_cast < float > ( picture.height ) * values [ 1 ] [ 1 ] / 100.0f;
	float aim = values [ 2 ] [ 0 ] * base::pi / 180.0f;
	float speed = values [ 3 ] [ 0 ];
	float gravity = values [ 5 ] [ 0 ];
	float radius = base::most ( values [ 6 ] [ 0 ], 0.1f );
	float age = static_cast < float > ( when.time );

	table.clear ( );
	aim -= 2.0f * base::pi * base::floor ( aim / ( 2.0f * base::pi ) );

	if ( values [ 0 ] [ 0 ] >= 0.5f ) {
		int32_t across = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 4 ] [ 0 ] + 0.5f ), 1.0f, 40.0f ) );
		int32_t down = base::most ( static_cast < int32_t > ( static_cast < float > ( across ) * static_cast < float > ( picture.height ) / base::most ( static_cast < float > ( picture.width ), 1.0f ) + 0.5f ), 1 );
		float vx = base::cosine ( aim ) * speed;
		float vy = base::sine ( aim ) * speed;

		for ( int32_t j = 0; j < down && age >= 0.0f; j++ ) {
			for ( int32_t i = 0; i < across; i++ ) {
				table.push ( ( static_cast < float > ( i ) + 0.5f ) / static_cast < float > ( across ) * static_cast < float > ( picture.width ) + vx * age );
				table.push ( ( static_cast < float > ( j ) + 0.5f ) / static_cast < float > ( down ) * static_cast < float > ( picture.height ) + vy * age + 0.5f * gravity * age * age );
				table.push ( radius );
				table.push ( 1.0f );
			}
		}
	} else {
		double rate = values [ 4 ] [ 0 ];
		double life = 5.0;

		if ( rate > 0.0 && when.time >= 0.0 ) {
			int32_t first = static_cast < int32_t > ( base::most ( base::ceil ( static_cast < float > ( ( when.time - life ) * rate ) ), 0.0f ) );
			int32_t last = static_cast < int32_t > ( base::floor ( static_cast < float > ( when.time * rate ) ) );

			first = base::most ( first, last - ( playground_most - 1 ) );

			for ( int32_t k = first; k <= last; k++ ) {
				uint32_t n = static_cast < uint32_t > ( k );
				float t = static_cast < float > ( when.time - static_cast < double > ( k ) / rate );
				float angle = aim + ( noise_at ( n, 1u, 31u ) * 2.0f - 1.0f ) * 0.17453293f;
				float pace = speed * ( 0.8f + 0.4f * noise_at ( n, 2u, 31u ) );

				table.push ( px + base::cosine ( angle ) * pace * t );
				table.push ( py + base::sine ( angle ) * pace * t + 0.5f * gravity * t * t );
				table.push ( radius );
				table.push ( 1.0f );
			}
		}
	}

	extra [ 0 ] = static_cast < float > ( table.count ( ) / 4 );
	plain_color ( values [ 7 ], extra + 1 );
}

void fx::dots_draw ( draw::canvas& picture, const base::list < float >& table, const float* rgb ) {
	for ( int32_t i = 0; i < picture.rgba.count ( ); i++ )
		picture.rgba [ i ] = 0.0f;

	for ( int32_t k = 0; k + 3 < table.count ( ); k += 4 )
		simulate_dot ( picture, table [ k ], table [ k + 1 ], table [ k + 2 ], rgb, table [ k + 3 ] );
}

void fx::particle_playground ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	float extra [ 4 ];

	playground_table ( picture, values, when, extra, table );
	dots_draw ( picture, table, extra + 1 );
}

void fx::particle_playground_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	playground_table ( picture, values, when, extra, table );
}

void fx::world_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	float ox = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float oy = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	double rate = values [ 1 ] [ 0 ];
	double life = base::most ( values [ 2 ] [ 0 ], 0.05f );
	float speed = values [ 3 ] [ 0 ];
	float gravity = values [ 3 ] [ 1 ];
	float floor_y = base::most ( values [ 4 ] [ 0 ], 0.0f );
	float yaw = values [ 5 ] [ 0 ] * base::pi / 180.0f;
	float pitch = values [ 5 ] [ 1 ] * base::pi / 180.0f;
	float size = base::most ( values [ 6 ] [ 0 ], 0.1f );
	float reach = base::most ( base::root ( static_cast < float > ( picture.width * picture.width + picture.height * picture.height ) ), 1.0f );
	base::list < float > depths;

	yaw -= 2.0f * base::pi * base::floor ( yaw / ( 2.0f * base::pi ) );
	pitch -= 2.0f * base::pi * base::floor ( pitch / ( 2.0f * base::pi ) );

	float cy = base::cosine ( yaw );
	float sy = base::sine ( yaw );
	float cp = base::cosine ( pitch );
	float sp = base::sine ( pitch );

	table.clear ( );

	if ( rate > 0.0 && when.time >= 0.0 ) {
		int32_t first = static_cast < int32_t > ( base::most ( base::ceil ( static_cast < float > ( ( when.time - life ) * rate ) ), 0.0f ) );
		int32_t last = static_cast < int32_t > ( base::floor ( static_cast < float > ( when.time * rate ) ) );

		first = base::most ( first, last - ( playground_most - 1 ) );

		for ( int32_t k = first; k <= last; k++ ) {
			uint32_t n = static_cast < uint32_t > ( k );
			float age = static_cast < float > ( when.time - static_cast < double > ( k ) / rate );
			float around = noise_at ( n, 1u, 37u ) * 2.0f * base::pi;
			float up = noise_at ( n, 2u, 37u ) * 2.0f - 1.0f;
			float flat = base::root ( base::most ( 1.0f - up * up, 0.0f ) );
			float pace = speed * ( 0.6f + 0.4f * noise_at ( n, 3u, 37u ) );
			float vx = base::cosine ( around ) * flat * pace;
			float vy = up * pace;
			float vz = base::sine ( around ) * flat * pace;
			float x = vx * age;
			float y = vy * age + 0.5f * gravity * age * age;
			float z = vz * age;

			if ( gravity > 0.0f && y > floor_y ) {
				float hit = ( -vy + base::root ( base::most ( vy * vy + 2.0f * gravity * floor_y, 0.0f ) ) ) / gravity;
				float after = age - hit;
				float bounce = -( vy + gravity * hit ) * 0.5f;

				x = vx * age;
				z = vz * age;
				y = base::least ( floor_y + bounce * after + 0.5f * gravity * after * after, floor_y );
			}

			float rx = x * cy + z * sy;
			float rz = -x * sy + z * cy;
			float ry = y * cp - rz * sp;
			float depth = y * sp + rz * cp + reach;

			if ( depth < 1.0f )
				continue;

			float scale = reach / depth;
			float d = depth;
			int32_t at = depths.count ( );

			depths.push ( d );
			table.push ( ox + rx * scale );
			table.push ( oy + ry * scale );
			table.push ( size * scale );
			table.push ( 1.0f - base::clamp ( age / static_cast < float > ( life ), 0.0f, 1.0f ) );

			while ( at > 0 && depths [ at - 1 ] < depths [ at ] ) {
				float kept = depths [ at - 1 ];

				depths [ at - 1 ] = depths [ at ];
				depths [ at ] = kept;

				for ( int32_t c = 0; c < 4; c++ ) {
					float swap = table [ ( at - 1 ) * 4 + c ];

					table [ ( at - 1 ) * 4 + c ] = table [ at * 4 + c ];
					table [ at * 4 + c ] = swap;
				}

				at--;
			}
		}
	}

	extra [ 0 ] = static_cast < float > ( table.count ( ) / 4 );
	plain_color ( values [ 7 ], extra + 1 );
}

void fx::particle_world_3d ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	float extra [ 4 ];

	world_table ( picture, values, when, extra, table );
	dots_draw ( picture, table, extra + 1 );
}

void fx::particle_world_3d_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	world_table ( picture, values, when, extra, table );
}

void fx::swarms_add ( ) {
	kind& mercury = catalog_add ( "mr_mercury", "Mr. Mercury", "Simulation", "Squirts lit, liquid-metal blobs from a producer that fly, fall and run together, colored by the layer at the producer.", mr_mercury );

	with_point ( mercury, "producer", 50.0f, 25.0f, "Where the blobs come from, in percent of width and height" );
	with_number ( mercury, "radius", 30.0f, 0.5f, 2000.0f, "Size of a blob in pixels" );
	with_number ( mercury, "birth_rate", 6.0f, 0.0f, 1000.0f, "Blobs a second" );
	with_number ( mercury, "longevity", 3.0f, 0.05f, 1000.0f, "Seconds a blob lasts" );
	with_number ( mercury, "velocity", 150.0f, -100000.0f, 100000.0f, "Starting speed in pixels a second" );
	with_number ( mercury, "gravity", 300.0f, -100000.0f, 100000.0f, "Pull downward in pixels a second squared" );
	with_number ( mercury, "light_direction", -45.0f, -3600.0f, 3600.0f, "Direction the light comes from, in degrees" );
	with_number ( mercury, "influence", 1.5f, 0.1f, 10.0f, "How far each blob reaches to run into others" );
	with_shade ( mercury,
		"px = pos.x + 0.5; py = pos.y + 0.5; field = 0; gx = 0; gy = 0;"
		"repeat k from 0 to p8.x - 1 {"
		"  b = item(k); dx = px - b.x; dy = py - b.y; u = dx * dx + dy * dy + 1;"
		"  field = field + b.z / u; gx = gx + -2 * b.z * dx / (u * u); gy = gy + -2 * b.z * dy / (u * u);"
		"}"
		"alpha = clamp((field - 1) * 4 + 0.5, 0, 1);"
		"nx = -gx / max(field, 0.0001) * p8.w * 0.5; ny = -gy / max(field, 0.0001) * p8.w * 0.5; inv = 1 / sqrt(nx * nx + ny * ny + 1);"
		"lit = max((nx * p8.y + ny * p8.z + 0.70710678) * inv, 0);"
		"hz = 1.70710678; hs = sqrt(p8.y * p8.y + p8.z * p8.z + hz * hz);"
		"shine = pow(max((nx * p8.y / hs + ny * p8.z / hs + hz / hs) * inv, 0), 40);"
		"c = clamp(vec(p9.x, p9.y, p9.z, 0) * (0.3 + 0.7 * lit) + shine * 0.8, 0, 1) * alpha;"
		"blob = vec(c.x, c.y, c.z, alpha);"
		"out = blob + under * (1 - alpha);" );
	prepare_named ( "mr_mercury", mr_mercury_prepare );

	kind& bubbles = catalog_add ( "foam", "Foam", "Simulation", "Blows bubbles from a producer that rise, wobble, grow and pop, drawn with a colored rim and a highlight.", foam );

	with_point ( bubbles, "producer", 50.0f, 90.0f, "Where the bubbles come from, in percent of width and height" );
	with_number ( bubbles, "size", 20.0f, 0.5f, 2000.0f, "Size of a bubble in pixels" );
	with_number ( bubbles, "birth_rate", 8.0f, 0.0f, 1000.0f, "Bubbles a second" );
	with_number ( bubbles, "lifespan", 4.0f, 0.05f, 1000.0f, "Seconds a bubble lasts before it pops" );
	with_number ( bubbles, "velocity", 120.0f, -100000.0f, 100000.0f, "How fast the bubbles rise, in pixels a second" );
	with_number ( bubbles, "wobble", 20.0f, 0.0f, 10000.0f, "How far the bubbles sway, in pixels" );
	with_color ( bubbles, "color", 0xBFE3FF, "Color of the bubble rims" );
	with_number ( bubbles, "seed", 1.0f, 0.0f, 100000.0f, "Picks a different stream of bubbles" );
	with_shade ( bubbles,
		"px = pos.x + 0.5; py = pos.y + 0.5; made = vec(0, 0, 0, 0);"
		"repeat k from 0 to p8.w - 1 {"
		"  b = item(k); dx = px - b.x; dy = py - b.y; d = sqrt(dx * dx + dy * dy);"
		"  hx = px - (b.x - b.z * 0.35); hy = py - (b.y - b.z * 0.35);"
		"  ring = clamp(1 - abs(d - b.z * 0.9) / (b.z * 0.15 + 0.5), 0, 1);"
		"  inner = clamp(b.z - d + 0.5, 0, 1) * 0.15;"
		"  spot = clamp(b.z * 0.2 - sqrt(hx * hx + hy * hy) + 0.5, 0, 1);"
		"  sum = ring + spot + inner; alpha = clamp(sum, 0, 1) * b.w;"
		"  c = clamp((vec(p8.x, p8.y, p8.z, 0) * (ring + inner) + spot) / max(sum, 0.0001), 0, 1) * alpha;"
		"  made = vec(c.x, c.y, c.z, alpha) + made * (1 - alpha);"
		"}"
		"out = made + under * (1 - made.w);" );
	prepare_named ( "foam", foam_prepare );

	kind& playground = catalog_add ( "particle_playground", "Particle playground", "Simulation", "Fires particles from a cannon or releases a grid of them, with a direction, speed and gravity.", particle_playground );

	with_number ( playground, "emitter", 0.0f, 0.0f, 1.0f, "0 cannon, 1 grid" );
	with_point ( playground, "position", 50.0f, 85.0f, "Where the cannon sits, in percent of width and height" );
	with_number ( playground, "direction", -90.0f, -3600.0f, 3600.0f, "Direction the particles fly, in degrees" );
	with_number ( playground, "velocity", 300.0f, -100000.0f, 100000.0f, "Starting speed in pixels a second" );
	with_number ( playground, "rate", 40.0f, 0.0f, 10000.0f, "Particles a second from the cannon, or particles across the grid" );
	with_number ( playground, "gravity", 300.0f, -100000.0f, 100000.0f, "Pull downward in pixels a second squared" );
	with_number ( playground, "radius", 3.0f, 0.1f, 1000.0f, "Size of a particle in pixels" );
	with_color ( playground, "color", 0xE6C34A, "Particle color" );
	with_shade ( playground,
		"made = vec(0, 0, 0, 0); tint = vec(p8.y, p8.z, p8.w, 1);"
		"repeat i from 0 to p8.x - 1 {"
		"  d = item(i); dx = pos.x + 0.5 - d.x; dy = pos.y + 0.5 - d.y;"
		"  cover = clamp(d.z + 0.5 - sqrt(dx * dx + dy * dy), 0, 1);"
		"  cover = cover * mix(1, d.z * 2, 1 - step(0.5, d.z));"
		"  cover = max(min(cover * d.w, 1), 0);"
		"  made = tint * cover + made * (1 - cover);"
		"}"
		"out = made;" );
	prepare_named ( "particle_playground", particle_playground_prepare );

	kind& world = catalog_add ( "particle_world_3d", "Particle world 3D", "Simulation", "Sprays particles into a 3D world where they fall, bounce off a floor and are seen through an orbiting camera.", particle_world_3d );

	with_point ( world, "producer", 50.0f, 40.0f, "Where the particles start, in percent of width and height" );
	with_number ( world, "birth_rate", 60.0f, 0.0f, 10000.0f, "Particles a second" );
	with_number ( world, "longevity", 3.0f, 0.05f, 1000.0f, "Seconds a particle lasts" );
	with_point ( world, "physics", 300.0f, 400.0f, "Starting speed and gravity, in pixels a second and a second squared" );
	with_number ( world, "floor", 300.0f, 0.0f, 100000.0f, "How far below the producer the floor is, in pixels" );
	with_point ( world, "camera", 30.0f, 15.0f, "Turn and tilt of the camera around the producer, in degrees" );
	with_number ( world, "size", 4.0f, 0.1f, 1000.0f, "Size of a particle in pixels at the producer's distance" );
	with_color ( world, "color", 0x8FD3FF, "Particle color" );
	with_shade ( world,
		"made = vec(0, 0, 0, 0); tint = vec(p8.y, p8.z, p8.w, 1);"
		"repeat i from 0 to p8.x - 1 {"
		"  d = item(i); dx = pos.x + 0.5 - d.x; dy = pos.y + 0.5 - d.y;"
		"  cover = clamp(d.z + 0.5 - sqrt(dx * dx + dy * dy), 0, 1);"
		"  cover = cover * mix(1, d.z * 2, 1 - step(0.5, d.z));"
		"  cover = max(min(cover * d.w, 1), 0);"
		"  made = tint * cover + made * (1 - cover);"
		"}"
		"out = made;" );
	prepare_named ( "particle_world_3d", particle_world_3d_prepare );
}